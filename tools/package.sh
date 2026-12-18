#!/bin/sh
# Builds the plugin for the MPC and makes the zip for Releases. Run from anywhere.
set -e
cd "$(dirname "$0")/.."
python3 ../sdk/tools/build.py .
python3 ../sdk/tools/package.py .
# The MIT texts go at the top of the zip, next to INSTALL.txt
# (the SDK's package.py does not add them).
version=$(python3 -c 'import json;print(json.load(open("plugin.json"))["version"])')
zip="dist/acid-line-$version-mpc.zip"
tmp=$(mktemp -d)
cp LICENSE "$tmp/LICENSE.txt"
cp src/open303/License.txt "$tmp/LICENSE-Open303.txt"
(cd "$tmp" && zip -X -q "$OLDPWD/$zip" LICENSE.txt LICENSE-Open303.txt)
rm -rf "$tmp"
echo "Packaged: $zip"
