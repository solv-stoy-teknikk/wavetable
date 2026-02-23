#!/bin/sh
# This script is used to set up the build environment for the CI workflows.
# It is run at the start of each workflow to ensure that the necessary dependencies are installed and
# the environment is configured correctly.

set -e

VERSION=$(grep -oP '(?<=<version>)[^<]+' solv.jucer)
SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
JUCE_VERSION="${JUCE_VERSION:-8.0.12}"

echo "Setting up build environment..."
echo "-------------------------------"
echo "Script directory: ${SCRIPT_DIR}"
echo "Version: ${VERSION}"
echo "JUCE version: ${JUCE_VERSION}"

# Install system dependencies (Linux)
if [ "$(uname)" = "Linux" ]; then
  sudo apt-get update -y
  sudo apt-get install -y \
    build-essential \
    cmake \
    git \
    zip \
    unzip
fi

# Install system dependencies (Windows)
if [ "$(uname -o)" = "Msys" ]; then
  winget install -y \
    cmake \
    git \
    7zip
fi

# Additional setup steps can be added here as needed, such as installing specific versions of tools or libraries.
git clone --depth 1 --branch "${VERSION}" \
            https://github.com/silverXnoise/solv.git "${SCRIPT_DIR}"

git submodule add --quiet --branch "${JUCE_VERSION}" \
    https://github.com/juce-framework/JUCE.git Source/JUCE
