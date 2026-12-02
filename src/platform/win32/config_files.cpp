#include "config_files.hpp"

#include <filesystem>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

#include <windows.h>

#include "resources/resource.h"
#include "utils/ini_reader.hpp"

namespace glyphbird::win32 {

std::string_view LoadBuiltInConfig(HINSTANCE instance) {
    const HRSRC resource = FindResourceW(instance, MAKEINTRESOURCEW(IDR_CONFIG_PROFILE), RT_RCDATA);
    if (resource == nullptr) {
        throw std::runtime_error("The built-in config profile was not found");
    }
    const HGLOBAL loaded = LoadResource(instance, resource);
    if (loaded == nullptr) {
        throw std::runtime_error("Could not load the built-in config profile");
    }
    const auto* data = static_cast<const char*>(LockResource(loaded));
    if (data == nullptr) {
        throw std::runtime_error("Could not access the built-in config profile");
    }
    return {data, SizeofResource(instance, resource)};
}

ConfigOverridePaths GetConfigOverridePaths(std::string_view profile) {
    const DWORD size = GetEnvironmentVariableW(L"LOCALAPPDATA", nullptr, 0);
    if (size == 0) {
        return {};
    }
    std::wstring local_app_data(size, L'\0');
    const DWORD length = GetEnvironmentVariableW(L"LOCALAPPDATA", local_app_data.data(), size);
    if (length == 0 || length >= size) {
        return {};
    }
    local_app_data.resize(length);

    std::string file_name(profile);
    file_name += ".ini";
    const auto config_root = std::filesystem::path(local_app_data) / L"Glyphbird";
    return {config_root / L"config" / file_name, config_root / L"features" / file_name};
}

utils::IniEntries ReadConfigOverrides(const ConfigOverridePaths& paths) {
    if (auto overrides = utils::ReadIniFile(paths.current)) {
        return std::move(*overrides);
    }
    return utils::ReadIniFile(paths.legacy).value_or(utils::IniEntries{});
}

}  // namespace glyphbird::win32
