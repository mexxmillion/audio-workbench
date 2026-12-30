set -e
SDK=${SDK:-../../max-sdk-base/c74support}
dest="../../build/coast-flow/Max/Coast Flow"
stage=$(mktemp -d)
out="$stage/plcoastflow2~.mxo/Contents"
mkdir -p "$dest"
mkdir -p "$out/MacOS"
cat > "$out/Info.plist" <<'XML'
<?xml version="1.0" encoding="UTF-8"?>
<plist version="1.0"><dict>
<key>CFBundleExecutable</key><string>plcoastflow2~</string>
<key>CFBundleIdentifier</key><string>audio.phaseloom.coastflow.max</string>
<key>CFBundleName</key><string>plcoastflow2~</string>
<key>CFBundlePackageType</key><string>iLaX</string>
<key>CFBundleVersion</key><string>1.0.0</string>
</dict></plist>
XML
clang++ -std=c++17 -O3 -fvisibility=hidden -bundle -F"$SDK/msp-includes" -framework MaxAudioAPI -undefined dynamic_lookup -I"$SDK/max-includes" -I"$SDK/msp-includes" external.cpp -o "$out/MacOS/plcoastflow2~"
codesign -fs - "$stage/plcoastflow2~.mxo"
codesign --verify --strict "$stage/plcoastflow2~.mxo"
cp -RX "$stage/plcoastflow2~.mxo" "$dest/"
xattr -d com.apple.FinderInfo "$dest/plcoastflow2~.mxo" 2>/dev/null || true
codesign --verify "$dest/plcoastflow2~.mxo"
python3 -c 'import shutil,sys;shutil.rmtree(sys.argv[1])' "$stage"
