//
// Created by kisly on 10.12.2026.
//

#include "LuaState.hpp"
#include <debug/Logger.hpp>

extern "C" {
#include <lauxlib.h>
#include <lua.h>
#include <lualib.h>
}

namespace perEngine {
std::unique_ptr<LuaState> LuaState::create() {
  return std::unique_ptr<LuaState>(new LuaState());
}

LuaState::~LuaState() { lua_close(L); }

void LuaState::setPathsModules(const std::string &paths) const {
  lua_getglobal(L, "package");
  lua_pushstring(L, paths.c_str());
  lua_setfield(L, -2, "path");
  lua_pop(L, 1);
}

std::string LuaState::getPathsModules() const {
  lua_getglobal(L, "package");
  lua_getfield(L, -1, "path");

  std::string info;
  if (lua_isstring(L, -1)) {
    info = lua_tostring(L, -1);
  }

  lua_pop(L, 2);
  return info;
}

void LuaState::runFile(const std::string &path) const {
  if (luaL_dofile(L, path.c_str()) != LUA_OK) {
    debug::THROW_ERR(std::format("[Lua error] {}", lua_tostring(L, -1)));
    lua_pop(L, 1);
  }
}

void LuaState::setGlobalNum(const std::string &name, const double num) const {
  lua_pushnumber(L, num);
  lua_setglobal(L, name.c_str());
}

void LuaState::setGlobalUserData(const std::string &name, void *data) const {
  lua_pushlightuserdata(L, data);
  lua_setglobal(L, name.c_str());
}

void LuaState::registerFunction(
    const std::string &name, int (*func)(lua_State *L)) const {
  lua_pushcfunction(L, func);
  lua_setglobal(L, name.c_str());
}

void LuaState::getGlobal(const std::string &name) const {
  lua_getglobal(L, name.c_str());
}

bool LuaState::isFunction() const {
  return lua_isfunction(L, -1);
}

LuaState::LuaState() {
  L = luaL_newstate();
  if (L == nullptr) {
    debug::THROW_ERR("Failed create lua state");
  }

  luaL_openlibs(L);
}

} // namespace perEngine
