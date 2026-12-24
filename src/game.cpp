#include "game.h"
#include <algorithm>
#include <filesystem>
#include <functional>
#include "glm/glm/gtx/norm.hpp"
#include "stb_image_write.h"
#include "utils.h"

Game *game;
const int AA_SAMPLES = 8;
const int SHADOW_WIDTH = 1024;
const int SHADOW_HEIGHT = 1024;

void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
    game->frmbuf_size_cb(window, width, height);
}
void mouseCallback(GLFWwindow* window, double xpos, double ypos) {
    game->mouseCb(window, xpos, ypos);

}
void scrollCallback(GLFWwindow* window, double xoffset, double yoffset) {
    game->scrCb(window, xoffset, yoffset);
}

Game::Game(bool minimized) {
    initGLFW(minimized);
    initShaders();
}

Game::~Game() {
    glfwTerminate();
}

void Game::addDirectionalLight(Shader *shader, float intensity, glm::vec3 color, glm::vec3 direction, glm::vec3 ambient) {
    shader->setInt("dirLightCount", static_cast<int>(dirLights.size()));
    int index = static_cast<int>(dirLights.size() - 1);
    shader->use();
    shader->setFloat("dirLights["+std::to_string(index)+"].intensity", dirLights[index].intensity);
    shader->setVec3("dirLights["+std::to_string(index)+"].color", dirLights[index].color);
    shader->setVec3("dirLights["+std::to_string(index)+"].ambient", dirLights[index].ambient);
    updateLights(shader);
}

void Game::addPointLight(Shader *shader, float intensity, glm::vec3 color, glm::vec3 position, float constant, float linear, float quadratic, glm::vec3 ambient) {
    shader->setInt("pointLightCount", static_cast<int>(pointLights.size()));
    int index = static_cast<int>(pointLights.size() - 1);
    shader->use();
    shader->setFloat("pointLights["+std::to_string(index)+"].intensity", pointLights[index].intensity);
    shader->setVec3("pointLights["+std::to_string(index)+"].color", pointLights[index].color);
    shader->setVec3("pointLights["+std::to_string(index)+"].position", pointLights[index].position);
    shader->setFloat("pointLights["+std::to_string(index)+"].constant", pointLights[index].constant);
    shader->setFloat("pointLights["+std::to_string(index)+"].linear", pointLights[index].linear);
    shader->setFloat("pointLights["+std::to_string(index)+"].quadratic", pointLights[index].quadratic);
    shader->setVec3("pointLights["+std::to_string(index)+"].ambient", pointLights[index].ambient);
    updateLights(shader);
}

void Game::addSpotLight(Shader *shader, float intensity, glm::vec3 color, glm::vec3 position, glm::vec3 direction, float constant, float linear, float quadratic, glm::vec3 ambient, float cutOff, float outerCutOff) {
    shader->setInt("spotLightCount", static_cast<int>(spotLights.size()));
    int index = static_cast<int>(spotLights.size() - 1);
    shader->use();
    shader->setFloat("spotLights["+std::to_string(index)+"].intensity", spotLights[index].intensity);
    shader->setVec3("spotLights["+std::to_string(index)+"].color", spotLights[index].color);
    shader->setVec3("spotLights["+std::to_string(index)+"].position", spotLights[index].position);
    shader->setVec3("spotLights["+std::to_string(index)+"].direction", spotLights[index].direction);
    shader->setFloat("spotLights["+std::to_string(index)+"].constant", spotLights[index].constant);
    shader->setFloat("spotLights["+std::to_string(index)+"].linear", spotLights[index].linear);
    shader->setFloat("spotLights["+std::to_string(index)+"].quadratic", spotLights[index].quadratic);
    shader->setVec3("spotLights["+std::to_string(index)+"].ambient", spotLights[index].ambient);
    shader->setFloat("spotLights["+std::to_string(index)+"].cutOff", spotLights[index].cutOff);
    shader->setFloat("spotLights["+std::to_string(index)+"].outerCutOff", spotLights[index].outerCutOff);
    updateLights(shader);
}

SObject* Game::loadFile(std::string path, glm::vec3 pos, glm::vec3 rot, glm::vec3 scl, bool transparent, GLenum edge) {
    MeshSettings settings;
    settings.directory = "";
    settings.shader = &lightingShader;
    settings.transparent = transparent;
    settings.edg = edge;
    SObject *rootNode = loadAllMeshes(path, settings);
    rootNode->setName(path);
    rootNode->setLocalPosition(pos);
    rootNode->setLocalRotation(rot);
    rootNode->setLocalScale(scl);
    return rootNode;
}

Mesh* Game::loadMesh(std::string path, bool transparent, GLenum edge) {
    MeshSettings settings;
    settings.directory = "";
    settings.shader = &lightingShader;
    settings.transparent = transparent;
    settings.edg = edge;
    Mesh *mesh = loadOneMesh(path, settings);
    return mesh;
}

void Game::frmbuf_size_cb(GLFWwindow * window, int width, int height) {
    // Minimizing reports a 0x0 framebuffer; keep the last real size so
    // rendering (and screenshot capture) continues at full resolution.
    if(width == 0 || height == 0) {
        return;
    }
    glViewport(0, 0, width, height);
    screenWidth = width;
    screenHeight = height;
}

