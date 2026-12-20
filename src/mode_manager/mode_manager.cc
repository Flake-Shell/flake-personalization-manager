/* Copyright (C) 2026 CharOfString <root@charofstring.cc>
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, version 3.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <https://www.gnu.org/licenses/>.
 * ----------------------------------------------------------------------------
 * Implementation of the mode manager.
 */

#include "src/mode_manager/mode_manager.h"

#include <gio/gio.h>
#include <glib-object.h>
#include <glib.h>
#include <fcntl.h>
#include <sys/wait.h>
#include <unistd.h>

#include <array>
#include <cerrno>
#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <sstream>
#include <string>
#include <vector>

#include "src/config_manager/config_manager.h"
#include "src/cursor_theme_manager/cursor_theme_manager.h"
#include "src/gtk_theme_manager/gtk_theme_manager.h"
#include "src/icon_theme_manager/icon_theme_manager.h"
#include "src/kvantum_theme_manager/kvantum_theme_manager.h"
#include "src/qt_theme_manager/qt_theme_manager.h"

namespace flake {
namespace personalization {
namespace manager {

namespace {
constexpr char KGSettingsSchema[] = "org.gnome.desktop.interface";
constexpr char KColorSchemeKey[] = "color-scheme";
constexpr char KDarkValue[] = "prefer-dark";
constexpr char KLightValue[] = "prefer-light";
constexpr char KModeConfigGroup[] = "mode";
constexpr char KModeKey[] = "mode";
constexpr char KAutoToggleKey[] = "auto_toggle";
constexpr char KLightTimeKey[] = "light_time";
constexpr char KDarkTimeKey[] = "dark_time";
constexpr char KLightMode[] = "light";
constexpr char KDarkMode[] = "dark";
constexpr int KDefaultLightTime = 700;
constexpr int KDefaultDarkTime = 1900;
constexpr char KCronStartMarker[] = "# >>> flake-personalization-manager >>>";
constexpr char KCronEndMarker[] = "# <<< flake-personalization-manager <<<";

// Reads a string value from gsettings.
std::string ReadSetting(const char* key, const char* fallback) {
  GSettings* settings = g_settings_new(KGSettingsSchema);
  gchar* value = g_settings_get_string(settings, key);
  std::string result = fallback;
  if (value != nullptr) {
    result = value;
  }
  g_free(value);
  g_object_unref(settings);
  return result;
}

// Writes a string value to gsettings.
bool WriteSetting(const char* key, const std::string& value) {
  GSettings* settings = g_settings_new(KGSettingsSchema);
  gboolean success = g_settings_set_string(settings, key, value.c_str());
  if (success != FALSE) {
    g_settings_apply(settings);

    // Sync GTK theme IMMEDIATELY.
    g_settings_sync();
  }
  g_object_unref(settings);
  return success != FALSE;
}

// Checks if an integer time is in HHMM 24-hour format.
bool IsValidTime(int time) {
  if (time < 0 || time > 2359) {
    return false;
  }
  int hour = time / 100;
  int minute = time % 100;
  return hour >= 0 && hour <= 23 && minute >= 0 && minute <= 59;
}

// Converts an HHMM integer time to minutes after midnight.
int ToMinutes(int time) {
  int hour = time / 100;
  int minute = time % 100;
  return (hour * 60) + minute;
}

// Returns the current local time as minutes after midnight.
int GetCurrentMinutes() {
  std::time_t now = std::time(nullptr);
  std::tm local_time{};
  localtime_r(&now, &local_time);
  return (local_time.tm_hour * 60) + local_time.tm_min;
}

// Returns true if the schedule indicates dark mode at the current time.
bool IsScheduledDarkMode(int light_time, int dark_time) {
  int light_minutes = ToMinutes(light_time);
  int dark_minutes = ToMinutes(dark_time);
  int now_minutes = GetCurrentMinutes();

  bool is_light = false;
  if (light_minutes < dark_minutes) {
    is_light = (now_minutes >= light_minutes) &&
               (now_minutes < dark_minutes);
  } else {
    is_light = (now_minutes >= light_minutes) ||
               (now_minutes < dark_minutes);
  }
  return !is_light;
}

// Returns the busctl executable path.
std::string GetBusctlPath() {
  constexpr std::array<const char*, 4> KCandidates = {
      "/usr/bin/busctl",
      "/bin/busctl",
      "/usr/sbin/busctl",
      "/sbin/busctl",
  };
  for (const char* candidate : KCandidates) {
    if (std::filesystem::exists(candidate)) {
      return candidate;
    }
  }
  return "busctl";
}

// Returns the user runtime directory.
std::string GetRuntimeDir() {
  const char* xdg_runtime_dir = std::getenv("XDG_RUNTIME_DIR");
  if (xdg_runtime_dir != nullptr) {
    std::string runtime_dir(xdg_runtime_dir);
    if (!runtime_dir.empty()) {
      return runtime_dir;
    }
  }
  return "/run/user/" + std::to_string(getuid());
}

// Builds one cron line that switches to the given mode.
std::string BuildCronLine(int time, const std::string& mode) {
  int hour = time / 100;
  int minute = time % 100;
  std::string runtime_dir = GetRuntimeDir();
  std::string command =
      "XDG_RUNTIME_DIR=" + runtime_dir +
      " DBUS_SESSION_BUS_ADDRESS=unix:path=" + runtime_dir + "/bus " +
      GetBusctlPath() +
      " --user call org.flake.PersonalizationManager "
      "/org/flake/PersonalizationManager org.flake.PersonalizationManager "
      "SetMode s " +
      mode + " >/dev/null 2>&1";
  return std::to_string(minute) + " " + std::to_string(hour) + " * * * " +
         command + "\n";
}

// Executes crontab with the given argument.
bool RunCrontabCommand(const std::string& argument,
                       const std::string& input) {
  int pipe_fds[2] = {-1, -1};
  if (pipe(pipe_fds) != 0) {
    return false;
  }

  pid_t pid = fork();
  if (pid < 0) {
    close(pipe_fds[0]);
    close(pipe_fds[1]);
    return false;
  }
  if (pid == 0) {
    char program[] = "crontab";
    std::string argument_copy = argument;
    char* const KArgs[] = {program, argument_copy.data(), nullptr};
    close(pipe_fds[1]);
    if (argument == "-") {
      dup2(pipe_fds[0], STDIN_FILENO);
    }
    close(pipe_fds[0]);
    execvp(program, KArgs);
    _exit(127);
  }

  close(pipe_fds[0]);
  bool ok = true;
  if (argument == "-") {
    std::size_t offset = 0;
    while (offset < input.size()) {
      std::string remaining = input.substr(offset);
      ssize_t written = write(pipe_fds[1], remaining.data(),
                              remaining.size());
      if (written < 0) {
        if (errno == EINTR) {
          continue;
        }
        ok = false;
        break;
      }
      offset += static_cast<std::size_t>(written);
    }
  }
  close(pipe_fds[1]);

  int status = 0;
  waitpid(pid, &status, 0);
  if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) {
    ok = false;
  }
  return ok;
}

// Reads the current user crontab.
std::string ReadCrontab() {
  int pipe_fds[2] = {-1, -1};
  if (pipe(pipe_fds) != 0) {
    return "";
  }

  pid_t pid = fork();
  if (pid < 0) {
    close(pipe_fds[0]);
    close(pipe_fds[1]);
    return "";
  }
  if (pid == 0) {
    char program[] = "crontab";
    char list_flag[] = "-l";
    char* const KArgs[] = {program, list_flag, nullptr};
    close(pipe_fds[0]);
    dup2(pipe_fds[1], STDOUT_FILENO);
    close(pipe_fds[1]);
    int devnull = open("/dev/null", O_WRONLY);  // NOLINT
    if (devnull >= 0) {
      dup2(devnull, STDERR_FILENO);
      close(devnull);
    }
    execvp(program, KArgs);
    _exit(127);
  }

  close(pipe_fds[1]);
  std::string content;
  std::array<char, 256> buffer{};
  ssize_t bytes_read = 0;
  while ((bytes_read = read(pipe_fds[0], buffer.data(), buffer.size())) > 0) {
    content.append(buffer.data(), static_cast<std::size_t>(bytes_read));
  }
  close(pipe_fds[0]);
  int status = 0;
  waitpid(pid, &status, 0);
  return content;
}

// Writes the user crontab.
bool WriteCrontab(const std::string& content) {
  return RunCrontabCommand("-", content);
}

// Removes our cron block from the given crontab content.
std::string RemoveCronBlock(const std::string& content) {
  std::istringstream input(content);
  std::ostringstream output;
  std::string line;
  bool in_block = false;
  while (std::getline(input, line)) {
    if (line == KCronStartMarker) {
      in_block = true;
      continue;
    }
    if (in_block) {
      if (line == KCronEndMarker) {
        in_block = false;
      }
      continue;
    }
    output << line << '\n';
  }
  return output.str();
}

// Installs our cron jobs into the user crontab.
bool InstallCronJobs(int light_time, int dark_time) {
  std::string content = RemoveCronBlock(ReadCrontab());
  if (!content.empty() && content.back() != '\n') {
    content += '\n';
  }
  content += KCronStartMarker;
  content += '\n';
  content += BuildCronLine(light_time, KLightMode);
  content += BuildCronLine(dark_time, KDarkMode);
  content += KCronEndMarker;
  content += '\n';
  return WriteCrontab(content);
}

// Removes our cron jobs from the user crontab.
bool RemoveCronJobs() {
  std::string content = ReadCrontab();
  if (content.find(KCronStartMarker) == std::string::npos) {
    return true;
  }
  std::string updated = RemoveCronBlock(content);
  if (updated.empty()) {
    return RunCrontabCommand("-r", "");
  }
  return WriteCrontab(updated);
}
}  // namespace

ModeManager::ModeManager(ConfigManager* config,
                         GtkThemeManager* gtk_manager,
                         IconThemeManager* icon_manager,
                         CursorThemeManager* cursor_manager,
                         QtThemeManager* qt_manager,
                         KvantumThemeManager* kvantum_manager)
    : config_(config),
      gtk_manager_(gtk_manager),
      icon_manager_(icon_manager),
      cursor_manager_(cursor_manager),
      qt_manager_(qt_manager),
      kvantum_manager_(kvantum_manager) {}  // NOLINT

bool ModeManager::Initialize() {
  if (config_ == nullptr) {
    return false;
  }

  std::string current_scheme = ReadSetting(KColorSchemeKey, "");
  std::string default_mode =
      (current_scheme == KDarkValue) ? KDarkMode : KLightMode;
  std::string configured_mode =
      config_->GetString(KModeConfigGroup, KModeKey, default_mode);
  if (configured_mode != KLightMode && configured_mode != KDarkMode) {
    configured_mode = default_mode;
  }

  auto_toggle_enabled_ =
      config_->GetString(KModeConfigGroup, KAutoToggleKey, "false") == "true";
  light_time_ =
      config_->GetInt(KModeConfigGroup, KLightTimeKey, KDefaultLightTime);
  dark_time_ =
      config_->GetInt(KModeConfigGroup, KDarkTimeKey, KDefaultDarkTime);
  if (!IsValidTime(light_time_)) {
    light_time_ = KDefaultLightTime;
  }
  if (!IsValidTime(dark_time_)) {
    dark_time_ = KDefaultDarkTime;
  }

  bool is_dark = configured_mode == KDarkMode;
  if (auto_toggle_enabled_) {
    is_dark = IsScheduledDarkMode(light_time_, dark_time_);
  }
  dark_mode_ = is_dark;

  std::string mode_value = is_dark ? KDarkMode : KLightMode;
  bool saved = config_->SetString(KModeConfigGroup, KModeKey, mode_value);
  bool auto_saved = config_->SetString(
      KModeConfigGroup, KAutoToggleKey,
      auto_toggle_enabled_ ? "true" : "false");
  bool light_saved =
      config_->SetInt(KModeConfigGroup, KLightTimeKey, light_time_);
  bool dark_saved =
      config_->SetInt(KModeConfigGroup, KDarkTimeKey, dark_time_);
  bool cron_updated = true;
  if (auto_toggle_enabled_) {
    cron_updated = InstallCronJobs(light_time_, dark_time_);
  } else {
    cron_updated = RemoveCronJobs();
  }
  bool scheme_set = WriteSetting(
      KColorSchemeKey, is_dark ? KDarkValue : KLightValue);
  return saved && auto_saved && light_saved && dark_saved && cron_updated &&
         scheme_set;
}

std::string ModeManager::GetMode() const {
  return dark_mode_ ? KDarkMode : KLightMode;
}

bool ModeManager::SetMode(const std::string& mode) {
  bool is_dark = false;
  if (mode == KDarkMode) {
    is_dark = true;
  } else if (mode == KLightMode) {
    is_dark = false;
  } else {
    return false;
  }

  dark_mode_ = is_dark;

  bool saved = true;
  if (config_ != nullptr) {
    saved = config_->SetString(KModeConfigGroup, KModeKey, mode);
  }
  bool scheme_set =
      WriteSetting(KColorSchemeKey, is_dark ? KDarkValue : KLightValue);
  bool applied = ApplyAllThemeManagers();
  return saved && scheme_set && applied;
}

bool ModeManager::GetAutoToggleEnabled() const {
  return auto_toggle_enabled_;
}

bool ModeManager::SetAutoToggleEnabled(bool enabled) {
  auto_toggle_enabled_ = enabled;

  bool saved = true;
  if (config_ != nullptr) {
    saved = config_->SetString(
        KModeConfigGroup, KAutoToggleKey, enabled ? "true" : "false");
  }
  if (!saved) {
    return false;
  }
  if (enabled) {
    bool installed = InstallCronJobs(light_time_, dark_time_);
    bool applied = ApplyScheduledMode();
    return installed && applied;
  }
  return RemoveCronJobs();
}

int ModeManager::GetLightTime() const {
  return light_time_;
}

int ModeManager::GetDarkTime() const {
  return dark_time_;
}

bool ModeManager::SetAutoToggleSchedule(int light_time, int dark_time) {
  if (!IsValidTime(light_time) || !IsValidTime(dark_time)) {
    return false;
  }

  light_time_ = light_time;
  dark_time_ = dark_time;

  bool light_saved =
      config_ != nullptr &&
      config_->SetInt(KModeConfigGroup, KLightTimeKey, light_time);
  bool dark_saved =
      config_ != nullptr &&
      config_->SetInt(KModeConfigGroup, KDarkTimeKey, dark_time);
  if (!light_saved || !dark_saved) {
    return false;
  }
  if (auto_toggle_enabled_) {
    bool installed = InstallCronJobs(light_time_, dark_time_);
    bool applied = ApplyScheduledMode();
    return installed && applied;
  }
  return true;
}

bool ModeManager::ApplyScheduledMode() {
  bool is_dark = IsScheduledDarkMode(light_time_, dark_time_);
  dark_mode_ = is_dark;

  std::string mode_value = is_dark ? KDarkMode : KLightMode;
  bool saved = true;
  if (config_ != nullptr) {
    saved = config_->SetString(KModeConfigGroup, KModeKey, mode_value);
  }
  bool scheme_set =
      WriteSetting(KColorSchemeKey, is_dark ? KDarkValue : KLightValue);
  bool applied = ApplyAllThemeManagers();
  return saved && scheme_set && applied;
}

bool ModeManager::ApplyAllThemeManagers() const {
  bool result = true;
  if (gtk_manager_ != nullptr) {
    result = gtk_manager_->ApplyActiveTheme() && result;
  }
  if (icon_manager_ != nullptr) {
    result = icon_manager_->ApplyActiveTheme() && result;
  }
  if (cursor_manager_ != nullptr) {
    result = cursor_manager_->ApplyActiveTheme() && result;
  }
  if (qt_manager_ != nullptr) {
    result = qt_manager_->ApplyActiveThemes() && result;
  }
  if (kvantum_manager_ != nullptr) {
    result = kvantum_manager_->ApplyActiveTheme() && result;
  }
  return result;
}

}  // namespace manager
}  // namespace personalization
}  // namespace flake
