#pragma once

#include <vishwakarma/graphics/IDevice.hpp>

#include <cstddef>
#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace vishwakarma::graphics {

/**
 * @brief Named cache and lifecycle manager for shader programs.
 *
 * The library owns one shared reference to each cached program. Callers may
 * retain shared references after erase() or clear(); the GPU resource is
 * released when the final shared reference is destroyed.
 *
 * This class is intentionally thread-confined. All methods that create,
 * reload, or destroy OpenGL-backed programs must be called on the owning
 * graphics-context thread. The referenced IDevice must outlive the library.
 */
class ShaderProgramLibrary final {
public:
    explicit ShaderProgramLibrary(IDevice& device) noexcept;

    ShaderProgramLibrary(const ShaderProgramLibrary&) = delete;
    ShaderProgramLibrary& operator=(const ShaderProgramLibrary&) = delete;
    ShaderProgramLibrary(ShaderProgramLibrary&&) = delete;
    ShaderProgramLibrary& operator=(ShaderProgramLibrary&&) = delete;

    /**
     * @brief Returns an existing named program or creates and caches it.
     *
     * If key already exists, the cached program is returned and sources are
     * ignored. Use reload() to explicitly replace its shader sources.
     * Empty or whitespace-only keys are rejected.
     */
    [[nodiscard]] std::shared_ptr<IShaderProgram> getOrCreate(
        std::string key, const std::vector<ShaderSource>& sources);

    /// Returns a shared reference, or nullptr when key is not cached.
    [[nodiscard]] std::shared_ptr<IShaderProgram> find(
        std::string_view key) const;

    /// Reloads a cached program. Throws std::out_of_range for an unknown key.
    void reload(std::string_view key, const std::vector<ShaderSource>& sources);

    /**
     * @brief Removes the library's reference to a cached program.
     * @return true if an entry was removed.
     */
    bool erase(std::string_view key);

    /// Removes all cache entries; external shared references remain valid.
    void clear() noexcept;

    [[nodiscard]] bool contains(std::string_view key) const;
    [[nodiscard]] std::size_t size() const noexcept;
    [[nodiscard]] bool empty() const noexcept;

private:
    static void validateKey(std::string_view key);

    IDevice& m_device;
    std::unordered_map<std::string, std::shared_ptr<IShaderProgram>> m_programs;
};

} // namespace vishwakarma::graphics