void Game::mouseCb(GLFWwindow * window, double xpos, double ypos) {
    float xposf = static_cast<float>(xpos);
    float yposf = static_cast<float>(ypos);
    if(firstMouse) {
        lastX = xposf;
        lastY = yposf;
        firstMouse = false;
    }
    float xoffset = xposf - lastX;
    float yoffset = lastY - yposf;
    lastX = xposf;
    lastY = yposf;
    camera.processMouse(xoffset, yoffset);
}

void Game::scrCb(GLFWwindow * window, double xoffset, double yoffset) {
    camera.processScroll(static_cast<float>(yoffset));
}

void Game::initGLFW(bool minimized) {

    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    if(minimized) {
        glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);
    }
    glfwWindowHint(GLFW_SAMPLES, AA_SAMPLES);

    
    GLFWmonitor* monitor = glfwGetPrimaryMonitor();
    const GLFWvidmode* vidmode = glfwGetVideoMode(monitor);
    screenWidth = vidmode->width;
    screenHeight = vidmode->height;

    //true fullscreen
    //window = glfwCreateWindow(screenWidth, screenHeight, "Some window", glfwGetPrimaryMonitor(), NULL);

    //undecorated fullscreen window
    glfwWindowHint(GLFW_DECORATED, 0);
    window = glfwCreateWindow(screenWidth, screenHeight, "Some window", NULL, NULL);

    if(window == NULL) {
        std::cout << "Failed to create GLFW window" << "\n";
        glfwTerminate();
        exit(-1);
    }
    if(minimized) {
        glfwIconifyWindow(window);
    }
    glfwMakeContextCurrent(window);

    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetCursorPosCallback(window, mouseCallback);
    glfwSetScrollCallback(window, scrollCallback);
    if(!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cout << "Failed to initialize GLAD" << "\n";
        exit(-1);
    }
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_STENCIL_TEST);
    glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_PROGRAM_POINT_SIZE);
    glEnable(GL_MULTISAMPLE);

    initFrameBuffer();

    float skyboxVertices[] = {

        -1.0f,  1.0f, -1.0f,
        -1.0f, -1.0f, -1.0f,
         1.0f, -1.0f, -1.0f,
         1.0f, -1.0f, -1.0f,
         1.0f,  1.0f, -1.0f,
        -1.0f,  1.0f, -1.0f,

        -1.0f, -1.0f,  1.0f,
        -1.0f, -1.0f, -1.0f,
        -1.0f,  1.0f, -1.0f,
        -1.0f,  1.0f, -1.0f,
        -1.0f,  1.0f,  1.0f,
        -1.0f, -1.0f,  1.0f,

         1.0f, -1.0f, -1.0f,
         1.0f, -1.0f,  1.0f,
         1.0f,  1.0f,  1.0f,
         1.0f,  1.0f,  1.0f,
         1.0f,  1.0f, -1.0f,
         1.0f, -1.0f, -1.0f,

        -1.0f, -1.0f,  1.0f,
        -1.0f,  1.0f,  1.0f,
         1.0f,  1.0f,  1.0f,
         1.0f,  1.0f,  1.0f,
         1.0f, -1.0f,  1.0f,
        -1.0f, -1.0f,  1.0f,

        -1.0f,  1.0f, -1.0f,
         1.0f,  1.0f, -1.0f,
         1.0f,  1.0f,  1.0f,
         1.0f,  1.0f,  1.0f,
        -1.0f,  1.0f,  1.0f,
        -1.0f,  1.0f, -1.0f,

        -1.0f, -1.0f, -1.0f,
        -1.0f, -1.0f,  1.0f,
         1.0f, -1.0f, -1.0f,
         1.0f, -1.0f, -1.0f,
        -1.0f, -1.0f,  1.0f,
         1.0f, -1.0f,  1.0f
    };

    glGenVertexArrays(1, &skyboxVAO);
    glGenBuffers(1, &skyboxVBO);

    glBindVertexArray(skyboxVAO);
    glBindBuffer(GL_ARRAY_BUFFER, skyboxVBO);

    glBufferData(GL_ARRAY_BUFFER, sizeof(skyboxVertices), &skyboxVertices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glDepthFunc(GL_LEQUAL);

    initUBO();

    //glBindVertexArray(0);

}

