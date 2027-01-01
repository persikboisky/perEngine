//
// Created by kisly on 30.12.2026.
//

#ifndef TESTENGINE_SHADERCOMPILER_HPP
#define TESTENGINE_SHADERCOMPILER_HPP

#include "../exports/macro.hpp"
#include <memory>
#include <slang/slang-com-ptr.h>
#include <slang/slang.h>
#include <string>
#include <vulkan/vulkan.hpp>

namespace perEngine {

class PER_ENGINE_API ShaderCompiler {
public:
  struct ShaderStageInfo {
    vk::ShaderStageFlagBits stage;
    std::string funcName;
  };

  struct Result {
    std::vector<ShaderStageInfo> stages;
    std::vector<char> bytecodes;
  };

  static std::unique_ptr<ShaderCompiler> create();

  Result compileFromFile(const std::string &pathToSlangFile);
  void compileFromFileInFile(
      const std::string &pathToSlangFile, const std::string &pathToDir);

  ~ShaderCompiler();
  ShaderCompiler();

private:
  Slang::ComPtr<slang::IGlobalSession> globalSession;
};

} // namespace perEngine

#endif // TESTENGINE_SHADERCOMPILER_HPP
