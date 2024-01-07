#pragma once

#include <vector>
#include <filesystem>

struct TextureData {
    int width = 0;
    int height = 0;
    std::vector<unsigned char> data;
};

class TextureDataLoader {
public:
    virtual ~TextureDataLoader() = default;

    /**
     * Loads texture data. Sets fields width, height and data.
     */
    virtual TextureData load() = 0;
};

class PreloadedTextureDataLoader : public TextureDataLoader {
public:
    PreloadedTextureDataLoader(TextureData data);

    TextureData load() override;

private:
    TextureData textureData;
};

class FileTextureData : public TextureDataLoader {
public:
    FileTextureData(std::filesystem::path path);

    TextureData load() override;

private:
    std::filesystem::path path;
};
