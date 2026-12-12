#include <vishwakarma/graphics/VertexLayout.hpp>

#include <limits>
#include <unordered_map>
#include <utility>
#include <vector>

namespace vishwakarma::graphics {
namespace {

struct FormatInfo {
    ShaderDataType shaderType;
    std::size_t bytes;
    std::size_t alignment;
};

FormatInfo formatInfo(VertexAttributeFormat format) {
    switch (format) {
    case VertexAttributeFormat::Float1: return {ShaderDataType::Float, 4, 4};
    case VertexAttributeFormat::Float2: return {ShaderDataType::FloatVec2, 8, 4};
    case VertexAttributeFormat::Float3: return {ShaderDataType::FloatVec3, 12, 4};
    case VertexAttributeFormat::Float4: return {ShaderDataType::FloatVec4, 16, 4};
    case VertexAttributeFormat::Int1: return {ShaderDataType::Int, 4, 4};
    case VertexAttributeFormat::Int2: return {ShaderDataType::IntVec2, 8, 4};
    case VertexAttributeFormat::Int3: return {ShaderDataType::IntVec3, 12, 4};
    case VertexAttributeFormat::Int4: return {ShaderDataType::IntVec4, 16, 4};
    case VertexAttributeFormat::UInt1: return {ShaderDataType::UInt, 4, 4};
    case VertexAttributeFormat::UInt2: return {ShaderDataType::UIntVec2, 8, 4};
    case VertexAttributeFormat::UInt3: return {ShaderDataType::UIntVec3, 12, 4};
    case VertexAttributeFormat::UInt4: return {ShaderDataType::UIntVec4, 16, 4};
    }
    return {ShaderDataType::Unknown, 0, 1};
}

bool isSupportedVertexInput(ShaderDataType type) {
    switch (type) {
    case ShaderDataType::Float:
    case ShaderDataType::FloatVec2:
    case ShaderDataType::FloatVec3:
    case ShaderDataType::FloatVec4:
    case ShaderDataType::Int:
    case ShaderDataType::IntVec2:
    case ShaderDataType::IntVec3:
    case ShaderDataType::IntVec4:
    case ShaderDataType::UInt:
    case ShaderDataType::UIntVec2:
    case ShaderDataType::UIntVec3:
    case ShaderDataType::UIntVec4:
        return true;
    default:
        return false;
    }
}

} // namespace

std::size_t vertexAttributeFormatSize(VertexAttributeFormat format) {
    return formatInfo(format).bytes;
}

std::vector<VertexLayoutIssue> validateVertexLayout(
    const ShaderProgramDiagnostics& program, const VertexLayout& layout) {
    std::vector<VertexLayoutIssue> issues;

    if (layout.stride == 0) {
        issues.push_back({"", "Vertex stride must be greater than zero"});
    }

    std::unordered_map<std::string, const VertexAttribute*> byName;
    std::vector<std::pair<std::size_t, std::size_t>> ranges;
    ranges.reserve(layout.attributes.size());

    for (const auto& attribute : layout.attributes) {
        if (attribute.name.empty()) {
            issues.push_back({"", "Vertex attribute name must not be empty"});
            continue;
        }
        if (!byName.emplace(attribute.name, &attribute).second) {
            issues.push_back({attribute.name, "Duplicate vertex attribute name"});
            continue;
        }

        const auto info = formatInfo(attribute.format);
        if (info.bytes == 0) {
            issues.push_back({attribute.name, "Unsupported vertex attribute format"});
            continue;
        }
        if (attribute.offset % info.alignment != 0) {
            issues.push_back(
                {attribute.name, "Attribute offset is not correctly aligned"});
        }
        if (attribute.offset >
            std::numeric_limits<std::size_t>::max() - info.bytes) {
            issues.push_back(
                {attribute.name, "Attribute byte range overflows size_t"});
            continue;
        }
        const std::size_t end = attribute.offset + info.bytes;
        if (layout.stride != 0 && end > layout.stride) {
            issues.push_back(
                {attribute.name, "Attribute extends beyond the vertex stride"});
        }
        ranges.emplace_back(attribute.offset, end);
    }

    for (std::size_t i = 0; i < ranges.size(); ++i) {
        for (std::size_t j = i + 1; j < ranges.size(); ++j) {
            if (ranges[i].first < ranges[j].second &&
                ranges[j].first < ranges[i].second) {
                issues.push_back({"", "Vertex attribute byte ranges overlap"});
            }
        }
    }

    for (const auto& reflected : program.attributes) {
        if (reflected.location < 0) {
            issues.push_back(
                {reflected.name, "Reflected shader attribute has an invalid location"});
            continue;
        }
        if (reflected.arraySize != 1) {
            issues.push_back(
                {reflected.name, "Attribute arrays are not supported by this vertex layout"});
            continue;
        }
        if (!isSupportedVertexInput(reflected.type)) {
            issues.push_back(
                {reflected.name, "Shader attribute type is not supported by this vertex layout"});
            continue;
        }

        const auto found = byName.find(reflected.name);
        if (found == byName.end()) {
            issues.push_back(
                {reflected.name, "Active shader attribute is missing from the vertex layout"});
            continue;
        }

        const auto info = formatInfo(found->second->format);
        if (info.shaderType != reflected.type) {
            issues.push_back(
                {reflected.name, "Vertex format does not match the reflected shader attribute type"});
        }
    }

    return issues;
}

} // namespace vishwakarma::graphics
