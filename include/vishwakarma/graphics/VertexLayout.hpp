#pragma once

#include <vishwakarma/graphics/ShaderProgramReflection.hpp>

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace vishwakarma::graphics {

/** Scalar storage and component count for one interleaved vertex attribute. */
enum class VertexAttributeFormat : std::uint8_t {
    Float1, Float2, Float3, Float4,
    Int1, Int2, Int3, Int4,
    UInt1, UInt2, UInt3, UInt4
};

/** One named attribute in an interleaved vertex record. */
struct VertexAttribute final {
    std::string name;
    VertexAttributeFormat format = VertexAttributeFormat::Float3;
    std::size_t offset = 0;
};

/** Interleaved vertex record layout. Offsets and stride are measured in bytes. */
struct VertexLayout final {
    std::size_t stride = 0;
    std::vector<VertexAttribute> attributes;
};

/** One independently actionable layout validation diagnostic. */
struct VertexLayoutIssue final {
    std::string attribute;
    std::string message;
};

/**
 * Validates an interleaved CPU vertex layout against linked-program reflection.
 *
 * This is a backend-neutral validation utility: it performs no GL calls and
 * does not mutate the program or device. Only scalar and vector float/int/uint
 * inputs are supported in this first version. Matrix, double, boolean,
 * sampler, unknown, and attribute-array inputs are reported as unsupported.
 *
 * Extra layout fields not consumed by the shader are allowed.
 */
[[nodiscard]] std::vector<VertexLayoutIssue> validateVertexLayout(
    const ShaderProgramDiagnostics& program,
    const VertexLayout& layout);

/** Returns the storage size in bytes for a supported vertex format. */
[[nodiscard]] std::size_t vertexAttributeFormatSize(
    VertexAttributeFormat format);

} // namespace vishwakarma::graphics
