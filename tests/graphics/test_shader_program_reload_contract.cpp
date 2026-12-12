#include <vishwakarma/graphics/IShaderProgram.hpp>

#include <catch2/catch_test_macros.hpp>

#include <array>
#include <string>
#include <vector>

using namespace vishwakarma::graphics;

namespace {

class ReloadContractProbe final : public IShaderProgram {
public:
    void bind() const override {}
    void unbind() const override {}
    void bindUniformBlock(const std::string&, std::uint32_t) const override {}

    void reload(const std::vector<ShaderSource>& sources) override {
        lastStages.clear();
        lastSources.clear();
        for (const auto& source : sources) {
            lastStages.push_back(source.stage());
            lastSources.push_back(source.source());
        }
        ++reloadCount;
    }

    void setUniform(const std::string&, int) const override {}
    void setUniform(const std::string&, float) const override {}
    void setUniform(const std::string&, const std::array<float, 2>&) const override {}
    void setUniform(const std::string&, const std::array<float, 3>&) const override {}
    void setUniform(const std::string&, const std::array<float, 4>&) const override {}
    void setUniformMatrix4(
        const std::string&, const std::array<float, 16>&, bool) const override {}

    int reloadCount = 0;
    std::vector<ShaderStage> lastStages;
    std::vector<std::string> lastSources;
};

} // namespace

TEST_CASE("IShaderProgram exposes reload with an ordered source collection") {
    ReloadContractProbe program;
    const std::vector<ShaderSource> sources{
        ShaderSource{ShaderStage::Vertex, "vertex source v2"},
        ShaderSource{ShaderStage::Fragment, "fragment source v2"}
    };

    program.reload(sources);

    REQUIRE(program.reloadCount == 1);
    REQUIRE(program.lastStages ==
            std::vector<ShaderStage>{ShaderStage::Vertex, ShaderStage::Fragment});
    REQUIRE(program.lastSources ==
            std::vector<std::string>{"vertex source v2", "fragment source v2"});
}

TEST_CASE("IShaderProgram reload can be invoked repeatedly") {
    ReloadContractProbe program;

    program.reload({
        ShaderSource{ShaderStage::Vertex, "vertex one"},
        ShaderSource{ShaderStage::Fragment, "fragment one"}
    });
    program.reload({
        ShaderSource{ShaderStage::Vertex, "vertex two"},
        ShaderSource{ShaderStage::Fragment, "fragment two"}
    });

    REQUIRE(program.reloadCount == 2);
    REQUIRE(program.lastSources[0] == "vertex two");
    REQUIRE(program.lastSources[1] == "fragment two");
}
