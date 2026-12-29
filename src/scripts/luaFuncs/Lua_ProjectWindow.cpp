//
// Created by kisly on 14.12.2026.
//

#include "Lua_ProjectWindow.hpp"

#include "types/keys.hpp"

#include <window/Window.hpp>

extern "C" {
#include <lauxlib.h>
#include <lua.h>
#include <lualib.h>
}

namespace perEngine::lua_projectWindow {
int setWidth(lua_State *L) {
  const auto width = luaL_checknumber(L, -1);
  const auto *window = static_cast<Window *>(lua_touserdata(L, -2));
  window->setWidth(width);
  return 0;
}

int setHeight(lua_State *L) {
  const auto height = luaL_checknumber(L, -1);
  const auto *window = static_cast<Window *>(lua_touserdata(L, -2));
  window->setHeight(height);
  return 0;
}

int setTitle(lua_State *L) {
  const auto title = luaL_checkstring(L, -1);
  const auto *window = static_cast<Window *>(lua_touserdata(L, -2));
  window->setTitle(title);
  return 0;
}

int setIcon(lua_State *L) {
  const auto icon = luaL_checkstring(L, -1);
  const auto *window = static_cast<Window *>(lua_touserdata(L, -2));
  window->setIcon(icon);
  return 0;
}

namespace event {
int getStateKey(lua_State *L) {
  const auto event = static_cast<Window *>(lua_touserdata(L, -2))->event();
  const auto index = luaL_checknumber(L, -1);
  const auto flag = event->getStateKey(static_cast<KEY>(index));
  lua_pushboolean(L, flag);
  return 1;
}

int getDownKey(lua_State *L) {
  const auto event = static_cast<Window *>(lua_touserdata(L, -2))->event();
  const auto index = luaL_checknumber(L, -1);
  const auto flag = event->getDownKey(static_cast<KEY>(index));
  lua_pushboolean(L, flag);
  return 1;
}

int getUpKey(lua_State *L) {
  const auto event = static_cast<Window *>(lua_touserdata(L, -2))->event();
  const auto index = luaL_checknumber(L, -1);
  const auto flag = event->getUpKey(static_cast<KEY>(index));
  lua_pushboolean(L, flag);
  return 1;
}

int getStateMouseKey(lua_State *L) {
  const auto event = static_cast<Window *>(lua_touserdata(L, -2))->event();
  const auto index = luaL_checknumber(L, -1);
  const auto flag = event->getStateMouseKey(static_cast<MOUSE_BUTTON>(index));
  lua_pushboolean(L, flag);
  return 1;
}

int getDownMouseKey(lua_State *L) {
  const auto event = static_cast<Window *>(lua_touserdata(L, -2))->event();
  const auto index = luaL_checknumber(L, -1);
  const auto flag = event->getDownMouseKey(static_cast<MOUSE_BUTTON>(index));
  lua_pushboolean(L, flag);
  return 1;
}

int getUpMouseKey(lua_State *L) {
  const auto event = static_cast<Window *>(lua_touserdata(L, -2))->event();
  const auto index = luaL_checknumber(L, -1);
  const auto flag = event->getUpMouseKey(static_cast<MOUSE_BUTTON>(index));
  lua_pushboolean(L, flag);
  return 1;
}
} // namespace event

} // namespace perEngine::lua_projectWindow
