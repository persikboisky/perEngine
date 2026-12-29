//
// Created by kisly on 24.12.2026.
//

#ifndef TESTENGINE_SHADER_HPP
#define TESTENGINE_SHADER_HPP

#include "../exports/macro.hpp"
#include <memory>
#include <slang/slang-com-ptr.h>
#include <slang/slang.h>
#include <string>
#include <vector>

namespace perEngine {

struct CompiledShaderStages {
  std::vector<uint32_t> vertexSpirv;
  std::vector<uint32_t> fragmentSpirv;
};

class PER_ENGINE_API ShaderCompiler {
public:
  ~ShaderCompiler();

  static std::unique_ptr<ShaderCompiler> create();

  CompiledShaderStages compileSlangFileToSprv(const std::string &pathToFile);

private:
  ShaderCompiler();

  Slang::ComPtr<slang::IGlobalSession> globalSession;
};

} // namespace perEngine

#endif // TESTENGINE_SHADER_HPP
