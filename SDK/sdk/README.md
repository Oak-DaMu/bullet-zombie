
# SDK 层架构

![SDK](../sdk.png)

# Files
```
📦 SDK
├── 📂 agent   # 示例
└── 📂 sdk
```
```
# CPU
Remove-Item build-win-cpu -Recurse -Force -ErrorAction SilentlyContinue; Remove-Item sdk-cpu -Recurse -Force; cmake -S . -B build-win-cpu -DGGML_CUDA=OFF
# CUDA GPU
Remove-Item build-win-cuda -Recurse -Force -ErrorAction SilentlyContinue; Remove-Item sdk-gpu -Recurse -Force; cmake -S . -B build-win-cuda -DGGML_CUDA=ON
# Vulkan GPU
Remove-Item build-win-vulkan -Recurse -Force -ErrorAction SilentlyContinue; Remove-Item sdk-gpu -Recurse -Force; cmake -S . -B build-win-vulkan -DGGML_VULKAN=ON
# Linux CPU
rm -rf build-linux-cpu; rm -rf sdk-cpu-linux; cmake -S . -B build-linux-cpu -DGGML_CUDA=OFF
# Linux GPU
rm -rf build-linux-cuda; rm -rf sdk-gpu-linux; cmake -S . -B build-linux-cuda -DGGML_CUDA=ON
# Linux Vulkan GPU
rm -rf build-linux-vulkan; rm -rf sdk-vulkan-gpu-linux; cmake -S . -B build-linux-vulkan -DGGML_VULKAN=ON

# Debug

# CPU
cmake --build build-win-cpu --config Debug --target mclib
cmake --install build-win-cpu --config Debug --prefix your_path/sdk-cpu
# CUDA GPU
cmake --build build-win-cuda --config Debug --target mclib
cmake --install build-win-cuda --config Debug --prefix your_path/sdk-gpu
# Vulkan GPU
cmake --build build-win-vulkan --config Debug --target mclib
cmake --install build-win-vulkan --config Debug --prefix your_path/sdk-gpu
# Linux CPU
cmake --build build-linux-cpu --config Debug --target mclib
cmake --install build-linux-cpu --config Debug --prefix sdk-cpu-linux
# Linux GPU
cmake --build build-linux-cuda --config Debug --target mclib
cmake --install build-linux-cuda --config Debug --prefix sdk-gpu-linux
# Linux Vulkan GPU
cmake --build build-linux-vulkan --config Debug --target mclib
cmake --install build-linux-vulkan --config Debug --prefix sdk-vulkan-gpu-linux

# Release

# CPU
cmake --build build-win-cpu --config Release --target mclib
cmake --install build-win-cpu --config Release --prefix your_path/sdk-cpu
# CUDA GPU
cmake --build build-win-cuda --config Release --target mclib
cmake --install build-win-cuda --config Release --prefix your_path/sdk-gpu
# Vulkan GPU
cmake --build build-win-vulkan --config Release --target mclib
cmake --install build-win-vulkan --config Release --prefix your_path/sdk-gpu
# Linux CPU
cmake --build build-linux-cpu --config Release --target mclib
cmake --install build-linux-cpu --config Release --prefix sdk-cpu-linux
# Linux GPU
cmake --build build-linux-cuda --config Release --target mclib
cmake --install build-linux-cuda --config Release --prefix sdk-gpu-linux
# Linux Vulkan GPU
cmake --build build-linux-vulkan --config Release --target mclib
cmake --install build-linux-vulkan --config Release --prefix sdk-vulkan-gpu-linux
```
