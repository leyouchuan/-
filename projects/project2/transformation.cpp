#include <glm/ext.hpp>
#include <glm/glm.hpp>
#include <glm/gtx/matrix_interpolation.hpp>
#include<glm/gtc/matrix_transform.hpp>
#include <unordered_map>

#include "../base/vertex.h"
#include "tiny_obj_loader.h"
#include "transformation.h"

const std::string modelRelPath = "obj/bunny.obj";

Transformation::Transformation(const Options& options) : Application(options) {
    // use tiny_obj_loader to load mesh data
    tinyobj::attrib_t attrib;
    std::vector<tinyobj::shape_t> shapes;
    std::vector<tinyobj::material_t> materials;

    std::string warn, err;

    std::string modelPath = getAssetFullPath(modelRelPath);
    std::string::size_type index = modelPath.find_last_of("/");
    std::string mtlBaseDir = modelPath.substr(0, index + 1);

    if (!tinyobj::LoadObj(
            &attrib, &shapes, &materials, &warn, &err, modelPath.c_str(), mtlBaseDir.c_str())) {
        throw std::runtime_error("load " + modelPath + " failure: " + err);
    }

    if (!warn.empty()) {
        std::cerr << "Loading model " + modelPath + " warnings: " << std::endl;
        std::cerr << warn << std::endl;
    }

    if (!err.empty()) {
        throw std::runtime_error("Loading model " + modelPath + " error:\n" + err);
    }

    std::vector<Vertex> vertices;
    std::vector<uint32_t> indices;
    std::unordered_map<Vertex, uint32_t> uniqueVertices;

    for (const auto& shape : shapes) {
        for (const auto& index : shape.mesh.indices) {
            Vertex vertex{};

            vertex.position.x = attrib.vertices[3 * index.vertex_index + 0];
            vertex.position.y = attrib.vertices[3 * index.vertex_index + 1];
            vertex.position.z = attrib.vertices[3 * index.vertex_index + 2];

            if (index.normal_index >= 0) {
                vertex.normal.x = attrib.normals[3 * index.normal_index + 0];
                vertex.normal.y = attrib.normals[3 * index.normal_index + 1];
                vertex.normal.z = attrib.normals[3 * index.normal_index + 2];
            }

            if (index.texcoord_index >= 0) {
                vertex.texCoord.x = attrib.texcoords[2 * index.texcoord_index + 0];
                vertex.texCoord.y = attrib.texcoords[2 * index.texcoord_index + 1];
            }

            // check if the vertex appeared before to reduce redundant data
            if (uniqueVertices.count(vertex) == 0) {
                uniqueVertices[vertex] = static_cast<uint32_t>(vertices.size());
                vertices.push_back(vertex);
            }

            indices.push_back(uniqueVertices[vertex]);
        }
    }
    // in this experiment we will not process with any material...
    // no more code for material preprocess

    // pass the data to the bunny
    for (int i = 0; i < 3; ++i) {
        _bunnies.push_back(Bunny(vertices, indices));
    }

    initShader();
    //初始化一个计时器
    _startTime = glfwGetTime();
    _lastFrameTime = _startTime;
    //保存一下初始位置
    for (int i = 0; i < 3; ++i) {
        _initialPositions[i] = _positions[i];
    }
}

