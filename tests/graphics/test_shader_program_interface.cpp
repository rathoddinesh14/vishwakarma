#include <vishwakarma/graphics/IShaderProgram.hpp>

#include <catch2/catch_test_macros.hpp>

#include <array>
#include <string>
#include <type_traits>

using namespace vishwakarma::graphics;

namespace {

class MockShaderProgram final : public IShaderProgram {
public:
    void bind() const override { bound = true; }
    void unbind() const override { bound = false; }
    void reload(const std::vector<ShaderSource>&) override {}
    void bindUniformBlock(const std::string&, std::uint32_t) const override {}

    void setUniform(const std::string&, int) const override { ++updates; }
    void setUniform(const std::string&, float) const override { ++updates; }
    void setUniform(const std::string&, const std::array<float, 2>&) const override {
        ++updates;
    }
    void setUniform(const std::string&, const std::array<float, 3>&) const override {
        ++updates;
    }
    void setUniform(const std::string&, const std::array<float, 4>&) const override {
        ++updates;
    }
    void setUniformMatrix4(const std::string&, const std::array<float, 16>&,
                           bool) const override {
        ++updates;
    }

    mutable bool bound = false;
    mutable int updates = 0;
};

} // namespace

TEST_CASE("IShaderProgram is backend-independent and exposes typed uniform setters") {
    static_assert(std::has_virtual_destructor_v<IShaderProgram>);
    static_assert(!std::is_copy_constructible_v<IShaderProgram>);
    static_assert(!std::is_move_constructible_v<IShaderProgram>);

    MockShaderProgram program;
    REQUIRE(program.diagnostics().linkLog.empty());
    REQUIRE(program.diagnostics().uniforms.empty());
    REQUIRE(program.diagnostics().attributes.empty());
    program.bind();
    REQUIRE(program.bound);

    program.setUniform("uMode", 2);
    program.setUniform("uOpacity", 0.5F);
    program.setUniform("uOffset", std::array<float, 2>{0.1F, 0.2F});
    program.setUniform("uDirection", std::array<float, 3>{1.F, 0.F, 0.F});
    program.setUniform("uColor", std::array<float, 4>{1.F, 0.F, 0.F, 1.F});
    program.setUniformMatrix4("uTransform", std::array<float, 16>{}, false);

    REQUIRE(program.updates == 6);
    program.unbind();
    REQUIRE_FALSE(program.bound);
}
