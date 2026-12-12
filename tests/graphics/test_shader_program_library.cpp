#include <vishwakarma/graphics/ShaderProgramLibrary.hpp>

#include <catch2/catch_test_macros.hpp>

#include <array>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

using namespace vishwakarma::graphics;

namespace {

class MockShaderProgram final : public IShaderProgram {
public:
    void bind() const override {}
    void unbind() const override {}
    void reload(const std::vector<ShaderSource>&) override {
        if (failReload) throw std::runtime_error("mock reload failure");
        ++reloadCount;
    }
    void bindUniformBlock(const std::string&, std::uint32_t) const override {}
    void setUniform(const std::string&, int) const override {}
    void setUniform(const std::string&, float) const override {}
    void setUniform(const std::string&, const std::array<float, 2>&) const override {}
    void setUniform(const std::string&, const std::array<float, 3>&) const override {}
    void setUniform(const std::string&, const std::array<float, 4>&) const override {}
    void setUniformMatrix4(const std::string&, const std::array<float, 16>&,
                           bool) const override {}

    bool failReload = false;
    int reloadCount = 0;
};

class MockDevice final : public IDevice {
public:
    Backend backend() const noexcept override { return Backend::OpenGL; }
    void resize(int, int) override {}
    void beginFrame(const Color&) override {}
    void setViewProjectionMatrix(const aryabhatta::math::Mat4&) override {}
    void setDepthState(const DepthState&) override {}

    std::unique_ptr<IShaderProgram> createShaderProgram(
        const std::vector<ShaderSource>&) override {
        ++createCount;
        if (returnNull) return nullptr;
        auto program = std::make_unique<MockShaderProgram>();
        lastCreated = program.get();
        return program;
    }

    std::unique_ptr<IUniformBuffer> createUniformBuffer(
        std::size_t, UniformBufferUsage, const void*) override {
        return nullptr;
    }
    std::unique_ptr<ITexture2D> createTexture2D(
        int, int, const std::uint8_t*, TextureFilter, TextureFilter,
        TextureWrap, TextureWrap) override {
        return nullptr;
    }

    void drawPoints(const float*, std::size_t) override {}
    void drawPoints(const float*, std::size_t, const IShaderProgram&) override {}
    void drawLines(const float*, std::size_t) override {}
    void drawLines(const float*, std::size_t, const IShaderProgram&) override {}
    void drawTriangles(const float*, std::size_t) override {}
    void drawTriangles(const float*, std::size_t, const IShaderProgram&) override {}
    void endFrame() override {}
    std::string_view name() const noexcept override { return "Mock"; }

    int createCount = 0;
    bool returnNull = false;
    MockShaderProgram* lastCreated = nullptr;
};

std::vector<ShaderSource> sources() {
    return {
        ShaderSource{ShaderStage::Vertex, "#version 450\nvoid main(){}"},
        ShaderSource{
            ShaderStage::Fragment,
            "#version 450\nout vec4 c; void main(){c=vec4(1);}"}
    };
}

} // namespace

TEST_CASE("ShaderProgramLibrary creates once and returns the cached shared program") {
    MockDevice device;
    ShaderProgramLibrary library(device);

    const auto first = library.getOrCreate("basic", sources());
    const auto second = library.getOrCreate("basic", sources());

    REQUIRE(first);
    REQUIRE(first == second);
    REQUIRE(device.createCount == 1);
    REQUIRE(library.size() == 1);
    REQUIRE(library.contains("basic"));
    REQUIRE(library.find("basic") == first);
}

TEST_CASE("ShaderProgramLibrary validates keys and handles missing entries") {
    MockDevice device;
    ShaderProgramLibrary library(device);

    REQUIRE_THROWS_AS(library.getOrCreate("", sources()), std::invalid_argument);
    REQUIRE_THROWS_AS(library.getOrCreate("   ", sources()), std::invalid_argument);
    REQUIRE_FALSE(library.find("missing"));
    REQUIRE_FALSE(library.contains("missing"));
    REQUIRE_THROWS_AS(library.reload("missing", sources()), std::out_of_range);
    REQUIRE_FALSE(library.erase("missing"));
    REQUIRE(device.createCount == 0);
}

TEST_CASE("ShaderProgramLibrary delegates reload and preserves cache on failure") {
    MockDevice device;
    ShaderProgramLibrary library(device);
    const auto program = library.getOrCreate("surface", sources());
    auto* mock = dynamic_cast<MockShaderProgram*>(program.get());
    REQUIRE(mock != nullptr);

    library.reload("surface", sources());
    REQUIRE(mock->reloadCount == 1);
    REQUIRE(library.find("surface") == program);

    mock->failReload = true;
    REQUIRE_THROWS_AS(library.reload("surface", sources()), std::runtime_error);
    REQUIRE(library.find("surface") == program);
    REQUIRE(library.size() == 1);
}

TEST_CASE("ShaderProgramLibrary erase and clear release only the library reference") {
    MockDevice device;
    ShaderProgramLibrary library(device);
    auto retained = library.getOrCreate("retained", sources());

    REQUIRE(library.erase("retained"));
    REQUIRE(library.empty());
    REQUIRE(retained);

    const auto another = library.getOrCreate("another", sources());
    library.clear();
    REQUIRE(library.size() == 0);
    REQUIRE(another);
    REQUIRE_FALSE(library.erase("another"));
}

TEST_CASE("ShaderProgramLibrary rejects a device that returns a null program") {
    MockDevice device;
    device.returnNull = true;
    ShaderProgramLibrary library(device);

    REQUIRE_THROWS_AS(
        library.getOrCreate("broken", sources()), std::runtime_error);
    REQUIRE(library.empty());
}
