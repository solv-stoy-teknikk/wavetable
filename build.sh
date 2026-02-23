#!/bin/bash

# Clean up previous build and/or build artefacts...
read -p "Clean up previous build? (y/n)" -n 1 -r
echo
if [[ $REPLY =~ ^[Yy]$ ]]; then
    rm -rf build
    echo "Previous build cleaned. Starting fresh build..."
    cmake -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build -j"$(nproc)"
else # ...otherwise continue with cached build.
    echo "Continuing with cached build..."
    rm -rf build/solvfm_plugin_artefacts
    cmake -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build -j"$(nproc)"
fi

# Optionally copy plugins to default VST3 and LV2 directories
read -p "Copy plugins to default VST3 and LV2 directories? (y/n) " -n 1 -r
echo
if [[ $REPLY =~ ^[Yy]$ ]]; then
    VST3_DIR="${VST3_DIR:-$HOME/.vst3}"
    LV2_DIR="${LV2_DIR:-$HOME/.lv2}"

    if [ ! -d "$VST3_DIR" ] || [ ! -d "$LV2_DIR" ]; then
        mkdir -p "$VST3_DIR" "$LV2_DIR"
    fi
    cp -r build/solvfm_plugin_artefacts/Release/VST3/solvfm_plugin.vst3 "$VST3_DIR/"
    cp -r build/solvfm_plugin_artefacts/Release/LV2/solvfm_plugin.lv2 "$LV2_DIR/"
    echo "Plugins copied successfully."
fi
