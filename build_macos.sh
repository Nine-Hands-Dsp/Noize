#!/bin/bash
# ===================================================================
#  Noize (NINE HANDS | DSP) - compilation locale macOS (binaire universel arm64 + x86_64)
#  Meme chaine que le build GitHub : CMake + Xcode, JUCE 8.0.15
#  Prerequis : Xcode (ou ses outils en ligne de commande), CMake 3.22+
#  Option : ./build_macos.sh install  -> copie aussi le .vst3 dans ~/Library/Audio/Plug-Ins/VST3
# ===================================================================
set -e
cd "$(dirname "$0")"

command -v cmake >/dev/null || { echo "[Noize] CMake introuvable (brew install cmake)"; exit 1; }

echo "[Noize] Configuration..."
cmake -B build-mac -G Xcode -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"

echo "[Noize] Compilation (Release)..."
cmake --build build-mac --config Release --parallel

OUT="build-mac/Noize_artefacts/Release/VST3/Noize.vst3"
[ -d "$OUT" ] || { echo "[Noize] Plugin introuvable apres la compilation"; exit 1; }

# signature ad hoc (sinon macOS peut refuser de charger le plugin)
codesign --force --deep --sign - "$OUT" || true

mkdir -p dist
rm -rf dist/Noize.vst3
cp -R "$OUT" dist/
echo "[Noize] OK : dist/Noize.vst3"

if [ "$1" = "install" ]; then
    mkdir -p "$HOME/Library/Audio/Plug-Ins/VST3"
    rm -rf "$HOME/Library/Audio/Plug-Ins/VST3/Noize.vst3"
    cp -R "$OUT" "$HOME/Library/Audio/Plug-Ins/VST3/"
    xattr -dr com.apple.quarantine "$HOME/Library/Audio/Plug-Ins/VST3/Noize.vst3" 2>/dev/null || true
    echo "[Noize] Installe dans ~/Library/Audio/Plug-Ins/VST3"
fi
