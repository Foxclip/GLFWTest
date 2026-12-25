#include "texture.h"
#include "stb_image.h"
#include <stdexcept>

unsigned int Texture::loadFromData(unsigned char* data, int width, int height, bool srgb, GLenum edge, GLenum interpolation) {
    unsigned int texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, edge);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, edge);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, interpolation);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, interpolation);
    GLenum srgbMode;
    if(srgb) {
        srgbMode = GL_SRGB_ALPHA;
    } else {
        srgbMode = GL_RGBA;
    }
    glTexImage2D(GL_TEXTURE_2D, 0, srgbMode, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
    glGenerateMipmap(GL_TEXTURE_2D);
    // Caller keeps ownership of `data` (it only needs to outlive glTexImage2D).
    return texture;
}

unsigned int Texture::loadFromFile(std::string filename, bool srgb, GLenum edge, GLenum interpolation) {
    int width, height, nrChannels;
    //stbi_set_flip_vertically_on_load(true);
    unsigned char* data = stbi_load(filename.c_str(), &width, &height, &nrChannels, STBI_rgb_alpha);
    if (data) {
        unsigned int result = Texture::loadFromData(data, width, height, srgb, edge, interpolation);
        stbi_image_free(data);
        return result;
    } else {
        throw std::runtime_error("Failed to load texture: " + filename);
    }
}

unsigned int Texture::loadFromMemory(const unsigned char* data, int length, bool srgb, GLenum edge, GLenum interpolation) {
    int width, height, nrChannels;
    unsigned char* decoded = stbi_load_from_memory(data, length, &width, &height, &nrChannels, STBI_rgb_alpha);
    if (!decoded) {
        throw std::runtime_error("Failed to decode embedded texture");
    }
    unsigned int result = Texture::loadFromData(decoded, width, height, srgb, edge, interpolation);
    stbi_image_free(decoded);
    return result;
}

Texture::Texture(unsigned char* data, int width, int height, bool srgb, GLenum edge) {
    id = Texture::loadFromData(data, width, height, srgb, edge);
}

Texture::Texture(const unsigned char* encodedData, int encodedLength, bool srgb, GLenum edge) {
    id = Texture::loadFromMemory(encodedData, encodedLength, srgb, edge);
}

Texture::Texture(std::string filename, bool srgb, GLenum edge) {
    this->path = filename;
    id = Texture::loadFromFile(filename, srgb, edge);
}

unsigned int Texture::getId() {
    return id;
}
