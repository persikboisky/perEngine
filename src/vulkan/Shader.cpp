//
// Created by kisly on 24.12.2026.
//

#include "Shader.hpp"
#include <consts.hpp>
#include <debug/Logger.hpp>
#include <file/file.hpp>

namespace perEngine {
ShaderCompiler::~ShaderCompiler() = default;

std::unique_ptr<ShaderCompiler> ShaderCompiler::create() {
  return std::unique_ptr<ShaderCompiler>(new ShaderCompiler());
}

void diagnoseIfNeeded(slang::IBlob *diagnosticsBlob) {
  if (diagnosticsBlob != nullptr) {
    debug::PRINT_D(
        static_cast<const char *>(diagnosticsBlob->getBufferPointer()));
  }
}

std::vector<uint32_t> blobToSpirvVector(slang::IBlob *codeBlob) {
  const size_t byteSize = codeBlob->getBufferSize();
  std::vector<uint32_t> spirv(byteSize / sizeof(uint32_t));
  std::memcpy(spirv.data(), codeBlob->getBufferPointer(), byteSize);
  return spirv;
}

CompiledShaderStages ShaderCompiler::compileSlangFileToSprv(
    const std::string &pathToFile) {

  slang::TargetDesc targetDesc = {};
  targetDesc.format = SLANG_SPIRV;
  targetDesc.profile = globalSession->findProfile(consts::SPIRV_VERSION.data());
  targetDesc.flags = SLANG_TARGET_FLAG_GENERATE_SPIRV_DIRECTLY;

  slang::SessionDesc sessionDesc = {};
  sessionDesc.targets = &targetDesc;
  sessionDesc.targetCount = 1;
  // sessionDesc.searchPaths = searchPaths.data();
  // sessionDesc.searchPathCount = static_cast<SlangInt>(searchPaths.size());

  Slang::ComPtr<slang::ISession> session;
  if (SLANG_FAILED(
          globalSession->createSession(sessionDesc, session.writeRef()))) {
    debug::THROW_ERR("Failed create Slang ISession");
  }

  auto sourceCode = file::readFile(pathToFile);

  Slang::ComPtr<slang::IBlob> diagnostics;
  slang::IModule *module = session->loadModuleFromSourceString(
      sourceCode.c_str(), sourceCode.c_str(), sourceCode.c_str(),
      diagnostics.writeRef());
  diagnoseIfNeeded(diagnostics);

  if (!module) {
    debug::THROW_ERR("Failed load module Slang");
  }

  Slang::ComPtr<slang::IEntryPoint> vertexEntry;
  if (SLANG_FAILED(module->findEntryPointByName(
          consts::NAME_MAIN_FUNC_VERT_SHADER.data(), vertexEntry.writeRef())) ||
      !vertexEntry) {
    debug::THROW_ERR("Vertex entry point not found");
  }

  Slang::ComPtr<slang::IEntryPoint> fragmentEntry;
  if (SLANG_FAILED(module->findEntryPointByName(
          consts::NAME_MAIN_FUNC_FRAG_SHADER.data(),
          fragmentEntry.writeRef())) ||
      !fragmentEntry) {
    debug::THROW_ERR("Fragment entry point not found");
  }

  std::array<slang::IComponentType *, 3> componentTypes = {
      module, vertexEntry, fragmentEntry};

  Slang::ComPtr<slang::IComponentType> composedProgram;
  if (SLANG_FAILED(session->createCompositeComponentType(
          componentTypes.data(), componentTypes.size(),
          composedProgram.writeRef(), diagnostics.writeRef()))) {
    diagnoseIfNeeded(diagnostics);
    debug::THROW_ERR("Error creating Slang composition");
  }
  diagnoseIfNeeded(diagnostics);

  Slang::ComPtr<slang::IComponentType> linkedProgram;
  if (SLANG_FAILED(composedProgram->link(
          linkedProgram.writeRef(), diagnostics.writeRef()))) {
    diagnoseIfNeeded(diagnostics);
    debug::THROW_ERR("Slang shader linking error");
  }
  diagnoseIfNeeded(diagnostics);

  CompiledShaderStages result;
  // Индекс 0 = vertexEntry
  Slang::ComPtr<slang::IBlob> vertexSpirvBlob;
  if (SLANG_FAILED(linkedProgram->getEntryPointCode(
          0, 0, vertexSpirvBlob.writeRef(), diagnostics.writeRef()))) {
    diagnoseIfNeeded(diagnostics);
    debug::THROW_ERR("Error generating SPIR-V for vertex shader");
  }
  result.vertexSpirv = blobToSpirvVector(vertexSpirvBlob);

  // Индекс 1 = fragmentEntry
  Slang::ComPtr<slang::IBlob> fragmentSpirvBlob;
  if (SLANG_FAILED(linkedProgram->getEntryPointCode(
          1, 0, fragmentSpirvBlob.writeRef(), diagnostics.writeRef()))) {
    diagnoseIfNeeded(diagnostics);
    debug::THROW_ERR("Error generating SPIR-V for fragment shader");
  }
  result.fragmentSpirv = blobToSpirvVector(fragmentSpirvBlob);

  return result;
}

ShaderCompiler::ShaderCompiler() {
  if (SLANG_FAILED(slang::createGlobalSession(globalSession.writeRef()))) {
    debug::THROW_ERR("Failed to create Slang global session");
  }
}

} // namespace perEngine