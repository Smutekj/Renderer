#include "Shader.h"

#include <utility>

#include <SDL2/SDL.h>
#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtc/matrix_transform.hpp>

#include "ShaderLoader.h"
#include "Utils/Logging.h"
#include "Errors.h"

static bool replace(std::string &str, const std::string &from, const std::string &to);
static std::string trim(const std::string &input);
static UniformType extractValue(const std::string &type_string, const std::string &initial_value);
static std::vector<std::string> splitToLines(const std::string &text);

//! \param location location in the shader (returned by glGetUniformLocation)
//! \param value    value of the uniform (the gl call is determined by the value type)
template <class ValueType>
void updateUniform(GLint location, const ValueType &value)
{
    if constexpr (std::is_same_v<ValueType, float>)
    {
        glUniform1f(location, value);
    }
    else if constexpr (std::is_same_v<ValueType, bool>)
    {
        glUniform1i(location, value);
    }
    else if constexpr (std::is_same_v<ValueType, int>)
    {
        glUniform1i(location, value);
    }
    else if constexpr (std::is_same_v<ValueType, uint32_t>)
    {
        glUniform1ui(location, value);
    }
    else if constexpr (std::is_same_v<ValueType, glm::vec2>)
    {
        glUniform2f(location, value.x, value.y);
    }
    else if constexpr (std::is_same_v<ValueType, glm::vec3>)
    {
        glUniform3f(location, value.x, value.y, value.z);
    }
    else if constexpr (std::is_same_v<ValueType, glm::vec4>)
    {
        glUniform4f(location, value.x, value.y, value.z, value.w);
    }
    else if constexpr (std::is_same_v<ValueType, Color>)
    {
        glUniform4f(location, value.r, value.g, value.b, value.a);
    }
    else if constexpr (std::is_same_v<ValueType, glm::mat2>)
    {
        glUniformMatrix2fv(location, 1, GL_FALSE, &value[0][0]);
    }
    else if constexpr (std::is_same_v<ValueType, glm::mat3>)
    {
        glUniformMatrix3fv(location, 1, GL_FALSE, &value[0][0]);
    }
    else if constexpr (std::is_same_v<ValueType, glm::mat4>)
    {
        glUniformMatrix4fv(location, 1, GL_FALSE, &value[0][0]);
    }
    else if constexpr (std::is_same_v<ValueType, utils::Vector2i>)
    {
        glUniform2i(location, value.x, value.y);
    }
    else if constexpr (std::is_same_v<ValueType, utils::Vector2u>)
    {
        glUniform2ui(location, value.x, value.y);
    }
    else if constexpr (std::is_same_v<ValueType, utils::Vector2f>)
    {
        glUniform2f(location, value.x, value.y);
    }
    else
    {
    }
}
//! \param name     name of the uniform
//! \param value    value of the uniform (the gl call is determined by the value type)
template <class ValueType>
void updateUniform(GLuint m_id, const std::string &name, const ValueType &value)
{
    GLint location = glGetUniformLocation(m_id, name.c_str());
    if (location != -1)
    {
        updateUniform(location, value);
    }
}

static std::string loadFileToString(const std::string &path)
{
    SDL_RWops *rw = SDL_RWFromFile(path.c_str(), "rb");
    if (!rw)
    {
        SDL_Log("Failed to open %s: %s", path.c_str(), SDL_GetError());
        return {};
    }

    Sint64 size = SDL_RWsize(rw);
    std::string buffer(size, '\0');
    SDL_RWread(rw, buffer.data(), 1, size);
    SDL_RWclose(rw);

    return buffer;
}

static std::istringstream loadFileToStream(const std::string &path)
{
    return std::istringstream{loadFileToString(path)};
}

//! \brief read a shader file in \p filename and extracts all uniforms (that are not textures!)
//! \brief the uniform names-values pairs are stored in \p shader_data
//! \param shader_data
//! \param filename
static void extractUniformNamesFromCode(VariablesData &shader_data, const std::string &code)
{
    auto lines = splitToLines(code);
    for (auto &line : lines)
    {
        auto split_line = separateLine(line, ' ');
        if (split_line.size() < 3)
        {
            continue;
        } //! try only lines that have some words on them
        if (split_line[0] == "uniform")
        {
            if (split_line[1] == "sampler2D" || split_line[1] == "sampler2DShadow") //! skip textures, we do them separately
            {
                continue;
            }
            auto initial_value = separateLine(line, '=');
            std::string initial_value_string = "";
            //! if there is no '=' then there is no initial value
            initial_value_string = initial_value.size() > 1 ? initial_value[1] : "";

            std::string uniform_name = split_line[2];
            const auto &type_string = split_line[1];
            auto value = extractValue(type_string, initial_value_string);
            //! remove ; at the end
            if (uniform_name.back() == ';')
            {
                uniform_name.pop_back();
            }
            shader_data.uniforms[uniform_name] = {-1, value, true};
        }
    }
}

