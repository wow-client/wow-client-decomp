#include "RealmConfig.h"
#include <cstdint>
#include "Engine/Source/FrameScript/FrameScript.h"
#include "Engine/Source/FrameScript/FrameScript_Object.h"
#include "Engine/Source/Storm/H/storm.h"
#include "Engine/Source/lua-5.1/src/lauxlib.h"
#include "Engine/Source/lua-5.1/src/lua.h"
#include "WoW/Source/Glue/CGlueMgr.h"
#include "WoW/Source/WowSvcs/WowSvcsClient/ClientServices.h"

// Forward declarations for helper functions
static const char* StringValue(lua_State* L, int32_t index, const char* defaultValue);

static int32_t Script_RealmConfigOpenWindow(lua_State* L) {
    CRealmConfig::OpenRealmConfigWindow();
    return 0;
}

static int32_t Script_RealmConfigCloseWindow(lua_State* L) {
    CRealmConfig::CloseRealmConfigWindow();
    return 0;
}

static int32_t Script_RealmConfigGetRealmListServer(lua_State* L) {
    const char* result = CRealmConfig::GetRealmListServer();
    lua_pushstring(L, result);
    return 1;
}

static int32_t Script_RealmConfigGetBattleNetServer(lua_State* L) {
    const char* result = CRealmConfig::GetBattleNetServer();
    lua_pushstring(L, result);
    return 1;
}

static int32_t Script_RealmConfigGetPortal(lua_State* L) {
    const char* result = CRealmConfig::GetPortal();
    lua_pushstring(L, result);
    return 1;
}

static int32_t Script_RealmConfigSetRealmListServer(lua_State* L) {
    const char* address = StringValue(L, 1, "");
    CRealmConfig::SetRealmListServer(address);
    return 0;
}

static int32_t Script_RealmConfigSetBattleNetServer(lua_State* L) {
    const char* address = StringValue(L, 1, "");
    CRealmConfig::SetBattleNetServer(address);
    return 0;
}

static int32_t Script_RealmConfigSetPortal(lua_State* L) {
    const char* portal = StringValue(L, 1, "");
    CRealmConfig::SetPortal(portal);
    return 0;
}

static int32_t Script_RealmConfigPingRealmServer(lua_State* L) {
    const char* address = StringValue(L, 1, nullptr);
    CRealmConfig::PingRealmServer(address);
    return 0;
}

static int32_t Script_RealmConfigGetRealmPing(lua_State* L) {
    lua_pushnumber(L, CRealmConfig::GetRealmPing());
    return 1;
}

static int32_t Script_RealmConfigSave(lua_State* L) {
    const char* address = StringValue(L, 1, nullptr);
    lua_pushnumber(L, CRealmConfig::SaveConfiguration(address) ? 1 : 0);
    return 1;
}

static int32_t Script_RealmConfigIsWindowOpen(lua_State* L) {
    lua_pushnumber(L, CRealmConfig::IsConfigWindowOpen());
    return 1;
}

// Helper function to get string value from Lua stack
static const char* StringValue(lua_State* L, int32_t index, const char* defaultValue) {
    if (lua_isstring(L, index)) {
        return lua_tostring(L, index);
    }
    return defaultValue;
}

// STATIC
static FrameScript_Method s_scriptFunctions[] = {
    { "RealmConfigOpenWindow", &Script_RealmConfigOpenWindow },
    { "RealmConfigCloseWindow", &Script_RealmConfigCloseWindow },
    { "RealmConfigGetRealmListServer", &Script_RealmConfigGetRealmListServer },
    { "RealmConfigGetBattleNetServer", &Script_RealmConfigGetBattleNetServer },
    { "RealmConfigGetPortal", &Script_RealmConfigGetPortal },
    { "RealmConfigSetRealmListServer", &Script_RealmConfigSetRealmListServer },
    { "RealmConfigSetBattleNetServer", &Script_RealmConfigSetBattleNetServer },
    { "RealmConfigSetPortal", &Script_RealmConfigSetPortal },
    { "RealmConfigSave", &Script_RealmConfigSave },
    { "RealmConfigIsWindowOpen", &Script_RealmConfigIsWindowOpen },
    { "RealmConfigPingRealmServer", &Script_RealmConfigPingRealmServer },
    { "RealmConfigGetRealmPing", &Script_RealmConfigGetRealmPing },
};

void RealmConfigRegisterScriptFunctions() {
    for (uint32_t i = 0; i < sizeof(s_scriptFunctions) / sizeof(s_scriptFunctions[0]); i++) {
        FrameScript_RegisterFunction(s_scriptFunctions[i].m_name, s_scriptFunctions[i].m_method);
    }
}

void RealmConfigUnregisterScriptFunctions() {
    for (uint32_t i = 0; i < sizeof(s_scriptFunctions) / sizeof(s_scriptFunctions[0]); i++) {
        FrameScript_UnregisterFunction(s_scriptFunctions[i].m_name);
    }
}
