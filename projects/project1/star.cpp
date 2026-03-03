#include "star.h"
#include <cmath>

Star::Star(const glm::vec2& position, float rotation, float radius, float aspect)
    : _position(position), _rotation(rotation), _radius(radius) {
    // TODO: assemble the vertex data of the star
    // write your code here
    _vertices.clear();
    constexpr float PI = 3.14159265358979323846f;
    const int N = 5;

    float outerR = _radius;
    float innerR = outerR *((3.0 - std::sqrt(5.0)) / 2.0);

    glm::vec2 outer[5];
    glm::vec2 inner[5];
    const float step = 2.0f * PI / static_cast<float>(2 * N);
    const float startAngle = PI * 0.5f;

    //生成外/内顶点位置
    for (int i = 0; i < N; ++i) {
        float angleOuter = startAngle + _rotation + i * (2.0f * step);
        float ox = std::cos(angleOuter) * outerR;
        float oy = std::sin(angleOuter) * outerR;
        ox /= aspect;
        outer[i] = glm::vec2(ox, oy) + _position;

        float angleInner = startAngle + _rotation + step + i * (2.0f * step);
        float ix = std::cos(angleInner) * innerR;
        float iy = std::sin(angleInner) * innerR;
        ix /= aspect;
        inner[i] = glm::vec2(ix, iy) + _position;
    }

    //按五个三角展开到顶点数组（每个三角为 outer[i], inner[i+3], inner[i+1]）
    for (int i = 0; i < N; ++i) {
        _vertices.push_back(outer[i]);
        _vertices.push_back(inner[(i + 3) % N]);
        _vertices.push_back(inner[(i + 1) % N]);
    }
    /*--for (int i = 0; i <=2; ++i) {
        _vertices.push_back(outer[i]);
        _vertices.push_back(outer[(i + 3) % N]);
        _vertices.push_back(inner[(i + 1) % N]);
    }--*/

    glGenVertexArrays(1, &_vao);
    glGenBuffers(1, &_vbo);

    glBindVertexArray(_vao);
    glBindBuffer(GL_ARRAY_BUFFER, _vbo);
    glBufferData(
        GL_ARRAY_BUFFER, sizeof(glm::vec2) * _vertices.size(), _vertices.data(), GL_STATIC_DRAW);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(glm::vec2), (void*)0);
    glEnableVertexAttribArray(0);

    glBindVertexArray(0);
}

Star::Star(Star&& rhs) noexcept
    : _position(rhs._position), _rotation(rhs._rotation), _radius(rhs._radius), _vao(rhs._vao),
      _vbo(rhs._vbo) {
    rhs._vao = 0;
    rhs._vbo = 0;
}

Star::~Star() {
    if (_vbo) {
        glDeleteBuffers(1, &_vbo);
        _vbo = 0;
    }

    if (_vao) {
        glDeleteVertexArrays(1, &_vao);
        _vao = 0;
    }
}

void Star::draw() const {
    glBindVertexArray(_vao);
    glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(_vertices.size()));
}