//! \brief removes initial values of uniforms from shader code
//!         This is necessary because
//! \param code       string containing old shader code
//! \returns new string with reduced code
static std::string removeInitialValues(const std::string &code)
{
    auto lines = splitToLines(code);
    std::string new_code;
    for (auto &line : lines)
    {
        auto equal_sign_pos = line.find("=");
        auto uniform_pos = line.find("uniform");
        bool layout_not_found = line.find("layout") == std::string::npos;
        bool uniform_found = uniform_pos != std::string::npos;

        //! remove intial values (beware, uniform can also be part of UBO block!!!)
        if (layout_not_found && uniform_found && equal_sign_pos > uniform_pos)
        {
            line = line.substr(0, line.find("=")) += ";";
        }
        new_code += line + "\n";
    }
    return new_code;
}

//! \brief read a shader file in \p filename and extracts all uniforms (that are not textures!)
//! \brief the uniform names-values pairs are stored in \p shader_data
//! \param shader_data
//! \param filename
void static extractTextureNamesFromCode(VariablesData &shader_data, const std::string &code)
{
    auto lines = separateLine(code, '\n');
    int slot = 0;
    for (auto &line : lines)
    {
        auto split_line = separateLine(line, ' ');
        if (split_line.size() < 3)
        {
            continue;
        } //! try only lines that have some words on them
        bool is_uniform = split_line[0] == "uniform";
        bool is_texture = split_line[1] == "sampler2D" || split_line[1] == "sampler2DShadow";
        if (is_uniform && is_texture)
        {
            std::string texture_var_name = split_line[2];

            //! remove ; at the end
            auto colon_pos = texture_var_name.find_last_of(';');
            texture_var_name = texture_var_name.substr(0, colon_pos);
            // shader_data.p_program->setUniform2(texture_var_name, texture_shader_id);
            shader_data.textures[texture_var_name] = {slot, 0};
            slot++;
        }
    }
}
//! \brief read a shader file in \p filename and extracts all uniforms (that are not textures!)
//! \brief the uniform names-values pairs are stored in \p shader_data
//! \param shader_data
//! \param filename
void extractUniformNames(VariablesData &shader_data, const std::string &filename)
{
    auto file = loadFileToStream(filename);
    if (!file.good())
    {
        throw std::runtime_error("File not found: " + filename);
    }

    shader_data.uniforms.clear();

    std::string line;
    while (std::getline(file, line))
    {
        std::stringstream iss(line);
        auto split_line = separateLine(line, ' ');
        if (split_line.size() < 3)
        {
            continue;
        } //! try only lines that have some words on them
        if (split_line[0] == "uniform")
        {
            if (split_line[1] == "sampler2D" || split_line[1] == "sampler2DShadow")
            {
                continue;
            }
            auto initial_value = separateLine(line, '=');
            std::string initial_value_string = "";
            initial_value_string = initial_value.size() > 1 ? initial_value[1] : "";

            std::string uniform_name = split_line[2];
            const auto &type_string = split_line[1];
            auto value = extractValue(type_string, initial_value_string);
            //! remove ; at the end
            if (uniform_name.back() == ';')
            {
                uniform_name.pop_back();
            }
            shader_data.uniforms[uniform_name] = {-1, value, true};
        }
    }
}

//! \brief read a shader file in \p filename and extracts all uniforms that are textures
//! \brief the texture names-values pairs are stored in \p shader_data
//! \param shader_data
//! \param filename
[[maybe_unused]] void static extractTextureNames(VariablesData &shader_data, std::string filename)
{
    auto file = loadFileToStream(filename);
    if (!file.good())
    {
        throw std::runtime_error("File not found: " + filename);
    }

    int slot = 0;
    std::string line;
    while (std::getline(file, line))
    {
        std::stringstream iss(line);
        auto split_line = separateLine(line, ' ');
        if (split_line.size() < 3) //! try only lines that have some words on them
        {
            continue;
        }
        bool is_uniform = split_line[0] == "uniform";
        bool is_texture = split_line[1] == "sampler2D" || split_line[1] == "sampler2DShadow";
        if (is_uniform && is_texture)
        {
            std::string texture_var_name = split_line[2];

            //! remove ; at the end
            auto colon_pos = texture_var_name.find_last_of(';');
            texture_var_name = texture_var_name.substr(0, colon_pos);
            // shader_data.p_program->setUniform2(texture_var_name, texture_shader_id);
            shader_data.textures[texture_var_name] = {slot, 0};
            slot++;
        }
    }
}

