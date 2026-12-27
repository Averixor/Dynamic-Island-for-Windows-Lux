// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Averixor and contributors.
// See LICENSE, LICENSE-MIT and NOTICE in the repository root.

#include "autostart.h"

#include "logging.h"

#include <windows.h>

#include <string>
#include <vector>

namespace {
constexpr wchar_t kRunKey[] = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
constexpr wchar_t kApprovedKey[] =
    L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\StartupApproved\\Run";
constexpr wchar_t kValueName[] = L"DynamicIslandLux";
// Historical / mistaken names that must not leave a second Run entry for the same exe.
constexpr wchar_t kLegacyRunNames[][32] = {
    L"Dynamic Island Lux",
    L"DynamicIsland",
};

std::wstring ExePath() {
  std::wstring path(MAX_PATH, L'\0');
  for (;;) {
    const DWORD n = GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));
    if (n == 0) {
      return {};
    }
    if (n < path.size()) {
      path.resize(n);
      return path;
    }
    if (path.size() >= 32768) {
      return {};
    }
    path.resize(path.size() * 2);
  }
}

std::wstring QuotedExeCommand() {
  const std::wstring exe = ExePath();
  if (exe.empty()) {
    return {};
  }
  return L"\"" + exe + L"\" --minimized";
}

std::wstring UnquoteExeFromCommand(const std::wstring& command) {
  if (command.size() >= 2 && command[0] == L'"') {
    const size_t end = command.find(L'"', 1);
    if (end != std::wstring::npos) {
      return command.substr(1, end - 1);
    }
  }
  const size_t space = command.find(L' ');
  if (space == std::wstring::npos) {
    return command;
  }
  return command.substr(0, space);
}

bool PathsEqual(const std::wstring& left, const std::wstring& right) {
  if (left.empty() || right.empty()) {
    return false;
  }
  return _wcsicmp(left.c_str(), right.c_str()) == 0;
}

bool DeleteRegistryValue(HKEY root, const wchar_t* subkey, const wchar_t* name) {
  HKEY key = nullptr;
  if (RegOpenKeyExW(root, subkey, 0, KEY_SET_VALUE, &key) != ERROR_SUCCESS) {
    return true;
  }
  const LONG rc = RegDeleteValueW(key, name);
  RegCloseKey(key);
  return rc == ERROR_SUCCESS || rc == ERROR_FILE_NOT_FOUND;
}

bool DeleteStartupApproved() {
  return DeleteRegistryValue(HKEY_CURRENT_USER, kApprovedKey, kValueName);
}

bool ReadApprovedDisabled() {
  HKEY key = nullptr;
  if (RegOpenKeyExW(HKEY_CURRENT_USER, kApprovedKey, 0, KEY_READ, &key) != ERROR_SUCCESS) {
    return false;
  }
  BYTE data[12] = {};
  DWORD type = 0;
  DWORD size = sizeof(data);
  const LONG rc = RegQueryValueExW(key, kValueName, nullptr, &type, data, &size);
  RegCloseKey(key);
  if (rc != ERROR_SUCCESS || type != REG_BINARY || size < 1) {
    return false;
  }
  // StartupApproved first byte: 0x02 = enabled, 0x03 = disabled (Task Manager).
  // Odd low bit ⇒ disabled.
  return (data[0] & 0x01) != 0;
}

bool WriteStartupApproved(bool enabled) {
  HKEY key = nullptr;
  if (RegCreateKeyExW(HKEY_CURRENT_USER, kApprovedKey, 0, nullptr, 0, KEY_SET_VALUE, nullptr, &key,
                      nullptr) != ERROR_SUCCESS) {
    return false;
  }
  BYTE data[12] = {};
  data[0] = enabled ? 0x02 : 0x03;
  const LONG rc =
      RegSetValueExW(key, kValueName, 0, REG_BINARY, data, static_cast<DWORD>(sizeof(data)));
  RegCloseKey(key);
  return rc == ERROR_SUCCESS;
}

bool ReadRunCommand(std::wstring* command) {
  command->clear();
  HKEY key = nullptr;
  if (RegOpenKeyExW(HKEY_CURRENT_USER, kRunKey, 0, KEY_READ, &key) != ERROR_SUCCESS) {
    return false;
  }
  DWORD type = 0;
  DWORD size = 0;
  LONG rc = RegQueryValueExW(key, kValueName, nullptr, &type, nullptr, &size);
  if (rc != ERROR_SUCCESS || (type != REG_SZ && type != REG_EXPAND_SZ) || size < sizeof(wchar_t)) {
    RegCloseKey(key);
    return false;
  }
  std::vector<wchar_t> value((size / sizeof(wchar_t)) + 1, L'\0');
  DWORD bytes = static_cast<DWORD>(value.size() * sizeof(wchar_t));
  rc = RegQueryValueExW(key, kValueName, nullptr, &type, reinterpret_cast<LPBYTE>(value.data()),
                        &bytes);
  RegCloseKey(key);
  if (rc != ERROR_SUCCESS || value[0] == L'\0') {
    return false;
  }
  *command = value.data();
  if (type == REG_EXPAND_SZ) {
    const DWORD needed = ExpandEnvironmentStringsW(command->c_str(), nullptr, 0);
    if (needed > 1) {
      std::wstring expanded(needed, L'\0');
      const DWORD written = ExpandEnvironmentStringsW(command->c_str(), expanded.data(), needed);
      if (written > 0 && written <= needed) {
        if (!expanded.empty() && expanded.back() == L'\0') {
          expanded.pop_back();
        }
        *command = std::move(expanded);
      }
    }
  }
  return true;
}

