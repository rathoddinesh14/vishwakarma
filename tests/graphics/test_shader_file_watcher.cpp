#include <vishwakarma/graphics/ShaderFileWatcher.hpp>

#include <catch2/catch_test_macros.hpp>

#include <chrono>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

using namespace vishwakarma::graphics;

namespace {

class TemporaryShaderFile {
public:
    explicit TemporaryShaderFile(const std::string& name)
        : m_path(std::filesystem::temp_directory_path() / name) {
        write("#version 450 core\nvoid main() {}\n");
    }

    ~TemporaryShaderFile() {
        std::error_code ignored;
        std::filesystem::remove(m_path, ignored);
    }

    const std::filesystem::path& path() const noexcept { return m_path; }

    void write(const std::string& contents) const {
        std::ofstream output(m_path, std::ios::binary | std::ios::trunc);
        if (!output) {
            throw std::runtime_error("Could not create temporary shader file");
        }
        output.write(contents.data(),
                     static_cast<std::streamsize>(contents.size()));
        if (!output) {
            throw std::runtime_error("Could not write temporary shader file");
        }
    }

private:
    std::filesystem::path m_path;
};

} // namespace

TEST_CASE("ShaderFileWatcher rejects an empty file list") {
    REQUIRE_THROWS_AS(
        (ShaderFileWatcher(std::vector<ShaderFileWatcher::File>{})),
        std::invalid_argument);
}

TEST_CASE("ShaderFileWatcher rejects negative debounce intervals") {
    TemporaryShaderFile file{"vishwakarma_watcher_negative_debounce.glsl"};
    REQUIRE_THROWS_AS(
        (ShaderFileWatcher{
            {{ShaderStage::Vertex, file.path()}},
            std::chrono::milliseconds{-1}}),
        std::invalid_argument);
}

TEST_CASE("ShaderFileWatcher rejects missing files during construction") {
    const auto missing = std::filesystem::temp_directory_path() /
                         "vishwakarma_watcher_missing_74a9.glsl";
    std::error_code ignored;
    std::filesystem::remove(missing, ignored);

    REQUIRE_THROWS_AS(
        (ShaderFileWatcher{{{ShaderStage::Vertex, missing}}}),
        std::runtime_error);
}

TEST_CASE("ShaderFileWatcher reports changed shader sources after debounce") {
    using namespace std::chrono_literals;

    TemporaryShaderFile vertex{"vishwakarma_watcher_vertex.glsl"};
    TemporaryShaderFile fragment{"vishwakarma_watcher_fragment.glsl"};

    ShaderFileWatcher watcher{
        {
            {ShaderStage::Vertex, vertex.path()},
            {ShaderStage::Fragment, fragment.path()}
        },
        0ms
    };

    REQUIRE_FALSE(watcher.poll().has_value());

    vertex.write("#version 450 core\nvoid main() { gl_Position = vec4(1.0); }\n");
    REQUIRE_FALSE(watcher.poll().has_value());

    // A zero debounce interval makes the next poll eligible immediately.
    const auto changed = watcher.poll();
    REQUIRE(changed.has_value());
    REQUIRE(changed->size() == 2);
    REQUIRE((*changed)[0].stage() == ShaderStage::Vertex);
    REQUIRE((*changed)[1].stage() == ShaderStage::Fragment);
    REQUIRE((*changed)[0].source().find("vec4(1.0)") != std::string::npos);
}

TEST_CASE("ShaderFileWatcher restarts debounce after another file change") {
    using namespace std::chrono_literals;

    TemporaryShaderFile vertex{"vishwakarma_watcher_debounce_reset.glsl"};
    ShaderFileWatcher watcher{
        {{ShaderStage::Vertex, vertex.path()}}, 60ms};

    vertex.write("#version 450 core\nvoid main() { gl_Position = vec4(1.0); }\n");
    REQUIRE_FALSE(watcher.poll().has_value());
    std::this_thread::sleep_for(35ms);

    vertex.write("#version 450 core\nvoid main() { gl_Position = vec4(100.0); }\n");
    REQUIRE_FALSE(watcher.poll().has_value());
    std::this_thread::sleep_for(35ms);
    REQUIRE_FALSE(watcher.poll().has_value());

    std::this_thread::sleep_for(35ms);
    REQUIRE(watcher.poll().has_value());
}

TEST_CASE("ShaderFileWatcher keeps offering changes until acknowledged") {
    using namespace std::chrono_literals;

    TemporaryShaderFile vertex{"vishwakarma_watcher_retry.glsl"};
    ShaderFileWatcher watcher{
        {{ShaderStage::Vertex, vertex.path()}}, 0ms};

    vertex.write("#version 450 core\nvoid main() { gl_Position = vec4(0.5); }\n");
    REQUIRE_FALSE(watcher.poll().has_value());

    REQUIRE(watcher.poll().has_value());
    REQUIRE(watcher.poll().has_value());

    watcher.markReloaded();
    REQUIRE_FALSE(watcher.poll().has_value());
}

TEST_CASE("ShaderFileWatcher detects same-size edits when timestamp changes") {
    using namespace std::chrono_literals;

    TemporaryShaderFile vertex{"vishwakarma_watcher_same_size.glsl"};
    vertex.write("#version 450 core\nvoid main() { int x = 1; }\n");
    ShaderFileWatcher watcher{
        {{ShaderStage::Vertex, vertex.path()}}, 0ms};

    const auto originalSize = std::filesystem::file_size(vertex.path());
    const auto originalTime = std::filesystem::last_write_time(vertex.path());
    vertex.write("#version 450 core\nvoid main() { int x = 2; }\n");
    REQUIRE(std::filesystem::file_size(vertex.path()) == originalSize);

    std::error_code error;
    std::filesystem::last_write_time(
        vertex.path(), originalTime + std::chrono::seconds{2}, error);
    REQUIRE_FALSE(error);

    REQUIRE_FALSE(watcher.poll().has_value());
    REQUIRE(watcher.poll().has_value());
}