//! \brief connects a slot in shader with GL handle of the texture
//! \param slot   the slot where the texture will be bound
//! \param handle the GL handle of the texture
//! \returns name of the texture at the slot
std::string VariablesData::setTexture(int slot, GLuint handle)
{
    auto name_it = std::find_if(textures.begin(), textures.end(), [slot](auto &tex_data)
                                { return tex_data.second.slot == slot; });

    if (name_it != textures.end())
    {
        textures.at(name_it->first) = {slot, handle, true};
        return name_it->first;
    }
    return "";
}

const std::string &Shader::getName() const
{
    return m_shader_name;
}

bool Shader::wasSuccessfullyBuilt() const
{
    return m_successfully_built;
}

void Shader::setTexture(const std::string &uniform_tex_key, int slot, GLuint tex_handle)
{
    if (m_variables.textures.contains(uniform_tex_key))
    {
        m_variables.textures.at(uniform_tex_key) = {slot, tex_handle, true};
    }
}
//! \brief does GL calls to activate textures at the slots
void Shader::setTexture(TextureArray handles)
{
    for (size_t slot = 0; slot < handles.size(); ++slot)
    {
        if (handles.at(slot) != 0)
        {
            auto name = m_variables.setTexture(slot, handles.at(slot));
        }
    }
}

void Shader::setUniform(const std::string &uniform_name, UniformType uniform_value)
{
    if (m_variables.uniforms.contains(uniform_name))
    {
        m_variables.uniforms[uniform_name].value = uniform_value;
        m_variables.uniforms[uniform_name].needs_update = true;
    }
}

void Shader::retrieveCode(const char *code_path, std::string &code)
{
    std::ifstream shader_file;
    // ensure ifstream objects can throw exceptions:
    shader_file.exceptions(std::ifstream::failbit | std::ifstream::badbit);
    try
    {

        std::cout << code_path << "\n";
        // open files
        shader_file.open(code_path);
        if (!shader_file.is_open())
        {
            std::cout << "FILE NOT FOUND!\n";
        }
        else
        {
            std::cout << "FILE FOUND!\n";
        }

        std::stringstream shader_stream;
        // read file's buffer contents into streams
        shader_stream << shader_file.rdbuf();
        // close file handlers
        shader_file.close();
        // convert stream into string
        code = shader_stream.str();
        std::cout << code << "\n";
    }
    catch (std::ifstream::failure &e)
    {
        std::cout << "ERROR::SHADER::FILE_NOT_SUCCESFULLY_READ" << std::endl;
    }
}

Shader::Shader(const std::string &vertex_shader_code, const std::string &frament_shader_code)
{
    m_shader_name = frament_shader_code;
    if (!loadFromCode(vertex_shader_code, frament_shader_code))
    {
        return; //! shouldn't I use maybe some flag to test that the shader is ok?
    }
}

//! \brief construct from paths to vertex and fragment shaders
Shader::Shader(const std::filesystem::path &vertex_path,
               const std::filesystem::path &fragment_path,
               const std::string &shader_name) : m_vertex_path(vertex_path.string()),
                                                 m_fragment_path(fragment_path.string()),
                                                 m_shader_name(shader_name)
{
    recompile();
}

Shader::Shader(const std::filesystem::path &vertex_path,
               const std::filesystem::path &fragment_path)
    : m_vertex_path(vertex_path.string()),
      m_fragment_path(fragment_path.string()),
      m_shader_name(fragment_path.string())
{
    recompile();
}

Shader::Shader(const std::string &vertex_code,
               const std::filesystem::path &fragment_path)
    : m_fragment_path(fragment_path.string()),
      m_shader_name(fragment_path.string())
{
#if !defined(__ANDROID__)
    glsl_include::ShaderLoader vertex_loader = glsl_include::ShaderLoader("#include", {});
    glsl_include::ShaderLoader fragment_loader = glsl_include::ShaderLoader("#include");
    std::string fragment_code = vertex_loader.load_shader(m_fragment_path);
#else
    std::string fragment_code = loadFileToString(m_fragment_path);
#endif
    loadFromCode(vertex_code, fragment_code);
}
Shader::~Shader()
{
    if (m_id != 0)
    {
        glDeleteProgram(m_id);
    }
}

