#include <catch2/catch_test_macros.hpp>

#include "GlLoader.hpp"

#include <stdexcept>
#include <string>

namespace {

void (*missingFunction(const char*))() {
    return nullptr;
}

} // namespace

TEST_CASE("OpenGL loader reports every missing required entry point", "[opengl][loader]") {
    std::string message;
    try {
        static_cast<void>(loadGl(missingFunction));
    } catch (const std::runtime_error& error) {
        message = error.what();
    }

    REQUIRE(message.find("glClearColor") != std::string::npos);
    REQUIRE(message.find("glCreateProgram") != std::string::npos);
    REQUIRE(message.find("glUseProgram") != std::string::npos);
    REQUIRE(message.find("glGetActiveUniform") != std::string::npos);
    REQUIRE(message.find("glGetActiveAttrib") != std::string::npos);
    REQUIRE(message.find("glGetAttribLocation") != std::string::npos);
    REQUIRE(message.find("glBufferSubData") != std::string::npos);
    REQUIRE(message.find("glBindBufferBase") != std::string::npos);
    REQUIRE(message.find("glGetUniformBlockIndex") != std::string::npos);
    REQUIRE(message.find("glUniformBlockBinding") != std::string::npos);
    REQUIRE(message.find("glGenTextures") != std::string::npos);
    REQUIRE(message.find("glDeleteTextures") != std::string::npos);
    REQUIRE(message.find("glBindTexture") != std::string::npos);
    REQUIRE(message.find("glActiveTexture") != std::string::npos);
    REQUIRE(message.find("glTexParameteri") != std::string::npos);
    REQUIRE(message.find("glPixelStorei") != std::string::npos);
    REQUIRE(message.find("glTexImage2D") != std::string::npos);
    REQUIRE(message.find("glTexSubImage2D") != std::string::npos);
}

TEST_CASE("OpenGL loader rejects a null resolver", "[opengl][loader]") {
    REQUIRE_THROWS_AS(loadGl(nullptr), std::invalid_argument);
}
