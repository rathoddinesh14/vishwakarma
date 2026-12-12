#include <vishwakarma/graphics/ShaderSource.hpp>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>

using namespace vishwakarma::graphics;

namespace {

class TemporaryShaderFile {
public:
    explicit TemporaryShaderFile(const std::string& name)
        : m_path(std::filesystem::temp_directory_path() / name) {}

    ~TemporaryShaderFile() {
        std::error_code ignored;
        std::filesystem::remove(m_path, ignored);
    }

    const std::filesystem::path& path() const noexcept { return m_path; }

    void write(const std::string& contents) const {
        std::ofstream output(m_path, std::ios::binary | std::ios::trunc);
        REQUIRE(output.is_open());
        output.write(contents.data(), static_cast<std::streamsize>(contents.size()));
        REQUIRE(output.good());
    }

private:
    std::filesystem::path m_path;
};

} // namespace

TEST_CASE("ShaderSource loads source from a file and preserves its contents") {
    TemporaryShaderFile file{"vishwakarma_shader_source_vertex_test.glsl"};
    const std::string contents =
        "#version 450 core\n"
        "void main() { gl_Position = vec4(0.0); }\n";
    file.write(contents);

    const auto shader = ShaderSource::fromFile(ShaderStage::Vertex, file.path());

    REQUIRE(shader.stage() == ShaderStage::Vertex);
    REQUIRE(shader.source() == contents);
}

TEST_CASE("ShaderSource reports the path when a file cannot be opened") {
    const auto missing = std::filesystem::temp_directory_path() /
                         "vishwakarma_file_that_does_not_exist_8f12.glsl";
    std::error_code ignored;
    std::filesystem::remove(missing, ignored);

    REQUIRE_THROWS_WITH(
        ShaderSource::fromFile(ShaderStage::Fragment, missing),
        Catch::Matchers::ContainsSubstring(missing.string()));
}

TEST_CASE("ShaderSource rejects an empty file with its path in the message") {
    TemporaryShaderFile file{"vishwakarma_shader_source_empty_test.glsl"};
    file.write("");

    REQUIRE_THROWS_WITH(
        ShaderSource::fromFile(ShaderStage::Fragment, file.path()),
        Catch::Matchers::ContainsSubstring(file.path().string()));
}

TEST_CASE("ShaderSource rejects whitespace-only files") {
    TemporaryShaderFile file{"vishwakarma_shader_source_whitespace_test.glsl"};
    file.write(" \t\r\n ");

    REQUIRE_THROWS_AS(
        ShaderSource::fromFile(ShaderStage::Geometry, file.path()),
        std::invalid_argument);
}

TEST_CASE("ShaderSource rejects an empty file path") {
    REQUIRE_THROWS_AS(
        ShaderSource::fromFile(ShaderStage::Vertex, std::filesystem::path{}),
        std::invalid_argument);
}