//! \brief creates shaders from source codes, links them, extracts uniforms and finds their locations
bool Shader::loadFromCode(const std::string &vertex_code, const std::string &fragment_code)
{
    m_successfully_built = false;

    try
    {
        extractTextureNamesFromCode(m_variables, fragment_code);
        extractUniformNamesFromCode(m_variables, fragment_code);
        extractUniformNamesFromCode(m_variables, vertex_code);
    }
    catch (std::exception &e)
    {
        LOGE("failed to extract variales from code!");
        return false;
    }
    std::string cleaned_fragment_code = removeInitialValues(fragment_code);

    const char *vertex_shader_code = vertex_code.c_str();
    const char *fragment_shader_code = cleaned_fragment_code.c_str();
    // 2. compile shaders
    unsigned int vertex, fragment;
    int success;
    char info_log[512];

    // vertex Shader
    vertex = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertex, 1, &vertex_shader_code, NULL);
    glCompileShader(vertex);
    // print compile errors if any
    glGetShaderiv(vertex, GL_COMPILE_STATUS, &success);
    if (!success)
    {
        glGetShaderInfoLog(vertex, 512, NULL, info_log);
        LOGE("ERROR::SHADER::Vertex::COMPILATION_FAILED\n%s\nPROGRAM: %s", info_log, vertex_code.c_str());
        return false;
    }

    // fragment Shader
    fragment = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragment, 1, &fragment_shader_code, NULL);
    glCompileShader(fragment);
    // print compile errors if any
    glGetShaderiv(fragment, GL_COMPILE_STATUS, &success);
    if (!success)
    {
        glGetShaderInfoLog(fragment, 512, NULL, info_log);
        LOGE("ERROR::SHADER::FRAGMENT::COMPILATION_FAILED\n%s\nPROGRAM: %s", info_log, fragment_code.c_str());
        return false;
    }

    // shader Program
    m_id = glCreateProgram();
    glAttachShader(m_id, vertex);
    glAttachShader(m_id, fragment);
    glLinkProgram(m_id);
    // print linking errors if any
    glGetProgramiv(m_id, GL_LINK_STATUS, &success);
    if (!success)
    {
        glGetProgramInfoLog(m_id, 512, NULL, info_log);
        LOGE("ERROR::SHADER::LINKING_FAILED\nError %s", info_log);
        return false;
    }

    // delete the shaders as they're linked into our program now and no longer necessary
    glDeleteShader(vertex);
    glDeleteShader(fragment);

    //! get texture slots to uniforms
    for (auto &[key, texture_data] : m_variables.textures)
    {
        m_variables.uniforms[key] = {-1, texture_data.slot, true};
    }
    //! get uniform locations
    for (auto &[key, uniform] : m_variables.uniforms)
    {
        uniform.location = glGetUniformLocation(m_id, key.c_str());
    }

    m_successfully_built = true;
    return true;
}

//! \brief loads shader from source files and compiles them
void Shader::recompile()
{
#if !defined(__ANDROID__)
    glsl_include::ShaderLoader vertex_loader = glsl_include::ShaderLoader("#include");
    glsl_include::ShaderLoader fragment_loader = glsl_include::ShaderLoader("#include");
    std::string vertex_code = vertex_loader.load_shader(m_vertex_path);
    std::string fragment_code = fragment_loader.load_shader(m_fragment_path);
#else
    std::string vertex_code = loadFileToString(m_vertex_path);
    std::string fragment_code = loadFileToString(m_fragment_path);
#endif
    loadFromCode(vertex_code, fragment_code);
}

//! \brief calls glUseProgram(id)
//! \brief the shader is recompiled in case the fragment shaderfile
//! \brief  has been changed since the last time
void Shader::use()
{
    if (m_reload_on_file_change)
    {

        auto last_time = std::filesystem::last_write_time(m_fragment_path);
        if (last_time != m_last_writetime)
        {
            if (m_id != 0) //! 0 is the default value so it makes no sense to delete?
            {
                glDeleteProgram(m_id);
            }
            recompile();
            m_last_writetime = last_time;
        }
    }
    if (!m_successfully_built)
    {
        std::cout << "WARNING, Trying to use unbuilt shader named: " << m_shader_name << "\n";
        std::cout << "The shader will not be used!\n";
        return;
    }
    glUseProgram(m_id);

    updateUniforms();
}

