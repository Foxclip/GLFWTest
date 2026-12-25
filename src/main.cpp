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

    //game->addDirectionalLight(1.0f, glm::vec3(1.0f, 1.0f, 1.0f), glm::vec3(1.0f, 0.0f, -1.0f), glm::vec3(1.0f));
    //game->addDirectionalLight(0.5f, glm::vec3(1.0f, 0.5f, 0.0f), glm::vec3(-1.0f, 0.0f, 0.0f), glm::vec3(0.0f));

    //game->addPointLight(5.0f, glm::vec3(1.0f, 0.5f, 0.5f), glm::vec3(-3.0f, 3.0f, 3.0f), 0.0f, 0.0f, 1.0f, glm::vec3(0.0f));   //red
    //game->addPointLight(5.0f, glm::vec3(1.0f, 1.0f, 0.2f), glm::vec3(-6.0f, 1.0f, -10.0f), 0.0f, 0.0f, 1.0f, glm::vec3(0.0f)); //yellow

    //Model& nanosuit = game->addModel("models/nanosuit/nanosuit.obj", glm::vec3(0.0f, 0.0f, -10.0f), glm::vec3(0.0f), glm::vec3(1.0f));
    ////nanosuit.setShader(game->pointShader);

    //Model& digits = game->addModel("models/digits/digits.dae", glm::vec3(0.0f, 3.0f, 0.0f), glm::vec3(0.0f), glm::vec3(1.0f));
    ////digits.setShader(game->uniformShader);

    //Model& sphere2 = game->addModel("models/sphere2/sphere2.dae", glm::vec3(3.0f, 1.2f, 2.0f), glm::vec3(0.0f), glm::vec3(1.0f));
    //Model& mirrorCube = game->addModel("models/mirrorcube/mirrorcube.dae", glm::vec3(0.0f, 1.001f, 3.0f), glm::vec3(0.0f), glm::vec3(1.0f));
    //mirrorCube.setShader(&game->fragShader);

    //Model& plane = game->addModel("models/plane/plane.obj", glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f), glm::vec3(4.0f));
    //Model& cube = game->addModel("models/cube/cube.obj", glm::vec3(0.0f, 1.001f, 0.0f), glm::vec3(0.0f), glm::vec3(1.0f));
    //Model& grass = game->addModel("models/grass/grass.obj", glm::vec3(3.0f, 4.0f, 0.0f), glm::vec3(0.0f), glm::vec3(4.0f), true, GL_CLAMP_TO_EDGE);

    //Model& window1 = game->addModel("models/window/window.obj", glm::vec3(-3.0f, 1.0f, 0.0f), glm::vec3(0.0f), glm::vec3(1.0f), true);
    //Model& window3 = game->addModel("models/window/window.obj", glm::vec3(-3.0f, 1.0f, 2.0f), glm::vec3(0.0f), glm::vec3(1.0f), true);
    //Model& window2 = game->addModel("models/window/window.obj", glm::vec3(-3.0f, 1.0f, 1.0f), glm::vec3(0.0f), glm::vec3(1.0f), true);
    //Model& windowcube = game->addModel("models/windowcube/windowcube.obj", glm::vec3(-3.0f, 1.001f, -3.0f), glm::vec3(0.0f), glm::vec3(1.0f), true);




    game->addDirectionalLight(1.0f, glm::vec3(1.0f, 1.0f, 1.0f), glm::vec3(1.0f, 0.0f, -1.0f), glm::vec3(1.0f));
    game->addDirectionalLight(0.5f, glm::vec3(1.0f, 0.5f, 0.0f), glm::vec3(-1.0f, 0.0f, 0.0f), glm::vec3(0.0f));

    game->addPointLight(5.0f, glm::vec3(1.0f, 0.5f, 0.5f), glm::vec3(-3.0f, 3.0f, 3.0f), 0.0f, 0.0f, 1.0f, glm::vec3(0.0f));   //red
    game->addPointLight(5.0f, glm::vec3(1.0f, 1.0f, 0.2f), glm::vec3(-6.0f, 1.0f, -10.0f), 0.0f, 0.0f, 1.0f, glm::vec3(0.0f)); //yellow

    game->loadFile("models/digits/digits.dae", glm::vec3(0.0f, 3.0f, 0.0f), glm::vec3(0.0f), glm::vec3(1.0f));
    game->loadFile("models/nanosuit/nanosuit.obj", glm::vec3(0.0f, 0.0f, -10.0f), glm::vec3(0.0f), glm::vec3(1.0f));

    game->loadFile("models/windowcube/windowcube.obj", glm::vec3(-3.0f, 1.001f, -3.0f), glm::vec3(0.0f), glm::vec3(1.0f), true);

    game->loadFile("models/sphere2/sphere2.dae", glm::vec3(3.0f, 1.2f, 2.0f), glm::vec3(0.0f), glm::vec3(1.0f));
    game->loadFile("models/mirrorcube/mirrorcube.dae", glm::vec3(0.0f, 1.001f, 3.0f), glm::vec3(0.0f), glm::vec3(1.0f));

    game->loadFile("models/plane/plane.obj", glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f), glm::vec3(4.0f));
    game->loadFile("models/cube/cube.obj", glm::vec3(0.0f, 1.001f, 0.0f), glm::vec3(0.0f), glm::vec3(1.0f));
    game->loadFile("models/grass/grass.obj", glm::vec3(3.0f, 4.0f, 0.0f), glm::vec3(0.0f), glm::vec3(4.0f), true, GL_CLAMP_TO_EDGE);

    game->loadFile("models/window/window.obj", glm::vec3(-3.0f, 1.0f, 3.0f), glm::vec3(0.0f), glm::vec3(1.0f), true);
    game->loadFile("models/window/window.obj", glm::vec3(-3.0f, 1.0f, 2.0f), glm::vec3(0.0f), glm::vec3(1.0f), true);
    game->loadFile("models/window/window.obj", glm::vec3(-3.0f, 1.0f, 1.0f), glm::vec3(0.0f), glm::vec3(1.0f), true);

    game->loadFile("models/crate/crate.glb", glm::vec3(0.0f, 2.001f, -3.0f), glm::vec3(0.0f), glm::vec3(1.0f));

    game->setCubeMap("skybox");
    game->enableCubeMap();



    //game->addDirectionalLight(2.0f, glm::vec3(1.0f, 1.0f, 1.0f), glm::vec3(1.0f, 0.0f, -1.0f), glm::vec3(0.0f));
    //game->loadFile("models/earth/earth.dae", glm::vec3(0.0f), glm::vec3(0.0f, -90.0f, 0.0f), glm::vec3(1.0f));
    game->addParticleField("models/wcube/wcube.dae", 1000, glm::vec3(0.0f), glm::vec3(0.0f), glm::vec3(2.0f));
    //game->setBgColor(0.0f, 0.0f, 0.0f);


    //game->loadFile("models/prkt/prkt.dae", glm::vec3(0.0f), glm::vec3(0.0f, -90.0f, 0.0f), glm::vec3(1.0));
    //game->addPointLight(3.0f, glm::vec3(1.0), glm::vec3(0.0f, 2.0f, 0.0f), 0.0f, 0.0f, 1.0f, glm::vec3(0.2f));
    //game->setBgColor(0.1f, 0.1f, 0.1f);
    //game->uniformShader.setVec4("ourColor", 0.5f, 0.1f, 0.1f, 1.0f);

    if(screenshot) {
        if(!game->saveScreenshot(screenshot_path)) {
            std::cerr << "Failed to save screenshot to " << screenshot_path << std::endl;
            return 1;
        }
    } else {
        game->start();
    }

    return 0;

    // TODO: make specular objects reflect environment

}