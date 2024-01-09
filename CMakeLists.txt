cmake_minimum_required(VERSION 3.16.3)

project(RTR-W2023)

set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
add_subdirectory(ext/glfw)

set(glm_DIR ext/glm/cmake/glm) # if necessary
find_package(glm REQUIRED)


# Finding Vulkan starts
# Following CMake lines for finding Vulkan are taken from: https://github.com/PacktPublishing/Learning-Vulkan/blob/master/Chapter%2003/HandShake/CMakeLists.txt
# AUTO_LOCATE_VULKAN - accepted value ON or OFF
# ON  - Use CMake to auto locate the Vulkan SDK.
# OFF - Vulkan SDK path can be specified manually. This is helpful to test the build on various Vulkan version.
option(AUTO_LOCATE_VULKAN "AUTO_LOCATE_VULKAN" OFF)

if(AUTO_LOCATE_VULKAN)
	message(STATUS "Attempting auto locate Vulkan using CMake......")
	
	# Find Vulkan Path using CMake's Vulkan Module
	# This will return Boolean 'Vulkan_FOUND' indicating the status of find as success(ON) or fail(OFF).
	# Include directory path - 'Vulkan_INCLUDE_DIRS' and 'Vulkan_LIBRARY' with required libraries.
	find_package(Vulkan)
	
	# Try extracting VulkanSDK path from ${Vulkan_INCLUDE_DIRS}
	if (NOT ${Vulkan_INCLUDE_DIRS} STREQUAL "")
		set(VULKAN_PATH ${Vulkan_INCLUDE_DIRS})
		STRING(REGEX REPLACE "/Include" "" VULKAN_PATH ${VULKAN_PATH})
	endif()
		 
	if(NOT Vulkan_FOUND)
		# CMake may fail to locate the libraries but could be able to 
		# provide some path in Vulkan SDK include directory variable
		# 'Vulkan_INCLUDE_DIRS', try to extract path from this.
		message(STATUS "Failed to locate Vulkan SDK, retrying again...")
		if(EXISTS "${VULKAN_PATH}")
			message(STATUS "Successfully located the Vulkan SDK: ${VULKAN_PATH}")
		else()
			message("Error: Unable to locate Vulkan SDK. Please turn off auto locate option by specifying 'AUTO_LOCATE_VULKAN' as 'OFF'")
			message("and specify manually path using 'VULKAN_SDK' and 'VULKAN_VERSION' variables in the CMakeLists.txt.")
			return()
		endif()
	endif()
else()
	message(STATUS "Attempting to locate Vulkan SDK using manual path......")
	set(VULKAN_SDK "C:/VulkanSDK")
	set(VULKAN_VERSION "1.3.268.0")
	set(VULKAN_PATH "${VULKAN_SDK}/${VULKAN_VERSION}")
	message(STATUS "Using manual specified path: ${VULKAN_PATH}")

	# Check if manual set path exists
	if(NOT EXISTS "${VULKAN_PATH}")
		message("Error: Unable to locate this Vulkan SDK path VULKAN_PATH: ${VULKAN_PATH}, please specify correct path.
		For more information on correct installation process, please refer to subsection 'Getting started with Lunar-G SDK'
		and 'Setting up first project with CMake' in Chapter 3, 'Shaking hands with the device' in this book 'Learning Vulkan', ISBN - 9781786469809.")
	   return()
	endif()
endif()

# Add any required preprocessor definitions here
# add_definitions(-DVK_USE_PLATFORM_WIN32_KHR) # causes confusion on std::max and std::min and probably many more

# vulkan-1 library for build Vulkan application.
set(VULKAN_LIB_LIST "vulkan-1")

if(${CMAKE_SYSTEM_NAME} MATCHES "Windows")
	# Include Vulkan header files from Vulkan SDK
	include_directories(AFTER ${VULKAN_PATH}/Include)

	# Link directory for vulkan-1
	link_directories(${VULKAN_PATH}/Bin;${VULKAN_PATH}/Lib;)
endif()
# Finding Vulkan ends

add_executable(
    ${PROJECT_NAME}
	
    src/main.cpp
	src/descriptor.cpp
    src/engine.cpp
	src/app.cpp
	src/scene.cpp
	src/memory.cpp
	src/image.cpp
	src/single_time_commands.cpp
	src/frame.cpp
	src/config.cpp
	src/obj_mesh.cpp
	src/shaders.cpp
	src/job.cpp
	src/compute_pipeline.cpp
	src/buffer.cpp
	src/bounding_box.cpp
	src/triangle.cpp
	src/bvh.cpp
	src/input_handler.cpp
	src/default_input_handler.cpp
	src/gltf_scene_loader.cpp
	src/mesh.cpp
	src/hardcoded_scenes.cpp
	src/camera.cpp
	src/animator.cpp
	src/transform.cpp
	src/texture_data.cpp
	src/run_config.cpp
)

include_directories(ext/stb)
include_directories(ext/tinygltf)

target_include_directories(${PROJECT_NAME} PUBLIC include)
target_include_directories(${PROJECT_NAME} PUBLIC src/shaders)

target_link_libraries(${PROJECT_NAME} glfw)
target_link_libraries(${PROJECT_NAME} glm::glm)

# Link the debug and release libraries to the project
target_link_libraries(${PROJECT_NAME} ${VULKAN_LIB_LIST})

# Define C++ version to be used for building the project
set_property(TARGET ${PROJECT_NAME} PROPERTY CXX_STANDARD 20)
set_property(TARGET ${PROJECT_NAME} PROPERTY CXX_STANDARD_REQUIRED ON)

# Check if glslangValidator is available
find_program(GLSLANG_VALIDATOR NAMES glslangValidator)

if(GLSLANG_VALIDATOR)
	function(compile_glsl_shader INPUT_FILE OUTPUT_FILE)
        set(TEMP_OUTPUT_FILE "${CMAKE_CURRENT_BINARY_DIR}/shader_compilation_log.txt")

        add_custom_command(
            OUTPUT ${OUTPUT_FILE}
            COMMAND ${GLSLANG_VALIDATOR} -V ${INPUT_FILE} -o ${OUTPUT_FILE} > ${TEMP_OUTPUT_FILE} 2>&1 || (exit 0)
            DEPENDS ${INPUT_FILE}
            COMMENT "Compiling ${INPUT_FILE} to ${OUTPUT_FILE}"
            VERBATIM
        )

        add_custom_target(dummy_target ALL DEPENDS ${OUTPUT_FILE})

        add_custom_command(
            TARGET dummy_target
            POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E echo "GLSL Shader Compilation Errors (if any). Result of the compilation can also be found at ${TEMP_OUTPUT_FILE}."
            COMMAND ${CMAKE_COMMAND} -E cat ${TEMP_OUTPUT_FILE}
            WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
            COMMENT "Checking shader compilation result."
            VERBATIM
        )
    endfunction()

    # Example usage: Compile a shader file
    set(SHADER_SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/raytracer.comp")
    set(SPIRV_OUTPUT "${CMAKE_CURRENT_SOURCE_DIR}/build/raytracer.spv")

    compile_glsl_shader(${SHADER_SOURCE} ${SPIRV_OUTPUT})

    # Add your target and link the generated SPIR-V file
    add_custom_target("${PROJECT_NAME}-Shader" DEPENDS ${SPIRV_OUTPUT})

    # Optionally, you can add this target as a dependency of another target
    add_dependencies(${PROJECT_NAME} "${PROJECT_NAME}-Shader")
else()
    message(WARNING "glslangValidator not found. Unable to compile GLSL shaders. You may try to compile the shader file using ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/shader_compiler.bat file.")
endif()