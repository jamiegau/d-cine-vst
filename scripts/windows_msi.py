# SPDX-License-Identifier: MIT | https://github.com/jamiegau/d-cine-vst
"""Compile a self-contained x64 MSI with wixl and Windows Installer standard actions."""
from pathlib import Path, PureWindowsPath
import subprocess
from installer_dialogs import add_dialogs
from tempfile import TemporaryDirectory
from uuid import UUID, uuid5
from xml.etree.ElementTree import Element, SubElement, ElementTree

# Keep this stable across releases. Version changes generate new product codes.
UPGRADE = UUID("94818ba8-fc9b-48bd-a4c1-c6a8d51e5052")
TITLE = "D-Cine Post Production Tools"


def make_msi(output, version, files):
    product_id = str(uuid5(UPGRADE, version)).upper()
    wix = Element("Wix", xmlns="http://schemas.microsoft.com/wix/2006/wi")
    product = SubElement(wix, "Product", Id=product_id, Manufacturer="D-Cine",
                         Name=TITLE, Language="1033", Version=version, UpgradeCode=str(UPGRADE).upper())
    SubElement(product, "Package", InstallerVersion="500", Compressed="yes", InstallScope="perMachine")
    SubElement(product, "MajorUpgrade", DowngradeErrorMessage="A newer D-Cine version is installed.")
    SubElement(product, "Property", Id="DefaultUIFont", Value="Body")
    SubElement(product, "Media", Id="1", Cabinet="dcine.cab", EmbedCab="yes")
    SubElement(product, "Property", Id="ARPHELPLINK", Value="https://github.com/jamiegau/d-cine-vst")
    SubElement(product, "Condition", Message="D-Cine requires 64-bit Windows.").text = "VersionNT64"
    SubElement(product, "Condition", Message="Use the interactive installer to confirm replacement.").text = (
        'Installed OR NOT WIX_UPGRADE_DETECTED OR DCINE_REPLACE = "1"')
    top = SubElement(product, "Directory", Id="TARGETDIR", Name="SourceDir")
    feature = SubElement(product, "Feature", Id="Core", Title=TITLE, Level="1")
    directories = {}
    search, locations, signatures = [], [], []
    with TemporaryDirectory() as tmp:
        work = Path(tmp)
        for n, (folder, relative, content) in enumerate(files):
            path = PureWindowsPath(relative)
            if path.anchor or ".." in path.parts:
                raise ValueError(relative)
            parent = top
            for i, part in enumerate((folder, *path.parts[:-1])):
                key = (parent.get("Id"), part)
                if key not in directories:
                    directories[key] = SubElement(parent, "Directory",
                        Id=part if i == 0 else f"Dir{len(directories)}", Name="." if i == 0 else part)
                parent = directories[key]
            ident = f"Item{n}"
            guid = str(uuid5(UPGRADE, folder + "/" + relative)).upper()
            comp = SubElement(parent, "Component", Id=ident, Guid=guid, Win64="yes")
            src = "payload" + str(n)
            (work / src).write_bytes(content)
            SubElement(comp, "File", Id=f"File{n}", Name=path.name, Source=src, KeyPath="yes")
            SubElement(feature, "ComponentRef", Id=ident)
            if folder == "ProgramFiles64Folder":
                continue
            # Detect manual copies before the first install. Avoid taking ownership
            # of files that the MSI would otherwise remove on uninstall.
            signature = f"Existing{n}"
            prop = f"DCINE_FOUND_{n}"
            search.append([prop, signature])
            locations.append([signature, "", f"[{folder}]{path.parent}", "0"])
            signatures.append([signature, path.name] + [""] * 7)
            message = f"Back up and move the existing {path.name} outside the scan folders before installing."
            SubElement(product, "Condition", Message=message).text = (
                f"Installed OR WIX_UPGRADE_DETECTED OR NOT {prop}")
        ElementTree(wix).write(work / "package.wxs", encoding="utf-8", xml_declaration=True)
        subprocess.run(["wixl", "-a", "x64", "-o", "package.msi", "package.wxs"], cwd=work, check=True)

        # wixl 0.106 lacks DirectorySearch. Import the three standard MSI tables
        # directly and run AppSearch before LaunchConditions in both sequences.
        def table(name, columns, types, keys, rows):
            lines = [columns, types, [name, *keys], *rows]
            (work / f"{name}.idt").write_bytes(
                "".join("\t".join(row) + "\r\n" for row in lines).encode("ascii"))

        dialogs = add_dialogs(table, search, version)
        table("AppSearch", ["Property", "Signature_"], ["s72", "s72"],
              ["Property", "Signature_"], search)
        table("DrLocator", ["Signature_", "Parent", "Path", "Depth"], ["s72", "S72", "S255", "I2"],
              ["Signature_", "Parent", "Path"], locations)
        table("Signature", ["Signature", "FileName", "MinVersion", "MaxVersion", "MinSize",
              "MaxSize", "MinDate", "MaxDate", "Languages"],
              ["s72", "s255", "S20", "S20", "I4", "I4", "I4", "I4", "S255"], ["Signature"], signatures)
        cmd = ["msibuild", "package.msi"]
        for item in sorted(work.glob("*.idt")):
            cmd.extend(["-i", item.name])
        # Detect either direction in one row. A second MSI with this exact
        # version has the same ProductCode and uses maintenance mode instead.
        cmd += ["-q", "DELETE FROM Upgrade WHERE ActionProperty = 'WIX_DOWNGRADE_DETECTED'",
                "-q", "DELETE FROM Upgrade WHERE ActionProperty = 'WIX_UPGRADE_DETECTED'",
                "-q", "INSERT INTO Upgrade (UpgradeCode, Attributes, ActionProperty) VALUES "
                      f"('{{{str(UPGRADE).upper()}}}', 1, 'WIX_UPGRADE_DETECTED')",
                "-q", "DELETE FROM LaunchCondition WHERE Condition = 'NOT WIX_DOWNGRADE_DETECTED'",
                "-q", "UPDATE Property SET Value = 'WIX_UPGRADE_DETECTED;DCINE_REPLACE' "
                      "WHERE Property = 'SecureCustomProperties'",
                "-q", "UPDATE InstallExecuteSequence SET Sequence = 1501 WHERE Action = 'RemoveExistingProducts'"]
        cmd += ["-q", "UPDATE InstallUISequence SET Sequence = 650 WHERE Action = 'LaunchConditions'"]
        for name, condition, position in dialogs:
            cmd += ["-q", f"INSERT INTO InstallUISequence (Action, Condition, Sequence) "
                          f"VALUES ('{name}', '{condition}', {position})"]
        for sequence in ["InstallExecuteSequence", "InstallUISequence"]:
            cmd += ["-q", f"INSERT INTO {sequence} (Action, Sequence) VALUES ('AppSearch', 50)"]
        subprocess.run(cmd, cwd=work, check=True)
        output.write_bytes((work / "package.msi").read_bytes())
    return "{" + product_id + "}"
