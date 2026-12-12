#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace vishwakarma::graphics {

enum class ShaderDataType : std::uint8_t {
    Unknown,
    Float, FloatVec2, FloatVec3, FloatVec4,
    Int, IntVec2, IntVec3, IntVec4,
    UInt, UIntVec2, UIntVec3, UIntVec4,
    Bool, BoolVec2, BoolVec3, BoolVec4,
    FloatMat2, FloatMat3, FloatMat4,
    FloatMat2x3, FloatMat2x4, FloatMat3x2, FloatMat3x4,
    FloatMat4x2, FloatMat4x3,
    Sampler
};

struct ShaderUniformInfo {
    std::string name;
    ShaderDataType type = ShaderDataType::Unknown;
    std::uint32_t backendType = 0;
    std::int32_t location = -1;
    std::int32_t arraySize = 1;
};

struct ShaderAttributeInfo {
    std::string name;
    ShaderDataType type = ShaderDataType::Unknown;
    std::uint32_t backendType = 0;
    std::int32_t location = -1;
    std::int32_t arraySize = 1;
};

struct ShaderProgramDiagnostics {
    std::string linkLog;
    std::vector<ShaderUniformInfo> uniforms;
    std::vector<ShaderAttributeInfo> attributes;
};

} // namespace vishwakarma::graphics
