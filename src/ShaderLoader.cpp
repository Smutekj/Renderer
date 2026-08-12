#include "ShaderLoader.h"

#include <algorithm>
#include <fstream>
#include <iostream>
#include <regex>

namespace glsl_include
{

    ShaderLoader::ShaderLoader(const char *_custom_keyword,
                               const std::vector<std::filesystem::path> &include_dirs)
        : m_include_keyword(_custom_keyword),
          m_include_dirs(include_dirs)
    {
        m_already_included.reserve(10);
    }

    /**
     *   Loads a shader file and handles #include statements.
     *
     *   @param file_path The path to the shader file to be loaded.
     *
     *   @return A string containing the contents of the shader file, with any custom #include statements replaced by their contents.
     */
    std::string ShaderLoader::load_shader(const std::string &file_path)
    {
        // If size is 0, it indicates, that we are at the top of the recursive load stack
        bool stack_top = (m_already_included.size() == 0);
        if (stack_top)
        {
            m_already_included.emplace_back(file_path);
        }

        std::string ret_data = "";
        std::ifstream file(file_path);
        if (!file.good())
        {
            std::cout << "ERROR [ ShaderLoader::load_shader ]: Failed to start fstream, check if '" << file_path << "' exists\n";
            return ret_data;
        }
        if (file.is_open())
        {
            std::string line;
            while (getline(file, line))
            {
                // //! remove intial values
                // if(line.find("uniform") != std::string::npos && line.find("=") != std::string::npos)
                // {
                //     line = line.substr(0, line.find("=")) += ";\n";
                // }

                // Custom include statement has to be at the start of the line
                if (line.find(m_include_keyword) == 0)
                {
                    // Get path between double quotes
                    std::string rel_include_path = extract_first_between(line.substr(m_include_keyword.length()), '"', '"');
// Modify path according to os
#ifdef _WIN32
                    std::replace(rel_include_path.begin(), rel_include_path.end(), '/', '\\');
#elif __linux__
                    std::replace(rel_include_path.begin(), rel_include_path.end(), '\\', '/');
#endif
                    //! check if relative path exists w.r.t. path or is in any of the include directories
                    std::string full_include_path = extract_path(file_path) + rel_include_path;
                    if (!std::filesystem::exists(full_include_path))
                    {
                        bool include_path_exists = false;
                        for (std::filesystem::path include_dir_path : m_include_dirs)
                        {
                            full_include_path = include_dir_path / std::filesystem::path{rel_include_path};
                            if (std::filesystem::exists(full_include_path))
                            {
                                include_path_exists = true;
                                break;
                            }
                        }
                        if (!include_path_exists)
                        {
                            std::cout << "WARNING! Include path: " << rel_include_path << " does not exist!\n";
                            return "";
                        }
                    }

                    // Avoid including self
                    if (file_path == full_include_path)
                    {
                        std::cout << "WARNING [ ShaderLoader::load_shader ]: '" << file_path << "' tried to include itself\n";
                        continue;
                    }
                    else
                    {
                        bool not_yet_included = true;
                        // Check if current file already included
                        not_yet_included &=
                            std::find(begin(m_already_included),
                                      end(m_already_included),
                                      full_include_path) == end(m_already_included);
                        // If not yet included, push path to include vector and replace line with file content
                        if (not_yet_included)
                        {
                            m_already_included.push_back(full_include_path);
                            // Repeat recurively
                            ret_data += load_shader(full_include_path) + "\n";
                        }
                    }
                }
                else
                {
                    ret_data += line + "\n";
                }
            }
            file.close();
        }
        else
        {
            std::cout << "ERROR [ ShaderLoader::load_shader ]: Unable to open file '" << file_path << "'\n";
        }
        // We are back to the first call
        if (stack_top)
        {
            m_already_included.clear();
        }
        return ret_data;
    }

    /**
     *   Helper function that strips filename from a path, basically getting the path to the directory containing the file
     *
     *   @param file_path Input path
     *
     *   @return Path without the filename, or an empty string if no separator character fround
     */
    std::string ShaderLoader::extract_path(const std::string &path)
    {
        // Find the position of the last directory separator
        std::size_t pos = path.find_last_of("\\/");

        // Strip fname from path
        if (pos != std::string::npos)
        {
            return path.substr(0, pos + 1);
        }
        return "";
    }

    /**
     *  Helper function, that extracts the first substring that occurs between two characters in a given string.
     *
     *  @param str The input string to search.
     *  @param start The starting character to search for.
     *  @param end The ending character to search for.
     *
     *  @example: extract_first_between("extract_between_underscores", '_', '_'); // will return "between"
     *
     *  @return The extracted string (excluding the symbols themselves), or an empty string if no match is found.
     */
    std::string ShaderLoader::extract_first_between(const std::string &input, char start_symbol, char end_symbol)
    {
        size_t start_index = input.find(start_symbol);
        size_t end_index = input.find(end_symbol, start_index + 1);
        std::string extracted_string = "";
        if (start_index != std::string::npos && end_index != std::string::npos)
        {
            extracted_string = input.substr(start_index + 1, end_index - start_index - 1);
        }
        else
        {
            std::cout << "ERROR [ ShaderLoader::extract_first_between ]: Start '" << start_symbol << "' or end symbol '" << end_symbol << "' not found" << std::endl;
        }
        return extracted_string;
    }

} //! namespace glsl_include