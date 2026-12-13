#!/bin/zsh
# SPDX-License-Identifier: MIT  |  D-Cine  |  https://github.com/jamiegau/d-cine-vst
# Resolve uses the system OpenFX directory on a normal startup.
if pgrep -x Resolve >/dev/null; then
  echo 'Quit Resolve first so it can rescan OpenFX at launch.'
  exit 1
fi
open --env OFX_PLUGIN_PATH="$HOME/Library/OFX/Plugins${OFX_PLUGIN_PATH:+:$OFX_PLUGIN_PATH}" "/Applications/DaVinci Resolve/DaVinci Resolve.app"