bool ReadNamedRunCommand(const wchar_t* valueName, std::wstring* command) {
  command->clear();
  HKEY key = nullptr;
  if (RegOpenKeyExW(HKEY_CURRENT_USER, kRunKey, 0, KEY_READ, &key) != ERROR_SUCCESS) {
    return false;
  }
  DWORD type = 0;
  DWORD size = 0;
  LONG rc = RegQueryValueExW(key, valueName, nullptr, &type, nullptr, &size);
  if (rc != ERROR_SUCCESS || (type != REG_SZ && type != REG_EXPAND_SZ) || size < sizeof(wchar_t)) {
    RegCloseKey(key);
    return false;
  }
  std::vector<wchar_t> value((size / sizeof(wchar_t)) + 1, L'\0');
  DWORD bytes = static_cast<DWORD>(value.size() * sizeof(wchar_t));
  rc = RegQueryValueExW(key, valueName, nullptr, &type, reinterpret_cast<LPBYTE>(value.data()),
                        &bytes);
  RegCloseKey(key);
  if (rc != ERROR_SUCCESS || value[0] == L'\0') {
    return false;
  }
  *command = value.data();
  if (type == REG_EXPAND_SZ) {
    const DWORD needed = ExpandEnvironmentStringsW(command->c_str(), nullptr, 0);
    if (needed > 1) {
      std::wstring expanded(needed, L'\0');
      const DWORD written = ExpandEnvironmentStringsW(command->c_str(), expanded.data(), needed);
      if (written > 0 && written <= needed) {
        if (!expanded.empty() && expanded.back() == L'\0') {
          expanded.pop_back();
        }
        *command = std::move(expanded);
      }
    }
  }
  return true;
}

void PurgeLegacyDuplicateRunEntries() {
  const std::wstring self = ExePath();
  if (self.empty()) {
    return;
  }
  for (const auto& legacyName : kLegacyRunNames) {
    std::wstring command;
    if (!ReadNamedRunCommand(legacyName, &command)) {
      continue;
    }
    if (!PathsEqual(UnquoteExeFromCommand(command), self)) {
      continue;
    }
    if (DeleteRegistryValue(HKEY_CURRENT_USER, kRunKey, legacyName)) {
      LUX_LOGI(L"Autostart: removed duplicate Run value \"%s\"", legacyName);
    }
    DeleteRegistryValue(HKEY_CURRENT_USER, kApprovedKey, legacyName);
  }
}
}  // namespace

AutostartState AutostartQuery() {
  PurgeLegacyDuplicateRunEntries();
  std::wstring command;
  if (!ReadRunCommand(&command)) {
    // Orphan StartupApproved without a Run value confuses Task Manager — drop it.
    DeleteStartupApproved();
    return AutostartState::Off;
  }
  const std::wstring registered = UnquoteExeFromCommand(command);
  const bool samePath = PathsEqual(registered, ExePath());
  if (ReadApprovedDisabled()) {
    return AutostartState::DisabledByUser;
  }
  if (!samePath) {
    return AutostartState::StalePath;
  }
  return AutostartState::On;
}

bool AutostartIsEnabled() {
  return AutostartQuery() == AutostartState::On;
}

bool AutostartSetEnabled(bool enabled) {
  PurgeLegacyDuplicateRunEntries();
  HKEY key = nullptr;
  if (RegCreateKeyExW(HKEY_CURRENT_USER, kRunKey, 0, nullptr, 0, KEY_SET_VALUE, nullptr, &key,
                      nullptr) != ERROR_SUCCESS) {
    LUX_LOGE(L"Autostart: cannot open HKCU Run key");
    return false;
  }
  LONG rc = ERROR_SUCCESS;
  if (enabled) {
    const std::wstring cmd = QuotedExeCommand();
    if (cmd.empty()) {
      RegCloseKey(key);
      LUX_LOGE(L"Autostart: GetModuleFileNameW failed");
      return false;
    }
    std::wstring existing;
    if (ReadRunCommand(&existing) && existing == cmd && !ReadApprovedDisabled()) {
      RegCloseKey(key);
      // Already correct — do not rewrite Run / StartupApproved every launch.
      return true;
    }
    rc = RegSetValueExW(key, kValueName, 0, REG_SZ, reinterpret_cast<const BYTE*>(cmd.c_str()),
                        static_cast<DWORD>((cmd.size() + 1) * sizeof(wchar_t)));
  } else {
    rc = RegDeleteValueW(key, kValueName);
    if (rc == ERROR_FILE_NOT_FOUND) {
      rc = ERROR_SUCCESS;
    }
  }
  RegCloseKey(key);
  if (rc != ERROR_SUCCESS) {
    LUX_LOGE(L"Autostart: RegSet/Delete Run failed (%ld)", rc);
    return false;
  }
  if (enabled) {
    if (!WriteStartupApproved(true)) {
      LUX_LOGW(L"Autostart: StartupApproved\\Run write failed (Run value still updated)");
    }
  } else {
    // Delete — do not leave a disabled StartupApproved zombie after opting out.
    if (!DeleteStartupApproved()) {
      LUX_LOGW(L"Autostart: StartupApproved\\Run delete failed (Run value still removed)");
    }
  }
  return true;
}
