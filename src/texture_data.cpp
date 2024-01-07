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
    stbi_uc *imageData = stbi_load(path.string().c_str(), &width, &height, &numChannels, STBI_rgb_alpha);
    if (!imageData) {
        std::cerr << "Failed to load: " << path << std::endl;
    }
    data.assign(imageData, imageData + (width * height * 4)); //copy into vector
    stbi_image_free(imageData);
}
