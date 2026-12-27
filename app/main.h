// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Averixor and contributors.
// See LICENSE, LICENSE-MIT and NOTICE in the repository root.

#pragma once

#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <windows.h>
#include <shellapi.h>
#include <commctrl.h>
#include <cstdint>

constexpr wchar_t kAppMutexName[] = L"Local\\DynamicIslandLux";
constexpr wchar_t kAppReadyEventName[] = L"Local\\DynamicIslandLux.Ready";
constexpr wchar_t kOverlayClassName[] = L"DynamicIslandLux.Overlay";
constexpr wchar_t kHostClassName[] = L"DynamicIslandLux.Host";

constexpr UINT32 kCopyDataProtocolVersion = 1;

// Process exit codes (smoke / CI). Keep stable — scripts branch on these.
enum class LuxExitCode : int {
  Ok = 0,
  InitFailure = 1,      // mutex/host/overlay/runtime initialization failed
  WorkersStuck = 2,     // Uninit timed out waiting for a worker thread
  FrameFailure = 3,     // smoke: renderedFrames==0 or lastFrameHr failed
  JsonTestFailure = 4,  // --test-json round-trip failed
};

enum class CopyDataCommand : UINT32 {
  OpenSettings = 1,
  ShowIsland = 2,
  Quit = 3,
};

#pragma pack(push, 1)
struct CopyDataPayload {
  UINT32 version;
  UINT32 cmd;
};
#pragma pack(pop)

struct AppOptions {
  bool smokeTest = false;
  bool testJson = false;
  bool noTray = false;
  bool noAutostart = false;
  bool fromStartup = false;    // launched via HKCU Run (--startup / --minimized)
  bool startMinimized = false; // hide island, keep tray (--minimized)
  bool ephemeral = false;
  bool openSettings = false;
  bool quit = false;
  bool enableAutostart = false;
  DWORD smokeTimeoutMs = 10000;  // used when smokeTest; override via --smoke-timeout-ms=
  // Empty = schema default. Smoke-with-workers may set acrylic unless overridden.
  wchar_t smokeBackdrop[32] = {};
  // Empty = leave LuxLogInit default (Info in Release, Debug in Debug builds).
  wchar_t logLevel[16] = {};
};

struct AppState {
  HINSTANCE instance = nullptr;
  HWND hostHwnd = nullptr;
  HWND overlayHwnd = nullptr;
  HWND settingsHwnd = nullptr;  // modal settings dialog while open (reentrancy guard)
  HANDLE singleInstanceMutex = nullptr;
  HANDLE readyEvent = nullptr;
  NOTIFYICONDATAW tray = {};
  bool trayRegistered = false;
  UINT taskbarCreatedMsg = 0;
  AppOptions options;
  volatile LONG renderedFrames = 0;
  volatile LONG lastFrameHr = S_OK;
  bool running = true;
};

AppState& GetApp();
AppOptions ParseCommandLine(int argc, wchar_t** argv);
bool AcquireSingleInstance(AppState& app);
// True when CreateMutexW succeeded and the name was already owned.
// lastError must be captured immediately after CreateMutexW.
bool SingleInstanceMutexAlreadyExists(HANDLE mutex, DWORD lastError);
bool SingleInstanceMutexSelfTest();
void SignalAppReady(AppState& app);
bool NotifyRunningInstance(CopyDataCommand cmd);
void RegisterTrayIcon(AppState& app);
void UnregisterTrayIcon(AppState& app);
void ShowTrayMenu(AppState& app, POINT screenPt);
void NotifyTrayBalloon(const wchar_t* title, const wchar_t* text);
