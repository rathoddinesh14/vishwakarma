#pragma once

#include <vishwakarma/graphics/ShaderStage.hpp>

#include <filesystem>
#include <string>

namespace vishwakarma::graphics {

/// Owns source text and its programmable graphics-pipeline stage.
///
/// This backend-independent value type does not compile or retain a GPU
/// object. Use fromFile() to load source text from a UTF-8/ASCII GLSL file.
class ShaderSource {
public:
    ShaderSource(ShaderStage stage, std::string source);

    /// Loads a shader source file. Throws std::runtime_error when the file
    /// cannot be opened or read, and std::invalid_argument for empty content.
    [[nodiscard]] static ShaderSource fromFile(
        ShaderStage stage, const std::filesystem::path& filePath);

    [[nodiscard]] ShaderStage stage() const noexcept { return m_stage; }
    [[nodiscard]] const std::string& source() const noexcept { return m_source; }

private:
    ShaderStage m_stage;
    std::string m_source;
};

} // namespace vishwakarma::graphics