void Shader::updateUniforms()
{
    //!  update global shader time
    if (m_variables.uniforms.contains("u_time"))
    {
        setUniform("u_time", Shader::m_time);
    }

    for (auto &it : m_variables.uniforms)
    {
        const std::string &key = it.first;
        auto &uniform = it.second;
        //        assert(glGetUniformLocation(m_id, key.c_str()) == uniform.location);
        if (uniform.needs_update && uniform.location != -1)
        {
            auto update_value = [location = uniform.location](auto &&v)
            {
                using T = std::decay_t<decltype(v)>;
                updateUniform<T>(location, v);
            };
            std::visit(update_value, uniform.value);
            glCheckErrorMsg((key + std::string{" does not exist in the shader "} + m_shader_name).c_str());

            uniform.needs_update = false;
        }
    }
}

GLuint Shader::getId() const
{
    return m_id;
}

void Shader::setReloadOnChange(bool new_flag_value)
{
    m_reload_on_file_change = new_flag_value;
}

bool Shader::getReloadOnChange() const
{
    return m_reload_on_file_change;
}

VariablesData &Shader::getVariables()
{
    return m_variables;
}

const std::string &Shader::getFragmentPath()
{
    return m_fragment_path;
}
const std::string &Shader::getVertexPath()
{
    return m_vertex_path;
}

// ShaderUIData::ShaderUIData(Shader &program)
//     : p_program(&program), filename(program.getFragmentPath()), variables(program.getVariables())
// {
//     if (!filename.empty())
//     {
//         last_write_time = std::filesystem::last_write_time(filename);
//     }
// }

std::vector<std::string> splitToLines(const std::string &text)
{
    std::vector<std::string> lines;
    std::string line;
    std::istringstream stream{text};
    while (std::getline(stream, line))
    {
        lines.push_back(line);
    }
    return lines;
}

//! \brief some utility functions
//! \returns a vector of strings obtained from line
std::vector<std::string> separateLine(std::string line, char delimiter)
{
    std::vector<std::string> result;
    size_t start = 0u;
    size_t end = 0u;

    do
    {
        end = line.find(delimiter, start);
        result.push_back(line.substr(start, end - start));
    } while ((start = line.find_first_not_of(delimiter, end)) != std::string::npos);

    return result;
}

//! \brief removes trailing spaces before and after the \p input
//! \param input
//! \returns the trimmed string
std::string trim(const std::string &input)
{

    auto last_nonspace = input.find_last_not_of(' ');
    auto first_nonspace = input.find_first_not_of(' ');
    if (last_nonspace == std::string::npos || first_nonspace == std::string::npos)
    {
        return "";
    }
    std::string result = input.substr(first_nonspace, last_nonspace);
    return result;
}

bool replace(std::string &str, const std::string &from, const std::string &to)
{
    size_t start_pos = str.find(from);
    if (start_pos == std::string::npos)
        return false;
    str.replace(start_pos, from.length(), to);
    return true;
}

