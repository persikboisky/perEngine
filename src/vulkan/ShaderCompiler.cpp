//
// Created by kisly on 30.12.2026.
//

#include "ShaderCompiler.hpp"
#include "../file/file.hpp"
#include <consts.hpp>
#include <debug/Logger.hpp>
#include <engine/Engine.hpp>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>

using Slang::ComPtr;
namespace fs = std::filesystem;

namespace perEngine {

static void checkDiagnostics(slang::IBlob *diagnostics) {
  if (diagnostics) {
    std::stringstream ss;
    ss << "Slang Diagnostics:\n"
       << static_cast<const char *>(diagnostics->getBufferPointer());
    debug::THROW_ERR(ss.str());
  }
}

static vk::ShaderStageFlagBits convertShaderStage(SlangStage stage) {
  switch (stage) {
  case SLANG_STAGE_FRAGMENT:
    return vk::ShaderStageFlagBits::eFragment;
  case SLANG_STAGE_VERTEX:
    return vk::ShaderStageFlagBits::eVertex;
  case SLANG_STAGE_COMPUTE:
    return vk::ShaderStageFlagBits::eCompute;
  case SLANG_STAGE_GEOMETRY:
    return vk::ShaderStageFlagBits::eGeometry;
  default:
    debug::THROW_ERR(
        std::format(
            "Unsupported SlangShaderStage: {}", static_cast<int>(stage)));
    return vk::ShaderStageFlagBits::eAll;
  }
}

std::unique_ptr<ShaderCompiler> ShaderCompiler::create() {
  return std::unique_ptr<ShaderCompiler>(new ShaderCompiler());
}

ShaderCompiler::Result ShaderCompiler::compileFromFile(
    const std::string &pathToSlangFile) {
  slang::TargetDesc targetDesc = {};
  targetDesc.format = SLANG_SPIRV;
  targetDesc.profile = globalSession->findProfile(consts::SPIRV_VERSION.data());
  targetDesc.flags = SLANG_TARGET_FLAG_GENERATE_SPIRV_DIRECTLY;

  slang::SessionDesc sessionDesc = {};
  sessionDesc.targets = &targetDesc;
  sessionDesc.targetCount = 1;
  // для slang модулей
  // sessionDesc.searchPathCount = 0;
  // sessionDesc.searchPaths = nullptr;

  ComPtr<slang::ISession> session;
  if (SLANG_FAILED(
          globalSession->createSession(sessionDesc, session.writeRef()))) {
    debug::THROW_ERR("Failed create a Session");
  }

  ComPtr<slang::IBlob> diagnostics;

  slang::IModule *module =
      session->loadModule(pathToSlangFile.c_str(), diagnostics.writeRef());
  checkDiagnostics(diagnostics);

  ComPtr<slang::IComponentType> linkedProgram;
  module->link(linkedProgram.writeRef(), diagnostics.writeRef());
  checkDiagnostics(diagnostics);

  ComPtr<slang::IBlob> spirvBlob;
  linkedProgram->getTargetCode(0, spirvBlob.writeRef(), diagnostics.writeRef());
  checkDiagnostics(diagnostics);

  const auto entryPointCount = module->getDefinedEntryPointCount();

  Result result = {};
  result.stages.resize(entryPointCount);
  result.bytecodes.resize(spirvBlob->getBufferSize());
  std::memcpy(
      result.bytecodes.data(), spirvBlob->getBufferPointer(),
      spirvBlob->getBufferSize());

  for (SlangInt32 i = 0; i < entryPointCount; i++) {
    ComPtr<slang::IEntryPoint> entryPoint;
    module->getDefinedEntryPoint(i, entryPoint.writeRef());

    slang::FunctionReflection *funcReflection =
        entryPoint->getFunctionReflection();
    const char *funcName = funcReflection->getName();

    slang::ProgramLayout *layout = entryPoint->getLayout();
    slang::EntryPointReflection *epReflection = layout->getEntryPointByIndex(0);
    const SlangStage stage = epReflection->getStage();

    result.stages[i].stage = convertShaderStage(stage);
    result.stages[i].funcName = funcName;
  }

  if (Engine::isEngineDebugEnabled())
    debug::PRINT_D("Ok compiler slang shader: " + pathToSlangFile);
  return result;
}

void ShaderCompiler::compileFromFileInFile(
    const std::string &pathToSlangFile, const std::string &pathToDir) {

  const auto last_time = fs::last_write_time(fs::path(pathToSlangFile));
  const auto nameShader = fs::path(pathToSlangFile).stem();
  const auto pathToDirShaders = fs::path(pathToSlangFile).parent_path();
  const fs::path cacheDir =
      fs::path(consts::PATH_TO_SHADER_CACHE_DIRECTORY) / nameShader;
  const auto pathToShaderSpv = fs::path(cacheDir) / "byte_code.spv";
  const auto pathToShaderBin = fs::path(cacheDir) / "cache.bin";

  if (file::isFile(pathToShaderBin) && file::isFile(pathToShaderSpv)) {
    std::ifstream file(pathToShaderBin, std::ios::binary);
    std::filesystem::file_time_type time;
    if (file.is_open()) {
      file.read(reinterpret_cast<char *>(&time), sizeof(time));
    }
    file.close();

    if (time == last_time)
      return;
  }

  std::cout << fs::path(pathToDir) << std::endl;

  fs::create_directories(cacheDir);

  const auto r = compileFromFile(pathToSlangFile);

  {
    std::ofstream out(pathToShaderSpv, std::ios::binary);
    if (!out.is_open()) {
      debug::THROW_ERR(
          std::format(
              "Failed open or create file: {}", pathToShaderSpv.string()));
    }
    out.write(r.bytecodes.data(), r.bytecodes.size());
    out.close();
  }

  std::ofstream out(pathToShaderBin, std::ios::binary);
  if (!out.is_open()) {
    debug::THROW_ERR(
        std::format(
            "Failed open or create file: {}", pathToShaderBin.string()));
  }

  out.write(reinterpret_cast<const char *>(&last_time), sizeof(last_time));

  auto size = r.stages.size();
  if (size >= 10)
    debug::THROW_ERR("Too many shader stages in file: 10");
  out.write(reinterpret_cast<char *>(&size), sizeof(char));

  for (uint8_t i = 0; i < size; i++) {
    uint32_t indexStage = static_cast<uint32_t>(r.stages[i].stage);
    out.write(reinterpret_cast<char *>(&indexStage), sizeof(uint32_t));

    const auto nameLen = static_cast<uint32_t>(r.stages[i].funcName.size());
    out.write(reinterpret_cast<const char *>(&nameLen), sizeof(nameLen));
    out.write(r.stages[i].funcName.c_str(), r.stages[i].funcName.size());
  }

  out.close();
}

ShaderCompiler::~ShaderCompiler() = default;

ShaderCompiler::ShaderCompiler() {
  if (SLANG_FAILED(slang::createGlobalSession(globalSession.writeRef()))) {
    debug::THROW_ERR("Failed to create Slang global session");
  }
}

} // namespace perEngine