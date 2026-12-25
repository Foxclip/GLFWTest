#include "sobject.h"
#include "glm/glm/gtc/matrix_transform.hpp"
#include "glm/glm/gtx/euler_angles.hpp"
#include "glm/glm/gtx/matrix_decompose.hpp"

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
