#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_WRITE_IMPLEMENTATION

// 定义 M_PI (Visual Studio 需要)
#define _USE_MATH_DEFINES
#include <cmath>

#include <iostream>
#include <vector>
#include <string>
#include <algorithm>
#include <filesystem>

// 定义 M_PI (如果未定义)
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// stb 库
#include "libs/stb_image.h"
#include "libs/stb_image_write.h"

namespace fs = std::filesystem;

struct Vec3 {
    float x, y, z;
    Vec3() : x(0), y(0), z(0) {}
    Vec3(float x, float y, float z) : x(x), y(y), z(z) {}

    Vec3 normalize() const {
        float len = sqrt(x*x + y*y + z*z);
        if (len > 0) {
            return Vec3(x/len, y/len, z/len);
        }
        return Vec3(0, 0, 0);
    }

    Vec3 operator*(float s) const { return Vec3(x*s, y*s, z*s); }
    Vec3 operator+(const Vec3& v) const { return Vec3(x+v.x, y+v.y, z+v.z); }
    Vec3 operator-(const Vec3& v) const { return Vec3(x-v.x, y-v.y, z-v.z); }
    float dot(const Vec3& v) const { return x*v.x + y*v.y + z*v.z; }
};

// 立方体面枚举
enum CubeFace {
    RIGHT = 0,    // +X
    LEFT,         // -X
    TOP,          // +Y
    BOTTOM,       // -Y
    FRONT,        // +Z
    BACK          // -Z
};

// 根据面索引和像素坐标获取世界坐标系中的方向向量
Vec3 getDirectionVector(CubeFace face, int x, int y, int size) {
    // 将像素坐标转换为 [-1, 1] 范围
    float u = (2.0f * x + 1.0f) / size - 1.0f;
    float v = (2.0f * y + 1.0f) / size - 1.0f;

    Vec3 dir;
    switch (face) {
        case RIGHT:   // +X face
            dir = Vec3(1.0f, -v, -u);
            break;
        case LEFT:    // -X face
            dir = Vec3(-1.0f, -v, u);
            break;
        case TOP:     // +Y face
            dir = Vec3(u, 1.0f, v);
            break;
        case BOTTOM:  // -Y face
            dir = Vec3(u, -1.0f, -v);
            break;
        case FRONT:   // +Z face
            dir = Vec3(u, -v, 1.0f);
            break;
        case BACK:    // -Z face
            dir = Vec3(-u, -v, -1.0f);
            break;
    }
    return dir.normalize();
}

// RGBE 编码（HDR 格式）
void encodeRGBE(unsigned char* rgbe, float r, float g, float b) {
    float v = std::max(std::max(r, g), std::max(b, 1e-32f));
    int e;
    v = std::frexp(v, &e) * 256.0f / v;
    rgbe[0] = (unsigned char)(r * v);
    rgbe[1] = (unsigned char)(g * v);
    rgbe[2] = (unsigned char)(b * v);
    rgbe[3] = (unsigned char)(e + 128);
}

// RGBE 解码（HDR 格式）
Vec3 decodeRGBE(const unsigned char* rgbe) {
    if (rgbe[3]) {
        float f = std::ldexp(1.0f, (int)rgbe[3] - (128 + 8));
        return Vec3(rgbe[0] * f, rgbe[1] * f, rgbe[2] * f);
    } else {
        return Vec3(0, 0, 0);
    }
}

// 从 HDR 环境贴图采样
Vec3 sampleEnvironment(const float* hdr_data, int width, int height, const Vec3& dir) {
    // 将方向向量转换为球面坐标
    float phi = atan2f(dir.z, dir.x);
    if (phi < 0) phi += 2.0f * M_PI;
    float theta = acosf(std::clamp(dir.y, -1.0f, 1.0f));

    // 转换为纹理坐标
    float u = phi / (2.0f * M_PI);  // [0, 1]
    float v = theta / M_PI;         // [0, 1]

    // 转换为像素坐标
    float x = u * (width - 1);
    float y = v * (height - 1);

    // 双线性插值
    int x0 = (int)floor(x);
    int y0 = (int)floor(y);
    int x1 = std::min(x0 + 1, width - 1);
    int y1 = std::min(y0 + 1, height - 1);

    float dx = x - x0;
    float dy = y - y0;

    // 获取四个角的像素
    int idx00 = (y0 * width + x0) * 3;  // HDR 是 3 通道 (RGB)
    int idx01 = (y0 * width + x1) * 3;
    int idx10 = (y1 * width + x0) * 3;
    int idx11 = (y1 * width + x1) * 3;

    Vec3 c00(hdr_data[idx00], hdr_data[idx00 + 1], hdr_data[idx00 + 2]);
    Vec3 c01(hdr_data[idx01], hdr_data[idx01 + 1], hdr_data[idx01 + 2]);
    Vec3 c10(hdr_data[idx10], hdr_data[idx10 + 1], hdr_data[idx10 + 2]);
    Vec3 c11(hdr_data[idx11], hdr_data[idx11 + 1], hdr_data[idx11 + 2]);

    // 插值
    Vec3 c0 = c00 * (1 - dx) + c01 * dx;
    Vec3 c1 = c10 * (1 - dx) + c11 * dx;
    Vec3 color = c0 * (1 - dy) + c1 * dy;

    return color;
}

