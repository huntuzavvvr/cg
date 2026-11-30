#!/bin/zsh
set -eu
project_dir="${0:A:h}"
export VULKAN_SDK="${VULKAN_SDK:-$HOME/VulkanSDK/1.4.321.0/macOS}"
export PATH="$VULKAN_SDK/bin:/opt/homebrew/bin:$PATH"
export DYLD_LIBRARY_PATH="$VULKAN_SDK/lib${DYLD_LIBRARY_PATH:+:$DYLD_LIBRARY_PATH}"
export VK_DRIVER_FILES="$VULKAN_SDK/share/vulkan/icd.d/MoltenVK_icd.json"
export VK_ICD_FILENAMES="$VK_DRIVER_FILES"
export VK_LAYER_PATH="$VULKAN_SDK/share/vulkan/explicit_layer.d"
unset VK_ADD_DRIVER_FILES VK_ADD_LAYER_PATH
cd "$project_dir"
if [[ ! -x build-debug/vulkan-starter-app ]]; then
    ./build.sh
fi
exec ./build-debug/vulkan-starter-app "$@"
