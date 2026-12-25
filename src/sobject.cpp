#include "sobject.h"
#include "glm/glm/gtx/matrix_decompose.hpp"
#include "stb_image.h"

unsigned int loadFromData(unsigned char* data, int width, int height, bool srgb, GLenum edge, GLenum interpolation) {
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

unsigned int loadFromFile(std::string filename, bool srgb, GLenum edge, GLenum interpolation) {
    int width, height, nrChannels;
    //stbi_set_flip_vertically_on_load(true);
    unsigned char* data = stbi_load(filename.c_str(), &width, &height, &nrChannels, STBI_rgb_alpha);
    if (data) {
        unsigned int result = loadFromData(data, width, height, srgb, edge, interpolation);
        stbi_image_free(data);
        return result;
    } else {
        throw std::runtime_error("Failed to load texture: " + filename);
    }
}

unsigned int loadFromMemory(const unsigned char* data, int length, bool srgb, GLenum edge, GLenum interpolation) {
    int width, height, nrChannels;
    unsigned char* decoded = stbi_load_from_memory(data, length, &width, &height, &nrChannels, STBI_rgb_alpha);
    if (!decoded) {
        throw std::runtime_error("Failed to decode embedded texture");
    }
    unsigned int result = loadFromData(decoded, width, height, srgb, edge, interpolation);
    stbi_image_free(decoded);
    return result;
}

Mesh::Mesh(
    const std::string& name,
    Shader *shader,
    Material material,
    std::vector<Vertex> vertices,
    std::vector<unsigned int> indices,
    GLenum edge
) : SObject(name) {
    this->transform = glm::mat4(1.0f);
    this->shader = shader;
    this->material = material;
    this->vertices = vertices;
    this->indices = indices;
    this->edge = edge;
    setupMesh();

    this->parent = nullptr;

}

glm::mat4 SObject::getGlobalTransform() {
    if(parent) {
        return parent->getGlobalTransform() * transform;
    } else {
        return transform;
    }
}

glm::vec3 SObject::getGlobalPosition() {
    glm::vec3 scale;
    glm::quat rotation;
    glm::vec3 translation;
    glm::vec3 skew;
    glm::vec4 perspective;
    glm::decompose(getGlobalTransform(), scale, rotation, translation, skew, perspective);
    return translation;
}

void SObject::setLocalPosition(glm::vec3 position) {
    glm::vec3 scale;
    glm::quat rotation;
    glm::vec3 translation;
    glm::vec3 skew;
    glm::vec4 perspective;
    glm::decompose(transform, scale, rotation, translation, skew, perspective);
    glm::vec3 delta = position - translation;
    transform = glm::translate(transform, delta);
}

void SObject::setLocalRotation(glm::vec3 ypr) {
    glm::vec3 newYpr = glm::vec3(glm::radians(ypr.x), glm::radians(ypr.y), glm::radians(ypr.z));
    glm::vec3 scale;
    glm::quat rotation;
    glm::vec3 translation;
    glm::vec3 skew;
    glm::vec4 perspective;
    glm::decompose(transform, scale, rotation, translation, skew, perspective);
    glm::vec3 currentYpr(glm::yaw(rotation), glm::pitch(rotation), glm::roll(rotation));
    glm::vec3 delta = newYpr - currentYpr;
    glm::mat4 rot = glm::yawPitchRoll(delta.x, delta.y, delta.z);
    transform *= rot;
}

Material Mesh::getMaterial() {
    return material;
}

unsigned int Mesh::getVAO() {
    return VAO;
}

unsigned int Mesh::getIndexCount() {
    return static_cast<unsigned int>(indices.size());
}

void Mesh::setupMesh() {

    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);

    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), &vertices[0], GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), &indices[0], GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, Normal));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, TexCoords));
    glEnableVertexAttribArray(2);

    glBindVertexArray(0);

}

void Mesh::setTextures(Shader *pShader) {
    pShader->use();
    pShader->setBool("material.hasDiffuse", material.hasDiffuse);
    pShader->setBool("material.hasSpecular", material.hasSpecular);
    pShader->setVec3("material.diffuseColor", material.diffuseColor);
    pShader->setVec3("material.specularColor", material.specularColor);
    pShader->setVec3("material.mirrorColor", material.mirrorColor);
    pShader->setFloat("material.shininess", material.exponent);
    pShader->setFloat("material.reflectivity", material.reflectivity);
    pShader->setInt("material.diffuse", 1);
    pShader->setInt("material.specular", 2);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, material.diffuseTexture.getId());
    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, material.specularTexture.getId());
}

Texture::Texture(unsigned char* data, int width, int height, bool srgb, GLenum edge) {
    id = loadFromData(data, width, height, srgb, edge);
}

Texture::Texture(const unsigned char* encodedData, int encodedLength, bool srgb, GLenum edge) {
    id = loadFromMemory(encodedData, encodedLength, srgb, edge);
}

Texture::Texture(std::string filename, bool srgb, GLenum edge) {
    this->path = filename;
    id = loadFromFile(filename, srgb, edge);
}

unsigned int Texture::getId() {
    return id;
}

void SObject::rotate(glm::vec3 ypr) {
    glm::vec3 deltaYpr = glm::vec3(glm::radians(ypr.x), glm::radians(ypr.y), glm::radians(ypr.z));
    glm::mat4 rotation = glm::yawPitchRoll(deltaYpr.x, deltaYpr.y, deltaYpr.z);
    transform *= rotation;
}

