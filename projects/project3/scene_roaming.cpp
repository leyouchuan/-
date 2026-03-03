#include "scene_roaming.h"

const std::string modelRelPath = "obj/bunny.obj";
float _yawAngle = 0.0f;
float _pitchAngle = 0.0f;
const float _maxPitch = glm::radians(89.0f);
float deltaTime = 0.0f; // 当前帧与上一帧的时间差
float lastFrame = 0.0f; // 上一帧的时间。即使得速度=多少速度/帧 * 帧/秒。解决FPS变化使得速度变化的问题。

SceneRoaming::SceneRoaming(const Options& options) : Application(options) {
    // set input mode
    glfwSetInputMode(_window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);//隐藏并捕捉光标
    _input.mouse.move.xNow = _input.mouse.move.xOld = 0.5f * _windowWidth;
    _input.mouse.move.yNow = _input.mouse.move.yOld = 0.5f * _windowHeight;//设置初始的位置
    glfwSetCursorPos(_window, _input.mouse.move.xNow, _input.mouse.move.yNow);//使用setcursorpos直接让光标居中，避免刚进去一跳

    // init cameras
    _cameras.resize(2);

    const float aspect = 1.0f * _windowWidth / _windowHeight;
    constexpr float znear = 0.1f;
    constexpr float zfar = 10000.0f;

    // perspective camera 透视相机,fovy是60
    _cameras[0].reset(new PerspectiveCamera(glm::radians(60.0f), aspect, 0.1f, 10000.0f));
    _cameras[0]->transform.position = glm::vec3(0.0f, 0.0f, 15.0f);

    // orthographic camera正交相机
    _cameras[1].reset(
        new OrthographicCamera(-4.0f * aspect, 4.0f * aspect, -4.0f, 4.0f, znear, zfar));
    _cameras[1]->transform.position = glm::vec3(0.0f, 0.0f, 15.0f);

    //pitch角度限制
    Camera* cam = _cameras[activeCameraIndex].get();
    glm::vec3 front = cam->transform.getFront();

    //pitch = asin(front.y)
    _pitchAngle = glm::asin(glm::clamp(front.y, -1.0f, 1.0f));

    //yaw = atan2(front.x, front.z)
    _yawAngle = std::atan2(front.x, front.z);
    _pitchAngle = glm::clamp(_pitchAngle, -_maxPitch, _maxPitch);

    //init model
    _bunny.reset(new Model(getAssetFullPath(modelRelPath)));

    //init shader
    initShader();
}

