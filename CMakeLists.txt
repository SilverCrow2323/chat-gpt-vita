cmake_minimum_required(VERSION 3.16)
if(NOT DEFINED ENV{VITASDK})
    message(FATAL_ERROR "VITASDK is not set. Install VitaSDK and export VITASDK.")
endif()
include("$ENV{VITASDK}/share/vita.cmake" REQUIRED)
project(ChatGPTVita C)
set(VITA_APP_NAME "ChatGPT Vita")
set(VITA_TITLEID "CGVT00001")
set(VITA_VERSION "01.00")
find_path(LUAJIT_INCLUDE_DIR lua.h
    PATHS "$ENV{VITASDK}/arm-vita-eabi/include/luajit-2.1" "$ENV{VITASDK}/arm-vita-eabi/include"
    REQUIRED)
find_library(LUAJIT_LIBRARY NAMES luajit-5.1 luajit PATHS "$ENV{VITASDK}/arm-vita-eabi/lib" REQUIRED)
add_executable(${PROJECT_NAME}.elf src/main.c src/dlfcn_stub.c native/auth/siwc.c native/auth/siwc_crypto.c native/auth/siwc_storage.c native/auth/siwc_listener.c native/auth/siwc_flow.c native/auth/siwc_token_response.c native/auth/siwc_jwt.c native/chat/responses.c native/json/json_token.c native/ui/ime.c native/ui/notification.c native/net/http_client.c)
target_include_directories(${PROJECT_NAME}.elf PRIVATE ${LUAJIT_INCLUDE_DIR})
target_compile_options(${PROJECT_NAME}.elf PRIVATE -Wall -Wextra -Wpedantic -O2)
target_link_libraries(${PROJECT_NAME}.elf vita2d ${LUAJIT_LIBRARY} mbedcrypto -Wl,--whole-archive pthread -Wl,--no-whole-archive m SceCtrl_stub SceDisplay_stub SceGxm_stub SceSysmem_stub ScePgf_stub SceLibKernel_stub SceIofilemgr_stub SceKernelThreadMgr_stub SceSysmodule_stub ScePower_stub SceAppMgr_stub SceCommonDialog_stub SceIme_stub SceAppUtil_stub SceHttp_stub SceNotificationUtil_stub SceNet_stub SceNetCtl_stub SceSsl_stub)
vita_create_self(${PROJECT_NAME}.self ${PROJECT_NAME}.elf)
vita_create_vpk(${PROJECT_NAME}.vpk ${VITA_TITLEID} ${PROJECT_NAME}.self
    VERSION ${VITA_VERSION}
    NAME ${VITA_APP_NAME}
    FILE assets/main.lua assets/main.lua)
