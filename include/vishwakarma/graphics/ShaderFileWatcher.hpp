#pragma once

#include <vishwakarma/graphics/ShaderSource.hpp>

#include <chrono>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <vector>

namespace vishwakarma::graphics {

/**
 * Application-polled watcher for a set of shader source files.
 *
 * This class creates no threads and performs no OpenGL calls. Call poll()
 * from the application's normal update/render thread. When it returns new
 * sources, pass them to IShaderProgram::reload(). Call markReloaded() only
 * after reload succeeds; otherwise poll() will continue offering the update.
 *
 * A file is considered changed when its last-write timestamp or file size
 * differs from the last acknowledged snapshot. Debouncing waits for the
 * configured quiet interval before reading and returning the new contents.
 */
class ShaderFileWatcher final {
public:
    struct File {
        ShaderStage stage;
        std::filesystem::path path;
    };

    using Duration = std::chrono::milliseconds;
    using Sources = std::vector<ShaderSource>;

    explicit ShaderFileWatcher(
        std::vector<File> files,
        Duration debounce = Duration{150});

    /**
     * Returns updated sources after a change has remained quiet for the
     * debounce interval. Returns nullopt when there is no stable change.
     *
     * Does not acknowledge the change. Call markReloaded() after the
     * associated IShaderProgram::reload() succeeds.
     */
    [[nodiscard]] std::optional<Sources> poll();

    /// Records the current file metadata as the successfully loaded baseline.
    void markReloaded();

    [[nodiscard]] Duration debounceInterval() const noexcept {
        return m_debounce;
    }

private:
    struct Snapshot {
        std::filesystem::file_time_type writeTime;
        std::uintmax_t size;

        bool operator==(const Snapshot&) const = default;
    };

    [[nodiscard]] std::vector<Snapshot> takeSnapshot() const;
    [[nodiscard]] bool hasChanged(const std::vector<Snapshot>& current) const;

    std::vector<File> m_files;
    std::vector<Snapshot> m_acknowledged;
    Duration m_debounce;
    std::optional<std::chrono::steady_clock::time_point> m_changeObservedAt;
    std::optional<std::vector<Snapshot>> m_lastObserved;
};

} // namespace vishwakarma::graphics
