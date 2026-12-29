//
// Created by kisly on 08.12.2026.
//

#include "Project.hpp"

#include <scripts/LuaState.hpp>
#include <scripts/luaFuncs/Lua_ProjectWindow.hpp>

#include <debug/Logger.hpp>
#include <engine/Engine.hpp>
#include <filesystem>
#include <format>
#include <fstream>
#include <toml++/toml.hpp>
#include <window/Window.hpp>

#define PATH_TO_SETTINGS_FILE "./settings.toml"
#define FILENAME_TO_PROJECT_INFO "project.toml"
#define FILENAME_TO_SCRIPT_INIT "scripts/init.lua"

using namespace std::literals;
namespace fs = std::filesystem;

namespace perEngine {
std::unique_ptr<Project> Project::create() {
  return std::unique_ptr<Project>(new Project());
}

Project::~Project() {}

void Project::run() const {
  while (!window->event()->isClose()) {
    Engine::pollEvents();
    window->event()->update();
  }
}

Project::Project() {
  settings();

  if (projectName == "null" || projectName.empty()) {
    debug::THROW_ERR(
        "Failed load project, the name is missing in the settings file");
  }

  engine = Engine::createInstance();
  loadProject();

  lua = LuaState::create();
  lua->setPathsModules(
      std::format("./{}/?.lua;./res/modules/?.lua", projectName));

  lua->setGlobalUserData("__w__", window.get());

  lua->registerFunction("p_w_set_w", lua_projectWindow::setWidth);
  lua->registerFunction("p_w_set_h", lua_projectWindow::setHeight);
  lua->registerFunction("p_w_set_i", lua_projectWindow::setIcon);
  lua->registerFunction("p_w_set_t", lua_projectWindow::setTitle);

  lua->registerFunction("p_w_e_s_k", lua_projectWindow::event::getStateKey);
  lua->registerFunction("p_w_e_d_k", lua_projectWindow::event::getDownKey);
  lua->registerFunction("p_w_e_u_k", lua_projectWindow::event::getUpKey);
  lua->registerFunction("p_w_e_s_m_k", lua_projectWindow::event::getStateMouseKey);
  lua->registerFunction("p_w_e_d_m_k", lua_projectWindow::event::getDownMouseKey);
  lua->registerFunction("p_w_e_u_m_k", lua_projectWindow::event::getUpMouseKey);

  lua->runFile(std::format("./{}/{}", projectName, FILENAME_TO_SCRIPT_INIT));

  // debug::PRINT_WAR(lua->getPathsModules());
}

void Project::settings() {
  bool is_modified = false;
  toml::table config;

  try {
    config = toml::parse_file(PATH_TO_SETTINGS_FILE);
  } catch (const toml::parse_error &err) {
    debug::PRINT_WAR(
        std::format(
            "Error TOML file[path: ./settings.toml]: {}\n", err.description()));
  }

  // TABLE ENGINE
  if (!config.contains("engine") || !config["engine"].is_table()) {
    config.insert_or_assign("engine", toml::table{});
    is_modified = true;
  }

  if (auto *engine = config["engine"].as_table()) {
    if (!engine->contains("debug-enable")) {
      engine->insert("debug-enable", false);
      is_modified = true;
    }
    Engine::enableEngineDebug((*engine)["debug-enable"].value_or(false));

    if (!engine->contains("allocator-memory-debug")) {
      engine->insert("allocator-memory-debug", false);
      is_modified = true;
    }
    Engine::enableAllocatorMemoryDebug(
        (*engine)["allocator-memory-debug"].value_or(false));

    if (!engine->contains("vulkan-validation-enable")) {
      engine->insert("vulkan-validation-enable", false);
      is_modified = true;
    }
    Engine::enableVulkanValidation(
        (*engine)["vulkan-validation-enable"].value_or(false));
  }

  // TABLE PROJECT
  if (!config.contains("project") || !config["project"].is_table()) {
    config.insert_or_assign("project", toml::table{});
    is_modified = true;
  }

  if (auto *project = config["project"].as_table()) {
    if (!project->contains("name")) {
      project->insert("name", "null");
      is_modified = true;
    }
    projectName = (*project)["name"].value_or("null");
  }

  if (is_modified) {
    std::ofstream file{std::filesystem::path(PATH_TO_SETTINGS_FILE)};
    if (file.is_open()) {
      file << config;
    }
  }
}

void Project::loadProject() {
  if (!fs::is_directory(projectName)) {
    fs::create_directory(projectName);
  }

  bool is_modified = false;
  toml::table config;

  const std::string path = "./" + projectName + "/" + FILENAME_TO_PROJECT_INFO;

  try {
    config = toml::parse_file(path);
  } catch (const toml::parse_error &err) {
    debug::PRINT_WAR(
        std::format(
            "Error TOML file[path: {}]: {}\n", path, err.description()));
  }

  if (!config.contains("info") || !config["info"].is_table()) {
    config.insert_or_assign("info", toml::table{});
    is_modified = true;
  }

  if (auto *info = config["info"].as_table()) {
    if (!info->contains("name")) {
      info->insert("name", projectName);
      is_modified = true;
    }

    if (!info->contains("version")) {
      info->insert("version", "0.0.1");
      is_modified = true;
    }

    if (!info->contains("description")) {
      info->insert("description", "info:)");
      is_modified = true;
    }
  }

  WindowCreateInfo windowCreateInfo = {};
  if (!config.contains("window") || !config["window"].is_table()) {
    config.insert_or_assign("window", toml::table{});
    is_modified = true;
  }

  if (auto *info_window = config["window"].as_table()) {
    if (!info_window->contains("title")) {
      info_window->insert("title", projectName);
      is_modified = true;
    }
    windowCreateInfo.title = (*info_window)["title"].value_or("null");

    if (!info_window->contains("width")) {
      info_window->insert("width", 800);
      is_modified = true;
    }
    windowCreateInfo.width = (*info_window)["width"].value_or(100.0);

    if (!info_window->contains("height")) {
      info_window->insert("height", 600);
      is_modified = true;
    }
    windowCreateInfo.height = (*info_window)["height"].value_or(100.0);

    if (!info_window->contains("fullscreen")) {
      info_window->insert("fullscreen", false);
      is_modified = true;
    }
    windowCreateInfo.fullscreen = (*info_window)["fullscreen"].value_or(true);

    if (!info_window->contains("path-to-icon")) {
      info_window->insert("path-to-icon", "");
      is_modified = true;
    }

    const std::string titleWindow = (*info_window)["path-to-icon"].value_or("");
    if (!titleWindow.empty() || titleWindow != "null") {
      windowCreateInfo.pathToIcon =
          projectName + "/" + (*info_window)["path-to-icon"].value_or("");
    }
  }

  window = Window::create(windowCreateInfo);

  if (is_modified) {
    std::ofstream file{std::filesystem::path(path)};
    if (file.is_open()) {
      file << config;
    }
  }
}

} // namespace perEngine