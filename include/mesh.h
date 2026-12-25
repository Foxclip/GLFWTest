#pragma once

#include <vector>
#include "shader.h"
#include "sobject.h"

class Mesh: public SObject {
public:
    Mesh(
        const std::string& name,
        Shader *shader,
        Material material,
        std::vector<Vertex> vertices,
        std::vector<unsigned int> indices
    );
    Material getMaterial();
    unsigned int getVAO();
    unsigned int getIndexCount();
    void setupMesh();
    void setTextures(Shader *pShader);
    Shader *getShader();
    void setShader(Shader *shader);

private:

    unsigned int VAO, VBO, EBO;
    Material material;
    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;

    Shader* shader;

};
