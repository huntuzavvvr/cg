#pragma once
#include "math.hpp"
#include <array>

struct alignas(16) SceneUniform {
    math::Mat4 viewProjection;
    math::Mat4 model;
    math::Mat4 lightViewProjection;
    std::array<float,4> cameraPosition;
    std::array<float,4> lightDirection;
    std::array<float,4> lightColor;
    std::array<float,4> ambient;
    std::array<float,4> albedo;
    std::array<float,4> specular;
};
static_assert(sizeof(SceneUniform)==288);
