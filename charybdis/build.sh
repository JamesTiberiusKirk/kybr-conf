#!/bin/bash
# Simple ZMK build script using Docker

set -e  # Exit on any error
set -o pipefail  # Catch errors in pipes
cd "$(dirname "$0")"  # run from anywhere

echo "Cleaning up old firmware"
rm -rf ./firmware/

DOCKER_IMAGE="zmkfirmware/zmk-build-arm:4.1"

echo "Building Charybdis firmware..."
echo ""

# Build left side
echo "→ Building LEFT side..."
if ! docker run --rm \
    -u $(id -u):$(id -g) \
    -v "$(pwd):/workspace" \
    -w /workspace \
    -e ZEPHYR_BASE=/workspace/zephyr \
    "$DOCKER_IMAGE" \
    sh -c "
        set -e  # Exit on error inside docker
        [ ! -d .west ] && west init -l config/ || echo 'Workspace already initialized'
        west update
        git -C zmk apply -R --check ../patches/zmk-host-disconnect-battery.patch 2>/dev/null || git -C zmk apply ../patches/zmk-host-disconnect-battery.patch
        west build -s zmk/app -b nice_nano//zmk -d build-out/left -- -DSHIELD=charybdis_left -DZMK_CONFIG=/workspace/config -DZMK_EXTRA_MODULES=/workspace/extras -DCMAKE_PREFIX_PATH=/workspace/zephyr/share/zephyr-package/cmake
        mkdir -p firmware
        cp build-out/left/zephyr/zmk.uf2 firmware/charybdis_left.uf2
    "; then
    echo ""
    echo "✗ LEFT side build FAILED!"
    echo "  Check the error messages above."
    exit 1
fi

echo ""
echo "→ Building RIGHT side..."
if ! docker run --rm \
    -u $(id -u):$(id -g) \
    -v "$(pwd):/workspace" \
    -w /workspace \
    -e ZEPHYR_BASE=/workspace/zephyr \
    "$DOCKER_IMAGE" \
    sh -c "
        set -e  # Exit on error inside docker
        west build -s zmk/app -b nice_nano//zmk -d build-out/right -S studio-rpc-usb-uart -- -DSHIELD=charybdis_right -DZMK_CONFIG=/workspace/config -DZMK_EXTRA_MODULES=/workspace/extras -DCMAKE_PREFIX_PATH=/workspace/zephyr/share/zephyr-package/cmake
        mkdir -p firmware
        cp build-out/right/zephyr/zmk.uf2 firmware/charybdis_right.uf2
    "; then
    echo ""
    echo "✗ RIGHT side build FAILED!"
    echo "  Check the error messages above."
    exit 1
fi

echo ""
echo "✓ Build complete!"
echo "  firmware/charybdis_left.uf2"
echo "  firmware/charybdis_right.uf2"
