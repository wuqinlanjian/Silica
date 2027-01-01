#pragma once

// Client mods import by default. Only the implementation exports symbols.
#if !defined(_WIN32)
#define SILICA_API
#elif defined(SILICA_BUILDING_DLL)
#define SILICA_API __declspec(dllexport)
#else
#define SILICA_API __declspec(dllimport)
#endif
