#pragma once

#include <string>
#include <glad/glad.h>

class Texture {
public:
    Texture() {}
    Texture(unsigned char* data, int width, int height, bool srgb, GLenum edge = GL_REPEAT);
    // Encoded image bytes (e.g. PNG/JPEG embedded in a model); decoded via stb_image.
    Texture(const unsigned char* encodedData, int encodedLength, bool srgb, GLenum edge = GL_REPEAT);
    Texture(std::string filename, bool srgb, GLenum edge = GL_REPEAT);
    static unsigned int loadFromData(
        unsigned char* data,
        int width,
        int height,
        bool srgb,
        GLenum edge = GL_REPEAT,
        GLenum interpolation = GL_LINEAR
    );
    static unsigned int loadFromFile(
        std::string filename,
        bool srgb,
        GLenum edge = GL_REPEAT,
        GLenum interpolation = GL_LINEAR
    );
    static unsigned int loadFromMemory(
        const unsigned char* data,
        int length,
        bool srgb,
        GLenum edge = GL_REPEAT,
        GLenum interpolation = GL_LINEAR
    );
    std::string path;
    unsigned int getId();

private:
    unsigned int id;
};
