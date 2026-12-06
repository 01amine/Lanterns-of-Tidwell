# Lanterns of Tidewell

A game that teaches game theory through play, built on a custom Vulkan engine (C++20, SDL3, MoltenVK on Apple).
The design is in `docs/` (coming soon). The current prototype is Chapters 1–2: *Two Fishermen* and *The Long Season*.

## Build (macOS)
```sh
brew install cmake sdl3 molten-vk vulkan-loader vulkan-headers shaderc vulkan-validationlayers
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j
ctest --test-dir build            # simulation tests
export VK_LAYER_PATH=/opt/homebrew/opt/vulkan-validationlayers/share/vulkan/explicit_layer.d
./build/tidewell
```
On Linux and Windows, install the Vulkan SDK and SDL3, then use the same CMake commands.

## Play
Each night you meet a villager at the shared net. The green lantern means **share** and the red lantern means **hoard**.
Each villager has a hidden personality: Copycat, Always Hoard, Always Share, Grudger or Detective.