// 创建天空盒
bool createSkybox(const std::string& input_path, const std::string& output_dir, int face_size) {
    int width, height, channels;

    std::cout << "正在加载 HDR 文件: " << input_path << std::endl;

    // 加载 HDR 图像
    float* hdr_data = stbi_loadf(input_path.c_str(), &width, &height, &channels, 0);
    if (!hdr_data) {
        std::cerr << "错误: 无法加载 HDR 文件: " << input_path << std::endl;
        return false;
    }

    std::cout << "HDR 图像尺寸: " << width << " x " << height << std::endl;
    std::cout << "通道数: " << channels << std::endl;

    // 创建输出目录
    if (!fs::exists(output_dir)) {
        if (!fs::create_directories(output_dir)) {
            std::cerr << "错误: 无法创建输出目录: " << output_dir << std::endl;
            stbi_image_free(hdr_data);
            return false;
        }
    }

    // 处理每个面
    for (int face = 0; face < 6; face++) {
        std::cout << "正在处理面 " << face << "/6..." << std::endl;

        // 分配内存
        std::vector<unsigned char> face_data(face_size * face_size * 3);

        // 生成该面的像素
        for (int y = 0; y < face_size; y++) {
            for (int x = 0; x < face_size; x++) {
                // 获取方向向量
                Vec3 dir = getDirectionVector((CubeFace)face, x, y, face_size);

                // 从 HDR 环境贴图采样
                Vec3 color = sampleEnvironment(hdr_data, width, height, dir);

                // 转换为 sRGB 并保存
                int idx = (y * face_size + x) * 3;

                // 简单的色调映射（Reinhard）
                float exposure = 1.0f;
                color = color * exposure;
                color.x = color.x / (1.0f + color.x);
                color.y = color.y / (1.0f + color.y);
                color.z = color.z / (1.0f + color.z);

                // Gamma 校正 (2.2)
                color.x = powf(std::max(color.x, 0.0f), 1.0f / 2.2f);
                color.y = powf(std::max(color.y, 0.0f), 1.0f / 2.2f);
                color.z = powf(std::max(color.z, 0.0f), 1.0f / 2.2f);

                // 转换为 0-255 范围
                face_data[idx + 0] = (unsigned char)(std::min(color.x * 255.0f + 0.5f, 255.0f));
                face_data[idx + 1] = (unsigned char)(std::min(color.y * 255.0f + 0.5f, 255.0f));
                face_data[idx + 2] = (unsigned char)(std::min(color.z * 255.0f + 0.5f, 255.0f));
            }
        }

        // 保存为 PNG
        std::string face_names[] = {"right", "left", "top", "bottom", "front", "back"};
        std::string output_path = output_dir + "/" + face_names[face] + ".png";

        int result = stbi_write_png(output_path.c_str(), face_size, face_size, 3, face_data.data(), face_size * 3);
        if (result == 0) {
            std::cerr << "错误: 无法保存 PNG 文件: " << output_path << std::endl;
            stbi_image_free(hdr_data);
            return false;
        }

        std::cout << "已保存: " << output_path << std::endl;
    }

    // 释放内存
    stbi_image_free(hdr_data);

    std::cout << "天空盒创建完成！" << std::endl;
    std::cout << "输出目录: " << output_dir << std::endl;

    return true;
}

int main() {
    std::cout << "HDR 转天空盒工具" << std::endl;
    std::cout << "=================" << std::endl;

    // 输入和输出路径
    std::string input_path = "Resources/skybox.hdr";
    std::string output_dir = "saved";
    int face_size = 1024;  // 每个面的尺寸

    // 检查输入文件是否存在
    if (!fs::exists(input_path)) {
        std::cerr << "错误: 输入文件不存在: " << input_path << std::endl;
        std::cerr << "请确保 Resources/skybox.hdr 文件存在" << std::endl;
        return 1;
    }

    std::cout << "输入文件: " << input_path << std::endl;
    std::cout << "输出目录: " << output_dir << std::endl;
    std::cout << "面尺寸: " << face_size << "x" << face_size << std::endl;
    std::cout << std::endl;

    // 创建天空盒
    if (createSkybox(input_path, output_dir, face_size)) {
        std::cout << "\n成功！" << std::endl;
        return 0;
    } else {
        std::cout << "\n失败！" << std::endl;
        return 1;
    }
}