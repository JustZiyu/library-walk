#pragma once
#include <glad/gl.h>
#include <stdexcept>
#include <string>

// The original renderer drew inspiration from Angel::InitShader.
// Both embedded and file-based shaders now use the same build and cleanup path.
namespace ShaderProgram {
struct Stage {
    const char* label;
    const char* source;
};

inline void check(GLuint object, bool linking, const std::string& label) {
    auto query = linking ? glGetProgramiv : glGetShaderiv;
    auto log = linking ? glGetProgramInfoLog : glGetShaderInfoLog;
    GLint success = 0;
    query(object, linking ? GL_LINK_STATUS : GL_COMPILE_STATUS, &success);
    if (success) return;

    GLint length = 0;
    query(object, GL_INFO_LOG_LENGTH, &length);
    std::string details(length > 0 ? length : 1, '\0');
    log(object, static_cast<GLsizei>(details.size()), nullptr, details.data());
    throw std::runtime_error(label + "\n" + details);
}

inline GLuint build(Stage vertex, Stage fragment) {
    const GLuint result = glCreateProgram();
    if (!result) throw std::runtime_error("Cannot allocate a shader program.");

    auto attach = [result](GLenum type, Stage stage) {
        const GLuint shader = glCreateShader(type);
        if (!shader) throw std::runtime_error("Cannot allocate a shader.");
        glAttachShader(result, shader);
        // The program owns the stage from here, including on an exception.
        glDeleteShader(shader);
        glShaderSource(shader, 1, &stage.source, nullptr);
        glCompileShader(shader);
        check(shader, false, stage.label);
    };
    try {
        attach(GL_VERTEX_SHADER, vertex);
        attach(GL_FRAGMENT_SHADER, fragment);
        glLinkProgram(result);
        check(result, true, std::string(vertex.label) + " + " + fragment.label);
        return result;
    } catch (...) {
        glDeleteProgram(result);
        throw;
    }
}
}
