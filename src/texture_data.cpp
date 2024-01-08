#include "texture_data.h"
#include <utility>
#include <iostream>

#define STB_IMAGE_IMPLEMENTATION

#include "stb_image.h"

TextureData::TextureData(int width, int height, const std::vector<unsigned char> &data) :
        width(width),
        height(height),
        data(data) {}

void TextureData::load() {}

void TextureData::release() {
    data.clear();
    data.shrink_to_fit(); // Note: according to cppreference, some implementations may not actually free up space
}

FileTextureData::FileTextureData(std::filesystem::path path) : path(std::move(path)) {}

void FileTextureData::load() {
    int numChannels;
    stbi_uc *imageData = stbi_load_wrapper(path.string().c_str(), &width, &height, &numChannels);
    if (!imageData) {
        std::cerr << "Failed to load: " << path << std::endl;
    }
    data.assign(imageData, imageData + (width * height * 4)); //copy into vector
    stbi_image_free(imageData);
}

unsigned char *stbi_load_wrapper(const char *filename, int *x, int *y, int *channels_in_file) {
    return stbi_load(filename, x, y, channels_in_file, STBI_rgb_alpha);
}

unsigned char *stbi_load_from_memory_wrapper(const unsigned char *buffer, int len, int *x, int *y, int *channels_in_file) {
    return stbi_load_from_memory(buffer, len, x, y, channels_in_file, STBI_rgb_alpha);
}
