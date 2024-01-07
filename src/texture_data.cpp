#include "texture_data.h"
#include <utility>
#include <iostream>

#define STB_IMAGE_IMPLEMENTATION

#include "stb_image.h"

PreloadedTextureDataLoader::PreloadedTextureDataLoader(TextureData textureData) : textureData(std::move(textureData)) {}

TextureData PreloadedTextureDataLoader::load() {
    return textureData;
}

FileTextureData::FileTextureData(std::filesystem::path path) : path(std::move(path)) {}

TextureData FileTextureData::load() {
    TextureData result{};
    int numChannels;
    stbi_uc *imageData = stbi_load(path.string().c_str(), &result.width, &result.height, &numChannels, STBI_rgb_alpha);
    if (!imageData) {
        std::cerr << "Failed to load: " << path << std::endl;
    }
    result.data.assign(imageData, imageData + (result.width * result.height * 4)); //copy into vector
    stbi_image_free(imageData);
    return result;
}
