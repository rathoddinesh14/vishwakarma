#include <vishwakarma/graphics/ShaderValidation.hpp>

#include <array>
#include <cstddef>
#include <string>
#include <utility>

namespace vishwakarma::graphics {
namespace {

void addIssue(std::vector<ShaderValidationIssue>& issues,
              ShaderValidationCode code, std::string message) {
    issues.push_back(
        {ShaderValidationSeverity::Error, code, std::move(message)});
}

} // namespace

std::vector<ShaderValidationIssue> validateShaderSources(
    const std::vector<ShaderSource>& sources) {
    std::vector<ShaderValidationIssue> issues;
    if (sources.empty()) {
        addIssue(issues, ShaderValidationCode::EmptyPipeline,
                 "A graphics shader pipeline requires shader sources");
        return issues;
    }

    std::array<unsigned int, 5> counts{};
    for (const auto& source : sources) {
        const auto index = static_cast<std::size_t>(source.stage());
        if (index >= counts.size()) {
            addIssue(issues, ShaderValidationCode::InvalidStage,
                     "Shader pipeline contains an invalid shader stage");
            continue;
        }
        ++counts[index];
    }

    for (std::size_t i = 0; i < counts.size(); ++i) {
        if (counts[i] > 1) {
            addIssue(issues, ShaderValidationCode::DuplicateStage,
                     "Shader pipeline contains duplicate " +
                         std::string(toString(static_cast<ShaderStage>(i))) +
                         " shader stages");
        }
    }

    if (counts[static_cast<std::size_t>(ShaderStage::Vertex)] == 0) {
        addIssue(issues, ShaderValidationCode::MissingVertexStage,
                 "A graphics shader pipeline requires a vertex shader");
    }
    if (counts[static_cast<std::size_t>(ShaderStage::Fragment)] == 0) {
        addIssue(issues, ShaderValidationCode::MissingFragmentStage,
                 "A graphics shader pipeline requires a fragment shader");
    }

    const bool hasTessControl =
        counts[static_cast<std::size_t>(ShaderStage::TessellationControl)] != 0;
    const bool hasTessEvaluation =
        counts[static_cast<std::size_t>(ShaderStage::TessellationEvaluation)] != 0;
    if (hasTessControl != hasTessEvaluation) {
        addIssue(issues, ShaderValidationCode::IncompleteTessellationPair,
                 "Tessellation control and evaluation shaders must be supplied together");
    }

    return issues;
}

bool isShaderSourceSetValid(const std::vector<ShaderSource>& sources) {
    return validateShaderSources(sources).empty();
}

} // namespace vishwakarma::graphics
