//
// Created by kisly on 10.12.2026.
//

#ifndef TESTENGINE_LUASTATE_HPP
#define TESTENGINE_LUASTATE_HPP

#include "../exports/macro.hpp"
#include <memory>
#include <string>

typedef struct lua_State lua_State;

namespace perEngine {

class PER_ENGINE_API LuaState {
public:
  static std::unique_ptr<LuaState> create();

  ~LuaState();

  void setPathsModules(const std::string &paths) const;
  std::string getPathsModules() const;

  void runFile(const std::string &path) const;

  void setGlobalNum(const std::string &name, double num) const;
  void setGlobalUserData(const std::string &name, void* data) const;

  void registerFunction(const std::string &name, int(*func)(lua_State* L)) const;

  void getGlobal(const std::string &name) const;

  bool isFunction() const;

private:
  LuaState();

  lua_State *L = nullptr;
};

} // namespace perEngine

#endif // TESTENGINE_LUASTATE_HPP
