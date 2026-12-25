#pragma once

#include <vector>
#include "mesh.h"
#include "sobject.h"
#include "glm/glm/glm.hpp"

class ParticleField: public SObject {
public:
    ParticleField(const std::string& name, Mesh *mesh, int count);
    Mesh* getMesh();
    std::vector<glm::mat4>& getModelMatrices();
    int getCount();
    unsigned int getModelMatricesVBO();

private:
    std::vector<glm::mat4> modelMatrices;
    Mesh *mesh;
    int count;
    unsigned int modelMatricesVBO;
    void updateModelMatrices();
    void setData();

};
