#include <vishwakarma/graphics/ShaderSource.hpp>

#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <utility>

namespace vishwakarma::graphics {

ShaderSource::ShaderSource(ShaderStage stage, std::string source)
    : m_stage(stage), m_source(std::move(source)) {
    if (m_source.find_first_not_of(" \t\n\r") == std::string::npos) {
        throw std::invalid_argument(
            "Shader source must not be empty or whitespace-only");
    }
}

ShaderSource ShaderSource::fromFile(
    ShaderStage stage, const std::filesystem::path& filePath) {
    if (filePath.empty()) {
        throw std::invalid_argument("Shader source file path must not be empty");
    }

    std::ifstream input(filePath, std::ios::in | std::ios::binary);
    if (!input.is_open()) {
        throw std::runtime_error(
            "Failed to open shader source file: " + filePath.string());
    }

    std::string contents{
        std::istreambuf_iterator<char>{input},
        std::istreambuf_iterator<char>{}
    };

    if (input.bad()) {
        throw std::runtime_error(
            "Failed to read shader source file: " + filePath.string());
    }

    try {
        return ShaderSource{stage, std::move(contents)};
    } catch (const std::invalid_argument& error) {
        throw std::invalid_argument(
            "Invalid shader source file '" + filePath.string() +
            "': " + error.what());
    }
}

} // namespace vishwakarma::graphics
