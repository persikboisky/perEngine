//
// Created by kisly on 26.12.2026.
//

#include "file.hpp"
#include <debug/Logger.hpp>
#include <engine/Engine.hpp>
#include <format>
#include <fstream>
#include <sstream>

namespace perEngine::file {
std::string readFile(const std::string &path) {
  std::ifstream ifs(path);
  if (!ifs.is_open()) {
    debug::THROW_ERR(std::format("Failed to open file '{}'", path));
  }

  std::ostringstream oss;
  oss << ifs.rdbuf();

  if (Engine::isEngineDebugEnabled()) {
    debug::PRINT_D("Ok read file: " + path);
  }

  ifs.close();
  return oss.str();
}

void writeBinFile(const std::string &path, const std::vector<char> &content) {
  std::ofstream ofs(path, std::ios::binary);
  if (!ofs.is_open()) {
    debug::THROW_ERR(std::format("Failed to open file '{}'", path));
  }

  ofs.write(content.data(), content.size());
  if (Engine::isEngineDebugEnabled()) {
    debug::PRINT_D("Ok write file: " + path);
  }

  ofs.close();
}

void writeBinFile(
    const std::string &path, const std::vector<uint32_t> &content) {
  std::ofstream ofs(path, std::ios::binary);
  if (!ofs.is_open()) {
    debug::THROW_ERR(std::format("Failed to open file '{}'", path));
  }

  ofs.write(
      reinterpret_cast<const char *>(content.data()),
      content.size() * sizeof(uint32_t));
  if (Engine::isEngineDebugEnabled()) {
    debug::PRINT_D("Ok write file: " + path);
  }

  ofs.close();
}

bool isFile(const fs::path &filePath) {
  std::error_code ec;
  return fs::exists(filePath, ec) && fs::is_regular_file(filePath, ec);
}

} // namespace perEngine::file
