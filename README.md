### Build
Simply use CMake commands or CMake GUI to build.

### Regarding Vulkan
Beware that CMake attempts to find Vulkan by itself (see CMakeLists.txt at root). 
If not found, you have to enter the path of Vulkan manually.
You can download Vulkan SDK [here](https://vulkan.lunarg.com/sdk/home#windows).

### Tips
- Currently only Windows supported.
- Beware the path of shader files are obtained dynamically using ```std::filepath::current_path(fileName)```. If necessary, please modify it accordingly, and then build it. See also ```Engine::make_pipeline()```. This must be improved in the future.
- Beware that shader files needs to be compiled before each build (_assuming there has been a change in the shader files_). For that please run ```./shader_compiler.bat``` in the __projectRoot/src/shaders__ folder. Make sure that the compilation ends with no errors. __In the future, please automate this process including running this script before each build and stop build process in case of encountered errors in shader files.__
- Beware the Vulkan path entered in __src/shaders/shader_compiler.bat__. Modify it accordingly.\
- For devs: Careful with the use of code formatter. The order of included files matter.
- Beware that validation layers are "hardcodedly" on. In the future, this must be configurable by the user.
- Beware that all loaded meshes (i.e. triangles) must have corresponding normals per each vertex.