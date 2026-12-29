//
// Created by kisly on 14.12.2026.
//

#ifndef TESTENGINE_LUA_PROJECTWINDOW_HPP
#define TESTENGINE_LUA_PROJECTWINDOW_HPP

typedef struct lua_State lua_State;

namespace perEngine::lua_projectWindow {

int setWidth(lua_State *L);
int setHeight(lua_State *L);
int setTitle(lua_State *L);
int setIcon(lua_State *L);

namespace event {
int getStateKey(lua_State *L);
int getDownKey(lua_State *L);
int getUpKey(lua_State *L);

int getStateMouseKey(lua_State *L);
int getDownMouseKey(lua_State *L);
int getUpMouseKey(lua_State *L);
} // namespace event

} // namespace perEngine::lua_projectWindow

#endif // TESTENGINE_LUA_PROJECTWINDOW_HPP
