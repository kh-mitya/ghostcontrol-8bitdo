#!/usr/bin/env bash
# Writes the release's catalog for PS5 Payload Manager (a custom source, schema:
# https://github.com/itsPLK/ps5-payload-manager/blob/main/CUSTOM_REPOSITORIES.md):
# one payload, this release's ELF and its SHA-256, so the manager can install
# and update it.
#
#   tools/make-payloads-json.sh GC_v0.5_8bitdo.elf [payloads.json]
#
# Upload the result to the release as `payloads.json`. GitHub serves the latest
# release's copy at a fixed address, the one added to the manager:
#
#   https://github.com/kh-mitya/ghostcontrol-8bitdo/releases/latest/download/payloads.json
#
# The version comes from VERSION in src/main.c and must match the ELF's name.
# The id stays "ghostcontrol-8bitdo" across releases: the manager keeps
# favorites and autoload by id, even though the file name carries the version.
set -euo pipefail

root=$(cd "$(dirname "$0")/.." && pwd)
[[ $# -ge 1 && $# -le 2 ]] || { echo "usage: $0 <GC_vX.Y_8bitdo.elf> [payloads.json]" >&2; exit 2; }
elf=$1
out=${2:-payloads.json}
repo=kh-mitya/ghostcontrol-8bitdo

version=$(sed -n 's/^#define VERSION *"ghostcontrol-8bitdo \(v[0-9.]*\)".*/\1/p' "$root/src/main.c")
[[ -n $version ]] || { echo "$0: no VERSION in src/main.c" >&2; exit 1; }
asset=GC_${version}_8bitdo.elf
[[ -f $elf && $(basename "$elf") == "$asset" ]] || { echo "$0: expected a file named $asset" >&2; exit 1; }
sha=$(sha256sum -- "$elf" | cut -d' ' -f1)

cat > "$out" << EOF
{
  "name": "GhostControl 8BitDo",
  "payloads": [
    {
      "id": "ghostcontrol-8bitdo",
      "name": "GhostControl 8BitDo",
      "filename": "$asset",
      "url": "https://github.com/$repo/releases/download/$version/$asset",
      "version": "$version",
      "last_update": "$(date -u +%F)",
      "description": "Play on the PS5 with an Xbox controller through the 8BitDo USB Adapter 2 (or a wired Xbox pad): it becomes a DualSense, with a button mapper on port 8096 and a Media tile.",
      "category": "Utilities & Tools",
      "checksum": "$sha",
      "author": "kh-mitya",
      "source": "https://github.com/$repo",
      "details_url": "https://github.com/$repo#readme"
    }
  ]
}
EOF
python3 -I -c 'import json,sys; p=json.load(open(sys.argv[1]))["payloads"][0]; assert p["checksum"]==sys.argv[2]' "$out" "$sha"
echo "wrote $out: $asset, sha256 $sha"
