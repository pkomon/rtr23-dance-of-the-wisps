#pragma once

#include <vector>
#include <filesystem>

/**
 * Wrapper for stbi_load, see stb_image.h for documentation
 * This wrapper always uses STBI_rgb_alpha for desired_channels, forcing the output image to have 4 components.
 */
unsigned char *stbi_load_wrapper(char const *filename, int *x, int *y, int *channels_in_file);

/**
 * Wrapper for stbi_load, see stb_image.h for documentation
 * This wrapper always uses STBI_rgb_alpha for desired_channels, forcing the output image to have 4 components.
 */
unsigned char *stbi_load_from_memory_wrapper(unsigned char const *buffer, int len, int *x, int *y, int *channels_in_file);


/**
 * Holds image size (width, height) and pixel data in a std::vector (RGBA components, 1 byte per component).
 * The default implementation can be used for preloaded textures (i.e. for gltf loading).
 */
class TextureData {
public:
    TextureData() = default;
    TextureData(int width, int height, const std::vector<unsigned char>& data);

    virtual ~TextureData() = default;

    /**
     * Loads image data.
     * Note: Before this call, width, height and data may contain garbage.
     * Side effect: width, height and data contain values
     */
    virtual void load();

    /**
     * Frees resources allocated for pixel data.
     * Side effect: data contains nothing and/or garbage
     */
    virtual void release();

    int width = 0;
    int height = 0;
    std::vector<unsigned char> data;
};

class FileTextureData: public TextureData {
public:
    FileTextureData(std::filesystem::path path);

    void load() override;

private:
    std::filesystem::path path;
};