//! \brief extracts the value from the string obtained by reading a framgent shader
//! \param type_string  should contain part of the GLSL uniform definition with type and variable name
//! \param initial_value should contain part behind the equal sign containing the initial value
UniformType extractValue(const std::string &type_string, const std::string &initial_value)
{
    UniformType value;

    if (initial_value.empty()) //! when there is no string with initial values we set value to some default values
    {
        if (type_string == "float")
        {
            value = 0.f;
        }
        else if (type_string == "int")
        {
            value = 0;
        }
        else if (type_string == "uint")
        {
            value = 0;
        }
        else if (type_string == "vec2")
        {
            value = utils::Vector2f(1, 1);
        }
        else if (type_string == "uvec2")
        {
            value = utils::Vector2u(1, 1);
        }
        else if (type_string == "vec3")
        {
            value = glm::vec3(1, 1, 1);
        }
        else if (type_string == "vec4")
        {
            value = glm::vec4(0, 0, 0, 0);
        }
        else if (type_string == "mat3")
        {
            value = glm::mat3(1.f);
        }
        else if (type_string == "mat4")
        {
            value = glm::mat4(1.f);
        }
    }
    else
    { //! we set value to
        auto value_string = trim(initial_value);
        if (type_string == "float")
        {
            value = std::stof(value_string);
        }
        else if (type_string == "int")
        {
            value = std::stoi(value_string);
        }
        else if (type_string == "uint")
        {
            value = std::stoi(value_string);
        }
        else if (type_string == "vec2")
        {
            replace(value_string, type_string, "");
            replace(value_string, "(", "");
            replace(value_string, ")", "");
            auto values = separateLine(value_string, ',');
            value = glm::vec2(std::stof(values[0]), std::stof(values[1]));
        }
        else if (type_string == "uvec2")
        {
            replace(value_string, type_string, "");
            replace(value_string, "(", "");
            replace(value_string, ")", "");
            auto values = separateLine(value_string, ',');
            value = utils::Vector2u(std::stoi(values[0]), std::stoi(values[1]));
        }
        else if (type_string == "vec3")
        {
            replace(value_string, type_string, "");
            replace(value_string, "(", "");
            replace(value_string, ")", "");
            auto values = separateLine(value_string, ',');
            value = glm::vec3(std::stof(values[0]), std::stof(values[1]), std::stof(values[2]));
        }
        else if (type_string == "vec4")
        {
            replace(value_string, type_string, "");
            replace(value_string, "(", "");
            replace(value_string, ")", "");
            auto values = separateLine(value_string, ',');
            value = glm::vec4(std::stof(values[0]), std::stof(values[1]), std::stof(values[2]), std::stof(values[3]));
        }
    }
    return value;
}

Shader2::Shader2(const std::string &source_code, ShaderType type)
    : m_type(type)
{
    m_id = glCreateShader(getGLCode(m_type));
    compile(source_code);
}
Shader2::Shader2(const std::filesystem::path &code_path, ShaderType type)
    : m_type(type)
{
#if !defined(__ANDROID__)
    m_id = glCreateShader(getGLCode(m_type));
    glsl_include::ShaderLoader loader = glsl_include::ShaderLoader("#include");
    std::string code = loader.load_shader(code_path);
#else
    std::string code = loadFileToString(code_path);
#endif
    compile(code);
}

Shader2::~Shader2()
{
    glDeleteShader(m_id);
}

GLuint Shader2::getId() const
{
    return m_id;
}

bool Shader2::isCompiled() const
{
    return m_compiled;
}

std::string getShaderTypeName(ShaderType type)
{
    using st = ShaderType;
    switch (type)
    {
    case st::Vertex:
        return "Vertex";
    case st::Fragment:
        return "Fragment";
#ifndef __EMSCRIPTEN__
    case st::Geometry:
        return "Geometry";
    case st::TessControl:
        return "Tesselation Control";
    case st::TessEvaluation:
        return "Tesselation Evaluation";
    case st::Compute:
        return "Compute";
#endif
    };
    return "";
}

static void logCodeWithLineNumbers(const std::string &source_code)
{
    auto lines = splitToLines(source_code);
    std::string code_with_line_numbers;
    code_with_line_numbers.reserve(source_code.size() + lines.size());
    for (int line_number = 0; line_number < lines.size(); ++line_number)
    {
        code_with_line_numbers += std::to_string(line_number + 1) + " " + lines[line_number] + "\n";
    }
    LOGI("Code:\n%s", code_with_line_numbers.c_str());
}

bool Shader2::compile(const std::string &source_code)
{
    const char *shader_code = source_code.data();
    glShaderSource(m_id, 1, &shader_code, NULL);
    glCompileShader(m_id);

    // print compile errors if any
    GLint success;
    glGetShaderiv(m_id, GL_COMPILE_STATUS, &success);
    if (!success)
    {
        int log_length;
        glGetShaderiv(m_id, GL_INFO_LOG_LENGTH, &log_length);
        std::string log_info_text;
        log_info_text.resize(log_length + 1);

        glGetShaderInfoLog(m_id, log_length, NULL, log_info_text.data());
        LOGE("ERROR IN COMPILATION OF SHADER TYPE: %s\n %s", getShaderTypeName(m_type).c_str(), log_info_text.c_str());
        // logCodeWithLineNumbers(shader_code);
        return false;
    };

    m_compiled = true;
    return true;
}

