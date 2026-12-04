#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <psp2/ctrl.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/kernel/clib.h>
#include <vita2d.h>
#include <psp2/io/stat.h>
#include "../native/auth/siwc_storage.h"
#include "../native/ui/ime.h"
#include "../native/auth/siwc.h"
#include "../native/auth/siwc_flow.h"
#include <lua.h>
#include <lauxlib.h>
#include <lualib.h>

static lua_State *g_lua;
static vita2d_pgf *g_font;
static char g_host_id[SIWC_HOST_ID_LENGTH + 1];
static char g_action_status[256];
static int session_ready(void) {
    char access_token[4096];
    int ok = siwc_credentials_get_access_token(access_token, sizeof(access_token)) == 0;
    memset(access_token, 0, sizeof(access_token));
    return ok;
}

static int l_vita_rect(lua_State *L) {
    float x=(float)luaL_checknumber(L,1), y=(float)luaL_checknumber(L,2);
    float w=(float)luaL_checknumber(L,3), h=(float)luaL_checknumber(L,4);
    uint32_t color=(uint32_t)luaL_checkinteger(L,5);
    vita2d_draw_rectangle(x,y,w,h,color);
    return 0;
}
static int l_vita_input(lua_State *L) {
    const char *title = luaL_optstring(L, 1, "ChatGPT Vita");
    const char *initial = luaL_optstring(L, 2, "");
    char value[SIWC_MAX_VALUE];
    int rc = vita_ime_input(value, sizeof(value), title, initial);
    if (rc == 0) { lua_pushstring(L, value); memset(value, 0, sizeof(value)); return 1; }
    memset(value, 0, sizeof(value));
    if (rc == 1) lua_pushnil(L); else lua_pushnil(L);
    return 1;
}
static int l_vita_sign_in(lua_State *L) {
    if (!g_host_id[0]) lua_pushstring(L, "Installation identity is unavailable - check ux0 storage");
    else if (session_ready()) lua_pushstring(L, "ChatGPT account is already connected");
    else if (siwc_flow_start(g_host_id) == 0) lua_pushstring(L, "Opening official ChatGPT sign-in. Return to this app after login.");
    else lua_pushstring(L, "Could not start sign-in. Check Wi-Fi and ux0 storage.");
    return 1;
}
static int l_vita_authenticated(lua_State *L) {
    lua_pushboolean(L, session_ready());
    return 1;
}
static int l_vita_text(lua_State *L) {
    float x=(float)luaL_checknumber(L,1), y=(float)luaL_checknumber(L,2);
    float scale=(float)luaL_checknumber(L,3);
    uint32_t color=(uint32_t)luaL_checkinteger(L,4);
    const char *value=luaL_checkstring(L,5);
    vita2d_pgf_draw_text(g_font,(int)x,(int)y,color,scale,value);
    return 0;
}
static void register_vita_api(lua_State *L) {
    lua_newtable(L);
    lua_pushcfunction(L,l_vita_rect); lua_setfield(L,-2,"rect");
    lua_pushcfunction(L,l_vita_input); lua_setfield(L,-2,"input");
    lua_pushcfunction(L,l_vita_sign_in); lua_setfield(L,-2,"sign_in");
    lua_pushcfunction(L,l_vita_authenticated); lua_setfield(L,-2,"authenticated");
    lua_pushcfunction(L,l_vita_text); lua_setfield(L,-2,"text");
    lua_setglobal(L,"vita");
}
static void draw_frontend(int screen,int selected,const char *status) {
    if (!g_lua) return;
    lua_getglobal(g_lua,"UI");
    if (!lua_istable(g_lua,-1)) { lua_pop(g_lua,1); return; }
    lua_getfield(g_lua,-1,"draw");
    if (!lua_isfunction(g_lua,-1)) { lua_pop(g_lua,2); return; }
    lua_pushinteger(g_lua,screen);
    lua_pushinteger(g_lua,selected);
    lua_pushstring(g_lua,status ? status : "");
    if (lua_pcall(g_lua,3,0,0)!=0) {
        const char *error=lua_tostring(g_lua,-1);
        vita2d_pgf_draw_text(g_font,28,510,RGBA8(255,90,90,255),0.8f,error ? error : "Lua frontend error");
        lua_pop(g_lua,1);
    }
    lua_pop(g_lua,1);
}
int main(int argc,char *argv[]) {
    (void)argc; (void)argv;
    sceCtrlSetSamplingMode(SCE_CTRL_MODE_ANALOG);
    vita2d_init();
    vita2d_set_clear_color(RGBA8(12,16,25,255));
    g_font=vita2d_load_default_pgf();
    g_lua=luaL_newstate();
    if (g_lua) {
        luaL_openlibs(g_lua);
        register_vita_api(g_lua);
        if (luaL_dofile(g_lua,"app0:assets/main.lua")!=0) {
            const char *error=lua_tostring(g_lua,-1);
            sceClibPrintf("ChatGPT Vita Lua: %s\n",error ? error : "load failed");
            lua_pop(g_lua,1);
        }
    }
    (void)sceIoMkdir("ux0:data/ChatGPTVita", 0777);
    int host_ready = siwc_load_or_create_host_id("ux0:data/ChatGPTVita/host_id.txt", g_host_id, sizeof(g_host_id)) == 0;
    int screen=0,selected=0;
    const char *status=host_ready ? "Installation identity ready - sign-in is not connected yet" : "Cannot save installation identity - check ux0 storage";
    uint32_t previous=0;
    for (;;) {
        SceCtrlData pad; memset(&pad,0,sizeof(pad));
        sceCtrlPeekBufferPositive(0,&pad,1);
        uint32_t pressed=pad.buttons & ~previous; previous=pad.buttons;
        if ((pad.buttons & (SCE_CTRL_SELECT|SCE_CTRL_START))==(SCE_CTRL_SELECT|SCE_CTRL_START)) break;
        if (pressed&SCE_CTRL_UP) selected=(selected+2)%3;
        if (pressed&SCE_CTRL_DOWN) selected=(selected+1)%3;
        if (pressed&SCE_CTRL_CROSS) {
            if ((screen == 1 || screen == 3) && g_lua) {
                lua_getglobal(g_lua, "UI");
                if (lua_istable(g_lua, -1)) {
                    lua_getfield(g_lua, -1, "action");
                    if (lua_isfunction(g_lua, -1)) {
                        lua_pushinteger(g_lua, screen);
                        lua_pushinteger(g_lua, selected);
                        if (lua_pcall(g_lua, 2, 1, 0) == 0) {
                            const char *message = lua_tostring(g_lua, -1);
                            snprintf(g_action_status, sizeof(g_action_status), "%s", message ? message : "Action completed");
                        } else {
                            snprintf(g_action_status, sizeof(g_action_status), "Frontend action failed");
                        }
                        lua_pop(g_lua, 1);
                    } else { lua_pop(g_lua, 1); }
                }
                lua_pop(g_lua, 1);
                status = g_action_status[0] ? g_action_status : "Choose an action with CROSS";
            } else if (screen == 1 || screen == 3) {
                status = "Lua frontend is unavailable";
            } else {
                screen=selected+1;
                if (screen==1) status="New chat - CROSS opens the Vita keyboard";
                else if (screen==2) status="Conversation history - local drafts";
                else status="Settings - account and language options";
            }
        }
        if (pressed&SCE_CTRL_CIRCLE) { screen=0; status="Frontend ready"; }
        siwc_flow_state_t auth_state = siwc_flow_poll();
        if (auth_state == SIWC_FLOW_CODE_RECEIVED) {
            status = siwc_flow_exchange() == 0
                ? "ChatGPT account connected. Tokens stay in memory; sign-in is needed after restart."
                : "Sign-in failed: token exchange or identity verification rejected.";
        } else if (auth_state == SIWC_FLOW_ERROR) {
            status = "Sign-in callback rejected or browser flow failed. Please retry.";
        }
        vita2d_start_drawing(); vita2d_clear_screen();
        if (g_font) draw_frontend(screen,selected,status);
        vita2d_end_drawing(); vita2d_swap_buffers();
        sceKernelDelayThread(16000);
    }
    if (g_lua) lua_close(g_lua);
    vita2d_fini();
    sceKernelExitProcess(0);
    return 0;
}
