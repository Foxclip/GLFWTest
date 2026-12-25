#include "particle_field.h"

#include <cmath>
#include <cstdlib>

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
