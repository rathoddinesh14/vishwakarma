#include <vishwakarma/graphics/ShaderFileWatcher.hpp>

#include <stdexcept>
#include <string>
#include <utility>

namespace vishwakarma::graphics {

ShaderFileWatcher::ShaderFileWatcher(
    std::vector<File> files, Duration debounce)
    : m_files(std::move(files)), m_debounce(debounce) {
    if (m_files.empty()) {
        throw std::invalid_argument(
            "ShaderFileWatcher requires at least one shader file");
    }
    if (m_debounce.count() < 0) {
        throw std::invalid_argument(
            "ShaderFileWatcher debounce interval must not be negative");
    }

    for (const auto& file : m_files) {
        if (file.path.empty()) {
            throw std::invalid_argument(
                "ShaderFileWatcher file paths must not be empty");
        }
    }

    m_acknowledged = takeSnapshot();
}

std::vector<ShaderFileWatcher::Snapshot>
ShaderFileWatcher::takeSnapshot() const {
    std::vector<Snapshot> result;
    result.reserve(m_files.size());

    for (const auto& file : m_files) {
        std::error_code error;
        const auto writeTime =
            std::filesystem::last_write_time(file.path, error);
        if (error) {
            throw std::runtime_error(
                "Cannot inspect shader file '" + file.path.string() +
                "': " + error.message());
        }

        const auto size = std::filesystem::file_size(file.path, error);
        if (error) {
            throw std::runtime_error(
                "Cannot get size of shader file '" + file.path.string() +
                "': " + error.message());
        }

        result.push_back(Snapshot{writeTime, size});
    }
    return result;
}

bool ShaderFileWatcher::hasChanged(
    const std::vector<Snapshot>& current) const {
    if (current.size() != m_acknowledged.size()) {
        return true;
    }

    for (std::size_t index = 0; index < current.size(); ++index) {
        if (current[index].writeTime != m_acknowledged[index].writeTime ||
            current[index].size != m_acknowledged[index].size) {
            return true;
        }
    }
    return false;
}

std::optional<ShaderFileWatcher::Sources> ShaderFileWatcher::poll() {
    const auto current = takeSnapshot();
    if (!hasChanged(current)) {
        m_changeObservedAt.reset();
        m_lastObserved.reset();
        return std::nullopt;
    }

    const auto now = std::chrono::steady_clock::now();
    if (!m_lastObserved || current != *m_lastObserved) {
        m_changeObservedAt = now;
        m_lastObserved = current;
        return std::nullopt;
    }

    if (now - *m_changeObservedAt < m_debounce) {
        return std::nullopt;
    }

    Sources sources;
    sources.reserve(m_files.size());
    for (const auto& file : m_files) {
        sources.push_back(ShaderSource::fromFile(file.stage, file.path));
    }
    return sources;
}

void ShaderFileWatcher::markReloaded() {
    m_acknowledged = takeSnapshot();
    m_changeObservedAt.reset();
    m_lastObserved.reset();
}

} // namespace vishwakarma::graphics
