#include <vishwakarma/graphics/ShaderProgramLibrary.hpp>

#include <algorithm>
#include <cctype>
#include <stdexcept>
#include <utility>

namespace vishwakarma::graphics {

ShaderProgramLibrary::ShaderProgramLibrary(IDevice& device) noexcept
    : m_device(device) {}

void ShaderProgramLibrary::validateKey(std::string_view key) {
    const auto hasNonWhitespace = std::any_of(
        key.begin(), key.end(),
        [](unsigned char ch) { return std::isspace(ch) == 0; });
    if (!hasNonWhitespace) {
        throw std::invalid_argument(
            "Shader program library key must not be empty or whitespace-only");
    }
}

std::shared_ptr<IShaderProgram> ShaderProgramLibrary::getOrCreate(
    std::string key, const std::vector<ShaderSource>& sources) {
    validateKey(key);

    if (const auto found = m_programs.find(key); found != m_programs.end()) {
        return found->second;
    }

    auto uniqueProgram = m_device.createShaderProgram(sources);
    if (!uniqueProgram) {
        throw std::runtime_error(
            "Graphics device returned a null shader program for key: " + key);
    }

    std::shared_ptr<IShaderProgram> program(std::move(uniqueProgram));
    const auto [insertedAt, inserted] =
        m_programs.emplace(std::move(key), program);
    if (!inserted) {
        return insertedAt->second;
    }
    return program;
}

std::shared_ptr<IShaderProgram> ShaderProgramLibrary::find(
    std::string_view key) const {
    const auto found = m_programs.find(std::string(key));
    return found == m_programs.end() ? nullptr : found->second;
}

void ShaderProgramLibrary::reload(
    std::string_view key, const std::vector<ShaderSource>& sources) {
    const auto found = m_programs.find(std::string(key));
    if (found == m_programs.end()) {
        throw std::out_of_range(
            "Shader program library has no entry named: " + std::string(key));
    }
    found->second->reload(sources);
}

bool ShaderProgramLibrary::erase(std::string_view key) {
    const auto found = m_programs.find(std::string(key));
    if (found == m_programs.end()) {
        return false;
    }
    m_programs.erase(found);
    return true;
}

void ShaderProgramLibrary::clear() noexcept {
    m_programs.clear();
}

bool ShaderProgramLibrary::contains(std::string_view key) const {
    return m_programs.find(std::string(key)) != m_programs.end();
}

std::size_t ShaderProgramLibrary::size() const noexcept {
    return m_programs.size();
}

bool ShaderProgramLibrary::empty() const noexcept {
    return m_programs.empty();
}

} // namespace vishwakarma::graphics
