//
// Created by kisly on 26.12.2026.
//

#ifndef TESTENGINE_G_HPP
#define TESTENGINE_G_HPP

#include "../exports/macro.hpp"
#include <cstdint>
#include <string>
#include <vector>

namespace perEngine::file {

std::string PER_ENGINE_API readFile(const std::string &path);

void PER_ENGINE_API
writeBinFile(const std::string &path, const std::vector<char> &content);
void PER_ENGINE_API
writeBinFile(const std::string &path, const std::vector<uint32_t> &content);

} // namespace perEngine::file

#endif // TESTENGINE_G_HPP