ShaderProgram::ShaderProgram()
{
    m_id = glCreateProgram();
}
ShaderProgram::~ShaderProgram()
{
    glDeleteProgram(m_id);
}
ShaderProgram::ShaderProgram(ShaderProgram &&other)
{
    m_id = std::exchange(other.m_id, 0);
    m_uniforms = other.m_uniforms;
    m_linked = other.m_linked;
    m_valid = other.m_valid;
    name = std::move(other.name);
}
ShaderProgram &ShaderProgram::operator=(ShaderProgram &&other)
{
    m_id = std::exchange(other.m_id, 0);
    m_uniforms = other.m_uniforms;
    m_linked = other.m_linked;
    m_valid = other.m_valid;
    name = std::move(other.name);
    return *this;
}

void ShaderProgram::pushShaderCode(const std::string &shader_code,
                                   ShaderType type)
{
    extractUniformNamesFromCode(m_uniforms, shader_code);
    extractTextureNamesFromCode(m_uniforms, shader_code);

    std::string cleaned_code = removeInitialValues(shader_code);
    Shader2 shader{cleaned_code, type};

    if (!shader.isCompiled())
    {
        m_valid = false;
        return;
    }
    glAttachShader(m_id, shader.getId());
}

void ShaderProgram::linkShaders()
{
    if (!m_valid)
    {
        LOGW("Trying to link invalidly built shaders!");
    }

    glLinkProgram(m_id);
    std::string info_log;
    info_log.resize(512);
    GLint success;
    glGetProgramiv(m_id, GL_LINK_STATUS, &success);
    if (!success)
    {
        glGetProgramInfoLog(m_id, 512, NULL, info_log.data());
        LOGE("ERROR::SHADER::LINKING_FAILED\n%sPROGRAM: %s", info_log.c_str(), name.c_str());
        return;
    }
    m_linked = true;

    //! get texture slots to uniforms
    for (auto &[key, texture_data] : m_uniforms.textures)
    {
        m_uniforms.uniforms[key] = {-1, texture_data.slot, true};
    }
    //! get uniform locations
    for (auto &[key, uniform] : m_uniforms.uniforms)
    {
        uniform.location = glGetUniformLocation(m_id, key.c_str());
    }
}

void ShaderProgram::use()
{
    if (m_linked)
    {
        glUseProgram(m_id);
        updateUniforms();
    }
}

bool ShaderProgram::isValid() const
{
    return m_valid;
}

VariablesData &ShaderProgram::getUniforms()
{
    return m_uniforms;
}

void ShaderProgram::setUniform(const std::string &uniform_name, UniformType value)
{
    if (!m_uniforms.uniforms.contains(uniform_name))
    {
        LOGW("Uniform Name: %s, does not exist!", uniform_name.c_str());
        return;
    }

    m_uniforms.uniforms.at(uniform_name).value = value;
    m_uniforms.uniforms.at(uniform_name).needs_update = true;
}

void ShaderProgram::updateUniforms()
{
    for (auto &it : m_uniforms.uniforms)
    {
        const std::string &key = it.first;
        auto &uniform = it.second;
        //        assert(glGetUniformLocation(m_id, key.c_str()) == uniform.location);
        if (uniform.needs_update && uniform.location != -1)
        {
            auto update_value = [location = uniform.location](auto &&v)
            {
                using T = std::decay_t<decltype(v)>;
                updateUniform<T>(location, v);
            };
            std::visit(update_value, uniform.value);
            // glCheckErrorMsg((key + std::string{" does not exist in the shader "}).c_str());

            uniform.needs_update = false;
        }
    }

    //! update global shader time
    if (m_uniforms.uniforms.contains("u_time"))
    {
        setUniform("u_time", Shader::m_time);
    }

    for (auto &[key, uniform_tex] : m_uniforms.textures)
    {
        if (uniform_tex.needs_update)
        {
            setUniform(key, uniform_tex.slot);
            uniform_tex.needs_update = false;
        }
    }
}
ShaderProgramHolder::ShaderProgramHolder(std::vector<std::filesystem::path> include_dirs)
    : m_include_dirs(include_dirs)
{
}

