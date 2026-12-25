#pragma once

#include <vector>
#include <string>
#include <functional>
#include "shader.h"
#include "texture.h"
#include "glm/glm/glm.hpp"

struct Vertex {
    glm::vec3 Position;
    glm::vec3 Normal;
    glm::vec2 TexCoords;
};

static std::vector<Texture> loaded_textures;

struct Material {
    glm::vec3 diffuseColor;
    glm::vec3 specularColor;
    glm::vec3 mirrorColor;
    float exponent;
    float reflectivity;
    Texture diffuseTexture;
    Texture specularTexture;
    bool hasDiffuse;
    bool hasSpecular;
};

struct DirectionalLight {
    float intensity;
    glm::vec3 color;
    glm::vec3 direction;
    glm::vec3 ambient;
};

struct PointLight {
    float intensity;
    glm::vec3 color;
    glm::vec3 position;
    float constant;
    float linear;
    float quadratic;
    glm::vec3 ambient;
};

struct SpotLight {
    float intensity;
    glm::vec3 color;
    glm::vec3 position;
    glm::vec3 direction;
    float constant;
    float linear;
    float quadratic;
    glm::vec3 ambient;
    float cutOff;
    float outerCutOff;
};

class SObject {
public:

    std::function<void(double)> OnProcessPhysics = [](double time) { };

    SObject(const std::string& name);
    SObject(const std::string& name, glm::vec3 pos, glm::vec3 rot, glm::vec3 scl);
    glm::mat4 getGlobalTransform();
    glm::vec3 getGlobalPosition();
    void setLocalPosition(glm::vec3 position);
    void setLocalRotation(glm::vec3 ypr);
    void rotate(glm::vec3 ypr);
    glm::vec3 getGlobalScale();
    void setLocalScale(glm::vec3 scale);
    SObject* getParent();
    void setParent(SObject *parent);
    void addChild(SObject *object);
    std::vector<SObject*>& getChildren();
    const std::string& getName() const;
    void setName(const std::string& name);

protected:
    std::string name;
    SObject *parent = nullptr;
    std::vector<SObject*> children;
    glm::mat4 transform;

};