void Game::initFrameBuffer() {

    //setting up framebuffers

    //multisample framebuffer

    glGenFramebuffers(1, &screenFrameBufferMultisample);
    glBindFramebuffer(GL_FRAMEBUFFER, screenFrameBufferMultisample);

    //setting up color buffer
    glGenTextures(1, &screenColorBufferMultisample);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D_MULTISAMPLE, screenColorBufferMultisample);
    glTexImage2DMultisample(GL_TEXTURE_2D_MULTISAMPLE, AA_SAMPLES, GL_RGB, screenWidth, screenHeight, GL_TRUE);
    glTexParameteri(GL_TEXTURE_2D_MULTISAMPLE, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D_MULTISAMPLE, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D_MULTISAMPLE, screenColorBufferMultisample, 0);
    glBindTexture(GL_TEXTURE_2D_MULTISAMPLE, 0);

    //setting up render buffer
    unsigned int rbo;
    glGenRenderbuffers(1, &rbo);
    glBindRenderbuffer(GL_RENDERBUFFER, rbo);
    glRenderbufferStorageMultisample(GL_RENDERBUFFER, AA_SAMPLES, GL_DEPTH24_STENCIL8, screenWidth, screenHeight);
    glBindRenderbuffer(GL_RENDERBUFFER, 0);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, rbo);

    //if some error occured
    if(glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        std::cout << "Multisample framebuffer is not complete\n";
        exit(-1);
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    //intermediate framebuffer

    glGenFramebuffers(1, &screenFrameBufferIntermediate);
    glBindFramebuffer(GL_FRAMEBUFFER, screenFrameBufferIntermediate);

    //setting up color buffer
    glGenTextures(1, &screenColorBufferIntermediate);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, screenColorBufferIntermediate);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, screenWidth, screenHeight, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, screenColorBufferIntermediate, 0);
    glBindTexture(GL_TEXTURE_2D, 0);

    //if some error occured
    if(glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        std::cout << "Intermediate framebuffer is not complete\n";
        exit(-1);
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    screenShader.setInt("screenTexture", 0);

    //setting up screen quad

    glGenVertexArrays(1, &screenVAO);
    glGenBuffers(1, &screenVBO);

    glBindVertexArray(screenVAO);
    glBindBuffer(GL_ARRAY_BUFFER, screenVBO);

    float vertices[] = {

        -1.0f, -1.0f,      0.0f, 0.0f,
        -1.0f,  1.0f,      0.0f, 1.0f,
         1.0f,  1.0f,      1.0f, 1.0f,

        -1.0f, -1.0f,      0.0f, 0.0f,
         1.0f,  1.0f,      1.0f, 1.0f,
         1.0f, -1.0f,      1.0f, 0.0f

    };

    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), &vertices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glBindVertexArray(0);
}

void Game::initDepthMap() {

    //framebuffer
    glGenFramebuffers(1, &depthMapBuffer);
    glBindFramebuffer(GL_FRAMEBUFFER, depthMapBuffer);

    //depth texture

    //depth map texture
    glGenTextures(1, &depthMapTexture);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, depthMapTexture);

    //depth map texture parameters
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT, SHADOW_WIDTH, SHADOW_HEIGHT, 0, GL_DEPTH_COMPONENT, GL_FLOAT, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

    //depth map texture binding to buffer
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depthMapTexture, 0);
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    glBindTexture(GL_TEXTURE_2D, 0);

    //color texture

    //color buffer texture
    glGenTextures(1, &depthMapVisTexture);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, depthMapVisTexture);

    //color texture parameters
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, screenWidth, screenHeight, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

    //color texture binding to buffer
    glBindTexture(GL_TEXTURE_2D, 0);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, depthMapVisTexture, 0);

    //render buffer

    //render buffer
    unsigned int rbo;
    glGenRenderbuffers(1, &rbo);
    glBindRenderbuffer(GL_RENDERBUFFER, rbo);

    //render buffer parameters
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, screenWidth, screenHeight);

    //bind render buffer
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, rbo);
    glBindRenderbuffer(GL_RENDERBUFFER, 0);

    //if some error occured
    if(glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        std::cout << "Intermediate framebuffer is not complete\n";
        exit(-1);
    }

    glBindFramebuffer(GL_FRAMEBUFFER, 0);

}

void Game::initUBO() {

    unsigned int matrixIndexLighting = glGetUniformBlockIndex(lightingShader.getID(), "Matrices");
    unsigned int matrixIndexSkybox = glGetUniformBlockIndex(skyboxShader.getID(), "Matrices");
    unsigned int matrixIndexTest = glGetUniformBlockIndex(testShader.getID(), "Matrices");
    glUniformBlockBinding(lightingShader.getID(), matrixIndexLighting, 0);
    glUniformBlockBinding(skyboxShader.getID(), matrixIndexSkybox, 0);
    glUniformBlockBinding(testShader.getID(), matrixIndexTest, 0);

    glGenBuffers(1, &uboMatrices);
    glBindBuffer(GL_UNIFORM_BUFFER, uboMatrices);
    unsigned int bufferSize = 3*sizeof(glm::mat4);
    glBufferData(GL_UNIFORM_BUFFER, bufferSize, NULL, GL_STATIC_DRAW);
    glBindBuffer(GL_UNIFORM_BUFFER, 0);

    glBindBufferRange(GL_UNIFORM_BUFFER, 0, uboMatrices, 0, bufferSize);

}

unsigned int Game::loadCubeMap(std::vector<std::string> faces) {
    unsigned int textureID;
    glGenTextures(1, &textureID);
    //glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_CUBE_MAP, textureID);
    int width, height, nrChannels;
    for(int i = 0; i < faces.size(); i++) {
        unsigned char *data = stbi_load(faces[i].c_str(), &width, &height, &nrChannels, 0);
        if(data) {
            glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, GL_SRGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, data);
            stbi_image_free(data);
        } else {
            std::cout << "Failed to load skybox texture: " << faces[i] << "\n";
            exit(-1);
        }
        
    }
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);

    return textureID;
}

