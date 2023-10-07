### Build
Simply use CMake commands or CMake GUI to build.

### Regarding Vulkan
Beware that CMake attempts to find Vulkan by itself (see CMakeLists.txt at root). 
If not found, you have to enter the path of Vulkan manually.
You can download Vulkan SDK [here](https://vulkan.lunarg.com/sdk/home#windows).

### Tips
- Currently only Windows supported.
- Beware the path of shader files are obtained dynamically using ```std::filepath::current_path(fileName)```. If necessary, please modify it accordingly, and then build it. See also ```Engine::make_pipeline()```. This must be improved in the future.