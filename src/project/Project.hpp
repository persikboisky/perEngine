//
// Created by kisly on 08.12.2026.
//

#ifndef TESTENGINE_PROJECT_HPP
#define TESTENGINE_PROJECT_HPP

#include "../exports/macro.hpp"
#include <memory>
#include <string>

namespace perEngine {

class Window;
class Engine;
class LuaState;
class PER_ENGINE_API Project {
public:
  static std::unique_ptr<Project> create();
  ~Project();

  void run() const;

private:
  Project();

  void settings();
  void loadProject();

  std::unique_ptr<Engine> engine;
  std::unique_ptr<Window> window;
  std::unique_ptr<LuaState> lua;
  std::string projectName;

  bool flagIsOnProjectUpdate = false;
};

} // namespace perEngine

#endif // TESTENGINE_PROJECT_HPP