glm::vec3 SObject::getGlobalScale() {
    glm::vec3 scale;
    glm::quat rotation;
    glm::vec3 translation;
    glm::vec3 skew;
    glm::vec4 perspective;
    glm::decompose(getGlobalTransform(), scale, rotation, translation, skew, perspective);
    return scale;
}

void SObject::setLocalScale(glm::vec3 newScale) {
    glm::vec3 scale;
    glm::quat rotation;
    glm::vec3 translation;
    glm::vec3 skew;
    glm::vec4 perspective;
    glm::decompose(transform, scale, rotation, translation, skew, perspective);
    glm::vec3 delta = newScale / scale;
    transform = glm::scale(transform, delta);
}

SObject * SObject::getParent() {
    return parent;
}

void SObject::setParent(SObject *parent) {
    this->parent = parent;
}

void SObject::addChild(SObject *object) {
    children.push_back(object);
}

std::vector<SObject*>& SObject::getChildren() {
    return children;
}

const std::string& SObject::getName() const {
    return this->name;
}

void SObject::setName(const std::string& name) {
    this->name = name;
}

Shader *Mesh::getShader() {
    return shader;
}

void Mesh::setShader(Shader *shader) {
    this->shader = shader;
}

SObject::SObject(const std::string& name) : name(name), transform(1.0f) { }

SObject::SObject(const std::string& name, glm::vec3 pos, glm::vec3 rot, glm::vec3 scl)
: name(name) {
    glm::mat4 matrix(1.0f);
    matrix = glm::translate(matrix, pos);
    glm::vec3 deltaYpr = glm::vec3(glm::radians(rot.x), glm::radians(rot.y), glm::radians(rot.z));
    glm::mat4 rotation = glm::yawPitchRoll(deltaYpr.x, deltaYpr.y, deltaYpr.z);
    matrix *= rotation;
    matrix = glm::scale(matrix, scl);
    transform = matrix;
}

ParticleField::ParticleField(const std::string& name, Mesh *mesh, int count): SObject(name) {
    modelMatrices.resize(count);
    this->mesh = mesh;
    this->count = count;
    updateModelMatrices();
    setData();
}

Mesh* ParticleField::getMesh() {
    return mesh;
}

std::vector<glm::mat4>& ParticleField::getModelMatrices() {
    return modelMatrices;
}

void ParticleField::updateModelMatrices() {

    srand(static_cast<int>(glfwGetTime())); // initialize random seed	
    float radius = 10.0;
    float offset = 2.5f;

    for(int i = 0; i < count; i++) {

        glm::mat4 model(1.0f);

        // 1. translation: displace along circle with 'radius' in range [-offset, offset]
        float angle = (float)i / (float)count * 360.0f;
        float displacement = (rand() % (int)(2 * offset * 100)) / 100.0f - offset;
        float x = sin(angle) * radius + displacement;
        displacement = (rand() % (int)(2 * offset * 100)) / 100.0f - offset;
        float y = displacement * 0.4f; // keep height of field smaller compared to width of x and z
        displacement = (rand() % (int)(2 * offset * 100)) / 100.0f - offset;
        float z = cos(angle) * radius + displacement;
        model = glm::translate(model, glm::vec3(x, y, z));

        // 2. scale: Scale between 0.05 and 0.25f
        float scale = 1.0f / 10.0f;
        model = glm::scale(model, glm::vec3(scale));

        // 3. rotation: add random rotation around a (semi)randomly picked rotation axis vector
        float rotAngle = static_cast<float>((rand() % 360));
        model = glm::rotate(model, rotAngle, glm::vec3(0.4f, 0.6f, 0.8f));

        // 4. now add to list of matrices
        modelMatrices[i] = model;

    }
}

int ParticleField::getCount() {
    return count;
}

unsigned int ParticleField::getModelMatricesVBO() {
    return modelMatricesVBO;
}

void ParticleField::setData() {

    unsigned int VAO = mesh->getVAO();
    glBindVertexArray(VAO);

    glGenBuffers(1, &modelMatricesVBO);
    glBindBuffer(GL_ARRAY_BUFFER, modelMatricesVBO);
    glBufferData(GL_ARRAY_BUFFER, count * sizeof(glm::mat4), modelMatrices.data(), GL_STATIC_DRAW);

    glEnableVertexAttribArray(3);
    glVertexAttribPointer(3, 4, GL_FLOAT, GL_FALSE, sizeof(glm::mat4), (void*)0);
    glEnableVertexAttribArray(4);
    glVertexAttribPointer(4, 4, GL_FLOAT, GL_FALSE, sizeof(glm::mat4), (void*)(sizeof(glm::vec4)));
    glEnableVertexAttribArray(5);
    glVertexAttribPointer(5, 4, GL_FLOAT, GL_FALSE, sizeof(glm::mat4), (void*)(2 * sizeof(glm::vec4)));
    glEnableVertexAttribArray(6);
    glVertexAttribPointer(6, 4, GL_FLOAT, GL_FALSE, sizeof(glm::mat4), (void*)(3 * sizeof(glm::vec4)));

    glVertexAttribDivisor(3, 1);
    glVertexAttribDivisor(4, 1);
    glVertexAttribDivisor(5, 1);
    glVertexAttribDivisor(6, 1);

    glBindVertexArray(0);

}
