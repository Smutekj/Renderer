/*
LICENCE

MIT License

Copyright (c) 2023 Szalai Balázs

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
*/

#pragma once

// ################
// ### Includes ###
// ################
#include <string>
#include <filesystem>
#include <vector>

// ####################
// ### Declarations ###
// ####################
namespace glsl_include
{

    class ShaderLoader
    {
    public:
        ShaderLoader(const char *_custom_keyword,
                     const std::vector<std::filesystem::path> &include_dirs = {});

        std::string load_shader(const std::filesystem::path &file_path);
        std::vector<std::filesystem::path> getIncludedFiles() const;

    private:
        std::string load_shader_impl(const std::filesystem::path &file_path);
        std::string extract_first_between(const std::string &input, char start_symbol, char end_symbol);

    private:
        std::vector<std::filesystem::path> m_include_dirs;     //!< directories that we will look in for includes
        std::vector<std::filesystem::path> m_already_included; //!< Store already included file paths
        std::string m_include_keyword;                         //!< Custom include keyword
    };
} //! namespace glsl_include