void Game::processInput(GLFWwindow * window) {
    if(glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
        glfwSetWindowShouldClose(window, true);
    }

    float currentFrame = static_cast<float>(glfwGetTime());
    deltaTime = currentFrame - lastFrame;
    lastFrame = currentFrame;
    if(glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) {
        camera.processKeyboard(FORWARD, deltaTime);
    }
    if(glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) {
        camera.processKeyboard(BACKWARD, deltaTime);
    }
    if(glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) {
        camera.processKeyboard(LEFT, deltaTime);
    }
    if(glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) {
        camera.processKeyboard(RIGHT, deltaTime);
    }
    if(glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS) {
        camera.processKeyboard(UP, deltaTime);
    }
    if(glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS) {
        camera.processKeyboard(DOWN, deltaTime);
    }
    if(glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS) {
        camera.movementSpeed = D_FAST_SPEED;
    }
    if(glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_RELEASE) {
        camera.movementSpeed = D_SLOW_SPEED;
    }
    if(glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS) {
        testBool = true;
    }
}

void Game::initShaders() {
    //lightingShader = Shader("plain.vert", "color.frag", "plain.geom");
    lightingShader = Shader("plain.vert", "color.frag");
    zShader = Shader("plain.vert", "z.frag");
    uniformShader = Shader("plain.vert", "uniform.frag");
    pointShader = Shader("point.vert", "uniform.frag");
    fragShader = Shader("plain.vert", "frag.frag");
    screenShader = Shader("quad.vert", "quad.frag");
    skyboxShader = Shader("skybox.vert", "skybox.frag");
    normalShader = Shader("normal.vert", "uniform.frag", "normal.geom");
    //testShader = Shader("test.vert", "test.frag", "test.geom");
    testShader = Shader("test.vert", "test.frag");
    depthShader = Shader("depth.vert", "depth.frag");
    depthMapVisShader = Shader("quad.vert", "dvis.frag");
}

void Game::processPhysics() {

    //nanosuit scene
    objects[1]->rotate(glm::vec3(1.0f, 0.0f, 0.0f));

    //space scene
    //objects[0]->rotate(glm::vec3(0.0f, 0.0f, 1.0f));
    //opaqueParticleFields[0]->rotate(glm::vec3(-0.1f, 0.0f, 0.0f));

    //if(objects[0]->getChildren().size() > 5) {
    //    objects[0]->getChildren()[5]->rotate(glm::vec3(-1.0f, 0.0f, 0.0f));
    //}
    //objects[1]->setLocalScale(glm::vec3(1.5 + sin(glfwGetTime())));
    //objects[2]->setLocalPosition(glm::vec3(3*sin(glfwGetTime()), 1.0f, -3.0f));
}

void Game::renderModel(Mesh *mesh, glm::mat4 viewMatrix, bool calculateNormalMatrix, Shader *overrideShader) {

    //preparing shader
    Shader *shader;
    if(overrideShader) {
        shader = overrideShader;
    } else {
        shader = mesh->getShader();
    }
    shader->use();

    shader->setBool("isInstance", false);

    glm::mat4 modelMatrix = mesh->getGlobalTransform();
    shader->setMat4("model", modelMatrix);

    //normal matrix
    if(calculateNormalMatrix) {
        glm::mat3 normalMatrix = glm::mat3(glm::transpose(glm::inverse(viewMatrix * modelMatrix)));
        shader->setMat3("newNormal", normalMatrix);
    }

    mesh->setTextures(shader);

    //finally, rendering
    shader->use();
    glBindVertexArray(mesh->getVAO());
    glDrawElements(GL_TRIANGLES, mesh->getIndexCount(), GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);

}

void Game::renderParticleField(ParticleField *field, glm::mat4 viewMatrix, Shader *overrideShader) {

    //preparing shader
    Shader *shader;
    if(overrideShader) {
        shader = overrideShader;
    } else {
        shader = field->getMesh()->getShader();
    }
    shader->use();

    field->getMesh()->setTextures(shader);
    shader->setBool("isInstance", true);
    glm::mat4 parentMatrix = field->getGlobalTransform();
    shader->setMat4("parentMatrix", parentMatrix);

    //drawing instances
    glBindVertexArray(field->getMesh()->getVAO());
    glDrawElementsInstanced(GL_TRIANGLES, field->getMesh()->getIndexCount(), GL_UNSIGNED_INT, 0, field->getCount());
    glBindVertexArray(0);

}

