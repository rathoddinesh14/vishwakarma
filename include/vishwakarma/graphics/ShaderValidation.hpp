#pragma once

#include <vishwakarma/graphics/ShaderSource.hpp>

#include <string>
#include <vector>

namespace vishwakarma::graphics {

enum class ShaderValidationSeverity {
    Error,
    Warning
};

enum class ShaderValidationCode {
    EmptyPipeline,
    InvalidStage,
    DuplicateStage,
    MissingVertexStage,
    MissingFragmentStage,
    IncompleteTessellationPair
};

struct ShaderValidationIssue {
    ShaderValidationSeverity severity = ShaderValidationSeverity::Error;
    ShaderValidationCode code = ShaderValidationCode::EmptyPipeline;
    std::string message;
};

/// Performs backend-independent validation of a graphics shader-stage set.
/// Returns every detected issue; an empty vector means the stage composition
/// is valid. This does not parse GLSL or replace driver compilation/linking.
[[nodiscard]] std::vector<ShaderValidationIssue> validateShaderSources(
    const std::vector<ShaderSource>& sources);

/// Returns true when validation contains no errors.
[[nodiscard]] bool isShaderSourceSetValid(
    const std::vector<ShaderSource>& sources);

} // namespace vishwakarma::graphics
