#include "render_flag.h"

RenderFlag::RenderFlag(const Options& options) : Application(options) {
    // create star shader
    const char* vsCode =
        "#version 420 core\n"
        "layout(location = 0) in vec2 aPosition;\n"
        "void main() {\n"
        "    gl_Position = vec4(aPosition, 0.0f, 1.0f);\n"
        "}\n";

    const char* fsCode =
        "#version 420 core\n"
        "out vec4 fragColor;\n"
        "void main() {\n"
        "    fragColor = vec4(1.0f, 0.870f, 0.0f, 1.0f);\n"
        "}\n";

    _starShader.reset(new GLSLProgram);
    _starShader->attachVertexShader(vsCode);
    _starShader->attachFragmentShader(fsCode);
    _starShader->link();

    // TODO: create 5 stars
    // hint: aspect_of_the_window = _windowWidth / _windowHeight
    // write your code here
    float aspect = static_cast<float>(_windowWidth) / static_cast<float>(_windowHeight);
    constexpr float PI = 3.14159265358979323846f;

    float bigRadius = 0.3f;
    float smallRadius = 0.1f;
    constexpr float bigRotation = glm::radians(0.0f);

    //指定各五角星位置，ndc
    glm::vec2 bigPos = glm::vec2(-2.0f/3.0f, 0.5f);
    glm::vec2 smallPositions[4] = {
        glm::vec2(-2.0f/6.0f,4.0f/5.0f),
        glm::vec2(-1.0f/5.0f,3.0f/5.0f),
        glm::vec2(-1.0f/5.0f,3.0f/10.0f),
        glm::vec2(-2.0f/6.0f,1.0f/10.0f),
    };

    //生成各个五角星
    _stars[0].reset(new Star(bigPos, bigRotation, bigRadius, aspect));
    for (int i = 0; i < 4; ++i) {
        glm::vec2 dir = glm::normalize(bigPos - smallPositions[i]);
        float angle = std::atan2(dir.y, dir.x);
        float rotation = angle - PI*0.5f;

        _stars[i + 1].reset(new Star(smallPositions[i],rotation, smallRadius, aspect));
    }
}

void RenderFlag::handleInput() {
    if (_input.keyboard.keyStates[GLFW_KEY_ESCAPE] != GLFW_RELEASE) {
        glfwSetWindowShouldClose(_window, true);
        return;
    }
}

void RenderFlag::renderFrame() {
    showFpsInWindowTitle();

    // we use background as the flag
    glClearColor(0.87f, 0.161f, 0.063f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    _starShader->use();
    for (int i = 0; i < 5; ++i) {
        if (_stars[i] != nullptr) {
            _stars[i]->draw();
        }
    }
}