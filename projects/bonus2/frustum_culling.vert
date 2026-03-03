#version 330 core
layout(location = 0) in vec3 aPosition;
layout(location = 3) in mat4 aInstanceMatrix;
//flat out int visible;
out float visible;
struct BoundingBox {
    vec3 min;
    vec3 max;
};

struct Plane {
    vec3 normal;
    float signedDistance;
};

struct Frustum {
    Plane planes[6];
};

uniform BoundingBox boundingBox;
uniform Frustum frustum;

// TODO: Modify the following code to achieve GPU frustum culling
bool intersectsFrustum(mat4 modelMatrix) {
    // AABB 8 个角（局部空间）
    vec3 corners[8];
    corners[0] = vec3(boundingBox.min.x, boundingBox.min.y, boundingBox.min.z);
    corners[1] = vec3(boundingBox.max.x, boundingBox.min.y, boundingBox.min.z);
    corners[2] = vec3(boundingBox.min.x, boundingBox.max.y, boundingBox.min.z);
    corners[3] = vec3(boundingBox.max.x, boundingBox.max.y, boundingBox.min.z);
    corners[4] = vec3(boundingBox.min.x, boundingBox.min.y, boundingBox.max.z);
    corners[5] = vec3(boundingBox.max.x, boundingBox.min.y, boundingBox.max.z);
    corners[6] = vec3(boundingBox.min.x, boundingBox.max.y, boundingBox.max.z);
    corners[7] = vec3(boundingBox.max.x, boundingBox.max.y, boundingBox.max.z);

    // 将角点变换到世界空间
    vec3 worldCorners[8];
    for (int i = 0; i < 8; ++i) {
        vec4 wc = modelMatrix * vec4(corners[i], 1.0);
        worldCorners[i] = wc.xyz / wc.w;
    }

    // 对每个平面进行测试：若所有点都在平面外侧（dot + d < 0），则剔除
    for (int p = 0; p < 6; ++p) {
        Plane plane = frustum.planes[p];
        int outsideCount = 0;
        for (int i = 0; i < 8; ++i) {
            float distance = dot(plane.normal, worldCorners[i]) + plane.signedDistance;
            if (distance < 0.0) {
                outsideCount++;
            }
        }
        if (outsideCount == 8) {
            return false;
        }
    }

    return true;
}

void main() {
    visible=1.0;
    visible = intersectsFrustum(aInstanceMatrix) ? 1.0 : 0.0;

    gl_Position = vec4(0.0);
}