#pragma once

#include "IncludesGl.h"
#include "GLTypeDefs.h"
#include "Color.h"
#include "Utils/Vector2.h"

#include <string>
#include <fstream>
#include <sstream>
#include <numeric>
#include <unordered_map>
#include <type_traits>
#include <variant>
#include <filesystem>

#define GLM_ENABLE_EXPERIMENTAL
#include <glm/mat4x4.hpp>
#include <glm/vec2.hpp>
#include <glm/vec3.hpp>
#include <glm/vec4.hpp>

class ShaderHolder;

//! \struct TextureGlData
//! \brief combines slot in Sprite + GL handle
struct TextureGlData
{
    int slot = 0;
    GLuint handle = 0;
    bool needs_update = true;
};

//! Types used in GLSL for uniforms
using UniformType = std::variant<float,
                                 bool,
                                 int,
                                 uint32_t,
                                 glm::vec4,
                                 glm::vec3,
                                 glm::vec2,
                                 glm::mat4,
                                 Color,
                                 utils::Vector2i,
                                 utils::Vector2f,
                                 utils::Vector2u
                                 >;

//! \struct VariablesData
//! \brief contains mappings from uniform names of uniforms and textures in corresponding shader
struct VariablesData
{
    struct UniformValue
    {
        GLint location;
        UniformType value;
        bool needs_update = true;
    };
    std::unordered_map<std::string, UniformValue> uniforms;
    std::unordered_map<std::string, TextureGlData> textures;

    std::string setTexture(int slot, GLuint handle);
};

//! \class Shader
//! \brief combines vertex + framgnet shader and holds uniform info of the fragment shader
//!  the shaders are load via specified paths
class Shader
{

public:
    Shader() = default;
    Shader(const std::string &vertex_shader_code, const std::string &frament_shader_code);
    Shader(const std::filesystem::path &vertex_path, const std::filesystem::path &fragment_path);
    Shader(const std::string &vertex_shader_code, const std::filesystem::path &fragment_path);
    Shader(const std::filesystem::path &vertex_path, const std::filesystem::path &fragment_path, const std::string &shader_name);

    ~Shader();
    Shader(const Shader &other) = default;
    Shader(Shader &&other) = default;
    Shader &operator=(const Shader &other) = default;
    Shader &operator=(Shader &&other) = default;

    VariablesData &getVariables();
    GLuint getId() const;
    void recompile();
    bool loadFromCode(const std::string &vertex_code, const std::string &fragment_code);

    const std::string &getFragmentPath();
    const std::string &getVertexPath();

    // use/activate the shader
    void use();

    const std::string &getName() const;
    bool wasSuccessfullyBuilt() const;

    void setTexture(TextureArray handles);
    void setTexture(const std::string &uniform_tex_key, int slot, GLuint tex_handle);
    void setUniform(const std::string &uniform_name, UniformType uniform_value);

    void setReloadOnChange(bool new_flag_value);
    bool getReloadOnChange() const;

    friend ShaderHolder;

private:
    void updateUniforms();

    void retrieveCode(const char *code_path, std::string &code);

private:
    unsigned int m_id = 0; //!< OpenGL id of the program
    std::string m_vertex_path;
    std::string m_fragment_path;
    std::string m_shader_name = "default_name";       //!< shader_id
    std::filesystem::file_time_type m_last_writetime; //!< last time of change of the fragment shader file.

    bool m_reload_on_file_change = false; //!< reloads the shader when it is changed in filesystem (this is useful for playing with shaders, but slow because of filesystem calls)
    bool m_successfully_built = false;    //!< is set to true if built process runs successfully, when false the shader is not used

    VariablesData m_variables; //!< contains data about uniforms and textures in the fragment shader.

    std::vector<std::pair<GLint, UniformType>> m_uniforms_to_update;

public:
    inline static float m_time;
};

std::vector<std::string> inline separateLine(std::string line, char delimiter = ' ');

class Shader2
{

public:
    Shader2(const std::string &source_code,
            ShaderType type);
    Shader2(const std::filesystem::path &code_path,
            ShaderType type);
    ~Shader2();

    Shader2(const Shader2 &other) = delete;
    Shader2 &operator=(const Shader2 &other) = delete;
    Shader2(Shader2 &&other);
    Shader2 &operator=(Shader2 &&other);

    GLuint getId() const;

    bool isCompiled() const;
    bool compile(const std::string &source_code);

private:
    bool m_compiled = false;
    ShaderType m_type;
    GLuint m_id = 0;
};

class ShaderProgram
{
public:
    ShaderProgram();
    ~ShaderProgram();

    ShaderProgram(const ShaderProgram &other) = delete;
    ShaderProgram &operator=(const ShaderProgram &other) = delete;
    ShaderProgram(ShaderProgram &&other);
    ShaderProgram &operator=(ShaderProgram &&other);

    void pushShader(const std::filesystem::path &shader_code_path,
                    ShaderType type,
                    const std::vector<std::filesystem::path> &include_dirs = {});
    void pushShaderCode(const std::string &shader_code,
                        ShaderType type);
    void linkShaders();

    void use();
    
    GLuint getId()const;

    bool isValid() const;

    void setUniform(const std::string &uniform_name, UniformType value);
    VariablesData &getUniforms();

private:
    void updateUniforms();

public:
    std::string name;

private:
    bool m_valid = true;
    bool m_linked = false;
    VariablesData m_uniforms;
    GLuint m_id = 0;
};

using ShaderCodeString = std::string;
using ShaderCodeLiteral = const char *;
using ShaderCodeRepresentation = std::variant<ShaderCodeString, ShaderCodeLiteral, std::filesystem::path>;
struct ShaderRepresentation
{
    ShaderType type;
    ShaderCodeRepresentation code;
};

class ShaderProgramHolder
{
    struct ShaderInfo
    {
        ShaderType type;
        ShaderCodeRepresentation representation;
        std::filesystem::file_time_type last_write_time;
    };
    struct ShaderProgramData
    {
        std::string id;
        std::vector<ShaderInfo> shaders_info;
    };

public:
    ShaderProgramHolder() = default;
    explicit ShaderProgramHolder(std::vector<std::filesystem::path> include_dirs);

    void insertShader(const std::string &id,
                      std::vector<ShaderRepresentation> pipeline);
    bool eraseShader(const std::string &id);
    void refresh();

    template <
        class EnumType,
        class = typename std::enable_if_t<std::is_enum_v<EnumType>>>
    ShaderProgram &getShader(EnumType id)
    {
        return getShader(static_cast<std::size_t>(id));
    }
    ShaderProgram &getShader(const std::string &id);
    ShaderProgram &getShader(std::size_t index);

    
    void addIncludeDir(std::filesystem::path dir);
private:
    bool reloadShader(ShaderProgram &old_program, ShaderProgramData &data);

private:
    std::vector<ShaderProgramData> m_shader_data;
    std::vector<ShaderProgram> m_shaders;

    std::vector<std::filesystem::path> m_include_dirs;
};