/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file DynamicLibrary.hpp
/// @author Alexandru Delegeanu
/// @version 1.3
/// @brief DLL utility class.
///

#pragma once

#include <filesystem>

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX // Prevent Windows.h from defining min/max macros
#endif
#include <windows.h>
#else
#include <dlfcn.h>
#endif

namespace Graphite::Common::Plugin {

#if defined(_WIN32)
using LibHandle = HMODULE;
#else
using LibHandle = void*;
#endif

class DynamicLibrary
{
private:
    DynamicLibrary(const char* path);

public:
    DynamicLibrary(std::string_view const path);
    DynamicLibrary(std::filesystem::path const& path);

    ~DynamicLibrary();

    void* getSymbol(std::string_view const name) const;
    bool isLoaded() const;

private:
    LibHandle handle;
};

} // namespace Graphite::Common::Plugin
