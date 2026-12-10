#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

#include <lua.h>
#include <lauxlib.h>
#include <lualib.h>

#include "plugin.h"
#include "relay.h"
#include "player.h"
#include "game_state.h"
#include "server.h"

/* TODO:
 * Relay chat color codes as macro-enum-like
 * variables to Lua
 */

typedef struct {
  const char* name;
  const char* code;
} chat_color;

static const chat_color chat_colors[] {
  {"BLACK","&0"},
    {"DARKBLUE","&1"},
    {"DARKGREEN","&2"},
    {"DARKTEAL","&3"},
    {"DARKRED","&4"},
    {"PURPLE","&5"},
    {"GOLD","&6"},
    {"GRAY","&7"},
    {"DARKGRAY","&8"},
    {"BLUE","&9"},
    {"BRIGHTGREEN","&a"},
    {"TEAL","&b"},
    {"RED","&c"},
    {"PINK","&d"},
    {"YELLOW","&e"},
    {"WHITE","&f"}
};

static lua_State *lua = NULL;
pthread_mutex_t lua_lock = PTHREAD_MUTEX_INITIALIZER;

void lua_player_join(const char *username){
  pthread_mutex_lock(&lua_lock);

  lua_getglobal(lua, "on_player_join");

  if (lua_isfunction(lua, -1)) {
    lua_pushstring(lua, username);

    if (lua_pcall(lua, 1, 0, 0) != LUA_OK) {
      fprintf(stderr, "Lua error: %s\n", lua_tostring(lua, -1));
      lua_pop(lua, 1);
    }
  } else {
    lua_pop(lua, 1);
  }

  pthread_mutex_unlock(&lua_lock);
}

int lua_shout(lua_State *L){
  const char *message = luaL_checkstring(L, 1);
  broadcast_message("%s", message);
  return 0;
}

int lua_say(lua_State *L){
  const char* recipient_name = luaL_checkstring(L, 1);
  const char* message = luaL_checkstring(L, 2);
  for (size_t i=0;i<sizeof(players)/sizeof(players[0]);i++) {
    if(strcmp(recipient_name, players[i].username)==0) {
      send_message(players[i].sock, message);
    }
  }
  return 0;
}

void lua_init(void){
  lua = luaL_newstate();

  if (!lua) {
    fprintf(stderr, "ERROR: Failed to initialize Lua!\n");
    exit(EXIT_FAILURE);
  }

  luaL_openlibs(lua);
  lua_register(lua, "shout", lua_shout);
  lua_register(lua, "say", lua_say);

  size_t color_count = sizeof(chat_colors) / sizeof(chat_colors[0]);

  lua_newtable(L);
  for (size_t i = 0; i < color_count; i++) {
    lua_pushstring(L, chat_colors[i].code);
    lua_setfield(L, -2, chat_colors[i].name);
  }
  lua_setglobal(L, "colors");

  if (luaL_dofile(lua, "plugins.lua") != LUA_OK) {
    fprintf(stderr, "ERROR: Lua error: %s\n", lua_tostring(lua, -1));
    lua_pop(lua, 1);
  }
}
