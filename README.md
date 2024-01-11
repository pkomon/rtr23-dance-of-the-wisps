### Build
Simply use CMake commands or CMake GUI to build.

### Regarding Vulkan
Beware that CMake attempts to find Vulkan by itself (see CMakeLists.txt at root). 
If not found, you have to enter the path of Vulkan manually.
You can download Vulkan SDK [here](https://vulkan.lunarg.com/sdk/home#windows).

### Tips
- Currently only Windows supported.
- Beware the path of shader files are obtained dynamically using ```std::filepath::current_path(fileName)```. If necessary, please modify it accordingly, and then build it. See also ```Engine::make_pipeline()```. This must be improved in the future.
- Beware that shader files needs to be compiled before each build (_assuming there has been a change in the shader files_). CMake tries to automate this process using `GLSLANG_VALIDATOR` (see also `CMakeLists.txt` at the project root). However, if `GLSLANG_VALIDATOR` isn't found by CMake, you have to compile shader file(s) manually. For that please run ```./shader_compiler.bat``` in the __projectRoot/src/shaders__ folder. Make sure that the compilation ends with no errors.
- Beware the Vulkan path entered in __src/shaders/shader_compiler.bat__. Modify it accordingly.
- Beware that compiled shader file will be located at __projectRoot/build__ and expected to be read from that location. If this is not the case, please modify shader file acquisition in `Engine::makePipeline()` accordingly.
- For devs: Careful with the use of code formatter. The order of included files matter.
- Beware that validation layers are "hardcodedly" on. In the future, this must be configurable by the user.
- Beware that all loaded meshes (i.e. triangles) must have corresponding normals per each vertex.
- `FILTER_TIME_OFFSET` is currently set to 0.0, meaning reconstruction filter will be always applied to the rendered image. However, for the initial rendered frames--including when the camera is updated--beware that there might be some noticable visual artifacts. Increasing this value means that the reconstruction filter will be not applied for the defined amount of time elapsed. See also the function `evalReconstructionFilter()` and the constant defined in the compute shader.
- To improve performance, our approach mirrors the concept of image upscaling. Specifically, users can adjust the `UPSCALE_FACTOR` in `raytracer.comp` to set the desired upscaling level for the rendered image. The default value is set to `1` (i.e., no image upscaling).
  - *Details*. Rather than rendering the image in a lower resolution and then (up)scaling it with the defined `UPSCALE_FACTOR`—which would have resulted in a complex refactoring of the underlying window and image creation process—during rendering we skip every `UPSCALE_FACTOR` of pixel which we would've *ray traced*. Finally, every pixel we **ray traced** is stored into the n-neighbours of the original pixel, where n is the `UPSCALE_FACTOR`. The implementation can be found in `upscaleAndStorePixels()`, `raytracer.comp`.
- We accumulate previous renders to reduce the noise on still (scene) renders. By still renders we refer to a scene where neither the camera nor the objects moves. In case of any camera or object movement, we reset the accumulation, therefore it is expected to observe noiser images upon dynamic scenes.
  - *Details*. We use `NUMBER_RENDERS_BEFORE` constant to start accumulate previous renders (default `4`). If the value of the `DynamicSceneData::numStillRenders` exceeds this constant, we start to accumulate the previous renders. The implementation details can be found in `void storePixel(const ivec2, vec3)`.
  - Beware that in still scenes we limit the maximum amount renders to `MAX_SPP` (default `1024`). Hence, if the sum of accumulated samples per pixel count (`sceneData.numStillRenders * sceneData.spp * sceneData.spp`) exceeds this constant, we skip renders. The implementation can be found in `void main()`.