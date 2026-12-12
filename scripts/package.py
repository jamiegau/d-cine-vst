"""Package only deployable bundles, the user guide and dependency notices."""
import hashlib
from pathlib import Path
import sys
from zipfile import ZipFile, ZIP_DEFLATED

root = Path(__file__).resolve().parents[1]
dest = root / "dist"
dest.mkdir(exist_ok=True)
targets = {"mac": "macOS-arm64", "Windows": "Windows-x64", "Linux": "Linux-x64"}
for platform in sys.argv[1:] or targets:
    source = root / "build" / platform / "plugins"
    packages = [source / name for name in ("DCineLeqM.vst3", "DCineUpmix.vst3", "DCineLightBudget.ofx.bundle")]
    output = dest / f"D-Cine-0.1.0-{targets[platform]}.zip"
    with ZipFile(output, "w", compression=ZIP_DEFLATED, compresslevel=9) as z:
        for package in packages:
            files = [p for p in package.rglob("*") if p.is_file()
                     and p.suffix not in {".lib", ".pdb", ".exp"} and p.name != ".DS_Store"]
            if not any(p.parent.parent.name == "Contents" and p.name.startswith("DCine") for p in files):
                raise SystemExit(f"Missing plugin binary in {package}")
            for item in sorted(files):
                z.write(item, item.relative_to(source))
        for doc in ("README.md", "THIRD_PARTY_NOTICES.txt"):
            z.write(root / doc, doc)
        if platform == "mac":
            z.write(root / "scripts/resolve.command", "scripts/resolve.command")
    with ZipFile(output) as z:
        if z.testzip():
            raise SystemExit(f"Corrupt archive {output}")
    print(output)
with (dest / "SHA256SUMS").open("w") as sums:
    for archive in sorted(dest.glob("D-Cine-*.zip")):
        print(hashlib.sha256(archive.read_bytes()).hexdigest(), archive.name, sep="  ", file=sums)
