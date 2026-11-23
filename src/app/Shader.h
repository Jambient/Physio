#pragma once
#include <cstdint>
#include <filesystem>

// used to load a shader from file and compile and link them
uint32_t LoadShaderProgram(const std::filesystem::path& vertexPath, const std::filesystem::path& fragmentPath);
