#!/bin/sh
#
# Install the Binmark language module for BBEdit
#

set -e

SOURCE="$(dirname "$0")/Binmark.plist"
DEST="$HOME/Library/Application Support/BBEdit/Language Modules"

mkdir -p "$DEST"
install -m 644 "$SOURCE" "$DEST/"

echo "Installed to: $DEST/Binmark.plist"
echo "Now restart BBEdit to load it."