void Game::render() {

    //alt-tab crash prevention
    float aspectRatio;
    if(screenHeight == 0.0f) {
        aspectRatio = 1.0f;
    } else {
        aspectRatio = (float)screenWidth/screenHeight;
    }

    //rendering shadow map

    //initializing
    glViewport(0, 0, SHADOW_WIDTH, SHADOW_HEIGHT);
    glBindFramebuffer(GL_FRAMEBUFFER, depthMapBuffer);
    glClearColor(bgColorR, bgColorG, bgColorB, 1.0f);
    glStencilMask(0xFF);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);
    glBindTexture(GL_TEXTURE_CUBE_MAP, skyboxTexture);

    //setting matrices
    float near_plane = 1.0f;
    float far_plane = 7.5f;
    glm::mat4 lightProjection = glm::ortho(-10.0f, 10.0f, -10.0f, 10.0f, near_plane, far_plane);
    glm::mat4 lightView = glm::lookAt(glm::vec3(-2.0f, 4.0f, -1.0f), glm::vec3(0.0f, 0.0, 0.0f), glm::vec3(0.0f, 1.0f, 0.0f));
    glm::mat4 lightSpaceMatrix = lightProjection * lightView;
    depthShader.use();
    depthShader.setMat4("projView", lightSpaceMatrix);

    //render opaque models to depth map
    glEnable(GL_CULL_FACE);
    for(Mesh *model: opaqueModels) {
        renderModel(model, glm::mat4(1.0f), false, &depthShader);
    }

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, screenWidth, screenHeight);

    //initializing
    glBindFramebuffer(GL_FRAMEBUFFER, screenFrameBufferMultisample);
    glClearColor(bgColorR, bgColorG, bgColorB, 1.0f);
    glStencilMask(0xFF);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);
    glBindTexture(GL_TEXTURE_CUBE_MAP, skyboxTexture);

    //setting matrices

    //view
    glm::mat4 viewMatrix = camera.getViewMatrix();
    glBindBuffer(GL_UNIFORM_BUFFER, uboMatrices);
    glBufferSubData(GL_UNIFORM_BUFFER, 0, sizeof(glm::mat4), glm::value_ptr(viewMatrix));
    glBindBuffer(GL_UNIFORM_BUFFER, 0);

    //projection
    glm::mat4 projection = glm::perspective(glm::radians(camera.fov), aspectRatio, 0.1f, 100.0f);
    glBindBuffer(GL_UNIFORM_BUFFER, uboMatrices);
    glBufferSubData(GL_UNIFORM_BUFFER, sizeof(glm::mat4), sizeof(glm::mat4), glm::value_ptr(projection));
    glBindBuffer(GL_UNIFORM_BUFFER, 0);

    //inverted view
    glm::mat4 invView = glm::inverse(viewMatrix); //needed for reflections, because calculations are done in view space
    glBindBuffer(GL_UNIFORM_BUFFER, uboMatrices);
    glBufferSubData(GL_UNIFORM_BUFFER, 2*sizeof(glm::mat4), sizeof(glm::mat4), glm::value_ptr(invView));
    glBindBuffer(GL_UNIFORM_BUFFER, 0);

    //setting lights to shaders
    setLights(&lightingShader, viewMatrix);
    setLights(&testShader, viewMatrix);

    //render opaque models
    glEnable(GL_CULL_FACE);
    uniformShader.setVec3("ourColor", glm::vec3(1.0, 1.0, 1.0));
    for(Mesh *model: opaqueModels) {
        renderModel(model, viewMatrix, true);
    }

    //render opaque particle fields
    for(ParticleField *field: opaqueParticleFields) {
        renderParticleField(field, viewMatrix);
    }

    //render skybox
    if(cubemapEnabled) {
        glm::mat4 skyboxView = glm::mat4(glm::mat3(viewMatrix)); //no translation
        glDisable(GL_CULL_FACE);
        glDepthMask(GL_FALSE);
        skyboxShader.use();
        skyboxShader.setMat4("skyboxView", skyboxView);
        glBindVertexArray(skyboxVAO);
        glDrawArrays(GL_TRIANGLES, 0, 36);
        glDepthMask(GL_TRUE);
    }

    //sort transparent models
    std::map<float, Mesh*> sorted;
    for(Mesh *model: transparentModels) {
        float distance = glm::length2(camera.cameraPosition - model->getGlobalPosition());
        sorted[distance] = model;
    }
    //render transparent models
    glDisable(GL_CULL_FACE);
    for(std::map<float, Mesh*>::reverse_iterator it = sorted.rbegin(); it != sorted.rend(); ++it) {
        renderModel(it->second, viewMatrix, &testShader);
    }

    //render screen quad
    glDisable(GL_CULL_FACE);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, screenFrameBufferMultisample);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, screenFrameBufferIntermediate);
    glBlitFramebuffer(0, 0, screenWidth, screenHeight, 0, 0, screenWidth, screenHeight, GL_COLOR_BUFFER_BIT, GL_NEAREST);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glClearColor(0.1f, 0.0f, 0.1f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    screenShader.use();
    glBindVertexArray(screenVAO);
    glDisable(GL_DEPTH_TEST);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, screenColorBufferIntermediate);
    glDrawArrays(GL_TRIANGLES, 0, 6);

    ////render depth map
    //glDisable(GL_CULL_FACE);
    //glBindFramebuffer(GL_READ_FRAMEBUFFER, depthMapBuffer);
    //glBindFramebuffer(GL_DRAW_FRAMEBUFFER, screenFrameBufferIntermediate);
    //glBlitFramebuffer(0, 0, screenWidth, screenHeight, 0, 0, screenWidth, screenHeight, GL_COLOR_BUFFER_BIT, GL_NEAREST);
    //glBindFramebuffer(GL_FRAMEBUFFER, 0);
    //glClearColor(0.1f, 0.0f, 0.1f, 1.0f);
    //glClear(GL_COLOR_BUFFER_BIT);
    //screenShader.use();
    //glBindVertexArray(screenVAO);
    //glDisable(GL_DEPTH_TEST);
    //glActiveTexture(GL_TEXTURE0);
    //glBindTexture(GL_TEXTURE_2D, screenFrameBufferIntermediate);
    //glDrawArrays(GL_TRIANGLES, 0, 6);

    //final actions
    glfwSwapBuffers(window);
    glfwPollEvents();
}

