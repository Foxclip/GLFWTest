#include "mesh.h"

Mesh::Mesh(
    const std::string& name,
    Shader* shader,
    Material material,
    std::vector<Vertex> vertices,
    std::vector<unsigned int> indices
) : SObject(name) {
    this->transform = glm::mat4(1.0f);
    this->shader = shader;
    this->material = material;
    this->vertices = vertices;
    this->indices = indices;
    setupMesh();

    this->parent = nullptr;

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

Shader *Mesh::getShader() {
    return shader;
}

void Mesh::setShader(Shader *shader) {
    this->shader = shader;
}
