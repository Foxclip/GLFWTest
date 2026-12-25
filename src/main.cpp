#include <cstring>
#include <iostream>
#include <fstream>
#include <string>
#include "game.h"

int main(int argc, char* argv[]) {
    bool minimized = false;
    bool screenshot = false;
    std::string screenshot_path;
    for(int i = 1; i < argc; i++) {
        if(std::strcmp(argv[i], "--minimized") == 0) {
            minimized = true;
        }
        if(std::strcmp(argv[i], "--screenshot") == 0) {
            if(i + 1 >= argc) {
                std::cerr << "ERROR: --screenshot requires a file path argument" << std::endl;
                return 1;
            }
            screenshot = true;
            screenshot_path = argv[i + 1];
            minimized = true;
        }
    }

    game = new Game(minimized);

    game->uniformShader.use();
    game->uniformShader.setVec4("ourColor", 0.5f, 0.1f, 0.1f, 1.0f);

    game->pointShader.use();
    game->pointShader.setVec4("ourColor", 0.5f, 0.5f, 0.6f, 1.0f);

    game->addDirectionalLight(1.0f, glm::vec3(1.0f, 1.0f, 1.0f), glm::vec3(1.0f, 0.0f, -1.0f), glm::vec3(1.0f));
    game->addDirectionalLight(0.5f, glm::vec3(1.0f, 0.5f, 0.0f), glm::vec3(-1.0f, 0.0f, 0.0f), glm::vec3(0.0f));

    game->addPointLight(5.0f, glm::vec3(1.0f, 0.5f, 0.5f), glm::vec3(-3.0f, 3.0f, 3.0f), 0.0f, 0.0f, 1.0f, glm::vec3(0.0f));   //red
    game->addPointLight(5.0f, glm::vec3(1.0f, 1.0f, 0.2f), glm::vec3(-6.0f, 1.0f, -10.0f), 0.0f, 0.0f, 1.0f, glm::vec3(0.0f)); //yellow

    SObject* digits = game->loadFile("models/digits/digits.dae", glm::vec3(0.0f, 3.0f, 0.0f), glm::vec3(0.0f), glm::vec3(1.0f));
    SObject* nanosuit = game->loadFile("models/nanosuit/nanosuit.obj", glm::vec3(0.0f, 0.0f, -10.0f), glm::vec3(0.0f), glm::vec3(1.0f));
    nanosuit->OnProcessPhysics = [&](double time) {
        nanosuit->rotate(glm::vec3(1.0f, 0.0f, 0.0f));
    };

    SObject* windowCube = game->loadFile("models/windowcube/windowcube.obj", glm::vec3(-3.0f, 1.001f, -3.0f), glm::vec3(0.0f), glm::vec3(1.0f), true);

    SObject* sphere = game->loadFile("models/sphere2/sphere2.dae", glm::vec3(3.0f, 1.2f, 2.0f), glm::vec3(0.0f), glm::vec3(1.0f));
    SObject* mirrorCube = game->loadFile("models/mirrorcube/mirrorcube.dae", glm::vec3(0.0f, 1.001f, 3.0f), glm::vec3(0.0f), glm::vec3(1.0f));

    SObject* plane = game->loadFile("models/plane/plane.obj", glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f), glm::vec3(4.0f));
    SObject* cube = game->loadFile("models/cube/cube.obj", glm::vec3(0.0f, 1.001f, 0.0f), glm::vec3(0.0f), glm::vec3(1.0f));
    SObject* grass = game->loadFile("models/grass/grass.obj", glm::vec3(3.0f, 4.0f, 0.0f), glm::vec3(0.0f), glm::vec3(4.0f), true, GL_CLAMP_TO_EDGE);

    SObject* window1 = game->loadFile("models/window/window.obj", glm::vec3(-3.0f, 1.0f, 3.0f), glm::vec3(0.0f), glm::vec3(1.0f), true);
    SObject* window2 = game->loadFile("models/window/window.obj", glm::vec3(-3.0f, 1.0f, 2.0f), glm::vec3(0.0f), glm::vec3(1.0f), true);
    SObject* window3 = game->loadFile("models/window/window.obj", glm::vec3(-3.0f, 1.0f, 1.0f), glm::vec3(0.0f), glm::vec3(1.0f), true);

    SObject* crate = game->loadFile("models/crate/crate.glb", glm::vec3(0.0f, 2.001f, -3.0f), glm::vec3(0.0f), glm::vec3(1.0f));
    crate->OnProcessPhysics = [&](double time) {
        crate->rotate(glm::vec3(-1.0f, 0.0f, 0.0f));
    };

    game->setCubeMap("skybox");
    game->enableCubeMap();

    game->addParticleField("models/wcube/wcube.dae", 1000, glm::vec3(0.0f), glm::vec3(0.0f), glm::vec3(2.0f));

    if(screenshot) {
        if(!game->saveScreenshot(screenshot_path)) {
            std::cerr << "Failed to save screenshot to " << screenshot_path << std::endl;
            return 1;
        }
    } else {
        game->start();
    }

    return 0;

    // TODO: move classes into separate files
    // TODO: make specular objects reflect environment
    // TODO: make camera into SObject
    // TODO: use smart pointers

}