void SceneRoaming::handleInput() {
    float currentFrame = glfwGetTime();
    deltaTime = currentFrame - lastFrame;
    lastFrame = currentFrame;
    const float cameraMoveSpeed = 8.0f*deltaTime;//再乘一个deltatime避免速度不稳定（这太快了）
    const float cameraRotateSpeed = 0.002f;//鼠标转动敏感度
    constexpr float maxPitch = glm::radians(89.0f);//注意单位
    if (_input.keyboard.keyStates[GLFW_KEY_ESCAPE] != GLFW_RELEASE) {
        glfwSetWindowShouldClose(_window, true);
        return;
    }//退出处理，会方便很多

    if (_input.keyboard.keyStates[GLFW_KEY_SPACE] == GLFW_PRESS) {
        std::cout << "switch camera" << std::endl;
        // switch camera
        activeCameraIndex = (activeCameraIndex + 1) % _cameras.size();
        _input.keyboard.keyStates[GLFW_KEY_SPACE] = GLFW_RELEASE;
        return;
    }//相机切换

    Camera* camera = _cameras[activeCameraIndex].get();

    if (_input.keyboard.keyStates[GLFW_KEY_W] != GLFW_RELEASE) {
        std::cout << "W" << std::endl;
        // TODO: move the camera in its front direction
        // write your code here
        // -------------------------------------------------
        // camera->transform.position = ...;
        // -------------------------------------------------
        camera->transform.position += camera->transform.getFront() * cameraMoveSpeed;
    }

    if (_input.keyboard.keyStates[GLFW_KEY_A] != GLFW_RELEASE) {
        std::cout << "A" << std::endl;
        // TODO: move the camera in its left direction
        // write your code here
        // -------------------------------------------------
        // camera->transform.position = ...;
        // -------------------------------------------------
        camera->transform.position -= camera->transform.getRight() * cameraMoveSpeed;
    }

    if (_input.keyboard.keyStates[GLFW_KEY_S] != GLFW_RELEASE) {
        std::cout << "S" << std::endl;
        // TODO: move the camera in its back direction
        // write your code here
        // -------------------------------------------------
        // camera->transform.position = ...;
        // -------------------------------------------------
        camera->transform.position -= camera->transform.getFront() * cameraMoveSpeed;
    }

    if (_input.keyboard.keyStates[GLFW_KEY_D] != GLFW_RELEASE) {
        std::cout << "D" << std::endl;
        // TODO: move the camera in its right direction
        // write your code here
        // -------------------------------------------------
        // camera->transform.position = ...;
        // -------------------------------------------------
        camera->transform.position += camera->transform.getRight() * cameraMoveSpeed;
    }

    if (_input.mouse.move.xNow != _input.mouse.move.xOld) {
        std::cout << "mouse move in x direction" << std::endl;
        // TODO: rotate the camera around world up: glm::vec3(0.0f, 1.0f, 0.0f)
        // hint1: you should know how do quaternion work to represent rotation（欧拉角会产生万向节死锁，所以……
        // hint2: mouse_movement_in_x_direction = _input.mouse.move.xNow - _input.mouse.move.xOld
        // write your code here
        // -----------------------------------------------------------------------------
        // camera->transform.rotation = ...
        // -----------------------------------------------------------------------------
        float mouse_movement_in_x_dir = _input.mouse.move.xNow - _input.mouse.move.xOld;
        _yawAngle += -mouse_movement_in_x_dir * cameraRotateSpeed;
        //重建一下向前向量。否则直接yaw*rotation的话容易有累计或是顺序的问题
        glm::vec3 front;
        front.x = cos(_pitchAngle) * sin(_yawAngle);
        front.y = sin(_pitchAngle);
        front.z = cos(_pitchAngle) * cos(_yawAngle);
        front = glm::normalize(front);

        //赋值新的旋转
        camera->transform.rotation = glm::quatLookAt(front, glm::vec3(0.0f,1.0f,0.0f));
        camera->transform.rotation = glm::normalize(camera->transform.rotation);
    }//鼠标旋转的实现，四元数

    if (_input.mouse.move.yNow != _input.mouse.move.yOld) {
        std::cout << "mouse move in y direction" << std::endl;
        // TODO: rotate the camera around its local right
        // hint1: you should know how do quaternion work to represent rotation
        // hint2: mouse_movement_in_y_direction = _input.mouse.move.yNow - _input.mouse.move.yOld
        // write your code here
        // -----------------------------------------------------------------------------
        // camera->transform.rotation = ...
        // -----------------------------------------------------------------------------
        float mouse_movement_in_y_dir = _input.mouse.move.yNow - _input.mouse.move.yOld;
        float deltaPitch= -mouse_movement_in_y_dir * cameraRotateSpeed;
        _pitchAngle += deltaPitch;
        //pitch角度限制
        _pitchAngle = glm::clamp(_pitchAngle, -maxPitch, maxPitch);
        glm::vec3 front;
        front.x = cos(_pitchAngle) * sin(_yawAngle);
        front.y = sin(_pitchAngle);
        front.z = cos(_pitchAngle) * cos(_yawAngle);
        front = glm::normalize(front);

        camera->transform.rotation = glm::quatLookAt(front, glm::vec3(0.0f,1.0f,0.0f));
        camera->transform.rotation = glm::normalize(camera->transform.rotation);
    }

    _input.forwardState();
}

void SceneRoaming::renderFrame() {
    showFpsInWindowTitle();

    glClearColor(_clearColor.r, _clearColor.g, _clearColor.b, _clearColor.a);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);

    glm::mat4 projection = _cameras[activeCameraIndex]->getProjectionMatrix();
    glm::mat4 view = _cameras[activeCameraIndex]->getViewMatrix();

    _shader->use();
    _shader->setUniformMat4("projection", projection);
    _shader->setUniformMat4("view", view);
    _shader->setUniformMat4("model", _bunny->transform.getLocalMatrix());

    _bunny->draw();
}

void SceneRoaming::initShader() {
    const char* vsCode =
        "#version 330 core\n"
        "layout(location = 0) in vec3 aPosition;\n"
        "layout(location = 1) in vec3 aNormal;\n"

        "out vec3 worldPosition;\n"
        "out vec3 normal;\n"

        "uniform mat4 model;\n"
        "uniform mat4 view;\n"
        "uniform mat4 projection;\n"

        "void main() {\n"
        "    normal = mat3(transpose(inverse(model))) * aNormal;\n"
        "    worldPosition = vec3(model * vec4(aPosition, 1.0f));\n"
        "    gl_Position = projection * view * vec4(worldPosition, 1.0f);\n"
        "}\n";

    const char* fsCode =
        "#version 330 core\n"
        "in vec3 worldPosition;\n"
        "in vec3 normal;\n"
        "out vec4 fragColor;\n"

        "void main() {\n"
        "    vec3 lightPosition = vec3(100.0f, 100.0f, 100.0f);\n"
        "    // ambient color\n"
        "    float ka = 0.1f;\n"
        "    vec3 objectColor = vec3(1.0f, 1.0f, 1.0f);\n"
        "    vec3 ambient = ka * objectColor;\n"
        "    // diffuse color\n"
        "    float kd = 0.8f;\n"
        "    vec3 lightColor = vec3(1.0f, 1.0f, 1.0f);\n"
        "    vec3 lightDirection = normalize(lightPosition - worldPosition);\n"
        "    vec3 diffuse = kd * lightColor * max(dot(normalize(normal), lightDirection), 0.0f);\n"
        "    fragColor = vec4(ambient + diffuse, 1.0f);\n"
        "}\n";

    _shader.reset(new GLSLProgram);
    _shader->attachVertexShader(vsCode);
    _shader->attachFragmentShader(fsCode);
    _shader->link();
}