void Game::updateLights(Shader *shader) {
    shader->use();
    shader->setInt("dirLightCount", static_cast<int>(dirLights.size()));
    shader->setInt("pointLightCount", static_cast<int>(pointLights.size()));
    shader->setInt("spotLightCount", static_cast<int>(spotLights.size()));
}

void Game::setLights(Shader *shader, glm::mat4 viewMatrix) {
    shader->use();
    for(int i = 0; i < dirLights.size(); i++) {
        shader->setVec3("dirLights[" + std::to_string(i) + "].direction", glm::vec3(viewMatrix * glm::vec4(dirLights[i].direction, 0.0f)));
    }
    for(int i = 0; i < pointLights.size(); i++) {
        shader->setVec3("pointLights[" + std::to_string(i) + "].position", glm::vec3(viewMatrix * glm::vec4(pointLights[i].position, 1.0f)));
    }
    for(int i = 0; i < spotLights.size(); i++) {
        shader->setVec3("spotLights[" + std::to_string(i) + "].direction", glm::vec3(viewMatrix * glm::vec4(spotLights[i].direction, 0.0f)));
        shader->setVec3("spotLights[" + std::to_string(i) + "].position", glm::vec3(viewMatrix * glm::vec4(spotLights[i].position, 1.0f)));
    }

    shader->setVec3("bgColor", glm::vec3(bgColorR, bgColorG, bgColorB));
    shader->setBool("skyboxEnabled", cubemapEnabled);
}

void Game::setCubeMap(std::string folder) {
    std::vector<std::string> faces = {
        folder + "/right.jpg",
        folder + "/left.jpg",
        folder + "/top.jpg",
        folder + "/bottom.jpg",
        folder + "/back.jpg",
        folder + "/front.jpg"
    };
    glDeleteTextures(1, &skyboxTexture);
    skyboxTexture = loadCubeMap(faces);
}

void Game::enableCubeMap() {
    cubemapEnabled = true;
}

void Game::setBgColor(float r, float g, float b) {
    bgColorR = r;
    bgColorG = g;
    bgColorB = b;
}

void Game::addDirectionalLight(float intensity, glm::vec3 color, glm::vec3 direction, glm::vec3 ambient) {
    DirectionalLight newDirectionalLight = {intensity, color, direction, ambient};
    dirLights.push_back(newDirectionalLight);
    addDirectionalLight(&lightingShader, intensity, color, direction, ambient);
    addDirectionalLight(&testShader, intensity, color, direction, ambient);
}

void Game::addPointLight(float intensity, glm::vec3 color, glm::vec3 position, float constant, float linear, float quadratic, glm::vec3 ambient) {
    PointLight newPointLight = {intensity, color, position, constant, linear, quadratic, ambient};
    pointLights.push_back(newPointLight);
    addPointLight(&lightingShader, intensity, color, position, constant, linear, quadratic, ambient);
    addPointLight(&testShader, intensity, color, position, constant, linear, quadratic, ambient);
}

void Game::addSpotLight(float intensity, glm::vec3 color, glm::vec3 position, glm::vec3 direction, float constant, float linear, float quadratic, glm::vec3 ambient, float cutOff, float outerCutOff) {
    SpotLight newSpotLight = {intensity, color, position, direction, constant, linear, quadratic, ambient, cutOff, outerCutOff};
    spotLights.push_back(newSpotLight);
    addSpotLight(&lightingShader, intensity, color, position, direction, constant, linear, quadratic, ambient, cutOff, outerCutOff);
    addSpotLight(&testShader, intensity, color, position, direction, constant, linear, quadratic, ambient, cutOff, outerCutOff);
}

void Game::addParticleField(std::string path, int count, glm::vec3 pos, glm::vec3 rot, glm::vec3 scl, bool transparent) {
    Mesh *mesh = loadMesh(path, transparent);
    if(transparent) {
        std::cout << "Transparent particle field is not supported yet\n";
        exit(-1);
    } else {
        ParticleField *field = new ParticleField(path, mesh, count);
        field->setLocalPosition(pos);
        field->setLocalRotation(rot);
        field->setLocalScale(scl);
        opaqueParticleFields.push_back(field);
    }
}

void Game::start() {
    while(!glfwWindowShouldClose(window)) {
        processInput(window);
        processPhysics();
        render();
    }
}

