#ifndef HOD_CLIENT_VERSION_H
#define HOD_CLIENT_VERSION_H

#ifndef HOD_VERSION
#define HOD_VERSION "dev"
#endif

#if defined(__EMSCRIPTEN__)
#define HOD_PLATFORM "web"
#elif defined(_WIN32)
#define HOD_PLATFORM "windows"
#elif defined(__APPLE__)
#define HOD_PLATFORM "macos"
#elif defined(__ANDROID__)
#define HOD_PLATFORM "android"
#elif defined(__linux__)
#define HOD_PLATFORM "linux"
#else
#define HOD_PLATFORM "other"
#endif

#define HOD_CLIENT_PRODUCT "HeroesOfDragonAge/"
#define HOD_CLIENT_HEADER_NAME "X-Hod-Client"
#define HOD_CLIENT_HEADER HOD_CLIENT_HEADER_NAME ": " HOD_CLIENT_PRODUCT HOD_VERSION " " HOD_PLATFORM

#endif