void Transformation::handleInput() {
    if (_input.keyboard.keyStates[GLFW_KEY_ESCAPE] != GLFW_RELEASE) {
        glfwSetWindowShouldClose(_window, true);
        return;
    }

    // update bunnies position / rotation / scale here
    const glm::vec3 velocity = {0.0f, 2.0f, 0.0f};//速度
    const float angularVelocity = 1.0f;//角速度。这个单位是弧度还是度？
    const float scaleRate = 0.2f;//缩放速度，最好有上下限约束

    // TODO: update transformation attributes
    // write your code here
    // --------------------------------------------------
    // 周期性运动，故先设置常量
    static constexpr float PI = 3.14159265358979323846f;
    static constexpr float TWO_PI = 2.0f * PI;
    //计算时间
    double currentTime = glfwGetTime();
    double deltaTime = currentTime - _lastFrameTime;
    if (deltaTime < 0.0) deltaTime = 0.0;
    _lastFrameTime = currentTime;

    double t = currentTime - _startTime;

    //兔子0号
    const float leftCenter = 0.0f;
    const float period = 3.0f;
    const float omega = TWO_PI / period;
    //这里用备份的初始位置更保险，也可以直接用绝对位置。把2*velocity作为振幅。
    _positions[0].y = _initialPositions[0].y + 2*velocity.y * std::sin(omega * static_cast<float>(t));
    //防止其他地方改了
    _positions[0].x = _initialPositions[0].x;
    _positions[0].z = _initialPositions[0].z;

    //兔子1号
    _rotateAngles[1] += angularVelocity * static_cast<float>(deltaTime);
    //归一化处理
    if (_rotateAngles[1] >= TWO_PI) _rotateAngles[1] = std::fmod(_rotateAngles[1], TWO_PI);
    else if (_rotateAngles[1] < 0.0f) _rotateAngles[1] += TWO_PI;

    //兔子2号
    const float minScale = 0.5f;
    const float maxScale = 1.5f;
    const float scalePeriod = 2.5f;
    const float scaleOmega = TWO_PI / scalePeriod;
    float normalized = 0.5f * (std::sin(scaleOmega * static_cast<float>(t)) + 1.0f);
    float s = minScale + (maxScale - minScale) * normalized;
    _scales[2] = glm::vec3(s);
    //_positions[i] = ...
    // _rotateAngles[i] = ...
    // _scales[i] = ...
    // --------------------------------------------------
}

void Transformation::renderFrame() {
    showFpsInWindowTitle();

    glClearColor(_clearColor.r, _clearColor.g, _clearColor.b, _clearColor.a);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);
    //透视效果
    // projection matrix transform the homogenous coordinates
    // from view space to projection space, depending on following parameters:
    // @field of view
    constexpr float fovy = glm::radians(60.0f);//垂直视场角
    // @aspect of the window
    const float aspect = 1.0f * _windowWidth / _windowHeight;//视窗宽高比，保持物体不因窗口形状而拉伸
    // @near plane for clipping
    constexpr float znear = 0.1f;//近裁剪面距离
    // @far plane for clipping
    constexpr float zfar = 100.0f;//远裁剪面距离

    const glm::mat4 projection = glm::perspective(fovy, aspect, znear, zfar);//构造透视投影矩阵

    //构建视图矩阵
    // view matrix transform the homogenous coordinates
    // from world space to view space (view of camera), depending on following parameters:
    // @camera position
    const glm::vec3 eye = {0.0f, 0.0f, 15.0f};//相机位置
    // @target, positon and target defines the direction the camera looking at
    const glm::vec3 target = {0.0f, 0.0f, 0.0f};//相机目标点
    // @up, up vector of the camera
    const glm::vec3 up = {0.0f, 1.0f, 0.0f};//相机上方向

    const glm::mat4 view = glm::lookAt(eye, target, up);//构建视图矩阵，移动整个世界使相机位于原点并朝-z

    _shader->use();//激活着色器
    for (std::size_t i = 0; i < _bunnies.size(); ++i) {
        //对每个bunny向着色器上传了两个矩阵
        _shader->setUniformMat4("projection", projection);
        _shader->setUniformMat4("view", view);
        // model matrix transform the homogenous coodinates from
        // model space (raw vertex data of the model) to world space, depending on following
        // parametes:
        // TODO: calculate the translation, rotation, scale matrices
        // change your code here
        // -----------------------------------------------
        // @translation
        //glm::mat4 translation = glm::mat4(1.0f);
        glm::mat4 translation = glm::translate(glm::mat4(1.0f), _positions[i]);
        // @rotation
        //glm::mat4 rotation = glm::mat4(1.0f);
        glm::mat4 rotation = glm::rotate(glm::mat4(1.0f), _rotateAngles[i],_rotateAxis[i]);
        // @scale
        //glm::mat4 scale = glm::mat4(1.0f);
        glm::mat4 scale = glm::scale(glm::mat4(1.0f), glm::vec3(_scales[i]));
        // ------------------------------------------------

        glm::mat4 model = translation * rotation * scale;
        _shader->setUniformMat4("model", model);

        _bunnies[i].draw();
    }
}

void Transformation::initShader() {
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