void ShaderProgramHolder::pushShader(ShaderProgram &program, ShaderInfo &shader_info)
{
    auto visitor = [&](auto &&representation)
    {
        using T = std::decay_t<decltype(representation)>;
        if constexpr (std::is_same_v<T, std::filesystem::path>)
        {
#if !defined(__ANDROID__)
            glsl_include::ShaderLoader loader("#include", m_include_dirs);
            std::string shader_code = loader.load_shader(representation);
            const std::vector<std::filesystem::path> included_files = loader.getIncludedFiles();
#else
            std::string shader_code = loadFileToString(representation);
            const std::vector<std::filesystem::path> included_files{representation.lexically_normal()};
#endif

            shader_info.included_files.clear();
            for (const std::filesystem::path &path : included_files)
            {
                std::error_code error;
                const auto last_write_time = std::filesystem::last_write_time(path, error);
                if (error)
                {
                    LOGW("Unable to read shader file timestamp for %s: %s", path.string().c_str(), error.message().c_str());
                }
                shader_info.included_files.push_back(
                    {path, error ? std::filesystem::file_time_type::max() : last_write_time});
            }
            program.pushShaderCode(shader_code, shader_info.type);
        }
        else if constexpr (std::is_same_v<T, ShaderCodeLiteral>)
        {
            shader_info.included_files.clear();
            program.pushShaderCode(std::string{representation}, shader_info.type);
        }
        else if constexpr (std::is_same_v<T, ShaderCodeString>)
        {
            shader_info.included_files.clear();
            program.pushShaderCode(representation, shader_info.type);
        }
    };
    std::visit(visitor, shader_info.representation);
}

void ShaderProgramHolder::insertShader(const std::string &id,
                                       std::vector<ShaderRepresentation> pipeline)
{
    ShaderProgram program;
    program.name = id;
    ShaderProgramHolder::ShaderProgramData data = {.id = id};
    for (auto [type, representation] : pipeline)
    {
        auto visitor = [&](auto &&repre)
        {
            data.shaders_info.push_back({.type = type, .representation = repre});
            pushShader(program, data.shaders_info.back());
        };
        std::visit(visitor, representation);
    }
    program.linkShaders();
    if (!program.isValid())
    {
        LOGE("Failed to add Shader %s!", id.c_str());
    }

    m_shader_data.push_back(data);
    m_shaders.emplace_back(std::move(program));
}

bool ShaderProgramHolder::eraseShader(const std::string &id)
{
    auto it = std::find_if(begin(m_shader_data), end(m_shader_data), [&](auto &info)
                           { return info.id == id; });

    if (it == end(m_shader_data))
    {
        return false;
    }

    //! pop and move
    std::size_t index = it - begin(m_shader_data);
    std::size_t end_index = m_shader_data.size() - 1;
    if (index != end_index)
    {
        m_shaders[index] = std::move(m_shaders[end_index]);
    }
    m_shaders.pop_back();
    return true;
}

void ShaderProgramHolder::refresh()
{
    for (std::size_t i = 0; i < m_shader_data.size(); ++i)
    {
        auto &[id, shaders_data] = m_shader_data[i];
        for (ShaderInfo &shader_data : shaders_data)
        {
            bool file_changed = false;
            for (const FileInfo &file_info : shader_data.included_files)
            {
                std::error_code error;
                auto new_last_write_time = std::filesystem::last_write_time(file_info.path, error);
                if (error)
                {
                    LOGW("Unable to read shader file timestamp for %s: %s",
                         file_info.path.string().c_str(), error.message().c_str());
                    file_changed = true;
                    break;
                }
                if (new_last_write_time != file_info.last_write_time)
                {
                    file_changed = true;
                    break;
                }
            }
            if (file_changed)
            {
                reloadShader(m_shaders.at(i), m_shader_data[i]);
                break;
            }
        }
    }
}

bool ShaderProgramHolder::reloadShader(ShaderProgram &old_program, ShaderProgramHolder::ShaderProgramData &data)
{
    ShaderProgram new_program;
    ShaderProgramData new_data = data;
    for (ShaderInfo &shader_info : new_data.shaders_info)
    {
        pushShader(new_program, shader_info);
    }

    new_program.linkShaders();

    if (!new_program.isValid())
    {
        LOGE("Failed to build Shader %s", data.id.c_str());
        return false;
    }
    old_program = std::move(new_program);
    data = std::move(new_data);
    return true;
}

ShaderProgram &ShaderProgramHolder::getShader(const std::string &id)
{
    auto it = std::find_if(begin(m_shader_data), end(m_shader_data), [&](auto &info)
                           { return info.id == id; });
    assert(it != end(m_shader_data));
    return m_shaders.at(it - begin(m_shader_data));
}

ShaderProgram &ShaderProgramHolder::getShader(std::size_t index)
{
    assert(index < m_shaders.size());
    return m_shaders.at(index);
}

GLuint ShaderProgram::getId() const
{
    return m_id;
}

void ShaderProgramHolder::addIncludeDir(std::filesystem::path dir)
{
    m_include_dirs.push_back(dir);
}