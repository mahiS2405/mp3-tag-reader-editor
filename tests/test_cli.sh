#!/bin/sh
set -e

REPO_DIR="$(pwd)"
BIN_PATH="$REPO_DIR/mp3_tag_reader"
TMP_DIR="$(mktemp -d)"
trap 'rm -rf "$TMP_DIR"' EXIT

cp "$REPO_DIR/test_song.mp3" "$TMP_DIR/sample.mp3"
cd "$TMP_DIR"

# 1. View mode (-v)
VIEW_OUT=$("$BIN_PATH" -v sample.mp3)
echo "$VIEW_OUT" | grep -q "1.Title      : something"
echo "$VIEW_OUT" | grep -q "3.Album      : Evolve"

# 2. Edit mode (-e): update option 1 (Title) to "NewTitle"
EDIT_OUT=$(printf "1\nNewTitle\n" | "$BIN_PATH" -e sample.mp3)
echo "$EDIT_OUT" | grep -q "'Title' updated successfully!"
"$BIN_PATH" -v sample.mp3 | grep -q "1.Title      : NewTitle"

# 3. Verify invalid inputs return non-zero exit code
if "$BIN_PATH" -v missing.mp3 >/dev/null 2>&1; then
    echo "FAIL: Missing file should exit non-zero"
    exit 1
fi
if "$BIN_PATH" -v song.wav >/dev/null 2>&1; then
    echo "FAIL: Non-mp3 extension should exit non-zero"
    exit 1
fi

echo "All CLI integration tests passed!"
