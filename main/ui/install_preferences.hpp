#pragma once

#include <cstdlib>
#include <filesystem>
#include <fcntl.h>
#include <string>
#include <unistd.h>

namespace appstore_ui {
inline std::string install_preference_path(const char *name)
{
    const char *home = std::getenv("HOME");
    return std::string(home ? home : "/home/pi") + "/.config/cardputerzero-appstore/" + name;
}
inline bool install_preference_enabled(const char *name, bool default_value = true)
{
    const bool disabled = ::access(install_preference_path((std::string(name) + "-off").c_str()).c_str(), F_OK) == 0;
    const bool enabled = ::access(install_preference_path((std::string(name) + "-on").c_str()).c_str(), F_OK) == 0;
    return enabled ? true : disabled ? false : default_value;
}
inline bool set_install_preference(const char *name, bool enabled, bool default_value = true)
{
    const std::string on = install_preference_path((std::string(name) + "-on").c_str());
    const std::string off = install_preference_path((std::string(name) + "-off").c_str());
    std::error_code error;
    std::filesystem::create_directories(std::filesystem::path(on).parent_path(), error);
    if (error) return false;
    ::unlink(on.c_str()); ::unlink(off.c_str());
    const std::string &target = enabled == default_value ? std::string() : (enabled ? on : off);
    if (target.empty()) return true;
    const int fd = ::open(target.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0600);
    if (fd < 0) return false;
    const bool ok = ::fsync(fd) == 0;
    ::close(fd);
    return ok;
}
inline bool install_warning_enabled() { return install_preference_enabled("install-warning", true); }
inline bool root_auth_prompt_enabled() { return install_preference_enabled("root-auth-prompt", true); }
inline bool auto_refresh_enabled() { return install_preference_enabled("auto-refresh", true); }
}
