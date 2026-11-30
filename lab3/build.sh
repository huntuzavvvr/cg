#!/bin/zsh
set -eu
project_dir="${0:A:h}"
export VULKAN_SDK="${VULKAN_SDK:-$HOME/VulkanSDK/1.4.321.0/macOS}"
export PATH="$VULKAN_SDK/bin:/opt/homebrew/bin:$PATH"
cd "$project_dir"
cmake --preset macos-debug
cmake --build build-debug --parallel 4
ctest --test-dir build-debug --output-on-failure