bool Game::saveScreenshot(const std::string& file_path) {
    // Warm up so animated state (e.g. rotating objects) settles, as in GLVX.
    const int warmupFrames = 8;
    for(int i = 0; i < warmupFrames; i++) {
        processInput(window);
        processPhysics();
        render();
    }
    if(screenWidth == 0 || screenHeight == 0) {
        return false;
    }
    // Read back the resolved intermediate texture instead of the default
    // framebuffer: render() has already blitted the MSAA result into it,
    // and this works for a hidden/minimized window where swapBuffers is
    // a no-op and the default framebuffer may be black.
    std::vector<unsigned char> pixels(screenWidth * screenHeight * 3);
    glBindTexture(GL_TEXTURE_2D, screenColorBufferIntermediate);
    glGetTexImage(GL_TEXTURE_2D, 0, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
    glBindTexture(GL_TEXTURE_2D, 0);
    // Texture rows are bottom-up; PNG expects top-down.
    const size_t rowSize = screenWidth * 3;
    for(unsigned int y = 0; y < screenHeight / 2; y++) {
        std::swap_ranges(pixels.begin() + y * rowSize,
                         pixels.begin() + (y + 1) * rowSize,
                         pixels.begin() + (screenHeight - 1 - y) * rowSize);
    }
    std::filesystem::path path(file_path);
    if(path.has_parent_path()) {
        std::error_code ec;
        std::filesystem::create_directories(path.parent_path(), ec);
    }
    return stbi_write_png(file_path.c_str(), screenWidth, screenHeight, 3, pixels.data(), static_cast<int>(rowSize)) != 0;
}

SObject* Game::loadAllMeshes(std::string path, MeshSettings settings) {
    Assimp::Importer importer;
    const aiScene *scene = importer.ReadFile(path, aiProcess_Triangulate | aiProcess_FlipUVs);
    if(!scene || scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE || !scene->mRootNode) {
        std::cout << "Failed to load model " << path << "\n" << importer.GetErrorString() << "\n";
        return nullptr;
    }
    settings.directory = path.substr(0, path.find_last_of('/'));
    SObject *object = processNode(scene->mRootNode, scene, nullptr, settings);
    objects.push_back(object);
    return object;
}

Mesh* Game::loadOneMesh(std::string path, MeshSettings settings) {
    Assimp::Importer importer;
    const aiScene *scene = importer.ReadFile(path, aiProcess_Triangulate | aiProcess_FlipUVs);
    if(!scene || scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE || !scene->mRootNode) {
        std::cout << "Failed to load mesh " << path << "\n" << importer.GetErrorString() << "\n";
        return nullptr;
    }
    settings.directory = path.substr(0, path.find_last_of('/'));
    Mesh *mesh = findFirstMesh(scene->mRootNode, scene, settings);
    return mesh;
}

Mesh* Game::findFirstMesh(aiNode* node, const aiScene* scene, MeshSettings settings) {
    if(node->mNumMeshes > 0) {
        aiMesh *assimpMesh = scene->mMeshes[node->mMeshes[0]];
        Mesh *newMesh = processMesh(assimpMesh, scene, settings);
        return newMesh;
    } else if(node->mNumChildren > 0) {
        return findFirstMesh(node->mChildren[0], scene, settings);
    } else {
        throw std::runtime_error("Error while loading mesh: mesh not found in " + std::string(node->mName.C_Str()));
    }
}

SObject* Game::processNode(aiNode* node, const aiScene* scene, SObject *parent, MeshSettings settings) {

    //getting node transforms
    aiMatrix4x4 nodeTransform = node->mTransformation;
    aiVector3t<float> nodeTranslation;
    aiVector3t<float> nodeRotation; //TODO convert from Euler angles to yaw-pitch-roll
    aiVector3t<float> nodeScale;
    nodeTransform.Decompose(nodeScale, nodeRotation, nodeTranslation);

    //putting transforms in SObject
    SObject *newObject = new SObject(
        std::string(node->mName.C_Str()),
        glm::vec3(nodeTranslation.x, nodeTranslation.y, nodeTranslation.z),
        glm::vec3(nodeRotation.x, nodeRotation.y, nodeRotation.z),
        glm::vec3(nodeScale.x, nodeScale.y, nodeScale.z)
    );
    nodes.push_back(newObject);

    //adding meshes
    for(int i = 0; i < static_cast<int>(node->mNumMeshes); i++) {
        aiMesh *assimpMesh = scene->mMeshes[node->mMeshes[i]];
        Mesh *newMesh = processMesh(assimpMesh, scene, settings);
        newMesh->setParent(newObject);
        newObject->addChild(newMesh);
        if(settings.transparent) {
            transparentModels.push_back(newMesh);
        } else {
            opaqueModels.push_back(newMesh);
        }
    }

    //recursively calling for children
    for(int i = 0; i < static_cast<int>(node->mNumChildren); i++) {
        SObject *newNode = processNode(node->mChildren[i], scene, newObject, settings);
        newNode->setParent(newObject);
        newObject->addChild(newNode);
    }

    return newObject;

}

Mesh* Game::processMesh(aiMesh* mesh, const aiScene* scene, MeshSettings settings) {

    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;

    for(int i = 0; i < static_cast<int>(mesh->mNumVertices); i++) {

        Vertex vertex;

        glm::vec3 pos;
        pos.x = mesh->mVertices[i].x;
        pos.y = mesh->mVertices[i].y;
        pos.z = mesh->mVertices[i].z;
        vertex.Position = pos;

        glm::vec3 normal;
        normal.x = mesh->mNormals[i].x;
        normal.y = mesh->mNormals[i].y;
        normal.z = mesh->mNormals[i].z;
        vertex.Normal = normal;

        if(mesh->mTextureCoords[0]) {
            glm::vec2 tc;
            tc.x = mesh->mTextureCoords[0][i].x;
            tc.y = mesh->mTextureCoords[0][i].y;
            vertex.TexCoords = tc;
        } else {
            vertex.TexCoords = glm::vec2(0.0f, 0.0f);
        }

        vertices.push_back(vertex);
    }

    for(int i = 0; i < static_cast<int>(mesh->mNumFaces); i++) {
        aiFace face = mesh->mFaces[i];
        for(int j = 0; j < static_cast<int>(face.mNumIndices); j++) {
            indices.push_back(face.mIndices[j]);
        }
    }

    bool hasDiffuse;
    bool hasSpecular;

    Texture diffuseMap;
    Texture specularMap;

    aiColor3D diffuseColor;
    aiColor3D specularColor;
    aiColor3D mirrorColor;
    ai_real exponent;
    ai_real reflectivity;

    if(mesh->mMaterialIndex >= 0) {

        aiMaterial *material = scene->mMaterials[mesh->mMaterialIndex];

        if(material->Get(AI_MATKEY_COLOR_DIFFUSE, diffuseColor) != aiReturn_SUCCESS) {
            diffuseColor = {0.5f, 0.5f, 0.5f};
        }
        if(material->Get(AI_MATKEY_COLOR_SPECULAR, specularColor) != aiReturn_SUCCESS) {
            specularColor = {0.0f, 0.0f, 0.0f};
        }
        if(material->Get(AI_MATKEY_COLOR_REFLECTIVE, mirrorColor) != aiReturn_SUCCESS) {
            mirrorColor = {0.0f, 0.0f, 0.0f};
        }
        if(material->Get(AI_MATKEY_SHININESS, exponent) != aiReturn_SUCCESS) {
            exponent = 100.0f;
        }
        if(material->Get(AI_MATKEY_REFLECTIVITY, reflectivity) != aiReturn_SUCCESS) {
            reflectivity = 0.0f;
        }

        std::vector<Texture> diffuseMaps = loadMaterialTextures(material, scene, aiTextureType_DIFFUSE, settings, true);
        hasDiffuse = diffuseMaps.size() > 0;
        if(hasDiffuse) {
            diffuseMap = diffuseMaps[0];
        }
        std::vector<Texture> specularMaps = loadMaterialTextures(material, scene, aiTextureType_SPECULAR, settings, true); //change last argument to false in case of problems with gamma
        hasSpecular = specularMaps.size() > 0;
        if(hasSpecular) {
            specularMap = specularMaps[0];
        }

    }

    glm::vec3 diffuseColorGlmVec(diffuseColor.r, diffuseColor.g, diffuseColor.b);
    glm::vec3 specularColorGlmVec(specularColor.r, specularColor.g, specularColor.b);
    glm::vec3 mirrorColorGlmVec(mirrorColor.r, mirrorColor.g, mirrorColor.b);

    Material newMaterial = {
                             diffuseColorGlmVec, specularColorGlmVec, mirrorColorGlmVec,
                             exponent, reflectivity,
                             diffuseMap, specularMap,
                             hasDiffuse, hasSpecular
    };

    return new Mesh(std::string(mesh->mName.C_Str()), settings.shader, newMaterial, vertices, indices, settings.edg);

}

std::vector<Texture> Game::loadMaterialTextures(aiMaterial* mat, const aiScene* scene, aiTextureType type, MeshSettings settings, bool srgb) {
    std::vector<Texture> textures;
    for(int i = 0; i < static_cast<int>(mat->GetTextureCount(type)); i++) {
        aiString tex_path;
        mat->GetTexture(type, i, &tex_path);
        std::string tex_path_str(tex_path.C_Str());
        std::vector<std::string> str_split = split_string(tex_path_str, "*");
        bool is_embedded = str_split.size() > 1;
        if (is_embedded) {
            const aiTexture* texture = scene->GetEmbeddedTexture(tex_path.C_Str());
            if (!texture || !texture->pcData) {
                continue;
            }
            if (texture->mHeight == 0) {
                // Compressed image (PNG/JPEG/...): pcData is the raw encoded bytes
                // and mWidth is the byte length, not an aiTexel array. Decode first.
                Texture newTexture(
                    reinterpret_cast<const unsigned char*>(texture->pcData),
                    static_cast<int>(texture->mWidth),
                    srgb,
                    settings.edg
                );
                textures.push_back(newTexture);
            } else {
                // Uncompressed: pcData is mWidth*mHeight aiTexel (BGRA8888) pixels.
                std::vector<unsigned char> rgba(
                    static_cast<size_t>(texture->mWidth) * texture->mHeight * 4
                );
                for (unsigned int i = 0; i < texture->mWidth * texture->mHeight; i++) {
                    const aiTexel& texel = texture->pcData[i];
                    rgba[i * 4 + 0] = texel.r;
                    rgba[i * 4 + 1] = texel.g;
                    rgba[i * 4 + 2] = texel.b;
                    rgba[i * 4 + 3] = texel.a;
                }
                Texture newTexture(
                    rgba.data(),
                    static_cast<int>(texture->mWidth),
                    static_cast<int>(texture->mHeight),
                    srgb,
                    settings.edg
                );
                textures.push_back(newTexture);
            }
        } else {
            bool skip = false;
            for(int j = 0; j < loaded_textures.size(); j++) {
                if(std::strcmp(loaded_textures[j].path.c_str(), tex_path.C_Str()) == 0) {
                    textures.push_back(loaded_textures[j]);
                    skip = true;
                    break;
                }
            }
            if(!skip) {
                Texture newTexture(settings.directory + "/" + std::string(tex_path.C_Str()), srgb, settings.edg);
                textures.push_back(newTexture);
                loaded_textures.push_back(newTexture);
            }
        }
    }
    return textures;
}
