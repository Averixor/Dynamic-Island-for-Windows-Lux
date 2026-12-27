// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Averixor and contributors.
// See LICENSE, LICENSE-MIT and NOTICE in the repository root.

#include "settings_dialog.h"

#include "autostart.h"
#include "logging.h"
#include "lux_overlay.h"
#include "main.h"
#include "resource.h"
#include "settings_schema.h"
#include "settings_store.h"
#include "settings_theme.h"
#include "settings_ui_loc.h"
#include "settings_read_keys.gen.h"

#include <commctrl.h>
#include <commdlg.h>
#include <uxtheme.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cwchar>
#include <cwctype>
#include <new>
#include <string>
#include <vector>

#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "comdlg32.lib")
#pragma comment(lib, "uxtheme.lib")

namespace {
constexpr int kControlIdBase = 4000;
constexpr int kSwatchIdBase = 6000;
constexpr int kNavIdBase = 3600;
constexpr int kIdSearch = 3900;
constexpr int kIdOk = 3801;
constexpr int kIdCancelBtn = 3802;
constexpr int kIdApply = 3803;
constexpr int kIdResetDefaults = 3804;
constexpr UINT_PTR kFilterTimer = 1;
constexpr UINT_PTR kSubCombo = 1;
constexpr UINT_PTR kSubButton = 2;
constexpr UINT_PTR kSubEdit = 3;
constexpr UINT_PTR kSubHeader = 4;
constexpr UINT_PTR kSubLabel = 5;
constexpr UINT_PTR kSubComboList = 6;
constexpr UINT kMoveNoPaint = SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOREDRAW;
constexpr UINT kSliderSetRange = WM_USER + 40;
constexpr UINT kSliderSetPos = WM_USER + 41;
constexpr UINT kSliderGetPos = WM_USER + 42;
// Custom notification: kSliderSetRange (WM_USER+40) - 39 → 0x0401.
constexpr WORD kSliderChanged = static_cast<WORD>(kSliderSetRange - 39);

constexpr int kDlgClientW = 896;
constexpr int kDlgClientH = 690;
constexpr int kMinClientW = 720;
constexpr int kMinClientH = 520;
constexpr int kSidebarW = 200;
constexpr int kSearchH = 36;
constexpr int kCardPad = 18;
constexpr int kCardGap = 14;
constexpr int kHeaderIdBase = 7000;
constexpr int kFooterH = 56;
constexpr int kFooterBtnW = 100;
constexpr int kPageTitleH = 26;
constexpr int kContentPad = 20;
constexpr int kRowH = 48;
constexpr int kHeaderH = 28;
// 24px clipped ClearType glyphs (white fringe under combo text) and cramped checkboxes.
constexpr int kControlH = 34;
constexpr int kPreviewH = 96;
constexpr int kMaxControlW = 280;
constexpr int kMaxLabelW = 300;

constexpr SettingGroup kNavOrder[] = {
    SettingGroup::General,    SettingGroup::Appearance, SettingGroup::Themes, SettingGroup::Modules,
    SettingGroup::Events,     SettingGroup::Behavior,   SettingGroup::Animations, SettingGroup::Indicators,
    SettingGroup::Shortcuts,
};

const wchar_t kScrollClass[] = L"DynamicIslandLux.SettingsScroll";
const wchar_t kContentClass[] = L"DynamicIslandLux.SettingsContent";
const wchar_t kSliderClass[] = L"DynamicIslandLux.SettingsSlider";
const wchar_t kPreviewClass[] = L"DynamicIslandLux.SettingsPreview";
const wchar_t kHotProp[] = L"LuxHot";
const wchar_t kNavProp[] = L"LuxNav";
const wchar_t kSwatchProp[] = L"LuxSwatch";
const wchar_t kMutedProp[] = L"LuxMuted";
const wchar_t kListHookProp[] = L"LuxListHook";
const wchar_t kDropMinProp[] = L"LuxDropMin";

struct RowRef {
  size_t schemaIndex = 0;
  SettingsUiLoc::SettingsCard card = SettingsUiLoc::SettingsCard::General;
  HWND label = nullptr;
  HWND control = nullptr;
  HWND swatch = nullptr;
  RECT editSurface{};
  std::wstring labelText;
};

struct NavItem {
  SettingGroup group = SettingGroup::Themes;
  HWND button = nullptr;
};

struct CardHead {
  SettingsUiLoc::SettingsCard card = SettingsUiLoc::SettingsCard::General;
  HWND hwnd = nullptr;
  bool collapsed = false;
};

struct DialogState {
  HWND search = nullptr;
  RECT searchSurface{};
  RECT navGroups[3]{};
  HWND pageTitle = nullptr;
  HWND scroll = nullptr;
  HWND content = nullptr;
  HWND preview = nullptr;
  HWND emptyLabel = nullptr;
  HWND banner = nullptr;
  HWND okBtn = nullptr;
  HWND cancelBtn = nullptr;
  HWND applyBtn = nullptr;
  HWND resetBtn = nullptr;
  HWND tooltip = nullptr;
  std::vector<NavItem> nav;
  std::vector<CardHead> headers;
  std::vector<RowRef> rows;
  std::vector<std::wstring> baseline;
  std::vector<RECT> cardRects;
  std::vector<int> rowTop;
  wchar_t filter[128] = {};
  SettingsUiLoc::Lang lang = SettingsUiLoc::Lang::En;
  SettingGroup category = SettingGroup::General;
  size_t jumpSchemaIndex = static_cast<size_t>(-1);
  int contentHeight = 0;
  int scrollY = 0;
  int dpi = 96;
  int wheelRemainder = 0;
  HFONT uiFont = nullptr;
  HFONT headerFont = nullptr;
  HFONT navIconFont = nullptr;
  HFONT titleFont = nullptr;
  HFONT previewFont = nullptr;
  SettingsDialogPalette palette{};
  HBRUSH windowBrush = nullptr;
  HBRUSH navBrush = nullptr;
  HBRUSH navSelectedBrush = nullptr;
  HBRUSH elevatedBrush = nullptr;
  HBRUSH controlBrush = nullptr;
  HBRUSH bannerBrush = nullptr;
  ULONGLONG suppressCloseUntil = 0;
  bool ready = false;
  bool updating = false;
  bool layingOut = false;
  std::wstring bannerText;
  COLORREF customColors[16] = {};
};

struct SliderState {
  int minValue = 0;
  int maxValue = 100;
  int value = 0;
  int wheelRemainder = 0;
  bool dragging = false;
  bool hot = false;
  bool autoHide = false;
  HWND editor = nullptr;

  // The UI runs from immediate through 1..60 seconds to always visible.
  // The settings file uses -1 for immediate and 0 for always visible.
  int PositionForSetting(int seconds) const {
    if (!autoHide) {
      return seconds;
    }
    seconds = ClampAutoHideSeconds(seconds);
    return seconds < 0 ? 0 : seconds == 0 ? maxValue : seconds;
  }

  int SettingValue() const {
    if (!autoHide) {
      return value;
    }
    return value == 0 ? -1 : value == maxValue ? 0 : value;
  }
};

struct UpdateGuard {
  bool& flag;
  explicit UpdateGuard(bool& value) : flag(value) { flag = true; }
  ~UpdateGuard() { flag = false; }
  UpdateGuard(const UpdateGuard&) = delete;
  UpdateGuard& operator=(const UpdateGuard&) = delete;
};

DialogState* State(HWND hwnd) {
  return reinterpret_cast<DialogState*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
}

DialogState* StateFrom(HWND hwnd) {
  for (HWND cur = hwnd; cur; cur = GetParent(cur)) {
    wchar_t cls[32] = {};
    GetClassNameW(cur, cls, ARRAYSIZE(cls));
    if (wcscmp(cls, L"#32770") == 0) {
      return State(cur);
    }
  }
  return nullptr;
}

int Px(const DialogState& st, int dip) {
  return MulDiv(dip, st.dpi > 0 ? st.dpi : 96, 96);
}

COLORREF Blend(COLORREF from, COLORREF to, int percent) {
  percent = (std::clamp)(percent, 0, 100);
  auto channel = [&](int a, int b) { return (a * (100 - percent) + b * percent) / 100; };
  return RGB(channel(GetRValue(from), GetRValue(to)), channel(GetGValue(from), GetGValue(to)),
             channel(GetBValue(from), GetBValue(to)));
}

bool IsCustomPaletteKey(const wchar_t* key) {
  return key && (wcscmp(key, L"Themes.PillBgColor") == 0 || wcscmp(key, L"Themes.TextPrimaryColor") == 0 ||
                 wcscmp(key, L"Themes.TextSecondaryColor") == 0);
}

bool IsColorKey(const wchar_t* key) {
  return IsCustomPaletteKey(key) ||
         (key && (wcscmp(key, L"Themes.CustomAccentHex") == 0 || wcscmp(key, L"Themes.ContourBorderHex") == 0));
}

bool UseSlider(const SettingDef& def) {
  return def.type == SettingType::Int && def.minValue < def.maxValue;
}

bool AffectsPalette(const wchar_t* key) {
  return IsColorKey(key) || (key && (wcscmp(key, L"Themes.ThemePreset") == 0 ||
                                     wcscmp(key, L"Themes.AdaptiveTheme") == 0 ||
                                     wcscmp(key, L"Themes.AccentColorMode") == 0));
}

bool ShowFocusCue(HWND hwnd) {
  return hwnd && GetFocus() == hwnd;
}

bool FindNoCaseMatch(const wchar_t* haystack, const wchar_t* needle, size_t* start, size_t* length);
void DrawHighlightedText(HDC hdc, const wchar_t* text, RECT rc, COLORREF normal, COLORREF highlight,
                         const wchar_t* filter);
void LayoutContent(DialogState& st);
void JumpToSetting(HWND hwnd, DialogState& st, size_t schemaIndex);
void JumpToFirstMatch(HWND hwnd, DialogState& st);

HFONT CreateUiFont(int dpi) {
  NONCLIENTMETRICSW metrics = {};
  metrics.cbSize = sizeof(metrics);
  if (SystemParametersInfoForDpi(SPI_GETNONCLIENTMETRICS, sizeof(metrics), &metrics, 0,
                                 static_cast<UINT>(dpi > 0 ? dpi : 96))) {
    metrics.lfMessageFont.lfHeight = (std::min)(metrics.lfMessageFont.lfHeight,
                                               -static_cast<LONG>(MulDiv(14, dpi, 96)));
    return CreateFontIndirectW(&metrics.lfMessageFont);
  }
  return CreateFontW(-MulDiv(12, dpi > 0 ? dpi : 96, 96), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                     DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                     DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
}

HFONT CreateWeightFont(HFONT base, int dpi, int weight, int dip) {
  LOGFONTW lf = {};
  if (base && GetObjectW(base, sizeof(lf), &lf)) {
    lf.lfWeight = weight;
    if (dip > 0) {
      lf.lfHeight = -MulDiv(dip, dpi > 0 ? dpi : 96, 96);
    }
    return CreateFontIndirectW(&lf);
  }
  return CreateFontW(-MulDiv(dip > 0 ? dip : 12, dpi > 0 ? dpi : 96, 96), 0, 0, 0, weight, FALSE, FALSE,
                     FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                     DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
}

void ReleaseBrush(HBRUSH& brush) {
  if (brush) {
    DeleteObject(brush);
    brush = nullptr;
  }
}

void FreeBrushes(DialogState& st) {
  ReleaseBrush(st.windowBrush);
  ReleaseBrush(st.navBrush);
  ReleaseBrush(st.navSelectedBrush);
  ReleaseBrush(st.elevatedBrush);
  ReleaseBrush(st.controlBrush);
  ReleaseBrush(st.bannerBrush);
}

void RebuildBrushes(DialogState& st) {
  FreeBrushes(st);
  st.windowBrush = CreateSolidBrush(st.palette.windowBg);
  st.navBrush = CreateSolidBrush(st.palette.navBg);
  st.navSelectedBrush = CreateSolidBrush(st.palette.navSelected);
  st.elevatedBrush = CreateSolidBrush(st.palette.elevated);
  st.controlBrush = CreateSolidBrush(st.palette.controlBg);
  st.bannerBrush = CreateSolidBrush(st.palette.bannerBg);
}

HBRUSH HandleCtlColor(DialogState& st, HDC hdc, HWND child) {
  COLORREF text = st.palette.text;
  COLORREF bg = st.palette.windowBg;
  HBRUSH brush = st.windowBrush;
  wchar_t cls[32] = {};
  if (child) {
    GetClassNameW(child, cls, ARRAYSIZE(cls));
  }
  const bool enabled = !child || IsWindowEnabled(child);
  if (!enabled) {
    text = st.palette.muted;
  }
  if (child && child == st.banner) {
    text = st.palette.bannerText;
    bg = st.palette.bannerBg;
    brush = st.bannerBrush ? st.bannerBrush : st.windowBrush;
  } else if (child && child == st.pageTitle) {
    text = st.palette.text;
    bg = st.palette.windowBg;
    brush = st.windowBrush;
  } else if (child && child == st.emptyLabel) {
    text = st.palette.muted;
    bg = st.palette.windowBg;
  } else if (_wcsicmp(cls, L"EDIT") == 0 || _wcsicmp(cls, L"LISTBOX") == 0 || _wcsicmp(cls, L"COMBOLBOX") == 0) {
    text = st.palette.value;
    bg = st.palette.controlBg;
    brush = st.controlBrush ? st.controlBrush : st.windowBrush;
    if (!enabled) {
      text = st.palette.muted;
    }
  } else if (_wcsicmp(cls, L"STATIC") == 0) {
    bg = st.palette.elevated;
    brush = st.elevatedBrush ? st.elevatedBrush : st.windowBrush;
    for (const CardHead& head : st.headers) {
      if (head.hwnd == child) {
        text = enabled ? st.palette.headerText : st.palette.muted;
        break;
      }
    }
  }
  SetTextColor(hdc, text);
  SetBkColor(hdc, bg);
  SetBkMode(hdc, OPAQUE);
  return brush ? brush : reinterpret_cast<HBRUSH>(GetStockObject(WHITE_BRUSH));
}

void ApplyControlTheme(HWND hwnd) {
  if (!hwnd) {
    return;
  }
  wchar_t cls[32] = {};
  GetClassNameW(hwnd, cls, ARRAYSIZE(cls));
  if (wcscmp(cls, kSliderClass) == 0 || wcscmp(cls, kPreviewClass) == 0 || wcscmp(cls, kScrollClass) == 0 ||
      wcscmp(cls, kContentClass) == 0) {
    return;
  }
    SetWindowTheme(hwnd, L"", L"");
}

void FrameControl(HWND hwnd, COLORREF color) {
  HDC hdc = GetWindowDC(hwnd);
  if (!hdc) {
    return;
  }
  RECT rc = {};
  GetWindowRect(hwnd, &rc);
  OffsetRect(&rc, -rc.left, -rc.top);
  HBRUSH brush = CreateSolidBrush(color);
  if (brush) {
    FrameRect(hdc, &rc, brush);
    InflateRect(&rc, -1, -1);
    FrameRect(hdc, &rc, brush);
    DeleteObject(brush);
  }
  ReleaseDC(hwnd, hdc);
}

// Off-screen buffer. Flush() copies pixels while `dest` is still valid.
// The destructor never blits: a paint DC is released by EndPaint, and a blit
// from ~BufferedDc after that call draws nothing.
struct BufferedDc {
  HDC dest = nullptr;
  HDC mem = nullptr;
  HBITMAP bmp = nullptr;
  HGDIOBJ old = nullptr;
  int width = 1;
  int height = 1;
  bool pending = false;

  BufferedDc() = default;
  BufferedDc(const BufferedDc&) = delete;
  BufferedDc& operator=(const BufferedDc&) = delete;

  void Attach(HDC target, int w, int h) {
    Release();
    dest = target;
    width = (std::max)(1, w);
    height = (std::max)(1, h);
    if (!dest) {
      return;
    }
    mem = CreateCompatibleDC(dest);
    bmp = mem ? CreateCompatibleBitmap(dest, width, height) : nullptr;
    if (mem && bmp) {
      old = SelectObject(mem, bmp);
      pending = true;
    }
  }

  void Flush() {
    if (pending && mem && bmp && dest) {
      BitBlt(dest, 0, 0, width, height, mem, 0, 0, SRCCOPY);
    }
    pending = false;
  }

  void Release() {
    pending = false;
    if (mem && old) {
      SelectObject(mem, old);
    }
    old = nullptr;
    if (bmp) {
      DeleteObject(bmp);
    }
    bmp = nullptr;
    if (mem) {
      DeleteDC(mem);
    }
    mem = nullptr;
    dest = nullptr;
  }

  ~BufferedDc() { Release(); }

  HDC dc() const { return mem ? mem : dest; }
};

// Owns BeginPaint / Flush / EndPaint in that order. Declaring a BufferedDc in
// the same block as EndPaint runs EndPaint first and the blit lands on a
// released DC.
struct PaintSession {
  HWND hwnd = nullptr;
  PAINTSTRUCT ps{};
  HDC paint = nullptr;
  BufferedDc buffer;

  explicit PaintSession(HWND window, int blitHeight = 0) : hwnd(window) {
    paint = hwnd ? BeginPaint(hwnd, &ps) : nullptr;
    RECT rc{};
    if (hwnd) {
      GetClientRect(hwnd, &rc);
    }
    int width = (std::max)(1, static_cast<int>(rc.right - rc.left));
    int height = (std::max)(1, static_cast<int>(rc.bottom - rc.top));
    if (blitHeight > 0 && blitHeight < height) {
      height = blitHeight;
    }
    buffer.Attach(paint, width, height);
  }

  PaintSession(const PaintSession&) = delete;
  PaintSession& operator=(const PaintSession&) = delete;

  ~PaintSession() {
    buffer.Flush();
    if (paint && hwnd) {
      EndPaint(hwnd, &ps);
    }
    paint = nullptr;
  }

  HDC dc() const { return buffer.dc(); }
};

void InvalidateWindowTree(HWND hwnd) {
  if (!hwnd || !IsWindow(hwnd)) {
    return;
  }
  // WS_CLIPCHILDREN excludes children from InvalidateRect. RDW_ALLCHILDREN
  // is what actually marks STATIC labels and custom controls dirty.
  RedrawWindow(hwnd, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN | RDW_FRAME);
}

SliderState* SliderFrom(HWND hwnd) {
  return reinterpret_cast<SliderState*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
}

void NotifySlider(HWND hwnd) {
  const HWND parent = GetParent(hwnd);
  if (parent) {
    SendMessageW(parent, WM_COMMAND, MAKEWPARAM(GetDlgCtrlID(hwnd), kSliderChanged), reinterpret_cast<LPARAM>(hwnd));
  }
}

void SetSliderValue(HWND hwnd, SliderState& data, int value, bool notify) {
  const int clamped = (std::clamp)(value, data.minValue, data.maxValue);
  if (clamped == data.value) {
    return;
  }
  data.value = clamped;
  InvalidateRect(hwnd, nullptr, FALSE);
  if (notify) {
    NotifySlider(hwnd);
  }
}

void FillRoundRectBrush(HDC hdc, const RECT& rc, int radius, HBRUSH brush);

constexpr int kSliderLabelW = 72;
constexpr int kSliderRadius = 10;

int TypedSliderPosition(const SliderState& data, const wchar_t* text) {
  wchar_t* end = nullptr;
  long value = wcstol(text, &end, 10);
  if (end == text) return data.value;
  while (*end && iswspace(*end)) ++end;
  if (*end) return data.value;
  // The two terminal modes are chosen on the track. A typed duration is
  // always in seconds, including when an older delay exceeds one minute.
  const int maximum = data.autoHide ? kMaxAutoHideSeconds : data.maxValue;
  return (std::clamp)(static_cast<int>(value), data.minValue, maximum);
}

void EndSliderEdit(HWND slider, SliderState& data, bool commit) {
  HWND edit = data.editor;
  if (!edit) return;
  data.editor = nullptr;
  wchar_t text[32]{};
  GetWindowTextW(edit, text, ARRAYSIZE(text));
  ShowWindow(edit, SW_HIDE);
  if (commit) SetSliderValue(slider, data, TypedSliderPosition(data, text), true);
  InvalidateRect(slider, nullptr, FALSE);
}

LRESULT CALLBACK SliderEditProc(HWND edit, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR, DWORD_PTR) {
  if (msg == WM_GETDLGCODE && (wp == VK_RETURN || wp == VK_ESCAPE)) return DLGC_WANTALLKEYS;
  if (msg == WM_KEYDOWN && (wp == VK_RETURN || wp == VK_ESCAPE)) {
    HWND slider = GetParent(edit);
    if (auto* data = SliderFrom(slider)) EndSliderEdit(slider, *data, wp == VK_RETURN);
    SetFocus(slider);
    return 0;
  }
  if (msg == WM_CHAR && (wp == VK_RETURN || wp == VK_ESCAPE)) return 0;
  if (msg == WM_NCDESTROY) RemoveWindowSubclass(edit, SliderEditProc, 1);
  return DefSubclassProc(edit, msg, wp, lp);
}

void BeginSliderEdit(HWND slider, SliderState& data, const DialogState& st) {
  HWND edit = GetDlgItem(slider, 1);
  if (!edit) {
    edit = CreateWindowExW(0, L"EDIT", L"", WS_CHILD | ES_CENTER | ES_AUTOHSCROLL,
                           0, 0, 0, 0, slider, reinterpret_cast<HMENU>(1), GetModuleHandleW(nullptr), nullptr);
    if (!edit) return;
    SetWindowSubclass(edit, SliderEditProc, 1, 0);
    SendMessageW(edit, EM_SETLIMITTEXT, 10, 0);
  }
  data.editor = edit;
  SendMessageW(edit, WM_SETFONT, reinterpret_cast<WPARAM>(st.uiFont), FALSE);
  const bool always = data.autoHide && data.value == data.maxValue;
  SetWindowTextW(edit, always ? L"" : std::to_wstring(data.value).c_str());
  RECT rc{};
  GetClientRect(slider, &rc);
  SetWindowPos(edit, nullptr, rc.right - Px(st, kSliderLabelW - 12), (rc.bottom - Px(st, 20)) / 2,
               Px(st, kSliderLabelW - 16), Px(st, 20), SWP_SHOWWINDOW | SWP_NOZORDER);
  SetFocus(edit);
  SendMessageW(edit, EM_SETSEL, 0, -1);
  InvalidateRect(slider, nullptr, FALSE);
}

int SliderValueFromX(const SliderState& data, const RECT& rc, int x, int dpi) {
  const int labelW = MulDiv(kSliderLabelW, dpi > 0 ? dpi : 96, 96);
  const int radius = (std::max)(5, MulDiv(kSliderRadius, dpi > 0 ? dpi : 96, 96));
  const int pad = (std::max)(radius, MulDiv(2, dpi > 0 ? dpi : 96, 96));
  const int left = rc.left + pad;
  const int right = rc.right - labelW - pad;
  if (right <= left || data.maxValue <= data.minValue) {
    return data.minValue;
  }
  const double t = (std::clamp)((x - left) / static_cast<double>(right - left), 0.0, 1.0);
  return data.minValue + static_cast<int>(std::lround(t * (data.maxValue - data.minValue)));
}

void PaintSlider(HWND hwnd, HDC hdc, const DialogState& st, const SliderState& data) {
  RECT rc = {};
  GetClientRect(hwnd, &rc);
  const int dpi = st.dpi > 0 ? st.dpi : 96;
  HBRUSH bg = st.elevatedBrush ? st.elevatedBrush : st.windowBrush;
  if (bg) {
    FillRect(hdc, &rc, bg);
  }
  const bool enabled = IsWindowEnabled(hwnd) != FALSE;
  const int labelW = MulDiv(kSliderLabelW, dpi, 96);
  const int radius = (std::max)(5, MulDiv(kSliderRadius, dpi, 96));
  const int pad = (std::max)(radius, MulDiv(2, dpi, 96));
  const int trackH = Px(st, 6);
  RECT track = {rc.left + pad, (rc.top + rc.bottom - trackH) / 2, rc.right - labelW - pad,
                (rc.top + rc.bottom - trackH) / 2 + trackH};
  if (track.right < track.left) {
    track.right = track.left;
  }
  HBRUSH trackBrush = CreateSolidBrush(Blend(st.palette.elevated, st.palette.text, 22));
  HBRUSH fillBrush = CreateSolidBrush(enabled ? st.palette.accent : st.palette.muted);
  if (trackBrush) {
    FillRoundRectBrush(hdc, track, trackH, trackBrush);
    DeleteObject(trackBrush);
  }
  const double span = static_cast<double>(data.maxValue - data.minValue);
  const double t = span > 0.0 ? (data.value - data.minValue) / span : 0.0;
  RECT fill = track;
  fill.right = track.left + static_cast<int>(std::lround(t * (track.right - track.left)));
  if (fillBrush) {
    if (fill.right > fill.left) FillRoundRectBrush(hdc, fill, trackH, fillBrush);
    DeleteObject(fillBrush);
  }
  const int cx = fill.right;
  const int cy = (rc.top + rc.bottom) / 2;
  HBRUSH thumb = CreateSolidBrush(enabled ? st.palette.accent : st.palette.muted);
  HPEN pen = CreatePen(PS_SOLID, 1, ShowFocusCue(hwnd) ? st.palette.focus : st.palette.controlBg);
  HGDIOBJ oldBrush = thumb ? SelectObject(hdc, thumb) : nullptr;
  HGDIOBJ oldPen = pen ? SelectObject(hdc, pen) : nullptr;
  Ellipse(hdc, cx - radius, cy - radius, cx + radius, cy + radius);
  if (oldPen) {
    SelectObject(hdc, oldPen);
  }
  if (oldBrush) {
    SelectObject(hdc, oldBrush);
  }
  if (pen) {
    DeleteObject(pen);
  }
  if (thumb) {
    DeleteObject(thumb);
  }
  wchar_t value[32] = {};
  if (!data.autoHide) {
    swprintf_s(value, L"%d", data.value);
  } else if (data.value == data.minValue) {
    wcscpy_s(value, SettingsUiLoc::Pick(st.lang, L"Instant", L"Одразу", L"Сразу"));
  } else if (data.value == data.maxValue) {
    wcscpy_s(value, SettingsUiLoc::Pick(st.lang, L"Always", L"Завжди", L"Всегда"));
  } else {
    swprintf_s(value, L"%d %s", data.value, SettingsUiLoc::Pick(st.lang, L"s", L"с", L"с"));
  }
  RECT textRc = rc;
  textRc.left = (std::max)(rc.left, rc.right - labelW + Px(st, 8));
  FillRoundRectBrush(hdc, textRc, Px(st, 12), st.controlBrush);
  if (data.editor) {
    RECT underline = textRc;
    underline.top = underline.bottom - Px(st, 2);
    InflateRect(&underline, -Px(st, 5), 0);
    HBRUSH line = CreateSolidBrush(st.palette.focus);
    if (line) {
      FillRect(hdc, &underline, line);
      DeleteObject(line);
    }
    return;
  }
  SetBkMode(hdc, TRANSPARENT);
  SetTextColor(hdc, enabled ? st.palette.value : st.palette.muted);
  HFONT font = st.uiFont;
  HGDIOBJ oldFont = font ? SelectObject(hdc, font) : nullptr;
  DrawTextW(hdc, value, -1, &textRc, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
  if (oldFont) {
    SelectObject(hdc, oldFont);
  }
}

LRESULT CALLBACK SliderProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
  SliderState* data = SliderFrom(hwnd);
  DialogState* st = StateFrom(hwnd);
  switch (msg) {
  case WM_CREATE: {
    auto* created = new (std::nothrow) SliderState();
    if (!created) {
      return -1;
    }
    SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(created));
    return 0;
  }
  case WM_DESTROY:
    delete data;
    SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
    return 0;
  case WM_CTLCOLOREDIT:
    if (st) return reinterpret_cast<LRESULT>(HandleCtlColor(*st, reinterpret_cast<HDC>(wParam),
                                                           reinterpret_cast<HWND>(lParam)));
    break;
  case WM_SETCURSOR:
    if (data && st && LOWORD(lParam) == HTCLIENT) {
      POINT pt{};
      GetCursorPos(&pt);
      ScreenToClient(hwnd, &pt);
      RECT rc{};
      GetClientRect(hwnd, &rc);
      if (pt.x >= rc.right - Px(*st, kSliderLabelW - 8)) {
        SetCursor(LoadCursorW(nullptr, IDC_IBEAM));
        return TRUE;
      }
    }
    break;
  case WM_COMMAND:
    if (data && HIWORD(wParam) == EN_KILLFOCUS && data->editor == reinterpret_cast<HWND>(lParam)) {
      EndSliderEdit(hwnd, *data, true);
    }
    break;
  case WM_SIZE:
    if (data && data->editor) EndSliderEdit(hwnd, *data, true);
    break;
  case kSliderSetRange:
    if (data) {
      data->minValue = static_cast<int>(wParam);
      data->maxValue = static_cast<int>(lParam);
      if (data->maxValue < data->minValue) {
        data->maxValue = data->minValue;
      }
      data->value = (std::clamp)(data->value, data->minValue, data->maxValue);
      InvalidateRect(hwnd, nullptr, FALSE);
    }
    return 0;
  case kSliderSetPos:
    if (data) {
      EndSliderEdit(hwnd, *data, false);
      const int previous = data->value;
      const int position = data->PositionForSetting(static_cast<int>(wParam));
      data->value = (std::clamp)(position, data->minValue, data->maxValue);
      if (data->value != previous) {
        InvalidateRect(hwnd, nullptr, FALSE);
      }
    }
    return 0;
  case kSliderGetPos:
    return data ? data->SettingValue() : 0;
  case WM_GETDLGCODE:
    return DLGC_WANTARROWS | (wParam == VK_RETURN ? DLGC_WANTALLKEYS : 0);
  case WM_ERASEBKGND:
    return 1;
  case WM_PAINT: {
    PaintSession session(hwnd);
    if (st && data && session.dc()) {
      PaintSlider(hwnd, session.dc(), *st, *data);
    } else if (session.dc()) {
      RECT rc = {};
      GetClientRect(hwnd, &rc);
      FillRect(session.dc(), &rc, reinterpret_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));
    }
    return 0;
  }
  case WM_ENABLE:
  case WM_SETFOCUS:
  case WM_KILLFOCUS:
    InvalidateRect(hwnd, nullptr, FALSE);
    return DefWindowProcW(hwnd, msg, wParam, lParam);
  case WM_LBUTTONDOWN:
    if (data && st) {
      RECT rc{};
      GetClientRect(hwnd, &rc);
      const int x = static_cast<short>(LOWORD(lParam));
      if (x >= rc.right - Px(*st, kSliderLabelW - 8)) {
        BeginSliderEdit(hwnd, *data, *st);
        return 0;
      }
      SetFocus(hwnd);
      SetCapture(hwnd);
      data->dragging = true;
      SetSliderValue(hwnd, *data, SliderValueFromX(*data, rc, x, st->dpi), true);
    }
    return 0;
  case WM_MOUSEMOVE:
    if (data && st && data->dragging) {
      RECT rc = {};
      GetClientRect(hwnd, &rc);
      const int x = static_cast<int>(static_cast<short>(LOWORD(lParam)));
      SetSliderValue(hwnd, *data, SliderValueFromX(*data, rc, x, st->dpi), true);
      return 0;
    }
    if (data && !data->hot) {
      data->hot = true;
      TRACKMOUSEEVENT track = {sizeof(track), TME_LEAVE, hwnd, 0};
      TrackMouseEvent(&track);
      InvalidateRect(hwnd, nullptr, FALSE);
    }
    return 0;
  case WM_MOUSELEAVE:
    if (data) {
      data->hot = false;
      InvalidateRect(hwnd, nullptr, FALSE);
    }
    return 0;
  case WM_LBUTTONUP:
  case WM_CAPTURECHANGED:
    if (data) {
      data->dragging = false;
    }
    if (msg == WM_LBUTTONUP && GetCapture() == hwnd) {
      ReleaseCapture();
    }
    return 0;
  case WM_KEYDOWN:
    if (data) {
      if (st && (wParam == VK_F2 || wParam == VK_RETURN)) {
        BeginSliderEdit(hwnd, *data, *st);
        return 0;
      }
      const int page = (std::max)(1, (data->maxValue - data->minValue) / 10);
      int next = data->value;
      switch (wParam) {
      case VK_LEFT:
      case VK_DOWN:
        next -= 1;
        break;
      case VK_RIGHT:
      case VK_UP:
        next += 1;
        break;
      case VK_PRIOR:
        next -= page;
        break;
      case VK_NEXT:
        next += page;
        break;
      case VK_HOME:
        next = data->minValue;
        break;
      case VK_END:
        next = data->maxValue;
        break;
      default:
        return DefWindowProcW(hwnd, msg, wParam, lParam);
      }
      SetSliderValue(hwnd, *data, next, true);
      return 0;
    }
    break;
  case WM_MOUSEWHEEL:
    if (data && GetFocus() == hwnd) {
      data->wheelRemainder += GET_WHEEL_DELTA_WPARAM(wParam);
      const int steps = data->wheelRemainder / WHEEL_DELTA;
      data->wheelRemainder -= steps * WHEEL_DELTA;
      if (steps != 0) {
        SetSliderValue(hwnd, *data, data->value + steps, true);
      }
      return 0;
    }
    if (HWND parent = GetParent(hwnd)) {
      return SendMessageW(parent, msg, wParam, lParam);
    }
    break;
  default:
    break;
  }
  return DefWindowProcW(hwnd, msg, wParam, lParam);
}

void PaintPushButton(HWND hwnd, HDC hdc, const DialogState& st) {
  RECT rc = {};
  GetClientRect(hwnd, &rc);
  const bool enabled = IsWindowEnabled(hwnd) != FALSE;
  const int id = GetDlgCtrlID(hwnd);
  const bool primary = id == kIdOk || id == kIdApply;
  const bool reset = id == kIdResetDefaults;
  const bool hot = GetPropW(hwnd, kHotProp) != nullptr;
  const bool pressed = (SendMessageW(hwnd, BM_GETSTATE, 0, 0) & BST_PUSHED) != 0;
  const COLORREF danger = st.palette.highContrast ? st.palette.text :
      (st.palette.dark ? RGB(255, 137, 137) : RGB(173, 31, 45));
  COLORREF fill = primary ? st.palette.accent : st.palette.windowBg;
  if (primary && enabled && pressed) {
    fill = st.palette.accentPressed;
  } else if (primary && enabled && hot) {
    fill = st.palette.accentHover;
  } else if (!primary && enabled && pressed) {
    fill = Blend(fill, reset ? danger : st.palette.text, 16);
  } else if (!primary && enabled && hot) {
    fill = Blend(fill, reset ? danger : st.palette.text, 9);
  }
  if (!enabled) {
    fill = st.palette.elevated;
  }
  if (st.windowBrush) FillRect(hdc, &rc, st.windowBrush);
  RECT surface = rc;
  if (id == kIdCancelBtn) {
    HBRUSH edge = CreateSolidBrush(Blend(st.palette.windowBg, st.palette.text, 38));
    FillRoundRectBrush(hdc, surface, Px(st, 14), edge);
    if (edge) DeleteObject(edge);
    InflateRect(&surface, -1, -1);
  }
  HBRUSH brush = CreateSolidBrush(fill);
  if (brush) {
    FillRoundRectBrush(hdc, surface, Px(st, 12), brush);
    DeleteObject(brush);
  }
  wchar_t text[128] = {};
  GetWindowTextW(hwnd, text, ARRAYSIZE(text));
  SetBkMode(hdc, TRANSPARENT);
  SetTextColor(hdc, !enabled ? st.palette.muted : (primary ? st.palette.accentText : reset ? danger : st.palette.text));
  HFONT font = reinterpret_cast<HFONT>(SendMessageW(hwnd, WM_GETFONT, 0, 0));
  HGDIOBJ old = font ? SelectObject(hdc, font) : nullptr;
  DrawTextW(hdc, text, -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
  if (old) {
    SelectObject(hdc, old);
  }
}

float RoundRectSignedDistance(float px, float py, float left, float top, float right, float bottom,
                              float radius) {
  const float halfW = (right - left) * 0.5f;
  const float halfH = (bottom - top) * 0.5f;
  const float r = (std::max)(0.0f, (std::min)(radius, (std::min)(halfW, halfH)));
  const float dx = std::fabs(px - (left + right) * 0.5f) - (halfW - r);
  const float dy = std::fabs(py - (top + bottom) * 0.5f) - (halfH - r);
  const float ox = (std::max)(dx, 0.0f);
  const float oy = (std::max)(dy, 0.0f);
  return std::sqrt(ox * ox + oy * oy) + (std::min)((std::max)(dx, dy), 0.0f) - r;
}

COLORREF BlendCoverage(COLORREF dst, COLORREF src, float cover) {
  cover = (std::max)(0.0f, (std::min)(1.0f, cover));
  const int a = static_cast<int>(cover * 255.0f + 0.5f);
  const int b = 255 - a;
  return RGB((GetRValue(dst) * b + GetRValue(src) * a) / 255,
             (GetGValue(dst) * b + GetGValue(src) * a) / 255,
             (GetBValue(dst) * b + GetBValue(src) * a) / 255);
}

void BlendRoundRectAa(HDC hdc, const RECT& rc, float radius, COLORREF color, float stroke) {
  const int left = rc.left - 2;
  const int top = rc.top - 2;
  const int right = rc.right + 2;
  const int bottom = rc.bottom + 2;
  for (int y = top; y < bottom; ++y) {
    for (int x = left; x < right; ++x) {
      const float sd = RoundRectSignedDistance(static_cast<float>(x) + 0.5f, static_cast<float>(y) + 0.5f,
                                               static_cast<float>(rc.left), static_cast<float>(rc.top),
                                               static_cast<float>(rc.right), static_cast<float>(rc.bottom),
                                               radius);
      const float cover = stroke > 0.0f
                              ? (std::max)(0.0f, (std::min)(1.0f, stroke * 0.5f + 0.5f - std::fabs(sd)))
                              : (std::max)(0.0f, (std::min)(1.0f, 0.5f - sd));
      if (cover <= 0.001f) {
        continue;
      }
      const COLORREF dst = GetPixel(hdc, x, y);
      if (dst == CLR_INVALID) {
        continue;
      }
      SetPixel(hdc, x, y, BlendCoverage(dst, color, cover));
    }
  }
}

bool KeyboardFocusCue(HWND hwnd) {
  if (!ShowFocusCue(hwnd)) {
    return false;
  }
  return (SendMessageW(hwnd, WM_QUERYUISTATE, 0, 0) & UISF_HIDEFOCUS) == 0;
}

void PaintCheckbox(HWND hwnd, HDC hdc, const DialogState& st) {
  RECT rc = {};
  GetClientRect(hwnd, &rc);
  const int dpi = st.dpi > 0 ? st.dpi : 96;
  const int rowH = (std::max)(1, static_cast<int>(rc.bottom - rc.top));
  const bool enabled = IsWindowEnabled(hwnd) != FALSE;
  const bool checked = SendMessageW(hwnd, BM_GETCHECK, 0, 0) == BST_CHECKED;
  const bool hot = GetPropW(hwnd, kHotProp) != nullptr;
  if (st.elevatedBrush) FillRect(hdc, &rc, st.elevatedBrush);

  // Keep the native checkbox semantics and keyboard handling, with one
  // trailing switch column shared by all settings groups.
  const int h = (std::max)(1, (std::min)(rowH - 4, Px(st, 24)));
  const int w = Px(st, 46);
  const int y = (rowH - h) / 2;
  const int rightPad = Px(st, 5);
  RECT track{rc.right - w - rightPad, y, rc.right - rightPad, y + h};
  const COLORREF on = hot ? st.palette.accentHover : st.palette.accent;
  const COLORREF off = Blend(st.palette.controlBg, st.palette.muted, hot ? 38 : 22);
  const COLORREF rail = enabled ? (checked ? on : off) : Blend(st.palette.elevated, checked ? on : off, 42);
  const COLORREF dot = enabled ? (checked ? st.palette.accentText : st.palette.text) : st.palette.muted;
  BlendRoundRectAa(hdc, track, static_cast<float>(h) * 0.5f, rail, 0.0f);
  const int pad = Px(st, 4);
  const int size = (std::max)(1, h - pad * 2);
  const int x = checked ? track.right - pad - size : track.left + pad;
  RECT knob{x, y + pad, x + size, y + pad + size};
  BlendRoundRectAa(hdc, knob, static_cast<float>(size) * 0.5f, dot, 0.0f);
  if (KeyboardFocusCue(hwnd)) {
    RECT ring = track;
    InflateRect(&ring, Px(st, 3), Px(st, 3));
    BlendRoundRectAa(hdc, ring, static_cast<float>(ring.bottom - ring.top) * 0.5f, st.palette.focus, 1.5f);
  }
  wchar_t text[256] = {};
  GetWindowTextW(hwnd, text, ARRAYSIZE(text));
  RECT textRc = rc;
  textRc.right = track.left - MulDiv(10, dpi, 96);
  HFONT font = reinterpret_cast<HFONT>(SendMessageW(hwnd, WM_GETFONT, 0, 0));
  HGDIOBJ oldFont = font ? SelectObject(hdc, font) : nullptr;
  const COLORREF normal = enabled ? st.palette.label : st.palette.muted;
  if (st.filter[0] && enabled) {
    DrawHighlightedText(hdc, text, textRc, normal, st.palette.accent, st.filter);
  } else {
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, normal);
    DrawTextW(hdc, text, -1, &textRc, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
  }
  if (oldFont) {
    SelectObject(hdc, oldFont);
  }
}

void PaintSwatch(HWND hwnd, HDC hdc, const DialogState& st) {
  RECT rc = {};
  GetClientRect(hwnd, &rc);
  HWND edit = reinterpret_cast<HWND>(GetPropW(hwnd, kSwatchProp));
  COLORREF color = st.palette.accent;
  if (edit) {
    wchar_t text[64] = {};
    GetWindowTextW(edit, text, ARRAYSIZE(text));
    COLORREF parsed = 0;
    if (SettingsThemeTryParseHex(text, &parsed)) {
      color = parsed;
    }
  }
  if (!IsWindowEnabled(hwnd)) {
    color = Blend(color, st.palette.elevated, 45);
  }
  if (st.controlBrush) FillRect(hdc, &rc, st.controlBrush);
  InflateRect(&rc, -Px(st, 3), -Px(st, 3));
  HBRUSH edge = CreateSolidBrush(ShowFocusCue(hwnd) ? st.palette.focus : st.palette.muted);
  FillRoundRectBrush(hdc, rc, Px(st, 10), edge);
  if (edge) DeleteObject(edge);
  InflateRect(&rc, -1, -1);
  HBRUSH fill = CreateSolidBrush(color);
  FillRoundRectBrush(hdc, rc, Px(st, 8), fill);
  if (fill) DeleteObject(fill);
}

void FillRoundRectBrush(HDC hdc, const RECT& rc, int radius, HBRUSH brush) {
  if (!brush) {
    return;
  }
  HRGN rgn = CreateRoundRectRgn(rc.left, rc.top, rc.right + 1, rc.bottom + 1, radius, radius);
  if (rgn) {
    FillRgn(hdc, rgn, brush);
    DeleteObject(rgn);
  } else {
    FillRect(hdc, &rc, brush);
  }
}

void PaintSidebar(HDC hdc, const DialogState& st) {
  const int saved = SaveDC(hdc);
  SetBkMode(hdc, TRANSPARENT);
  FillRoundRectBrush(hdc, st.searchSurface, Px(st, 16), st.controlBrush);
  SetTextColor(hdc, st.palette.muted);
  if (st.navIconFont) {
    SelectObject(hdc, st.navIconFont);
    RECT lens = st.searchSurface;
    lens.right = lens.left + Px(st, 32);
    DrawTextW(hdc, L"\xE721", 1, &lens, DT_SINGLELINE | DT_CENTER | DT_VCENTER);
  }
  if (st.uiFont) SelectObject(hdc, st.uiFont);
  const wchar_t* labels[] = {
      SettingsUiLoc::Pick(st.lang, L"Basics", L"Основне", L"Основное"),
      SettingsUiLoc::Pick(st.lang, L"Features", L"Функції", L"Функции"),
      SettingsUiLoc::Pick(st.lang, L"Advanced", L"Додатково", L"Дополнительно")};
  HBRUSH divider = CreateSolidBrush(st.palette.divider);
  for (int i = 0; i < 3; ++i) {
    RECT group = st.navGroups[i];
    if (divider && i > 0) {
      RECT line{group.left, group.top, group.right, group.top + 1};
      FillRect(hdc, &line, divider);
    }
    DrawTextW(hdc, labels[i], -1, &group, DT_LEFT | DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX);
  }
  if (divider) DeleteObject(divider);
  RestoreDC(hdc, saved);
}

void PaintNavButton(HWND hwnd, HDC hdc, const DialogState& st) {
  RECT rc = {};
  GetClientRect(hwnd, &rc);
  const int index = GetDlgCtrlID(hwnd) - kNavIdBase;
  const bool selected = !st.filter[0] &&
      index >= 0 && index < static_cast<int>(ARRAYSIZE(kNavOrder)) && kNavOrder[index] == st.category;
  const bool hot = GetPropW(hwnd, kHotProp) != nullptr;
  if (st.navBrush) {
    FillRect(hdc, &rc, st.navBrush);
  } else if (st.windowBrush) {
    FillRect(hdc, &rc, st.windowBrush);
  }
  const int radius = Px(st, 14);
  RECT pill = rc;
  InflateRect(&pill, -Px(st, 4), -Px(st, 1));
  if (selected && st.navSelectedBrush) {
    FillRoundRectBrush(hdc, pill, radius, st.navSelectedBrush);
  } else if (hot && st.elevatedBrush) {
    FillRoundRectBrush(hdc, pill, radius, st.elevatedBrush);
  }
  if (selected) {
    RECT bar = pill;
    bar.top += Px(st, 9);
    bar.bottom -= Px(st, 9);
    bar.left = pill.left;
    bar.right = pill.left + (std::max)(3, Px(st, 3));
    const int barRadius = (std::max)(2, Px(st, 2));
    HBRUSH accent = CreateSolidBrush(st.palette.accent);
    if (accent) {
      FillRoundRectBrush(hdc, bar, barRadius, accent);
      DeleteObject(accent);
    }
  }
  wchar_t text[128] = {};
  GetWindowTextW(hwnd, text, ARRAYSIZE(text));
  RECT textRc = pill;
  static constexpr wchar_t icons[] = {0xE713, 0xE7F8, 0xE790, 0xE74C, 0xE91B, 0xE962, 0xE768, 0xE7F4, 0xE765};
  static_assert(ARRAYSIZE(icons) == ARRAYSIZE(kNavOrder));
  if (st.navIconFont && index >= 0 && index < static_cast<int>(ARRAYSIZE(icons))) {
    RECT icon = pill;
    icon.left += Px(st, 10);
    icon.right = icon.left + Px(st, 22);
    HGDIOBJ previous = SelectObject(hdc, st.navIconFont);
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, selected ? st.palette.navText : st.palette.label);
    DrawTextW(hdc, &icons[index], 1, &icon, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    SelectObject(hdc, previous);
  }
  textRc.left += Px(st, 40);
  textRc.right -= Px(st, 6);
  SetBkMode(hdc, TRANSPARENT);
  SetTextColor(hdc, selected ? st.palette.navText : st.palette.label);
  HFONT font = st.uiFont;
  HGDIOBJ old = font ? SelectObject(hdc, font) : nullptr;
  DrawTextW(hdc, text, -1, &textRc, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
  if (old) {
    SelectObject(hdc, old);
  }
}

LRESULT CALLBACK ButtonThemeProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam, UINT_PTR, DWORD_PTR) {
  DialogState* st = StateFrom(hwnd);
  switch (msg) {
  case WM_ERASEBKGND:
    return 1;
  case WM_PAINT: {
    PaintSession session(hwnd);
    if (st && session.dc()) {
      const LONG style = GetWindowLongW(hwnd, GWL_STYLE);
      if (GetPropW(hwnd, kNavProp)) {
        PaintNavButton(hwnd, session.dc(), *st);
      } else if (GetPropW(hwnd, kSwatchProp)) {
        PaintSwatch(hwnd, session.dc(), *st);
      } else if ((style & BS_TYPEMASK) == BS_AUTOCHECKBOX || (style & BS_TYPEMASK) == BS_CHECKBOX) {
        PaintCheckbox(hwnd, session.dc(), *st);
      } else {
        PaintPushButton(hwnd, session.dc(), *st);
      }
    }
    return 0;
  }
  case WM_MOUSEMOVE:
    if (!GetPropW(hwnd, kHotProp)) {
      SetPropW(hwnd, kHotProp, reinterpret_cast<HANDLE>(static_cast<ULONG_PTR>(1)));
      TRACKMOUSEEVENT track = {sizeof(track), TME_LEAVE, hwnd, 0};
      TrackMouseEvent(&track);
      InvalidateRect(hwnd, nullptr, FALSE);
    }
    break;
  case WM_MOUSELEAVE:
    RemovePropW(hwnd, kHotProp);
    InvalidateRect(hwnd, nullptr, FALSE);
    break;
  case WM_SETFOCUS:
  case WM_KILLFOCUS:
    InvalidateRect(hwnd, nullptr, FALSE);
    break;
  case WM_ENABLE:
    InvalidateRect(hwnd, nullptr, FALSE);
    return 0;
  case BM_SETCHECK: {
    const LRESULT hit = DefSubclassProc(hwnd, msg, wParam, lParam);
    InvalidateRect(hwnd, nullptr, FALSE);
    return hit;
  }
  case WM_NCDESTROY:
    RemovePropW(hwnd, kHotProp);
    RemovePropW(hwnd, kNavProp);
    RemovePropW(hwnd, kSwatchProp);
    break;
  case WM_MOUSEWHEEL:
    if (HWND parent = GetParent(hwnd)) {
      return SendMessageW(parent, msg, wParam, lParam);
    }
    break;
  default:
    break;
  }
  return DefSubclassProc(hwnd, msg, wParam, lParam);
}

LRESULT CALLBACK EditThemeProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam, UINT_PTR, DWORD_PTR) {
  DialogState* st = StateFrom(hwnd);
  const bool isSearch = st && hwnd == st->search;
  switch (msg) {
  case WM_KEYDOWN:
    if (isSearch && (wParam == VK_RETURN || wParam == VK_ESCAPE)) {
      if (wParam == VK_ESCAPE) {
        SetWindowTextW(hwnd, L"");
        return 0;
      }
      if (st->filter[0]) {
        JumpToFirstMatch(GetParent(hwnd), *st);
      }
      return 0;
    }
    break;
  case WM_GETDLGCODE:
    if (isSearch) {
      const LRESULT base = DefSubclassProc(hwnd, msg, wParam, lParam);
      if (wParam == VK_RETURN || wParam == VK_ESCAPE) {
        return base | DLGC_WANTALLKEYS;
      }
      return base | DLGC_WANTCHARS;
    }
    break;
  case WM_SETFOCUS:
  case WM_KILLFOCUS: {
    const LRESULT hit = DefSubclassProc(hwnd, msg, wParam, lParam);
    RedrawWindow(hwnd, nullptr, nullptr, RDW_FRAME | RDW_INVALIDATE);
    return hit;
  }
  case WM_MOUSEWHEEL:
    if (HWND parent = GetParent(hwnd)) {
      return SendMessageW(parent, msg, wParam, lParam);
    }
    break;
  default:
    break;
  }
  return DefSubclassProc(hwnd, msg, wParam, lParam);
}

void PaintChevron(HDC dc, const DialogState& st, int x, int y, bool up, COLORREF color) {
  const int half = Px(st, 5);
  const int rise = Px(st, 2) * (up ? -1 : 1);
  HPEN stroke = CreatePen(PS_SOLID, Px(st, 2), color);
  if (!stroke) return;
  HGDIOBJ previous = SelectObject(dc, stroke);
  MoveToEx(dc, x - half, y - rise, nullptr);
  LineTo(dc, x, y + rise);
  LineTo(dc, x + half, y - rise);
  SelectObject(dc, previous);
  DeleteObject(stroke);
}

void PaintCombo(HWND hwnd, HDC hdc, const DialogState& st) {
  RECT rc = {};
  GetClientRect(hwnd, &rc);
  // Full client height — truncating to COMBOBOXINFO.rcItem clipped ClearType
  // glyph bottoms and left white fringe streaks under the text.
  const bool enabled = IsWindowEnabled(hwnd) != FALSE;
  if (rc.bottom - rc.top < Px(st, kControlH)) {
    if (st.controlBrush) FillRect(hdc, &rc, st.controlBrush);
  } else {
    if (st.elevatedBrush) FillRect(hdc, &rc, st.elevatedBrush);
    FillRoundRectBrush(hdc, rc, Px(st, 14), st.controlBrush);
  }
  if (ShowFocusCue(hwnd)) {
    RECT line = rc;
    line.top = line.bottom - Px(st, 2);
    InflateRect(&line, -Px(st, 4), 0);
    HBRUSH accent = CreateSolidBrush(st.palette.focus);
    if (accent) {
      FillRect(hdc, &line, accent);
      DeleteObject(accent);
    }
  }
  std::wstring text;
  const int sel = static_cast<int>(SendMessageW(hwnd, CB_GETCURSEL, 0, 0));
  if (sel >= 0) {
    const int len = static_cast<int>(SendMessageW(hwnd, CB_GETLBTEXTLEN, static_cast<WPARAM>(sel), 0));
    if (len > 0 && len < 1024) {
      text.resize(static_cast<size_t>(len) + 1);
      SendMessageW(hwnd, CB_GETLBTEXT, static_cast<WPARAM>(sel), reinterpret_cast<LPARAM>(text.data()));
      text.resize(static_cast<size_t>(len));
    }
  }
  RECT textRc = rc;
  textRc.left += Px(st, 10);
  textRc.right -= Px(st, 30);
  textRc.top += 1;
  textRc.bottom -= 1;
  SetBkMode(hdc, TRANSPARENT);
  SetTextColor(hdc, enabled ? st.palette.value : st.palette.muted);
  HFONT font = reinterpret_cast<HFONT>(SendMessageW(hwnd, WM_GETFONT, 0, 0));
  HGDIOBJ old = font ? SelectObject(hdc, font) : nullptr;
  DrawTextW(hdc, text.c_str(), -1, &textRc, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
  if (old) {
    SelectObject(hdc, old);
  }
  const int mid = (rc.top + rc.bottom) / 2;
  const int x = rc.right - Px(st, 16);
  PaintChevron(hdc, st, x, mid, SendMessageW(hwnd, CB_GETDROPPEDSTATE, 0, 0) != 0,
               enabled ? st.palette.value : st.palette.muted);
}

LRESULT CALLBACK ComboListProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam, UINT_PTR, DWORD_PTR);

void EnsureComboListTheme(HWND combo, const DialogState& st) {
  if (!combo) {
    return;
  }
  COMBOBOXINFO info = {};
  info.cbSize = sizeof(info);
  if (!GetComboBoxInfo(combo, &info) || !info.hwndList) {
    return;
  }
  if (!GetPropW(info.hwndList, kListHookProp)) {
    SetWindowSubclass(info.hwndList, ComboListProc, kSubComboList, 0);
    SetPropW(info.hwndList, kListHookProp, reinterpret_cast<HANDLE>(static_cast<ULONG_PTR>(1)));
    SetWindowTheme(info.hwndList, L"", L"");
  }
  if (HFONT font = reinterpret_cast<HFONT>(SendMessageW(combo, WM_GETFONT, 0, 0))) {
    SendMessageW(info.hwndList, WM_SETFONT, reinterpret_cast<WPARAM>(font), FALSE);
  }
  int itemH = static_cast<int>(SendMessageW(combo, CB_GETITEMHEIGHT, 0, 0));
  if (itemH < Px(st, 16)) {
    itemH = Px(st, kControlH);
  }
  const int count = static_cast<int>(SendMessageW(combo, CB_GETCOUNT, 0, 0));
  const int visible = (std::clamp)((std::max)(count, 1), 1, 8);
  SetPropW(info.hwndList, kDropMinProp,
           reinterpret_cast<HANDLE>(static_cast<ULONG_PTR>(itemH * visible + Px(st, 2))));
}

void RestoreClosedComboHeight(HWND combo, const DialogState& st) {
  if (!combo) {
    return;
  }
  RECT rc = {};
  GetWindowRect(combo, &rc);
  POINT origin = {rc.left, rc.top};
  if (HWND parent = GetParent(combo)) {
    ScreenToClient(parent, &origin);
  }
  const int width = (std::max)(1, static_cast<int>(rc.right - rc.left));
  const int height = (std::max)(1, Px(st, kControlH));
  if (rc.bottom - rc.top == height) {
    return;
  }
  SetWindowPos(combo, nullptr, origin.x, origin.y, width, height, SWP_NOZORDER | SWP_NOACTIVATE);
}

LRESULT CALLBACK ComboListProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam, UINT_PTR, DWORD_PTR) {
  DialogState* st = StateFrom(hwnd);
  switch (msg) {
  case WM_ERASEBKGND:
    if (st && st->controlBrush) {
      RECT rc = {};
      GetClientRect(hwnd, &rc);
      FillRect(reinterpret_cast<HDC>(wParam), &rc, st->controlBrush);
      return 1;
    }
    break;
  case WM_NCPAINT: {
    const LRESULT hit = DefSubclassProc(hwnd, msg, wParam, lParam);
    if (st) {
      FrameControl(hwnd, st->palette.border);
    }
    return hit;
  }
  case WM_WINDOWPOSCHANGING: {
    auto* pos = reinterpret_cast<WINDOWPOS*>(lParam);
    const int minH = static_cast<int>(reinterpret_cast<ULONG_PTR>(GetPropW(hwnd, kDropMinProp)));
    if (pos && minH > 0 && !(pos->flags & SWP_NOSIZE) && !(pos->flags & SWP_HIDEWINDOW) && pos->cy > 0 &&
        pos->cy < minH) {
      pos->cy = minH;
    }
    break;
  }
  case WM_NCDESTROY:
    RemovePropW(hwnd, kListHookProp);
    RemovePropW(hwnd, kDropMinProp);
    break;
  default:
    break;
  }
  return DefSubclassProc(hwnd, msg, wParam, lParam);
}

LRESULT CALLBACK ComboThemeProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam, UINT_PTR, DWORD_PTR) {
  DialogState* st = StateFrom(hwnd);
  switch (msg) {
  case WM_ERASEBKGND:
    return 1;
  case WM_PAINT: {
    if (st) {
      EnsureComboListTheme(hwnd, *st);
    }
    // Full client blit — partial band clipped ClearType (white streaks under text).
    PaintSession session(hwnd);
    if (st && session.dc()) {
      PaintCombo(hwnd, session.dc(), *st);
    }
    return 0;
  }
  case WM_CTLCOLORLISTBOX:
    if (st) {
      return reinterpret_cast<LRESULT>(
          HandleCtlColor(*st, reinterpret_cast<HDC>(wParam), reinterpret_cast<HWND>(lParam)));
    }
    break;
  case WM_SETFOCUS:
  case WM_KILLFOCUS:
  case WM_ENABLE:
    InvalidateRect(hwnd, nullptr, FALSE);
    if (msg == WM_ENABLE) {
      return 0;
    }
    break;
  case WM_NCDESTROY: {
    COMBOBOXINFO info = {};
    info.cbSize = sizeof(info);
    if (GetComboBoxInfo(hwnd, &info) && info.hwndList) {
      RemoveWindowSubclass(info.hwndList, ComboListProc, kSubComboList);
      RemovePropW(info.hwndList, kListHookProp);
      RemovePropW(info.hwndList, kDropMinProp);
    }
    break;
  }
  case WM_MOUSEWHEEL:
    if (SendMessageW(hwnd, CB_GETDROPPEDSTATE, 0, 0) == FALSE) {
      if (HWND parent = GetParent(hwnd)) {
        return SendMessageW(parent, msg, wParam, lParam);
      }
    }
    break;
  default:
    break;
  }
  return DefSubclassProc(hwnd, msg, wParam, lParam);
}

bool IsModuleCard(SettingsUiLoc::SettingsCard card) {
  using Card = SettingsUiLoc::SettingsCard;
  return card >= Card::Media && card <= Card::GameOverlay;
}

void PaintHeader(HWND hwnd, HDC hdc, const DialogState& st) {
  RECT rc = {};
  GetClientRect(hwnd, &rc);
  if (st.elevatedBrush) {
    FillRect(hdc, &rc, st.elevatedBrush);
  }
  wchar_t text[128] = {};
  GetWindowTextW(hwnd, text, ARRAYSIZE(text));
  SetBkMode(hdc, TRANSPARENT);
  SetTextColor(hdc, st.palette.headerText);
  HFONT font = st.headerFont ? st.headerFont : reinterpret_cast<HFONT>(SendMessageW(hwnd, WM_GETFONT, 0, 0));
  HGDIOBJ old = font ? SelectObject(hdc, font) : nullptr;
  RECT textRc = rc;
  if (st.category == SettingGroup::Modules) {
    const int index = GetDlgCtrlID(hwnd) - kHeaderIdBase;
    if (index >= 0 && index < static_cast<int>(st.headers.size())) {
      textRc.right -= Px(st, 32);
      PaintChevron(hdc, st, rc.right - Px(st, 14), rc.bottom / 2,
                   !st.headers[index].collapsed, st.palette.label);
    }
  }
  DrawTextW(hdc, text, -1, &textRc, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
  if (old) {
    SelectObject(hdc, old);
  }
}

LRESULT CALLBACK HeaderThemeProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam, UINT_PTR, DWORD_PTR) {
  DialogState* st = StateFrom(hwnd);
  switch (msg) {
  case WM_SETCURSOR:
    if (st && st->category == SettingGroup::Modules) {
      SetCursor(LoadCursorW(nullptr, IDC_HAND));
      return TRUE;
    }
    break;
  case WM_SETFOCUS:
  case WM_KILLFOCUS:
    InvalidateRect(hwnd, nullptr, FALSE);
    break;
  case WM_ERASEBKGND:
    return 1;
  case WM_PAINT: {
    PaintSession session(hwnd);
    if (st && session.dc()) {
      PaintHeader(hwnd, session.dc(), *st);
    }
    return 0;
  }
  case WM_MOUSEWHEEL:
    if (HWND parent = GetParent(hwnd)) {
      return SendMessageW(parent, msg, wParam, lParam);
    }
    break;
  default:
    break;
  }
  return DefSubclassProc(hwnd, msg, wParam, lParam);
}

bool FindNoCaseMatch(const wchar_t* haystack, const wchar_t* needle, size_t* start, size_t* length) {
  if (!haystack || !needle || !needle[0]) {
    return false;
  }
  const size_t needleLen = wcslen(needle);
  for (size_t i = 0; haystack[i]; ++i) {
    size_t matched = 0;
    while (haystack[i + matched] && matched < needleLen &&
           towlower(haystack[i + matched]) == towlower(needle[matched])) {
      ++matched;
    }
    if (matched == needleLen) {
      if (start) {
        *start = i;
      }
      if (length) {
        *length = needleLen;
      }
      return true;
    }
  }
  return false;
}

void DrawHighlightedText(HDC hdc, const wchar_t* text, RECT rc, COLORREF normal, COLORREF highlight,
                         const wchar_t* filter) {
  if (!text) {
    return;
  }
  size_t matchStart = 0;
  size_t matchLen = 0;
  const bool hasMatch = filter && filter[0] && FindNoCaseMatch(text, filter, &matchStart, &matchLen);
  SetBkMode(hdc, TRANSPARENT);
  if (!hasMatch) {
    SetTextColor(hdc, normal);
    DrawTextW(hdc, text, -1, &rc, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
    return;
  }
  const size_t total = wcslen(text);
  RECT cursor = rc;
  SIZE size = {};
  if (matchStart > 0) {
    SetTextColor(hdc, normal);
    GetTextExtentPoint32W(hdc, text, static_cast<int>(matchStart), &size);
    RECT part = cursor;
    part.right = (std::min)(cursor.right, cursor.left + size.cx);
    DrawTextW(hdc, text, static_cast<int>(matchStart), &part,
              DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_NOCLIP);
    cursor.left += size.cx;
  }
  if (matchLen > 0 && cursor.left < rc.right) {
    SetTextColor(hdc, highlight);
    GetTextExtentPoint32W(hdc, text + matchStart, static_cast<int>(matchLen), &size);
    RECT part = cursor;
    part.right = (std::min)(cursor.right, cursor.left + size.cx);
    DrawTextW(hdc, text + matchStart, static_cast<int>(matchLen), &part,
              DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_NOCLIP);
    cursor.left += size.cx;
  }
  if (matchStart + matchLen < total && cursor.left < rc.right) {
    SetTextColor(hdc, normal);
    DrawTextW(hdc, text + matchStart + matchLen, -1, &cursor,
              DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
  }
}

void PaintLabel(HWND hwnd, HDC hdc, const DialogState& st) {
  RECT rc = {};
  GetClientRect(hwnd, &rc);
  const bool banner = hwnd == st.banner;
  const bool empty = hwnd == st.emptyLabel;
  const bool title = hwnd == st.pageTitle;
  const bool muted = GetPropW(hwnd, kMutedProp) != nullptr || IsWindowEnabled(hwnd) == FALSE;
  HBRUSH bg = st.elevatedBrush ? st.elevatedBrush : st.windowBrush;
  COLORREF text = muted ? st.palette.muted : st.palette.label;
  if (banner) {
    bg = st.bannerBrush ? st.bannerBrush : st.windowBrush;
    text = st.palette.bannerText;
  } else if (title) {
    bg = st.windowBrush ? st.windowBrush : st.elevatedBrush;
    text = st.palette.text;
  } else if (empty) {
    bg = st.windowBrush ? st.windowBrush : st.elevatedBrush;
    text = st.palette.muted;
  }
  if (bg) {
    FillRect(hdc, &rc, bg);
  }
  wchar_t textBuf[512] = {};
  GetWindowTextW(hwnd, textBuf, ARRAYSIZE(textBuf));
  HFONT font = reinterpret_cast<HFONT>(SendMessageW(hwnd, WM_GETFONT, 0, 0));
  HGDIOBJ old = font ? SelectObject(hdc, font) : nullptr;
  if (!banner && !empty && !title && st.filter[0]) {
    DrawHighlightedText(hdc, textBuf, rc, text, st.palette.accent, st.filter);
  } else {
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, text);
    DrawTextW(hdc, textBuf, -1, &rc, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
  }
  if (old) {
    SelectObject(hdc, old);
  }
}

LRESULT CALLBACK LabelThemeProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam, UINT_PTR, DWORD_PTR) {
  DialogState* st = StateFrom(hwnd);
  switch (msg) {
  case WM_ERASEBKGND:
    return 1;
  case WM_PAINT: {
    PaintSession session(hwnd);
    if (st && session.dc()) {
      PaintLabel(hwnd, session.dc(), *st);
    }
    return 0;
  }
  case WM_ENABLE:
    InvalidateRect(hwnd, nullptr, FALSE);
    return 0;
  case WM_SETTEXT: {
    const LRESULT hit = DefSubclassProc(hwnd, msg, wParam, lParam);
    InvalidateRect(hwnd, nullptr, FALSE);
    return hit;
  }
  case WM_NCHITTEST:
    // STATIC defaults to HTTRANSPARENT. Deliver tooltip and result clicks to the label.
    return HTCLIENT;
  case WM_NCDESTROY:
    RemovePropW(hwnd, kMutedProp);
    break;
  case WM_LBUTTONUP:
    if (st && st->filter[0] && hwnd != st->pageTitle && hwnd != st->emptyLabel && hwnd != st->banner) {
      for (const RowRef& row : st->rows) {
        if (row.label == hwnd) {
          HWND dialog = nullptr;
          for (HWND cur = hwnd; cur; cur = GetParent(cur)) {
            wchar_t cls[32] = {};
            GetClassNameW(cur, cls, ARRAYSIZE(cls));
            if (wcscmp(cls, L"#32770") == 0) {
              dialog = cur;
              break;
            }
          }
          if (dialog) {
            JumpToSetting(dialog, *st, row.schemaIndex);
          }
          return 0;
        }
      }
    }
    break;
  case WM_MOUSEWHEEL:
    if (HWND parent = GetParent(hwnd)) {
      return SendMessageW(parent, msg, wParam, lParam);
    }
    break;
  default:
    break;
  }
  return DefSubclassProc(hwnd, msg, wParam, lParam);
}

std::wstring ValueForKey(const DialogState& st, const wchar_t* key);

void PaintPreview(HWND hwnd, HDC hdc, const DialogState& st) {
  RECT rc = {};
  GetClientRect(hwnd, &rc);
  if (st.elevatedBrush) FillRect(hdc, &rc, st.elevatedBrush);
  FillRoundRectBrush(hdc, rc, Px(st, 18), st.windowBrush);
  RECT title = rc;
  title.left += Px(st, 14);
  title.top += Px(st, 8);
  title.bottom = title.top + Px(st, 18);
  SetBkMode(hdc, TRANSPARENT);
  SetTextColor(hdc, st.palette.muted);
  HFONT ui = st.uiFont ? st.uiFont : reinterpret_cast<HFONT>(SendMessageW(hwnd, WM_GETFONT, 0, 0));
  HGDIOBJ old = ui ? SelectObject(hdc, ui) : nullptr;
  DrawTextW(hdc, SettingsUiLoc::PreviewTitle(st.lang), -1, &title,
            DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);

  const std::wstring shape = ValueForKey(st, L"Appearance.ShapeStyle");
  const std::wstring borderMode = ValueForKey(st, L"Themes.ContourBorderMode");
  int opacity = _wtoi(ValueForKey(st, L"Themes.PillOpacity").c_str());
  if (opacity < 35) {
    opacity = 35;
  }
  if (opacity > 100) {
    opacity = 100;
  }
  const bool notch = _wcsicmp(shape.c_str(), L"notch") == 0;
  const bool flyout = _wcsicmp(shape.c_str(), L"w11") == 0;
  const bool borderless = _wcsicmp(borderMode.c_str(), L"borderless") == 0;
  const bool autoBorder = _wcsicmp(borderMode.c_str(), L"auto") == 0;
  const COLORREF shown = Blend(st.palette.windowBg, st.palette.pillBg, opacity);
  const int pillH = Px(st, notch ? 40 : 46);
  int pillW = (std::min)(Px(st, 420), (std::max)(Px(st, 160), static_cast<int>(rc.right - rc.left) - Px(st, 48)));
  RECT pill = {};
  pill.left = rc.left + ((rc.right - rc.left) - pillW) / 2;
  pill.right = pill.left + pillW;
  pill.top = notch ? title.bottom + Px(st, 4) : rc.bottom - Px(st, 18) - pillH;
  pill.bottom = pill.top + pillH;
  if (pill.top < title.bottom) {
    pill.top = title.bottom;
    pill.bottom = pill.top + pillH;
  }
  HBRUSH fill = CreateSolidBrush(shown);
  HPEN pen = borderless ? reinterpret_cast<HPEN>(GetStockObject(NULL_PEN))
                        : CreatePen(PS_SOLID, (std::max)(1, Px(st, 1)),
                                    autoBorder ? st.palette.accent : st.palette.pillBorder);
  const bool ownedPen = !borderless;
  HGDIOBJ oldBrush = fill ? SelectObject(hdc, fill) : nullptr;
  HGDIOBJ oldPen = pen ? SelectObject(hdc, pen) : nullptr;
  const int radius = notch ? Px(st, 14) : (flyout ? Px(st, 8) : pillH / 2);
  RoundRect(hdc, pill.left, pill.top, pill.right, pill.bottom, radius * 2, radius * 2);
  if (oldPen) {
    SelectObject(hdc, oldPen);
  }
  if (oldBrush) {
    SelectObject(hdc, oldBrush);
  }
  oldPen = nullptr;
  oldBrush = nullptr;
  if (notch && fill) {
    RECT cap = pill;
    cap.bottom = (std::min)(pill.bottom, pill.top + radius);
    FillRect(hdc, &cap, fill);
    if (!borderless && pen) {
      HGDIOBJ stroke = SelectObject(hdc, pen);
      MoveToEx(hdc, pill.left, pill.top, nullptr);
      LineTo(hdc, pill.right, pill.top);
      MoveToEx(hdc, pill.left, pill.top, nullptr);
      LineTo(hdc, pill.left, cap.bottom);
      MoveToEx(hdc, pill.right - 1, pill.top, nullptr);
      LineTo(hdc, pill.right - 1, cap.bottom);
      if (stroke) {
        SelectObject(hdc, stroke);
      }
    }
  }
  if (ownedPen && pen) {
    DeleteObject(pen);
  }
  if (fill) {
    DeleteObject(fill);
  }

  RECT textRc = pill;
  InflateRect(&textRc, -Px(st, 16), 0);
  textRc.right -= Px(st, 18);
  SetTextColor(hdc, st.palette.pillText);
  const auto family = ValueForKey(st, L"Themes.FontFamily");
  HFONT custom = family.empty() ? nullptr : CreateFontW(-Px(st, 20), 0, 0, 0, FW_SEMIBOLD, FALSE,
      FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
      DEFAULT_PITCH, family.c_str());
  HFONT preview = custom ? custom : (st.previewFont ? st.previewFont : ui);
  if (preview) {
    SelectObject(hdc, preview);
  }
  DrawTextW(hdc, L"9:41", -1, &textRc, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
  if (ui) {
    SelectObject(hdc, ui);
  } else {
    SelectObject(hdc, GetStockObject(DEFAULT_GUI_FONT));
  }
  if (custom) DeleteObject(custom);
  SetTextColor(hdc, st.palette.pillMuted);
  DrawTextW(hdc, L"Lux", -1, &textRc, DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
  const int dot = Px(st, 8);
  const int cy = (pill.top + pill.bottom) / 2;
  const int cx = pill.right - Px(st, 18);
  HBRUSH dotBrush = CreateSolidBrush(st.palette.accent);
  if (dotBrush) {
    HGDIOBJ prevBrush = SelectObject(hdc, dotBrush);
    HGDIOBJ prevPen = SelectObject(hdc, GetStockObject(NULL_PEN));
    Ellipse(hdc, cx, cy - dot / 2, cx + dot, cy + dot / 2);
    SelectObject(hdc, prevPen);
    SelectObject(hdc, prevBrush);
    DeleteObject(dotBrush);
  }
  if (old) {
    SelectObject(hdc, old);
  }
}

LRESULT CALLBACK PreviewProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
  DialogState* st = StateFrom(hwnd);
  switch (msg) {
  case WM_ERASEBKGND:
    return 1;
  case WM_PAINT: {
    PaintSession session(hwnd);
    if (st && session.dc()) {
      PaintPreview(hwnd, session.dc(), *st);
    } else if (session.dc()) {
      RECT rc = {};
      GetClientRect(hwnd, &rc);
      FillRect(session.dc(), &rc, reinterpret_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));
    }
    return 0;
  }
  case WM_MOUSEWHEEL:
    if (HWND parent = GetParent(hwnd)) {
      return SendMessageW(parent, msg, wParam, lParam);
    }
    break;
  default:
    break;
  }
  return DefWindowProcW(hwnd, msg, wParam, lParam);
}

int MatchRelevance(const wchar_t* haystack, const wchar_t* needle) {
  if (!needle || !needle[0]) {
    return 1000;
  }
  if (!haystack || !haystack[0]) {
    return 900;
  }
  size_t start = 0;
  size_t length = 0;
  if (!FindNoCaseMatch(haystack, needle, &start, &length)) {
    return 900;
  }
  if (start == 0) {
    return 0;
  }
  if (start > 0) {
    const wchar_t prev = haystack[start - 1];
    if (prev == L'.' || prev == L' ' || prev == L'-' || prev == L'_') {
      return 100 + static_cast<int>(start);
    }
  }
  return 200 + static_cast<int>(start);
}

int RowMatchRelevance(const RowRef& row, const wchar_t* filter) {
  const SettingDef& def = kSettingSchema[row.schemaIndex];
  const int labelScore = MatchRelevance(row.labelText.c_str(), filter);
  const int keyScore = MatchRelevance(def.key, filter) + 50;
  return (std::min)(labelScore, keyScore);
}

int GroupNavRank(SettingGroup group) {
  for (int i = 0; i < static_cast<int>(ARRAYSIZE(kNavOrder)); ++i) {
    if (kNavOrder[i] == group) {
      return i;
    }
  }
  return 100;
}

bool RowMatchesFilter(const RowRef& row, const wchar_t* filter) {
  if (!filter || !filter[0]) {
    return true;
  }
  const SettingDef& def = kSettingSchema[row.schemaIndex];
  return FindNoCaseMatch(def.key, filter, nullptr, nullptr) ||
         FindNoCaseMatch(row.labelText.c_str(), filter, nullptr, nullptr);
}

bool RowVisible(const DialogState& st, const RowRef& row) {
  if (!RowMatchesFilter(row, st.filter)) {
    return false;
  }
  if (st.filter[0] != L'\0') {
    return true;
  }
  return kSettingSchema[row.schemaIndex].group == st.category;
}

std::wstring DisplayLabelForRow(const DialogState& st, const RowRef& row) {
  if (st.filter[0] == L'\0') {
    return row.labelText;
  }
  const SettingDef& def = kSettingSchema[row.schemaIndex];
  std::wstring text = row.labelText;
  text += L"  ·  ";
  text += SettingsUiLoc::GroupTitle(st.lang, def.group);
  return text;
}

void SyncRowDisplayText(DialogState& st) {
  for (RowRef& row : st.rows) {
    const std::wstring text = DisplayLabelForRow(st, row);
    if (row.label) {
      SetWindowTextW(row.label, text.c_str());
    } else if (row.control) {
      wchar_t cls[32] = {};
      GetClassNameW(row.control, cls, ARRAYSIZE(cls));
      if (_wcsicmp(cls, L"BUTTON") == 0) {
        SetWindowTextW(row.control, text.c_str());
      }
    }
  }
}

void TipSetMaxWidth(DialogState& st) {
  if (st.tooltip) {
    SendMessageW(st.tooltip, TTM_SETMAXTIPWIDTH, 0, Px(st, 340));
  }
}

void TipBind(HWND tip, HWND tool, const wchar_t* text) {
  if (!tip || !tool || !text || !text[0]) {
    return;
  }
  HWND parent = GetParent(tool);
  if (!parent) {
    parent = tool;
  }
  TTTOOLINFOW ti = {};
  ti.cbSize = sizeof(ti);
  ti.uFlags = TTF_IDISHWND | TTF_SUBCLASS;
  ti.hwnd = parent;
  ti.uId = reinterpret_cast<UINT_PTR>(tool);
  ti.lpszText = const_cast<wchar_t*>(text);
  SendMessageW(tip, TTM_ADDTOOLW, 0, reinterpret_cast<LPARAM>(&ti));
  SendMessageW(tip, TTM_UPDATETIPTEXTW, 0, reinterpret_cast<LPARAM>(&ti));
}

void RefreshTooltips(DialogState& st) {
  if (!st.tooltip) {
    return;
  }
  TipSetMaxWidth(st);
  for (const NavItem& item : st.nav) {
    TipBind(st.tooltip, item.button, SettingsUiLoc::GroupHelp(st.lang, item.group));
  }
  for (const RowRef& row : st.rows) {
    const wchar_t* help = SettingsUiLoc::SettingHelp(st.lang, kSettingSchema[row.schemaIndex].key);
    if (row.label) {
      TipBind(st.tooltip, row.label, help);
    }
    TipBind(st.tooltip, row.control, help);
    if (row.swatch) {
      TipBind(st.tooltip, row.swatch, help);
    }
  }
}

void EnsureTooltips(HWND hwnd, DialogState& st) {
  if (st.tooltip) {
    RefreshTooltips(st);
    return;
  }
  st.tooltip = CreateWindowExW(WS_EX_TOPMOST, TOOLTIPS_CLASSW, nullptr,
                               WS_POPUP | TTS_NOPREFIX | TTS_ALWAYSTIP, CW_USEDEFAULT, CW_USEDEFAULT,
                               CW_USEDEFAULT, CW_USEDEFAULT, hwnd, nullptr, GetModuleHandleW(nullptr),
                               nullptr);
  if (!st.tooltip) {
    return;
  }
  SendMessageW(st.tooltip, TTM_SETDELAYTIME, TTDT_INITIAL, 350);
  SendMessageW(st.tooltip, TTM_SETDELAYTIME, TTDT_AUTOPOP, 12000);
  SetWindowPos(st.tooltip, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
  RefreshTooltips(st);
}

void RefreshLanguageChrome(HWND hwnd, DialogState& st);

void UpdatePageTitle(DialogState& st) {
  if (!st.pageTitle) {
    return;
  }
  if (st.filter[0]) {
    SetWindowTextW(st.pageTitle, SettingsUiLoc::SearchResultsTitle(st.lang));
  } else {
    SetWindowTextW(st.pageTitle, SettingsUiLoc::GroupTitle(st.lang, st.category));
  }
}

void UpdateScrollBar(DialogState& st) {
  if (!st.scroll) {
    return;
  }
  RECT rc = {};
  GetClientRect(st.scroll, &rc);
  const int page = (std::max)(1, static_cast<int>(rc.bottom - rc.top));
  const int maxScroll = (std::max)(0, st.contentHeight - page);
  st.scrollY = (std::clamp)(st.scrollY, 0, maxScroll);
  SCROLLINFO si = {};
  si.cbSize = sizeof(si);
  si.fMask = SIF_RANGE | SIF_PAGE | SIF_POS | SIF_DISABLENOSCROLL;
  si.nMin = 0;
  si.nMax = (std::max)(st.contentHeight - 1, 0);
  si.nPage = static_cast<UINT>(page);
  si.nPos = st.scrollY;
  SetScrollInfo(st.scroll, SB_VERT, &si, TRUE);
}

void PlaceContent(DialogState& st) {
  if (!st.content || !st.scroll) {
    return;
  }
  RECT rc = {};
  GetClientRect(st.scroll, &rc);
  const int viewW = (std::max)(1, static_cast<int>(rc.right - rc.left));
  const int height = (std::max)(st.contentHeight, static_cast<int>(rc.bottom - rc.top));
  SetWindowPos(st.content, nullptr, 0, -st.scrollY, viewW, height, SWP_NOZORDER | SWP_NOACTIVATE);
}

void ScrollTo(DialogState& st, int pos) {
  if (!st.scroll) {
    return;
  }
  RECT rc = {};
  GetClientRect(st.scroll, &rc);
  const int page = (std::max)(1, static_cast<int>(rc.bottom - rc.top));
  const int maxScroll = (std::max)(0, st.contentHeight - page);
  const int next = (std::clamp)(pos, 0, maxScroll);
  if (next == st.scrollY) {
    return;
  }
  st.scrollY = next;
  UpdateScrollBar(st);
  PlaceContent(st);
}

LRESULT PaintContentBackground(HWND hwnd, HDC hdc, DialogState* st) {
  RECT rc = {};
  GetClientRect(hwnd, &rc);
  if (!st || !st->windowBrush) {
    FillRect(hdc, &rc, reinterpret_cast<HBRUSH>(GetStockObject(WHITE_BRUSH)));
    return 1;
  }
  FillRect(hdc, &rc, st->windowBrush);
  if (st->elevatedBrush) {
    // The content DC clips children. Only paint shadows for visible cards.
    for (const RECT& card : st->cardRects) {
      RECT bounds = card;
      InflateRect(&bounds, Px(*st, 7), Px(*st, 8));
      if (!RectVisible(hdc, &bounds)) continue;
      if (!st->palette.highContrast) {
        for (int layer = 4; layer >= 1; --layer) {
          RECT shadow = card;
          InflateRect(&shadow, Px(*st, layer), Px(*st, layer));
          OffsetRect(&shadow, 0, Px(*st, 3));
          const int weight = (5 - layer) * (st->palette.dark ? 14 : 2);
          HBRUSH shade = CreateSolidBrush(Blend(st->palette.windowBg, RGB(0, 0, 0), weight));
          FillRoundRectBrush(hdc, shadow, Px(*st, 28 + layer * 2), shade);
          if (shade) DeleteObject(shade);
        }
      }
      FillRoundRectBrush(hdc, card, Px(*st, 28), st->elevatedBrush);
    }
    for (const auto& row : st->rows) {
      if (!IsRectEmpty(&row.editSurface) && RectVisible(hdc, &row.editSurface)) {
        FillRoundRectBrush(hdc, row.editSurface, Px(*st, 14), st->controlBrush);
      }
    }
  }
  return 1;
}

LRESULT CALLBACK ContentProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
LRESULT CALLBACK ScrollProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);

void EnsureWindowClasses() {
  static bool registered = false;
  if (registered) {
    return;
  }
  const HINSTANCE instance = GetModuleHandleW(nullptr);
  auto reg = [&](const wchar_t* name, WNDPROC proc) {
    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = proc;
    wc.hInstance = instance;
    // MAKEINTRESOURCEW: clangd without UNICODE treats IDC_ARROW as LPSTR.
    wc.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
    wc.lpszClassName = name;
    wc.style = CS_DBLCLKS | CS_HREDRAW | CS_VREDRAW;
    RegisterClassExW(&wc);
  };
  reg(kScrollClass, ScrollProc);
  reg(kContentClass, ContentProc);
  reg(kSliderClass, SliderProc);
  reg(kPreviewClass, PreviewProc);
  registered = true;
}

std::wstring GetControlText(HWND control) {
  const int len = GetWindowTextLengthW(control);
  if (len <= 0) {
    return {};
  }
  std::wstring text(static_cast<size_t>(len) + 1, L'\0');
  const int copied = GetWindowTextW(control, &text[0], len + 1);
  if (copied <= 0) {
    return {};
  }
  text.resize(static_cast<size_t>(copied));
  return text;
}

bool IsSlider(HWND hwnd) {
  wchar_t cls[64] = {};
  GetClassNameW(hwnd, cls, ARRAYSIZE(cls));
  return wcscmp(cls, kSliderClass) == 0;
}

bool IsComboBox(HWND hwnd) {
  wchar_t cls[32] = {};
  if (!hwnd) {
    return false;
  }
  GetClassNameW(hwnd, cls, ARRAYSIZE(cls));
  return _wcsicmp(cls, L"COMBOBOX") == 0;
}

void SyncComboItemHeight(HWND combo, const DialogState& st) {
  if (!combo) {
    return;
  }
  HFONT font = reinterpret_cast<HFONT>(SendMessageW(combo, WM_GETFONT, 0, 0));
  if (!font) {
    return;
  }
  HDC hdc = GetDC(combo);
  if (!hdc) {
    return;
  }
  HGDIOBJ old = SelectObject(hdc, font);
  TEXTMETRICW metrics = {};
  const BOOL measured = GetTextMetricsW(hdc, &metrics);
  if (old) {
    SelectObject(hdc, old);
  }
  ReleaseDC(combo, hdc);
  if (!measured) {
    return;
  }
  const int itemH = (std::max)(Px(st, 28), static_cast<int>(metrics.tmHeight) + Px(st, 8));
  SendMessageW(combo, CB_SETITEMHEIGHT, 0, itemH);
  // The native closed band adds its own edges around the selection field.
  const int selection = (std::max)(Px(st, 16), Px(st, kControlH) - 6);
  SendMessageW(combo, CB_SETITEMHEIGHT, static_cast<WPARAM>(-1), selection);
}

int EnumIndexForValue(const SettingDef& def, const std::wstring& value) {
  for (size_t e = 0; e < def.enumCount; ++e) {
    if (_wcsicmp(def.enums[e].value, value.c_str()) == 0) {
      return static_cast<int>(e);
    }
  }
  return -1;
}

int EnumDefaultIndex(const SettingDef& def) {
  for (size_t e = 0; e < def.enumCount; ++e) {
    if (def.defaultString && _wcsicmp(def.enums[e].value, def.defaultString) == 0) {
      return static_cast<int>(e);
    }
  }
  return 0;
}

std::wstring ComboEnumValue(const RowRef& row) {
  const SettingDef& def = kSettingSchema[row.schemaIndex];
  const int sel = static_cast<int>(SendMessageW(row.control, CB_GETCURSEL, 0, 0));
  if (sel < 0) {
    return def.defaultString ? def.defaultString : L"";
  }
  if (static_cast<size_t>(sel) < def.enumCount) {
    return def.enums[sel].value;
  }
  const int len = static_cast<int>(SendMessageW(row.control, CB_GETLBTEXTLEN, sel, 0));
  if (len <= 0) {
    return def.defaultString ? def.defaultString : L"";
  }
  std::wstring text(static_cast<size_t>(len) + 1, L'\0');
  SendMessageW(row.control, CB_GETLBTEXT, static_cast<WPARAM>(sel), reinterpret_cast<LPARAM>(text.data()));
  text.resize(static_cast<size_t>(len));
  return text;
}

int CALLBACK CollectFontFamily(const LOGFONTW* font, const TEXTMETRICW*, DWORD type, LPARAM context) {
  if ((type & RASTER_FONTTYPE) || font->lfCharSet == SYMBOL_CHARSET ||
      !font->lfFaceName[0] || font->lfFaceName[0] == L'@') {
    return 1;
  }
  auto& names = *reinterpret_cast<std::vector<std::wstring>*>(context);
  names.emplace_back(font->lfFaceName);
  return 1;
}

void FillEnumItems(HWND combo, const SettingDef& def, SettingsUiLoc::Lang lang) {
  for (size_t e = 0; e < def.enumCount; ++e) {
    SendMessageW(combo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(SettingsUiLoc::EnumLabel(lang, def, e)));
  }
  if (def.enums != kFontFamilyEnums) return;

  std::vector<std::wstring> families;
  if (HDC dc = GetDC(combo)) {
    LOGFONTW query{};
    query.lfCharSet = DEFAULT_CHARSET;
    EnumFontFamiliesExW(dc, &query, CollectFontFamily, reinterpret_cast<LPARAM>(&families), 0);
    ReleaseDC(combo, dc);
  }
  std::sort(families.begin(), families.end(), [](const auto& a, const auto& b) {
    return _wcsicmp(a.c_str(), b.c_str()) < 0;
  });
  const wchar_t* previous = nullptr;
  for (const auto& family : families) {
    if (previous && _wcsicmp(previous, family.c_str()) == 0) continue;
    SendMessageW(combo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(family.c_str()));
    previous = family.c_str();
  }
}

void SelectEnumValue(HWND combo, const SettingDef& def, const std::wstring& value) {
  int matched = EnumIndexForValue(def, value);
  if (matched < 0 && def.enums == kFontFamilyEnums) {
    matched = static_cast<int>(SendMessageW(combo, CB_FINDSTRINGEXACT, static_cast<WPARAM>(-1),
                                            reinterpret_cast<LPARAM>(value.c_str())));
  }
  if (matched >= 0) {
    SendMessageW(combo, CB_SETCURSEL, static_cast<WPARAM>(matched), 0);
    InvalidateRect(combo, nullptr, FALSE);
    return;
  }
  if (!value.empty()) {
    const int added =
        static_cast<int>(SendMessageW(combo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(value.c_str())));
    if (added >= 0) {
      SendMessageW(combo, CB_SETCURSEL, static_cast<WPARAM>(added), 0);
      InvalidateRect(combo, nullptr, FALSE);
      return;
    }
  }
  SendMessageW(combo, CB_SETCURSEL, static_cast<WPARAM>(EnumDefaultIndex(def)), 0);
  InvalidateRect(combo, nullptr, FALSE);
}

std::wstring ReadRowValue(const RowRef& row) {
  const SettingDef& def = kSettingSchema[row.schemaIndex];
  if (def.type == SettingType::Bool) {
    return SendMessageW(row.control, BM_GETCHECK, 0, 0) == BST_CHECKED ? L"1" : L"0";
  }
  if (def.type == SettingType::Enum && def.enums && def.enumCount > 0) {
    return ComboEnumValue(row);
  }
  if (UseSlider(def) && IsSlider(row.control)) {
    const int value = static_cast<int>(SendMessageW(row.control, kSliderGetPos, 0, 0));
    return std::to_wstring(value);
  }
  const std::wstring text = GetControlText(row.control);
  if (def.type == SettingType::Int) {
    wchar_t* end = nullptr;
    long value = wcstol(text.c_str(), &end, 10);
    while (end && iswspace(*end)) {
      ++end;
    }
    if (end == text.c_str() || (end && *end != L'\0')) {
      value = wcstol(def.defaultString ? def.defaultString : L"0", nullptr, 10);
    }
    if (def.minValue < def.maxValue) {
      value = (std::max)(static_cast<long>(def.minValue), value);
      value = (std::min)(static_cast<long>(def.maxValue), value);
    }
    return std::to_wstring(value);
  }
  return text;
}

std::wstring ValueForKey(const DialogState& st, const wchar_t* key) {
  if (!key) {
    return {};
  }
  for (const RowRef& row : st.rows) {
    if (wcscmp(kSettingSchema[row.schemaIndex].key, key) == 0) {
      return ReadRowValue(row);
    }
  }
  return {};
}

struct DialogLookup final : SettingsValueLookup {
  const DialogState* state = nullptr;
  explicit DialogLookup(const DialogState* value) : state(value) {}
  std::wstring Value(const wchar_t* key) const override { return state ? ValueForKey(*state, key) : std::wstring(); }
};

void WriteRowValue(const RowRef& row, const std::wstring& value) {
    const SettingDef& def = kSettingSchema[row.schemaIndex];
  if (def.type == SettingType::Bool) {
    SendMessageW(row.control, BM_SETCHECK, value == L"1" ? BST_CHECKED : BST_UNCHECKED, 0);
    InvalidateRect(row.control, nullptr, FALSE);
    return;
  }
  if (def.type == SettingType::Enum && def.enums && def.enumCount > 0) {
    SelectEnumValue(row.control, def, value);
    return;
  }
  if (UseSlider(def) && IsSlider(row.control)) {
    SendMessageW(row.control, kSliderSetPos, static_cast<WPARAM>(wcstol(value.c_str(), nullptr, 10)), 0);
    return;
  }
  SetWindowTextW(row.control, value.c_str());
}

void RefreshLanguageChrome(HWND hwnd, DialogState& st) {
  const SettingsUiLoc::Lang lang = SettingsUiLoc::ResolveLang();
  if (lang == st.lang) {
    return;
  }
  st.lang = lang;
  SetWindowTextW(hwnd, SettingsUiLoc::WindowTitle(st.lang));
  if (st.search) {
    SendMessageW(st.search, EM_SETCUEBANNER, TRUE,
                 reinterpret_cast<LPARAM>(SettingsUiLoc::FilterCue(st.lang)));
  }
  for (NavItem& item : st.nav) {
    if (item.button) {
      SetWindowTextW(item.button, SettingsUiLoc::GroupTitle(st.lang, item.group));
    }
  }
  for (CardHead& head : st.headers) {
    if (head.hwnd) {
      SetWindowTextW(head.hwnd, SettingsUiLoc::CardTitle(st.lang, head.card));
    }
  }
  for (RowRef& row : st.rows) {
    const SettingDef& def = kSettingSchema[row.schemaIndex];
    row.labelText = SettingsUiLoc::SettingLabel(st.lang, def.key);
    if (def.type == SettingType::Enum && def.enums && def.enumCount > 0 && row.control) {
      const std::wstring selected = ComboEnumValue(row);
      SendMessageW(row.control, CB_RESETCONTENT, 0, 0);
      FillEnumItems(row.control, def, st.lang);
      SelectEnumValue(row.control, def, selected);
    }
    if (row.swatch) {
      SetWindowTextW(row.swatch, SettingsUiLoc::ColorPickerLabel(st.lang));
    }
  }
  if (st.resetBtn) {
    SetWindowTextW(st.resetBtn, SettingsUiLoc::ResetDefaults(st.lang));
  }
  if (st.cancelBtn) {
    SetWindowTextW(st.cancelBtn, SettingsUiLoc::Cancel(st.lang));
  }
  if (st.applyBtn) {
    SetWindowTextW(st.applyBtn, SettingsUiLoc::Apply(st.lang));
  }
  if (st.okBtn) {
    SetWindowTextW(st.okBtn, SettingsUiLoc::Ok(st.lang));
  }
  if (st.emptyLabel) {
    SetWindowTextW(st.emptyLabel, SettingsUiLoc::NoMatches(st.lang));
  }
  SyncRowDisplayText(st);
  UpdatePageTitle(st);
  RefreshTooltips(st);
  LayoutContent(st);
}

void CaptureBaseline(DialogState& st) {
  st.baseline.clear();
  st.baseline.reserve(st.rows.size());
  for (const RowRef& row : st.rows) {
    st.baseline.push_back(ReadRowValue(row));
  }
}

void RestoreBaseline(DialogState& st) {
  UpdateGuard guard(st.updating);
  const size_t n = (std::min)(st.rows.size(), st.baseline.size());
  for (size_t i = 0; i < n; ++i) {
    WriteRowValue(st.rows[i], st.baseline[i]);
  }
}

SettingsThemeSource ThemeSourceFrom(const DialogState& st) {
  SettingsThemeSource source;
  source.preset = ValueForKey(st, L"Themes.ThemePreset");
  source.pillBg = ValueForKey(st, L"Themes.PillBgColor");
  source.textPrimary = ValueForKey(st, L"Themes.TextPrimaryColor");
  source.textSecondary = ValueForKey(st, L"Themes.TextSecondaryColor");
  source.borderHex = ValueForKey(st, L"Themes.ContourBorderHex");
  source.accentMode = ValueForKey(st, L"Themes.AccentColorMode");
  source.customAccent = ValueForKey(st, L"Themes.CustomAccentHex");
  source.adaptive = ValueForKey(st, L"Themes.AdaptiveTheme") == L"1";
  source.systemAccent = SettingsThemeSystemAccent();
  source.adaptiveSample = source.adaptive ? SettingsThemeSampleWallpaper() : source.systemAccent;
  source.autoAccent = SettingsThemeAutoAccent();
  return source;
}

void ApplyFonts(DialogState& st) {
  const auto assign = [&](HWND hwnd, HFONT font) {
    if (hwnd && font) {
      SendMessageW(hwnd, WM_SETFONT, reinterpret_cast<WPARAM>(font), TRUE);
    }
  };
  assign(st.search, st.uiFont);
  assign(st.pageTitle, st.titleFont ? st.titleFont : st.headerFont);
  assign(st.okBtn, st.uiFont);
  assign(st.cancelBtn, st.uiFont);
  assign(st.applyBtn, st.uiFont);
  assign(st.resetBtn, st.uiFont);
  assign(st.emptyLabel, st.uiFont);
  assign(st.banner, st.uiFont);
  assign(st.preview, st.uiFont);
  for (NavItem& item : st.nav) {
    assign(item.button, st.uiFont);
  }
  for (CardHead& head : st.headers) {
    assign(head.hwnd, st.headerFont ? st.headerFont : st.uiFont);
  }
  for (RowRef& row : st.rows) {
    assign(row.label, st.uiFont);
    assign(row.control, st.uiFont);
    assign(row.swatch, st.uiFont);
    if (IsComboBox(row.control)) {
      SyncComboItemHeight(row.control, st);
      EnsureComboListTheme(row.control, st);
    }
  }
}

void RebuildFonts(DialogState& st) {
  HFONT next = CreateUiFont(st.dpi);
  HFONT header = CreateWeightFont(next, st.dpi, FW_BOLD, 16);
  HFONT title = CreateWeightFont(next, st.dpi, FW_SEMIBOLD, 22);
  HFONT preview = CreateWeightFont(next, st.dpi, FW_SEMIBOLD, 20);
  HFONT previous = st.uiFont;
  HFONT previousHeader = st.headerFont;
  HFONT previousTitle = st.titleFont;
  HFONT previousPreview = st.previewFont;
  st.uiFont = next;
  st.headerFont = header;
  if (st.navIconFont) DeleteObject(st.navIconFont);
  st.navIconFont = CreateFontW(-Px(st, 16), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
      DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY,
      DEFAULT_PITCH, L"Segoe MDL2 Assets");
  st.titleFont = title;
  st.previewFont = preview;
  ApplyFonts(st);
  if (previous) {
    DeleteObject(previous);
  }
  if (previousHeader) {
    DeleteObject(previousHeader);
  }
  if (previousTitle) {
    DeleteObject(previousTitle);
  }
  if (previousPreview) {
    DeleteObject(previousPreview);
  }
}

void ThemeAllControls(DialogState& st) {
  ApplyControlTheme(st.search);
  ApplyControlTheme(st.pageTitle);
  ApplyControlTheme(st.okBtn);
  ApplyControlTheme(st.cancelBtn);
  ApplyControlTheme(st.applyBtn);
  ApplyControlTheme(st.resetBtn);
  ApplyControlTheme(st.emptyLabel);
  ApplyControlTheme(st.banner);
  for (NavItem& item : st.nav) {
    ApplyControlTheme(item.button);
  }
  for (CardHead& head : st.headers) {
    ApplyControlTheme(head.hwnd);
  }
  for (RowRef& row : st.rows) {
    ApplyControlTheme(row.label);
    ApplyControlTheme(row.control);
    ApplyControlTheme(row.swatch);
  }
}

void RefreshTheme(HWND hwnd, DialogState& st);
void UpdateEnabled(DialogState& st);
void LayoutContent(DialogState& st);
void LayoutShell(HWND hwnd, DialogState& st, bool placeOuter);
void JumpToSetting(HWND hwnd, DialogState& st, size_t schemaIndex);
void JumpToFirstMatch(HWND hwnd, DialogState& st);

void InvalidateChrome(HWND hwnd, DialogState& st) {
  RedrawWindow(hwnd, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN | RDW_FRAME | RDW_UPDATENOW);
  if (st.preview) {
    InvalidateRect(st.preview, nullptr, TRUE);
  }
}

void SetBanner(HWND hwnd, DialogState& st, const wchar_t* text) {
  st.bannerText = text ? text : L"";
  if (st.banner) {
    SetWindowTextW(st.banner, st.bannerText.c_str());
  }
  LayoutShell(hwnd, st, false);
}

void ClearBanner(HWND hwnd, DialogState& st) {
  if (st.bannerText.empty()) {
    return;
  }
  SetBanner(hwnd, st, L"");
}

int CardRank(SettingsUiLoc::SettingsCard card) {
  switch (card) {
  case SettingsUiLoc::SettingsCard::ThemeLook:
    return 0;
  case SettingsUiLoc::SettingsCard::ThemeAccent:
    return 1;
  case SettingsUiLoc::SettingsCard::ThemeSurface:
    return 2;
  case SettingsUiLoc::SettingsCard::ThemeBackdrop:
    return 3;
  case SettingsUiLoc::SettingsCard::Appearance:
    return 4;
  case SettingsUiLoc::SettingsCard::Placement:
    return 5;
  case SettingsUiLoc::SettingsCard::Rendering:
    return 6;
  case SettingsUiLoc::SettingsCard::Media:
    return 10;
  case SettingsUiLoc::SettingsCard::MediaClock:
    return 11;
  case SettingsUiLoc::SettingsCard::Lyrics:
    return 12;
  case SettingsUiLoc::SettingsCard::Volume:
    return 13;
  case SettingsUiLoc::SettingsCard::Clipboard:
    return 14;
  case SettingsUiLoc::SettingsCard::Battery:
    return 15;
  case SettingsUiLoc::SettingsCard::Progress:
    return 16;
  case SettingsUiLoc::SettingsCard::CapsLock:
    return 17;
  case SettingsUiLoc::SettingsCard::Weather:
    return 18;
  case SettingsUiLoc::SettingsCard::Calendar:
    return 19;
  case SettingsUiLoc::SettingsCard::Monitor:
    return 20;
  case SettingsUiLoc::SettingsCard::Bluetooth:
    return 21;
  case SettingsUiLoc::SettingsCard::DoNotDisturb:
    return 22;
  case SettingsUiLoc::SettingsCard::FocusTimer:
    return 23;
  case SettingsUiLoc::SettingsCard::QuickLookup:
    return 24;
  case SettingsUiLoc::SettingsCard::FileTray:
    return 25;
  case SettingsUiLoc::SettingsCard::GameOverlay:
    return 26;
  case SettingsUiLoc::SettingsCard::Events:
    return 27;
  case SettingsUiLoc::SettingsCard::Behavior:
    return 28;
  case SettingsUiLoc::SettingsCard::Animations:
    return 29;
  case SettingsUiLoc::SettingsCard::Indicators:
    return 30;
  case SettingsUiLoc::SettingsCard::Shortcuts:
    return 31;
  case SettingsUiLoc::SettingsCard::General:
    return 32;
  default: {
    const SettingsUiLoc::SettingsCard unhandled = card;
    (void)unhandled;
    return 100;
  }
  }
}

bool KeyEquals(const wchar_t* key, const wchar_t* expected) {
  return key && expected && wcscmp(key, expected) == 0;
}

bool KeyPrefix(const wchar_t* key, const wchar_t* prefix) {
  return key && prefix && wcsncmp(key, prefix, wcslen(prefix)) == 0;
}

SettingsUiLoc::SettingsCard CardForKey(const wchar_t* key, SettingGroup group) {
  if (KeyEquals(key, L"Appearance.Position") || KeyEquals(key, L"Appearance.TargetMonitor") ||
      KeyPrefix(key, L"Appearance.Offset") || KeyEquals(key, L"Appearance.SeparateExpandedOffsetY")) {
    return SettingsUiLoc::SettingsCard::Placement;
  }
  if (KeyEquals(key, L"Appearance.BackdropMaterial") || KeyEquals(key, L"Appearance.UseDirectComposition") ||
      KeyEquals(key, L"Appearance.ProgressStyle")) {
    return SettingsUiLoc::SettingsCard::Rendering;
  }
  if (KeyEquals(key, L"Themes.ThemePreset") || KeyEquals(key, L"Themes.AdaptiveTheme") ||
      KeyEquals(key, L"Themes.FontFamily")) {
    return SettingsUiLoc::SettingsCard::ThemeLook;
  }
  if (KeyEquals(key, L"Themes.AccentColorMode") || KeyEquals(key, L"Themes.CustomAccentHex") ||
      KeyEquals(key, L"Themes.AccentBloom") || KeyEquals(key, L"Themes.CalendarAccent") ||
      KeyEquals(key, L"Themes.ClockAccentGlow")) {
    return SettingsUiLoc::SettingsCard::ThemeAccent;
  }
  if (KeyEquals(key, L"Themes.PillOpacity") || KeyEquals(key, L"Themes.TextScale") ||
      KeyEquals(key, L"Themes.TintIntensity") || KeyEquals(key, L"Themes.MaterialDepth") ||
      KeyEquals(key, L"Themes.DropShadow") || KeyEquals(key, L"Themes.ContourBorderMode") ||
      KeyEquals(key, L"Themes.ContourBorderHex") || KeyEquals(key, L"Themes.PillBgColor") ||
      KeyEquals(key, L"Themes.TextPrimaryColor") || KeyEquals(key, L"Themes.TextSecondaryColor")) {
    return SettingsUiLoc::SettingsCard::ThemeSurface;
  }
  if (KeyEquals(key, L"Themes.BackdropMaterial") || KeyEquals(key, L"Themes.BackdropTint") ||
      KeyEquals(key, L"Themes.BackdropFillOpacity")) {
    return SettingsUiLoc::SettingsCard::ThemeBackdrop;
  }
  if (KeyEquals(key, L"Modules.Media") || KeyEquals(key, L"Modules.MediaAutoExpand") ||
      KeyEquals(key, L"Modules.MediaExpandBlocklist") || KeyEquals(key, L"Modules.MediaLikeBridge") ||
      KeyEquals(key, L"Modules.MediaLikeBridgePort")) {
    return SettingsUiLoc::SettingsCard::Media;
  }
  if (KeyEquals(key, L"Modules.MediaPillClock") || KeyEquals(key, L"Modules.MediaPillDate") ||
      KeyEquals(key, L"Modules.ClockFormat") || KeyEquals(key, L"Modules.DateFormat") ||
      KeyEquals(key, L"Modules.ShowSeconds")) {
    return SettingsUiLoc::SettingsCard::MediaClock;
  }
  if (KeyPrefix(key, L"Modules.Lyrics") || KeyPrefix(key, L"Modules.Karaoke") ||
      KeyEquals(key, L"Modules.CollapsedLyrics") || KeyEquals(key, L"Modules.MediaTabLyrics")) {
    return SettingsUiLoc::SettingsCard::Lyrics;
  }
  if (KeyEquals(key, L"Modules.Volume")) {
    return SettingsUiLoc::SettingsCard::Volume;
  }
  if (KeyEquals(key, L"Modules.Clipboard")) {
    return SettingsUiLoc::SettingsCard::Clipboard;
  }
  if (KeyEquals(key, L"Modules.Battery")) {
    return SettingsUiLoc::SettingsCard::Battery;
  }
  if (KeyEquals(key, L"Modules.Progress") || KeyEquals(key, L"Modules.StatusCountdownProgress")) {
    return SettingsUiLoc::SettingsCard::Progress;
  }
  if (KeyEquals(key, L"Modules.CapsLock") || KeyEquals(key, L"Modules.NumLock")) {
    return SettingsUiLoc::SettingsCard::CapsLock;
  }
  if (KeyPrefix(key, L"Modules.Weather")) {
    return SettingsUiLoc::SettingsCard::Weather;
  }
  if (KeyEquals(key, L"Modules.CalendarModule") || KeyEquals(key, L"Modules.FirstDayOfWeek")) {
    return SettingsUiLoc::SettingsCard::Calendar;
  }
  if (KeyEquals(key, L"Modules.HardwareMonitorModule") || KeyEquals(key, L"Modules.ShowMetricText")) {
    return SettingsUiLoc::SettingsCard::Monitor;
  }
  if (KeyPrefix(key, L"Modules.Bluetooth")) {
    return SettingsUiLoc::SettingsCard::Bluetooth;
  }
  if (KeyEquals(key, L"Modules.DoNotDisturbIndicator") || KeyEquals(key, L"Modules.NotificationRespectDnD") ||
      KeyEquals(key, L"Modules.Notifications") || KeyEquals(key, L"Modules.MessengerApps")) {
    return SettingsUiLoc::SettingsCard::DoNotDisturb;
  }
  if (KeyPrefix(key, L"Modules.Timer")) {
    return SettingsUiLoc::SettingsCard::FocusTimer;
  }
  if (KeyEquals(key, L"Modules.QuickLookup")) {
    return SettingsUiLoc::SettingsCard::QuickLookup;
  }
  if (KeyPrefix(key, L"Modules.FileTray")) {
    return SettingsUiLoc::SettingsCard::FileTray;
  }
  if (KeyPrefix(key, L"Modules.GameOverlay")) {
    return SettingsUiLoc::SettingsCard::GameOverlay;
  }
  if (KeyPrefix(key, L"Events.")) {
    return SettingsUiLoc::SettingsCard::Events;
  }
  switch (group) {
  case SettingGroup::Appearance:
    return SettingsUiLoc::SettingsCard::Appearance;
  case SettingGroup::Behavior:
    return SettingsUiLoc::SettingsCard::Behavior;
  case SettingGroup::Animations:
    return SettingsUiLoc::SettingsCard::Animations;
  case SettingGroup::Indicators:
    return SettingsUiLoc::SettingsCard::Indicators;
  case SettingGroup::Shortcuts:
    return SettingsUiLoc::SettingsCard::Shortcuts;
  case SettingGroup::General:
    return SettingsUiLoc::SettingsCard::General;
  case SettingGroup::Themes:
    return SettingsUiLoc::SettingsCard::ThemeLook;
  case SettingGroup::Modules:
    return SettingsUiLoc::SettingsCard::Media;
  case SettingGroup::Events:
    return SettingsUiLoc::SettingsCard::Events;
  case SettingGroup::Runtime:
    return SettingsUiLoc::SettingsCard::General;
  default: {
    const SettingGroup unhandled = group;
    (void)unhandled;
    return SettingsUiLoc::SettingsCard::General;
  }
  }
}

HWND HeaderFor(const DialogState& st, SettingsUiLoc::SettingsCard card) {
  for (const CardHead& head : st.headers) {
    if (head.card == card) {
      return head.hwnd;
    }
  }
  return nullptr;
}

struct RowPlacement {
  RECT label{};
  RECT control{};
  RECT swatch{};
  bool hasLabel = false;
  bool hasSwatch = false;
  int rowAdvance = 0;
};

int Dip(int dpi, int dip) {
  return MulDiv(dip, dpi > 0 ? dpi : 96, 96);
}

struct RowBand {
  int left = 0;
  int width = 0;
};

RowBand RowBandForView(int dpi, int viewW) {
  const int margin = Dip(dpi, 8);
  const int pad = Dip(dpi, kCardPad);
  RowBand band;
  band.left = margin + pad;
  band.width = (std::max)(Dip(dpi, 80), viewW - margin - pad - band.left);
  return band;
}

void ClampBottom(RECT& rc, int limit) {
  if (rc.bottom > limit) {
    rc.bottom = (std::max)(rc.top, static_cast<LONG>(limit));
  }
}

RowPlacement MeasureRow(int dpi, SettingType type, bool colorSwatch, int left, int top, int width) {
  RowPlacement out;
  out.rowAdvance = (std::max)(1, Dip(dpi, kRowH));
  width = (std::max)(1, width);
  const int controlH = (std::max)(1, Dip(dpi, kControlH));
  const int bottomLimit = top + out.rowAdvance;
  if (type == SettingType::Bool) {
    out.control = {left, top, left + width, top + (std::min)(controlH, out.rowAdvance)};
    return out;
  }
  const int gap = Dip(dpi, 8);
  const int minControl = Dip(dpi, colorSwatch ? 40 : 48);
  const int maxControl = Dip(dpi, kMaxControlW);
  // Prefer room for long labels; cap control width so combos/sliders don't stretch.
  int controlW = (std::min)(maxControl, (std::max)(minControl, width / 2));
  int labelW = width - gap - controlW;
  if (labelW > Dip(dpi, kMaxLabelW)) {
    labelW = Dip(dpi, kMaxLabelW);
    controlW = (std::min)(maxControl, (std::max)(minControl, width - gap - labelW));
    labelW = width - gap - controlW;
  }
  if (labelW < Dip(dpi, 72)) {
    labelW = (std::min)(Dip(dpi, 72), (std::max)(0, width - gap - minControl));
    controlW = (std::max)(minControl, width - gap - labelW);
  }
  if (labelW < 0) {
    labelW = 0;
  }
  if (controlW < 1) {
    labelW = (std::max)(0, width / 2);
    controlW = (std::max)(1, width - labelW - (labelW > 0 ? gap : 0));
  }
  const int labelGap = labelW > 0 ? gap : 0;
  const int controlX = left + labelW + labelGap;
  if (labelW > 0) {
    const int labelPad = Dip(dpi, 2);
    out.hasLabel = true;
    out.label = {left, top + labelPad, left + labelW, top + (std::min)(controlH, out.rowAdvance) - labelPad};
    ClampBottom(out.label, bottomLimit);
  }
  if (colorSwatch) {
    const int swatch = (std::min)(controlH, (std::max)(1, controlW));
    int editW = controlW - swatch;
    if (editW < 1) {
      editW = (std::max)(1, controlW / 2);
    }
    out.control = {controlX, top, controlX + editW, top + (std::min)(controlH, out.rowAdvance)};
    out.hasSwatch = true;
    const int swatchX = controlX + controlW - swatch;
    out.swatch = {swatchX, top, swatchX + swatch, top + (std::min)(controlH, out.rowAdvance)};
    if (out.control.right > out.swatch.left) {
      out.control.right = out.swatch.left;
    }
    if (out.control.right < out.control.left) {
      out.control.right = out.control.left;
    }
    ClampBottom(out.control, bottomLimit);
    ClampBottom(out.swatch, bottomLimit);
    return out;
  }
  // Closed combo, edit, and slider occupy one row. The dropdown is a popup
  // (CB_SETMINVISIBLE), not an 8-row-tall HWND that clips the rows below it.
  out.control = {controlX, top, controlX + (std::max)(1, controlW), top + (std::min)(controlH, out.rowAdvance)};
  ClampBottom(out.control, bottomLimit);
  return out;
}

void PlaceControl(HWND hwnd, const RECT& rc, UINT flags) {
  if (!hwnd) {
    return;
  }
  const int width = (std::max)(1, static_cast<int>(rc.right - rc.left));
  const int height = (std::max)(1, static_cast<int>(rc.bottom - rc.top));
  SetWindowPos(hwnd, nullptr, rc.left, rc.top, width, height, flags);
}

// In narrow columns put the caption above the control so the track and
// translated values keep their full width. Other rows share one label column.
int PlaceRow(DialogState& st, RowRef& row, int left, int top, int width, bool stacked = false) {
  const SettingDef& def = kSettingSchema[row.schemaIndex];
  const UINT flags = kMoveNoPaint | SWP_SHOWWINDOW;
  RowPlacement place = MeasureRow(st.dpi, def.type, row.swatch != nullptr, left, top, width);
  st.rowTop[row.schemaIndex] = top;
  if (stacked && place.hasLabel && !place.hasSwatch) {
    place.label = {left, top, left + width, top + Px(st, 20)};
    place.control = {left, top + Px(st, 24), left + width, top + Px(st, 24 + kControlH)};
    place.rowAdvance += Px(st, 24);
  }
  if (place.hasLabel) PlaceControl(row.label, place.label, flags);
  if (def.type == SettingType::String) {
    // One rounded surface behind the borderless edit and its optional color well.
    row.editSurface = place.control;
    if (place.hasSwatch) row.editSurface.right = place.swatch.right;
    const int inset = Px(st, 10);
    place.control.left += inset;
    place.control.right -= place.hasSwatch ? 0 : inset;
    InflateRect(&place.control, 0, -Px(st, 7));
    if (place.hasSwatch) InflateRect(&place.swatch, -Px(st, 3), -Px(st, 3));
  }
  PlaceControl(row.control, place.control, flags);
  if (def.type == SettingType::Enum) {
    // Some native themes force a shorter closed selection after WM_SETFONT.
    // Center that band in the same rounded surface as the other values.
    RECT actual{};
    GetWindowRect(row.control, &actual);
    const int extra = (place.control.bottom - place.control.top) - (actual.bottom - actual.top);
    if (extra > 0) {
      row.editSurface = place.control;
      SetWindowPos(row.control, nullptr, place.control.left, place.control.top + extra / 2,
                   0, 0, flags | SWP_NOSIZE);
    }
  }
  if (place.hasSwatch) PlaceControl(row.swatch, place.swatch, flags);
  return place.rowAdvance;
}

struct ColumnGrid {
  int left, right, width;
};

ColumnGrid TwoColumns(RowBand band, int dpi) {
  const int gap = Dip(dpi, 24);
  const int cell = (band.width - gap) / 2;
  return {band.left, band.left + band.width - cell, cell};
}

int PlaceGroupRows(DialogState& st, const std::vector<size_t>& order, size_t begin, size_t end,
                   RowBand band, int top) {
  using Card = SettingsUiLoc::SettingsCard;
  const Card card = st.rows[order[begin]].card;
  const ColumnGrid grid = TwoColumns(band, st.dpi);
  const bool wide = !st.filter[0] && grid.width >= Px(st, 244);
  int y = top;
  if (wide && card == Card::MediaClock) {
    int rightY = y;
    for (size_t i = begin; i < end; ++i) {
      auto& row = st.rows[order[i]];
      if (kSettingSchema[row.schemaIndex].type == SettingType::Bool) {
        y += PlaceRow(st, row, grid.left, y, grid.width);
      } else {
        rightY += PlaceRow(st, row, grid.right, rightY, grid.width, true);
      }
    }
    return (std::max)(y, rightY);
  }
  for (size_t i = begin; i < end; ++i) {
    auto& row = st.rows[order[i]];
    const auto& def = kSettingSchema[row.schemaIndex];
    if (wide && card == Card::Placement && i + 1 < end &&
        (KeyEquals(def.key, L"Appearance.OffsetX") || KeyEquals(def.key, L"Appearance.SeparateExpandedOffsetY"))) {
      auto& next = st.rows[order[i + 1]];
      const bool pair = KeyEquals(kSettingSchema[next.schemaIndex].key, L"Appearance.OffsetY") ||
                        KeyEquals(kSettingSchema[next.schemaIndex].key, L"Appearance.OffsetYExpanded");
      if (pair) {
        const int leftY = y + (def.type == SettingType::Bool ? Px(st, 24) : 0);
        PlaceRow(st, row, grid.left, leftY, grid.width, true);
        y += PlaceRow(st, next, grid.right, y, grid.width, true);
        ++i;
        continue;
      }
    }
    y += PlaceRow(st, row, band.left, y, band.width);
  }
  return y;
}

void ScrollRowIntoView(DialogState& st, size_t schemaIndex) {
  if (!st.scroll || schemaIndex >= st.rowTop.size()) {
    return;
  }
  const int top = st.rowTop[schemaIndex];
  if (top < 0) {
    return;
  }
  RECT rc = {};
  GetClientRect(st.scroll, &rc);
  const int page = (std::max)(1, static_cast<int>(rc.bottom - rc.top));
  const int rowH = Px(st, kRowH + 24);
  const int margin = Px(st, 8);
  if (top < st.scrollY + margin) {
    ScrollTo(st, top - margin);
  } else if (top + rowH > st.scrollY + page - margin) {
    ScrollTo(st, top + rowH - page + margin);
  }
}

void JumpToSetting(HWND hwnd, DialogState& st, size_t schemaIndex) {
  if (schemaIndex >= kSettingSchemaCount) {
    return;
  }
  const SettingDef& def = kSettingSchema[schemaIndex];
  if (def.group == SettingGroup::Runtime) {
    return;
  }
  st.category = def.group;
  KillTimer(hwnd, kFilterTimer);
  if (st.filter[0]) {
    UpdateGuard guard(st.updating);
    st.filter[0] = 0;
    SetWindowTextW(st.search, L"");
  }
  st.jumpSchemaIndex = schemaIndex;
  for (const auto& row : st.rows) {
    if (row.schemaIndex == schemaIndex) {
      for (auto& head : st.headers) {
        if (head.card == row.card) head.collapsed = false;
      }
      break;
    }
  }
  UpdatePageTitle(st);
  LayoutShell(hwnd, st, false);
  ScrollRowIntoView(st, schemaIndex);
  for (NavItem& item : st.nav) {
    InvalidateRect(item.button, nullptr, FALSE);
  }
  if (st.pageTitle) {
    InvalidateRect(st.pageTitle, nullptr, FALSE);
  }
  (void)hwnd;
}

void JumpToFirstMatch(HWND hwnd, DialogState& st) {
  size_t bestIndex = static_cast<size_t>(-1);
  int bestScore = 10000;
  int bestGroup = 1000;
  for (size_t i = 0; i < st.rows.size(); ++i) {
    if (!RowVisible(st, st.rows[i])) {
      continue;
    }
    const int score = RowMatchRelevance(st.rows[i], st.filter);
    const int group = GroupNavRank(kSettingSchema[st.rows[i].schemaIndex].group);
    if (score < bestScore || (score == bestScore && group < bestGroup) ||
        (score == bestScore && group == bestGroup &&
         (bestIndex == static_cast<size_t>(-1) || i < bestIndex))) {
      bestScore = score;
      bestGroup = group;
      bestIndex = i;
    }
  }
  if (bestIndex != static_cast<size_t>(-1)) {
    JumpToSetting(hwnd, st, st.rows[bestIndex].schemaIndex);
  }
}

void LayoutContent(DialogState& st) {
  if (!st.content) {
    return;
  }
  SyncRowDisplayText(st);
  UpdatePageTitle(st);
  RECT rc = {};
  GetClientRect(st.scroll ? st.scroll : st.content, &rc);
  int width = static_cast<int>(rc.right - rc.left);
  if (width < Px(st, 120)) {
    width = Px(st, 420);
  }
  std::vector<size_t> order;
  order.reserve(st.rows.size());
  for (size_t i = 0; i < st.rows.size(); ++i) {
    if (RowVisible(st, st.rows[i])) {
      order.push_back(i);
    }
  }
  const bool searching = st.filter[0] != L'\0';
  std::sort(order.begin(), order.end(), [&](size_t a, size_t b) {
    if (searching) {
      const int scoreA = RowMatchRelevance(st.rows[a], st.filter);
      const int scoreB = RowMatchRelevance(st.rows[b], st.filter);
      if (scoreA != scoreB) {
        return scoreA < scoreB;
      }
      const int groupA = GroupNavRank(kSettingSchema[st.rows[a].schemaIndex].group);
      const int groupB = GroupNavRank(kSettingSchema[st.rows[b].schemaIndex].group);
      if (groupA != groupB) {
        return groupA < groupB;
      }
      return a < b;
    }
    const int rankA = CardRank(st.rows[a].card);
    const int rankB = CardRank(st.rows[b].card);
    if (rankA != rankB) {
      return rankA < rankB;
    }
    return a < b;
  });

  const UINT hideFlags = SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_HIDEWINDOW | SWP_NOREDRAW;
  for (RowRef& row : st.rows) {
    row.editSurface = {};
    if (row.label) {
      SetWindowPos(row.label, nullptr, 0, 0, 0, 0, hideFlags);
    }
    if (row.control) {
      SetWindowPos(row.control, nullptr, 0, 0, 0, 0, hideFlags);
    }
    if (row.swatch) {
      SetWindowPos(row.swatch, nullptr, 0, 0, 0, 0, hideFlags);
    }
  }
  for (CardHead& head : st.headers) {
    if (head.hwnd) {
      SetWindowPos(head.hwnd, nullptr, 0, 0, 0, 0, hideFlags);
    }
  }

  const int margin = Px(st, 8);
  int y = margin;
  st.cardRects.clear();
  st.rowTop.assign(kSettingSchemaCount, -1);
  const UINT showFlags = SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOREDRAW | SWP_SHOWWINDOW;
  if (st.preview) SetWindowPos(st.preview, nullptr, 0, 0, 0, 0, hideFlags);

  if (order.empty()) {
    if (st.emptyLabel) {
      SetWindowTextW(st.emptyLabel, SettingsUiLoc::NoMatches(st.lang));
      SetWindowPos(st.emptyLabel, nullptr, margin, y, (std::max)(1, width - margin * 2), Px(st, 28), showFlags);
      y += Px(st, 40);
    }
  } else if (st.emptyLabel) {
    SetWindowPos(st.emptyLabel, nullptr, 0, 0, 0, 0, hideFlags);
  }

  const RowBand band = RowBandForView(st.dpi, width);
  for (size_t first = 0; first < order.size();) {
    const auto card = st.rows[order[first]].card;
    size_t end = first + 1;
    while (end < order.size() && (searching || st.rows[order[end]].card == card)) ++end;
    const int cardTop = y;
    const bool accordion = !searching && IsModuleCard(card);
    const bool repeated = wcscmp(SettingsUiLoc::CardTitle(st.lang, card),
                                 SettingsUiLoc::GroupTitle(st.lang, st.category)) == 0;
    bool collapsed = false;
    y += Px(st, accordion ? 12 : kCardPad);
    if (!searching && !repeated) {
      if (HWND header = HeaderFor(st, card)) {
        SetWindowPos(header, nullptr, band.left, y, band.width, Px(st, kHeaderH), showFlags);
        if (accordion) {
          const int index = GetDlgCtrlID(header) - kHeaderIdBase;
          collapsed = st.headers[index].collapsed;
        }
      }
      y += Px(st, kHeaderH);
      if (!collapsed) y += Px(st, 14);
    }
    if (!collapsed) {
      if (!searching && card == SettingsUiLoc::SettingsCard::ThemeLook && st.preview) {
        SetWindowPos(st.preview, nullptr, band.left, y, band.width, Px(st, kPreviewH), showFlags);
        y += Px(st, kPreviewH + 12);
      }
      y = PlaceGroupRows(st, order, first, end, band, y);
    }
    y += Px(st, collapsed ? 12 : 4);
    st.cardRects.push_back({margin, cardTop, width - margin, y});
    y += Px(st, kCardGap);
    first = end;
  }
  st.contentHeight = y + margin;
  UpdateScrollBar(st);
  PlaceContent(st);
  if (st.jumpSchemaIndex != static_cast<size_t>(-1)) {
    const size_t target = st.jumpSchemaIndex;
    st.jumpSchemaIndex = static_cast<size_t>(-1);
    ScrollRowIntoView(st, target);
  }
  InvalidateWindowTree(st.content);
  if (st.scroll) {
    InvalidateWindowTree(st.scroll);
  }
}

void LayoutShell(HWND hwnd, DialogState& st, bool placeOuter) {
  if (st.layingOut) {
    return;
  }
  st.layingOut = true;
  if (placeOuter) {
    RECT outer = {0, 0, Px(st, kDlgClientW), Px(st, kDlgClientH)};
    const DWORD style = static_cast<DWORD>(GetWindowLongPtrW(hwnd, GWL_STYLE));
    const DWORD exStyle = static_cast<DWORD>(GetWindowLongPtrW(hwnd, GWL_EXSTYLE));
    if (!AdjustWindowRectExForDpi(&outer, style, FALSE, exStyle, static_cast<UINT>(st.dpi))) {
      outer.right = Px(st, kDlgClientW) + Px(st, 16);
      outer.bottom = Px(st, kDlgClientH) + Px(st, 48);
    }
    int width = outer.right - outer.left;
    int height = outer.bottom - outer.top;
    HMONITOR monitor = MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST);
    MONITORINFO info = {sizeof(info)};
    int x = 0;
    int y = 0;
    if (GetMonitorInfoW(monitor, &info)) {
      width = (std::min)(width, static_cast<int>(info.rcWork.right - info.rcWork.left));
      height = (std::min)(height, static_cast<int>(info.rcWork.bottom - info.rcWork.top));
      x = info.rcWork.left + ((info.rcWork.right - info.rcWork.left) - width) / 2;
      y = info.rcWork.top + ((info.rcWork.bottom - info.rcWork.top) - height) / 2;
    }
    SetWindowPos(hwnd, nullptr, x, y, width, height, SWP_NOZORDER);
  }

  RECT client = {};
  GetClientRect(hwnd, &client);
  const int clientW = client.right - client.left;
  const int clientH = client.bottom - client.top;
  const int pad = Px(st, kContentPad);
  const int sidebarPad = Px(st, 8);
  const int bannerH = st.bannerText.empty() ? 0 : Px(st, 28);
  const int footerH = Px(st, kFooterH);
  const int footerTop = clientH - footerH;
  const int navW = Px(st, kSidebarW);
  const int available = (std::max)(1, clientW - navW - pad - Px(st, 4));
  const bool general = st.category == SettingGroup::General && !st.filter[0];
  const int contentW = (std::min)(available, Px(st, general ? 740 : 1010));
  const int contentX = navW + (available - contentW) / 2 + Px(st, 10);

  const int inset = Px(st, 12);
  st.searchSurface = {inset, pad, navW - inset, pad + Px(st, kSearchH)};
  const int titleH = Px(st, kPageTitleH);
  if (st.search) {
    SetWindowPos(st.search, nullptr, inset + Px(st, 32), pad + Px(st, 9),
                 navW - inset * 2 - Px(st, 38), Px(st, 20), kMoveNoPaint);
    SendMessageW(st.search, EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN, MAKELPARAM(1, 1));
  }
  const int sectionH = Px(st, 32);
  int y = st.searchSurface.bottom + Px(st, 6);
  const int step = (std::min)(Px(st, 44), (footerTop - sidebarPad - y - 3 * sectionH) / static_cast<int>(ARRAYSIZE(kNavOrder)));
  int section = 0;
  for (size_t i = 0; i < st.nav.size(); ++i) {
    if (i == 0 || i == 3 || i == 5) {
      st.navGroups[section++] = {inset + Px(st, 8), y, navW - inset, y + sectionH};
      y += sectionH;
    }
    SetWindowPos(st.nav[i].button, nullptr, sidebarPad, y, navW - sidebarPad * 2,
                 (std::max)(1, step - Px(st, 2)), kMoveNoPaint);
    y += step;
  }
  if (st.pageTitle) {
    SetWindowPos(st.pageTitle, nullptr, contentX + Px(st, 8), pad, contentW - Px(st, 16), titleH, kMoveNoPaint);
  }
  const int scrollTop = pad + titleH + Px(st, 10);
  const int contentBottom = footerTop - bannerH - (bannerH > 0 ? Px(st, 4) : Px(st, 10));
  const int contentH = (std::max)(Px(st, 80), contentBottom - scrollTop);
  if (st.scroll) {
    SetWindowPos(st.scroll, nullptr, contentX, scrollTop, contentW, contentH, kMoveNoPaint);
  }
  if (st.banner) {
    if (bannerH > 0) {
      SetWindowPos(st.banner, nullptr, contentX, scrollTop + contentH + Px(st, 4), contentW, bannerH,
                   kMoveNoPaint | SWP_SHOWWINDOW);
    } else {
      SetWindowPos(st.banner, nullptr, 0, 0, 0, 0, kMoveNoPaint | SWP_HIDEWINDOW | SWP_NOMOVE | SWP_NOSIZE);
    }
  }

  const int btnH = Px(st, 34);
  const int btnY = footerTop + (footerH - btnH) / 2;
  const int gap = Px(st, 8);
  const int btnW = Px(st, kFooterBtnW);
  int x = clientW - pad;
  if (st.okBtn) {
    x -= btnW;
    SetWindowPos(st.okBtn, nullptr, x, btnY, btnW, btnH, kMoveNoPaint);
  }
  if (st.applyBtn) {
    x -= gap + btnW;
    SetWindowPos(st.applyBtn, nullptr, x, btnY, btnW, btnH, kMoveNoPaint);
  }
  if (st.cancelBtn) {
    x -= gap + btnW;
    SetWindowPos(st.cancelBtn, nullptr, x, btnY, btnW, btnH, kMoveNoPaint);
  }
  if (st.resetBtn) {
    SetWindowPos(st.resetBtn, nullptr, pad, btnY, Px(st, 168), btnH, kMoveNoPaint);
  }
  LayoutContent(st);
  InvalidateWindowTree(hwnd);
  st.layingOut = false;
}

void UpdateEnabled(DialogState& st) {
  DialogLookup lookup(&st);
  for (RowRef& row : st.rows) {
    const bool enabled = SettingsControlIsEnabled(kSettingSchema[row.schemaIndex].key, lookup);
    auto apply = [&](HWND hwnd) {
      if (!hwnd) {
        return;
      }
      const bool current = IsWindowEnabled(hwnd) != FALSE;
      if (current != enabled) {
        EnableWindow(hwnd, enabled ? TRUE : FALSE);
      }
    };
    apply(row.control);
    apply(row.swatch);
    // Leave the STATIC label enabled. With visual styles stripped, a disabled
    // static ignores WM_CTLCOLORSTATIC and draws embossed gray text.
    if (row.label) {
      const bool wasMuted = GetPropW(row.label, kMutedProp) != nullptr;
      const bool shouldMute = !enabled;
      if (wasMuted != shouldMute) {
        if (shouldMute) {
          SetPropW(row.label, kMutedProp, reinterpret_cast<HANDLE>(static_cast<ULONG_PTR>(1)));
        } else {
          RemovePropW(row.label, kMutedProp);
        }
        InvalidateRect(row.label, nullptr, FALSE);
      }
      if (IsWindowEnabled(row.label) == FALSE) {
        EnableWindow(row.label, TRUE);
      }
    }
  }
}

void RefreshTheme(HWND hwnd, DialogState& st) {
  SettingsThemeSource source = ThemeSourceFrom(st);
  HIGHCONTRASTW contrast = {sizeof(contrast)};
  if (SystemParametersInfoW(SPI_GETHIGHCONTRAST, sizeof(contrast), &contrast, 0) &&
      (contrast.dwFlags & HCF_HIGHCONTRASTON)) {
    source.highContrast = true;
  }
  st.palette = BuildSettingsDialogPalette(source);
  RebuildBrushes(st);
  ApplySettingsWindowChrome(hwnd, st.palette);
  if (st.scroll) {
    AllowSettingsControlDarkMode(st.scroll, st.palette.dark);
  }
  ThemeAllControls(st);
  if (st.ready) {
    InvalidateChrome(hwnd, st);
  }
}

void OnSettingChanged(HWND hwnd, DialogState& st, const wchar_t* key) {
  if (!st.ready || st.updating) {
    return;
  }
  COLORREF color = 0;
  if (IsCustomPaletteKey(key) && SettingsThemeTryParseHex(ValueForKey(st, key).c_str(), &color)) {
    // A manual color would otherwise be hidden by the preset or wallpaper sampling.
    UpdateGuard guard(st.updating);
    for (const auto& row : st.rows) {
      const auto* name = kSettingSchema[row.schemaIndex].key;
      if (KeyEquals(name, L"Themes.ThemePreset")) WriteRowValue(row, L"custom");
      if (KeyEquals(name, L"Themes.AdaptiveTheme")) WriteRowValue(row, L"0");
    }
  }
  ClearBanner(hwnd, st);
  UpdateEnabled(st);
  if (AffectsPalette(key)) {
    RefreshTheme(hwnd, st);
  } else if (st.preview) {
    InvalidateRect(st.preview, nullptr, TRUE);
  }
  for (NavItem& item : st.nav) {
    InvalidateRect(item.button, nullptr, FALSE);
  }
}

const wchar_t* KeyForControl(const DialogState& st, int id) {
  if (id >= kSwatchIdBase && id < kSwatchIdBase + static_cast<int>(kSettingSchemaCount)) {
    return kSettingSchema[id - kSwatchIdBase].key;
  }
  if (id >= kControlIdBase && id < kControlIdBase + static_cast<int>(kSettingSchemaCount)) {
    return kSettingSchema[id - kControlIdBase].key;
  }
  (void)st;
  return nullptr;
}

RowRef* RowForControlId(DialogState& st, int id) {
  int index = -1;
  if (id >= kSwatchIdBase && id < kSwatchIdBase + static_cast<int>(kSettingSchemaCount)) {
    index = id - kSwatchIdBase;
  } else if (id >= kControlIdBase && id < kControlIdBase + static_cast<int>(kSettingSchemaCount)) {
    index = id - kControlIdBase;
  }
  if (index < 0) {
    return nullptr;
  }
  for (RowRef& row : st.rows) {
    if (static_cast<int>(row.schemaIndex) == index) {
      return &row;
    }
  }
  return nullptr;
}

void PickColor(HWND hwnd, DialogState& st, RowRef& row) {
  COLORREF parsed = st.palette.accent;
  const std::wstring text = GetControlText(row.control);
  COLORREF fromEdit = 0;
  if (SettingsThemeTryParseHex(text.c_str(), &fromEdit)) {
    parsed = fromEdit;
  }
  CHOOSECOLORW choose = {};
  choose.lStructSize = sizeof(choose);
  choose.hwndOwner = hwnd;
  choose.rgbResult = parsed;
  choose.lpCustColors = st.customColors;
  choose.Flags = CC_FULLOPEN | CC_RGBINIT | CC_ANYCOLOR;
  if (!ChooseColorW(&choose)) {
    return;
  }
  wchar_t hex[16] = {};
  swprintf_s(hex, L"#%02X%02X%02X", GetRValue(choose.rgbResult), GetGValue(choose.rgbResult),
             GetBValue(choose.rgbResult));
  SetWindowTextW(row.control, hex);
  if (row.swatch) {
    InvalidateRect(row.swatch, nullptr, FALSE);
  }
}

bool IsValidHotkeyKey(const wchar_t* keyName, const std::wstring& value) {
  std::wstring trimmed = value;
  const size_t first = trimmed.find_first_not_of(L" \t\r\n\"'");
  if (first == std::wstring::npos) {
    return false;
  }
  trimmed = trimmed.substr(first, trimmed.find_last_not_of(L" \t\r\n\"'") - first + 1);
  if (wcscmp(keyName, L"Shortcuts.LookupKey") == 0 && _wcsicmp(trimmed.c_str(), L"Space") == 0) {
    return true;
  }
  if (trimmed.size() != 1) {
    return false;
  }
  const wchar_t ch = towupper(trimmed[0]);
  return (ch >= L'A' && ch <= L'Z') || (ch >= L'0' && ch <= L'9');
}

std::wstring NormalizeHotkeyKey(const wchar_t* keyName, const std::wstring& value,
                                const std::wstring& previous) {
  if (IsValidHotkeyKey(keyName, value)) {
    std::wstring trimmed = value;
    const size_t first = trimmed.find_first_not_of(L" \t\r\n\"'");
    trimmed = trimmed.substr(first, trimmed.find_last_not_of(L" \t\r\n\"'") - first + 1);
    if (_wcsicmp(trimmed.c_str(), L"Space") == 0) {
      return L"Space";
    }
    trimmed[0] = towupper(trimmed[0]);
    return trimmed;
  }
  if (IsValidHotkeyKey(keyName, previous)) {
    return NormalizeHotkeyKey(keyName, previous, previous);
  }
  return (keyName && wcscmp(keyName, L"Shortcuts.LookupKey") == 0) ? L"Space" : L"D";
}

void FillControlsFromSchemaDefaults(DialogState& st) {
  UpdateGuard guard(st.updating);
  for (RowRef& row : st.rows) {
    const SettingDef& def = kSettingSchema[row.schemaIndex];
    const wchar_t* defValue = def.defaultString ? def.defaultString : L"";
    if (wcscmp(def.key, L"General.LaunchAtStartup") == 0) {
      WriteRowValue(row, defValue);
      continue;
    }
    if (wcscmp(def.key, L"app.version") == 0) {
      WriteRowValue(row, LUX_APP_VERSION_STRING);
      continue;
    }
    WriteRowValue(row, defValue);
  }
}

bool HotkeysCollide(const DialogState& st) {
  const std::wstring lookupKey =
      NormalizeHotkeyKey(L"Shortcuts.LookupKey", ValueForKey(st, L"Shortcuts.LookupKey"), L"Space");
  const std::wstring hideKey =
      NormalizeHotkeyKey(L"Shortcuts.HideShowKey", ValueForKey(st, L"Shortcuts.HideShowKey"), L"D");
  const bool lookupOn = ValueForKey(st, L"Modules.QuickLookup") == L"1";
  const bool hideOn = ValueForKey(st, L"Shortcuts.HideShowHotkeyEnabled") == L"1";
  return lookupOn && hideOn && !lookupKey.empty() && _wcsicmp(lookupKey.c_str(), hideKey.c_str()) == 0 &&
         _wcsicmp(ValueForKey(st, L"Shortcuts.LookupModifiers").c_str(),
                  ValueForKey(st, L"Shortcuts.HideShowModifiers").c_str()) == 0;
}

bool ResetToFactoryDefaults(HWND hwnd, DialogState& st) {
  const int answer = MessageBoxW(hwnd, SettingsUiLoc::ResetDefaultsConfirm(st.lang),
                                 SettingsUiLoc::ResetDefaultsTitle(st.lang),
                                 MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2);
  if (answer != IDYES) {
    return false;
  }
  if (!SettingsStoreResetToDefaults()) {
    LUX_LOGE(L"Settings dialog: SettingsStoreResetToDefaults failed");
    return false;
  }
  AutostartSetEnabled(false);
  FillControlsFromSchemaDefaults(st);
  CaptureBaseline(st);
  ClearBanner(hwnd, st);
  UpdateEnabled(st);
  RefreshTheme(hwnd, st);
  RefreshLanguageChrome(hwnd, st);
  LayoutContent(st);
  LuxOverlay_OnSettingsChanged();
  return true;
}

bool SaveFromControls(HWND hwnd, DialogState& st) {
  if (HotkeysCollide(st)) {
    SetBanner(hwnd, st, SettingsUiLoc::HotkeyCollision(st.lang));
    MessageBoxW(hwnd, SettingsUiLoc::HotkeyCollision(st.lang), SettingsUiLoc::WindowTitle(st.lang),
                MB_OK | MB_ICONWARNING);
    return false;
  }
  for (const RowRef& row : st.rows) {
    const SettingDef& def = kSettingSchema[row.schemaIndex];
    if (def.type == SettingType::Bool) {
      const bool checked = SendMessageW(row.control, BM_GETCHECK, 0, 0) == BST_CHECKED;
      SettingsSetBool(def.key, checked);
      if (wcscmp(def.key, L"General.LaunchAtStartup") == 0) {
        if (!AutostartSetEnabled(checked)) {
          SetBanner(hwnd, st, SettingsUiLoc::AutostartWriteFailed(st.lang));
          MessageBoxW(hwnd, SettingsUiLoc::AutostartWriteFailed(st.lang), SettingsUiLoc::WindowTitle(st.lang),
                      MB_OK | MB_ICONWARNING);
          const bool live = AutostartIsEnabled();
          SettingsSetBool(def.key, live);
          SendMessageW(row.control, BM_SETCHECK, live ? BST_CHECKED : BST_UNCHECKED, 0);
        }
      }
    } else if (def.type == SettingType::Enum && def.enums && def.enumCount > 0) {
      SettingsSetString(def.key, ComboEnumValue(row).c_str());
    } else if (def.type == SettingType::Int) {
      const std::wstring normalized = ReadRowValue(row);
      SettingsSetString(def.key, normalized.c_str());
    } else {
      std::wstring text = GetControlText(row.control);
      if (wcscmp(def.key, L"Shortcuts.LookupKey") == 0 || wcscmp(def.key, L"Shortcuts.HideShowKey") == 0) {
        const std::wstring previous = SettingsGetString(def.key, def.defaultString);
        text = NormalizeHotkeyKey(def.key, text, previous);
        WriteRowValue(row, text);
      }
      if (wcscmp(def.key, L"Appearance.SizeScale") == 0) {
        wchar_t* end = nullptr;
        float parsed = wcstof(text.c_str(), &end);
        while (end && iswspace(*end)) {
          ++end;
        }
        if (text.empty() || end == text.c_str() || (end && *end != L'\0') || parsed <= 0.1f ||
            parsed >= 10.0f) {
          parsed = 1.0f;
        }
        parsed = (std::max)(0.5f, (std::min)(parsed, 3.0f));
        wchar_t buf[32] = {};
        swprintf_s(buf, L"%.2f", parsed);
        text = buf;
        WriteRowValue(row, text);
      } else if (wcscmp(def.key, L"Animations.TargetFPS") == 0) {
        if (_wcsicmp(text.c_str(), L"auto") != 0) {
          wchar_t* end = nullptr;
          long fps = wcstol(text.c_str(), &end, 10);
          while (end && iswspace(*end)) {
            ++end;
          }
          if (text.empty() || end == text.c_str() || (end && *end != L'\0')) {
            text = L"auto";
          } else {
            fps = (std::max)(15L, (std::min)(fps, 240L));
            wchar_t buf[16] = {};
            swprintf_s(buf, L"%ld", fps);
            text = buf;
          }
          WriteRowValue(row, text);
        }
      }
      SettingsSetString(def.key, text.c_str());
    }
  }
  if (!SettingsStoreSaveUser()) {
    LUX_LOGE(L"Settings dialog: SettingsStoreSaveUser failed");
    return false;
  }
  LuxOverlay_OnSettingsChanged();
  return true;
}

void SubclassButton(HWND hwnd) {
  if (hwnd) {
    SetWindowSubclass(hwnd, ButtonThemeProc, kSubButton, 0);
  }
}

void SubclassEdit(HWND hwnd) {
  if (hwnd) {
    SetWindowSubclass(hwnd, EditThemeProc, kSubEdit, 0);
  }
}

void SubclassCombo(HWND hwnd) {
  if (hwnd) {
    // Owner-draw closed band via PaintCombo; strip visual styles on the combo itself.
    SetWindowTheme(hwnd, L"", L"");
    SetWindowSubclass(hwnd, ComboThemeProc, kSubCombo, 0);
  }
}

constexpr SettingsUiLoc::SettingsCard kAllCards[] = {
    SettingsUiLoc::SettingsCard::ThemeLook,     SettingsUiLoc::SettingsCard::ThemeAccent,
    SettingsUiLoc::SettingsCard::ThemeSurface,  SettingsUiLoc::SettingsCard::ThemeBackdrop,
    SettingsUiLoc::SettingsCard::Media,
    SettingsUiLoc::SettingsCard::MediaClock,    SettingsUiLoc::SettingsCard::Volume,
    SettingsUiLoc::SettingsCard::Clipboard,     SettingsUiLoc::SettingsCard::Battery,
    SettingsUiLoc::SettingsCard::Progress,      SettingsUiLoc::SettingsCard::CapsLock,
    SettingsUiLoc::SettingsCard::Weather,       SettingsUiLoc::SettingsCard::Calendar,
    SettingsUiLoc::SettingsCard::Monitor,       SettingsUiLoc::SettingsCard::Bluetooth,
    SettingsUiLoc::SettingsCard::DoNotDisturb,  SettingsUiLoc::SettingsCard::FocusTimer,
    SettingsUiLoc::SettingsCard::Lyrics,        SettingsUiLoc::SettingsCard::QuickLookup,
    SettingsUiLoc::SettingsCard::FileTray,      SettingsUiLoc::SettingsCard::GameOverlay,
    SettingsUiLoc::SettingsCard::Appearance,    SettingsUiLoc::SettingsCard::Placement,
    SettingsUiLoc::SettingsCard::Rendering,     SettingsUiLoc::SettingsCard::Behavior,
    SettingsUiLoc::SettingsCard::Animations,    SettingsUiLoc::SettingsCard::Indicators,
    SettingsUiLoc::SettingsCard::Shortcuts,     SettingsUiLoc::SettingsCard::General,
};

void BuildControls(HWND hwnd, DialogState& st) {
  st.lang = SettingsUiLoc::ResolveLang();
  EnsureWindowClasses();
  const COLORREF seeds[] = {RGB(0x4C, 0xC9, 0xF0), RGB(0x08, 0x08, 0x0A), RGB(0x1C, 0x1C, 0x1E),
                            RGB(0x11, 0x17, 0x21), RGB(0x2E, 0x34, 0x40), RGB(0x0C, 0x15, 0x12),
                            RGB(0x1A, 0x15, 0x12), RGB(0x16, 0x11, 0x1C), RGB(0xF5, 0xF6, 0xF8),
                            RGB(0xFF, 0xFF, 0xFF), RGB(0x9B, 0x9B, 0xA5), RGB(0xE8, 0xA8, 0x38),
                            RGB(0x51, 0xCF, 0x66), RGB(0xFF, 0x6B, 0x6B), RGB(0x84, 0x5E, 0xF7),
                            RGB(0x33, 0x33, 0x38)};
  for (int i = 0; i < 16; ++i) {
    st.customColors[i] = seeds[i];
  }

  const HINSTANCE instance = GetModuleHandleW(nullptr);
  st.search = CreateWindowExW(0, L"EDIT", L"",
                              WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_CLIPSIBLINGS | ES_AUTOHSCROLL, 0, 0, 0,
                              0, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdSearch)), instance,
                              nullptr);
  SendMessageW(st.search, EM_SETCUEBANNER, TRUE, reinterpret_cast<LPARAM>(SettingsUiLoc::FilterCue(st.lang)));
  SubclassEdit(st.search);

  st.pageTitle = CreateWindowExW(0, L"STATIC", SettingsUiLoc::GroupTitle(st.lang, st.category),
                                 WS_CHILD | WS_VISIBLE | SS_LEFT | SS_NOPREFIX | SS_ENDELLIPSIS, 0, 0, 0, 0,
                                 hwnd, nullptr, instance, nullptr);
  if (st.pageTitle) {
    SetWindowSubclass(st.pageTitle, LabelThemeProc, kSubLabel, 0);
  }

  for (int i = 0; i < static_cast<int>(ARRAYSIZE(kNavOrder)); ++i) {
    NavItem item;
    item.group = kNavOrder[i];
    item.button = CreateWindowExW(
        0, L"BUTTON", SettingsUiLoc::GroupTitle(st.lang, item.group),
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, 0, 0, 0, 0, hwnd,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kNavIdBase + i)), instance, nullptr);
    SetPropW(item.button, kNavProp, reinterpret_cast<HANDLE>(static_cast<ULONG_PTR>(1)));
    SubclassButton(item.button);
    st.nav.push_back(item);
  }

  st.scroll = CreateWindowExW(WS_EX_CONTROLPARENT, kScrollClass, L"",
                              WS_CHILD | WS_VISIBLE | WS_VSCROLL | WS_CLIPCHILDREN | WS_CLIPSIBLINGS | WS_TABSTOP,
                              0, 0, 0, 0, hwnd, nullptr, instance, nullptr);
  st.content = CreateWindowExW(WS_EX_CONTROLPARENT, kContentClass, L"",
                               WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN | WS_CLIPSIBLINGS, 0, 0, 0, 0, st.scroll,
                               nullptr, instance, nullptr);
  st.preview = CreateWindowExW(0, kPreviewClass, L"", WS_CHILD | WS_CLIPSIBLINGS, 0, 0, 0, 0, st.content, nullptr,
                               instance, nullptr);
  st.emptyLabel = CreateWindowExW(0, L"STATIC", SettingsUiLoc::NoMatches(st.lang),
                                  WS_CHILD | SS_LEFT | SS_NOPREFIX | SS_CENTERIMAGE, 0, 0, 0, 0, st.content,
                                  nullptr, instance, nullptr);
  if (st.emptyLabel) {
    SetWindowSubclass(st.emptyLabel, LabelThemeProc, kSubLabel, 0);
  }

  for (SettingsUiLoc::SettingsCard card : kAllCards) {
    CardHead head;
    head.card = card;
    const bool module = IsModuleCard(card);
    head.collapsed = module && card != SettingsUiLoc::SettingsCard::Media &&
                     card != SettingsUiLoc::SettingsCard::MediaClock;
    const INT_PTR id = kHeaderIdBase + static_cast<INT_PTR>(st.headers.size());
    head.hwnd = CreateWindowExW(0, module ? L"BUTTON" : L"STATIC", SettingsUiLoc::CardTitle(st.lang, card),
                                WS_CHILD | (module ? WS_TABSTOP | BS_PUSHBUTTON : SS_LEFT | SS_NOPREFIX),
                                0, 0, 0, 0, st.content, reinterpret_cast<HMENU>(id), instance, nullptr);
    SetWindowSubclass(head.hwnd, HeaderThemeProc, kSubHeader, 0);
    st.headers.push_back(head);
  }

  for (size_t i = 0; i < kSettingSchemaCount; ++i) {
    const SettingDef& def = kSettingSchema[i];
    if (def.group == SettingGroup::Runtime) {
      continue;
    }
    RowRef row;
    row.schemaIndex = i;
    row.card = CardForKey(def.key, def.group);
    row.labelText = SettingsUiLoc::SettingLabel(st.lang, def.key);
    const int id = kControlIdBase + static_cast<int>(i);
    if (def.type == SettingType::Bool) {
      bool on = SettingsGetBool(def.key, def.defaultString && def.defaultString[0] == L'1');
      if (wcscmp(def.key, L"General.LaunchAtStartup") == 0) {
        on = AutostartIsEnabled();
      }
      row.control = CreateWindowExW(0, L"BUTTON", row.labelText.c_str(),
                                    WS_CHILD | WS_TABSTOP | WS_CLIPSIBLINGS | BS_AUTOCHECKBOX, 0, 0, 0, 0,
                                    st.content, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), instance,
                                    nullptr);
      SendMessageW(row.control, BM_SETCHECK, on ? BST_CHECKED : BST_UNCHECKED, 0);
      SubclassButton(row.control);
    } else if (def.type == SettingType::Enum && def.enums && def.enumCount > 0) {
      row.label = CreateWindowExW(0, L"STATIC", row.labelText.c_str(),
                                  WS_CHILD | SS_LEFT | SS_NOPREFIX | SS_ENDELLIPSIS, 0, 0, 0, 0, st.content,
                                  nullptr, instance, nullptr);
      if (row.label) {
        SetWindowSubclass(row.label, LabelThemeProc, kSubLabel, 0);
      }
      row.control = CreateWindowExW(0, L"COMBOBOX", L"",
                                    WS_CHILD | WS_TABSTOP | WS_CLIPSIBLINGS | CBS_DROPDOWNLIST | WS_VSCROLL, 0, 0,
                                    0, 0, st.content, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), instance,
                                    nullptr);
      FillEnumItems(row.control, def, st.lang);
      SelectEnumValue(row.control, def, SettingsGetString(def.key, def.defaultString));
      SendMessageW(row.control, CB_SETMINVISIBLE, 8, 0);
      SubclassCombo(row.control);
    } else if (UseSlider(def)) {
      row.label = CreateWindowExW(0, L"STATIC", row.labelText.c_str(),
                                  WS_CHILD | SS_LEFT | SS_NOPREFIX | SS_ENDELLIPSIS, 0, 0, 0, 0, st.content,
                                  nullptr, instance, nullptr);
      if (row.label) {
        SetWindowSubclass(row.label, LabelThemeProc, kSubLabel, 0);
      }
      row.control = CreateWindowExW(0, kSliderClass, row.labelText.c_str(), WS_CHILD | WS_TABSTOP | WS_CLIPSIBLINGS | WS_CLIPCHILDREN,
                                    0, 0, 0, 0, st.content, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
                                    instance, nullptr);
      const bool autoHide = wcscmp(def.key, L"Behavior.AutoHideIdleSeconds") == 0;
      if (auto* slider = SliderFrom(row.control)) {
        slider->autoHide = autoHide;
      }
      SendMessageW(row.control, kSliderSetRange, static_cast<WPARAM>(autoHide ? 0 : def.minValue),
                   static_cast<LPARAM>(autoHide ? kMaxAutoHideSeconds + 1 : def.maxValue));
      WriteRowValue(row, SettingsGetString(def.key, def.defaultString));
    } else {
      row.label = CreateWindowExW(0, L"STATIC", row.labelText.c_str(),
                                  WS_CHILD | SS_LEFT | SS_NOPREFIX | SS_ENDELLIPSIS, 0, 0, 0, 0, st.content,
                                  nullptr, instance, nullptr);
      if (row.label) {
        SetWindowSubclass(row.label, LabelThemeProc, kSubLabel, 0);
      }
      const std::wstring value = SettingsGetString(def.key, def.defaultString);
      const DWORD editStyle = WS_CHILD | WS_TABSTOP | WS_CLIPSIBLINGS | ES_AUTOHSCROLL |
                              (wcscmp(def.key, L"app.version") == 0 ? ES_READONLY : 0);
      row.control = CreateWindowExW(0, L"EDIT", value.c_str(), editStyle, 0, 0, 0, 0, st.content,
                                    reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), instance, nullptr);
      SubclassEdit(row.control);
      if (IsColorKey(def.key)) {
        row.swatch = CreateWindowExW(
            0, L"BUTTON", SettingsUiLoc::ColorPickerLabel(st.lang), WS_CHILD | WS_TABSTOP | BS_PUSHBUTTON, 0, 0, 0, 0,
            st.content, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kSwatchIdBase + static_cast<int>(i))),
            instance, nullptr);
        SetPropW(row.swatch, kSwatchProp, row.control);
        SubclassButton(row.swatch);
      }
    }
    st.rows.push_back(std::move(row));
  }

  st.banner = CreateWindowExW(0, L"STATIC", L"", WS_CHILD | SS_LEFT | SS_NOPREFIX | SS_CENTERIMAGE | SS_ENDELLIPSIS,
                              0, 0, 0, 0, hwnd, nullptr, instance, nullptr);
  if (st.banner) {
    SetWindowSubclass(st.banner, LabelThemeProc, kSubLabel, 0);
  }
  st.resetBtn = CreateWindowExW(0, L"BUTTON", SettingsUiLoc::ResetDefaults(st.lang),
                                WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, 0, 0, 0, 0, hwnd,
                                reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdResetDefaults)), instance, nullptr);
  st.cancelBtn = CreateWindowExW(0, L"BUTTON", SettingsUiLoc::Cancel(st.lang),
                                 WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, 0, 0, 0, 0, hwnd,
                                 reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdCancelBtn)), instance, nullptr);
  st.applyBtn = CreateWindowExW(0, L"BUTTON", SettingsUiLoc::Apply(st.lang),
                                WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, 0, 0, 0, 0, hwnd,
                                reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdApply)), instance, nullptr);
  st.okBtn = CreateWindowExW(0, L"BUTTON", SettingsUiLoc::Ok(st.lang),
                             WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON, 0, 0, 0, 0, hwnd,
                             reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdOk)), instance, nullptr);
  SubclassButton(st.resetBtn);
  SubclassButton(st.cancelBtn);
  SubclassButton(st.applyBtn);
  SubclassButton(st.okBtn);

  RebuildFonts(st);
  UpdateEnabled(st);
  RefreshTheme(hwnd, st);
  LayoutShell(hwnd, st, true);
  EnsureTooltips(hwnd, st);
  CaptureBaseline(st);
  st.ready = true;
}

void RemoveSubclasses(DialogState& st) {
  auto drop = [](HWND hwnd, SUBCLASSPROC proc, UINT_PTR id) {
    if (hwnd) {
      RemoveWindowSubclass(hwnd, proc, id);
    }
  };
  drop(st.search, EditThemeProc, kSubEdit);
  drop(st.pageTitle, LabelThemeProc, kSubLabel);
  drop(st.emptyLabel, LabelThemeProc, kSubLabel);
  drop(st.banner, LabelThemeProc, kSubLabel);
  drop(st.okBtn, ButtonThemeProc, kSubButton);
  drop(st.cancelBtn, ButtonThemeProc, kSubButton);
  drop(st.applyBtn, ButtonThemeProc, kSubButton);
  drop(st.resetBtn, ButtonThemeProc, kSubButton);
  for (NavItem& item : st.nav) {
    drop(item.button, ButtonThemeProc, kSubButton);
  }
  for (CardHead& head : st.headers) {
    drop(head.hwnd, HeaderThemeProc, kSubHeader);
  }
  for (RowRef& row : st.rows) {
    drop(row.label, LabelThemeProc, kSubLabel);
    if (row.label) {
      RemovePropW(row.label, kMutedProp);
    }
    if (IsComboBox(row.control)) {
      COMBOBOXINFO info = {};
      info.cbSize = sizeof(info);
      if (GetComboBoxInfo(row.control, &info) && info.hwndList) {
        drop(info.hwndList, ComboListProc, kSubComboList);
        RemovePropW(info.hwndList, kListHookProp);
        RemovePropW(info.hwndList, kDropMinProp);
      }
    }
    drop(row.control, ButtonThemeProc, kSubButton);
    drop(row.control, EditThemeProc, kSubEdit);
    drop(row.control, ComboThemeProc, kSubCombo);
    drop(row.swatch, ButtonThemeProc, kSubButton);
  }
}

LRESULT CALLBACK ContentProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
  HWND scroll = GetParent(hwnd);
  HWND parent = scroll ? GetParent(scroll) : nullptr;
  DialogState* st = parent ? State(parent) : nullptr;
  switch (msg) {
  case WM_CTLCOLORSTATIC:
  case WM_CTLCOLOREDIT:
  case WM_CTLCOLORBTN:
  case WM_CTLCOLORLISTBOX:
    if (st) {
      return reinterpret_cast<LRESULT>(HandleCtlColor(*st, reinterpret_cast<HDC>(wParam), reinterpret_cast<HWND>(lParam)));
    }
    break;
  case WM_ERASEBKGND:
    return PaintContentBackground(hwnd, reinterpret_cast<HDC>(wParam), st);
  case WM_MOUSEWHEEL:
    if (scroll) {
      return SendMessageW(scroll, msg, wParam, lParam);
    }
    break;
  case WM_COMMAND: {
    const WORD code = HIWORD(wParam);
    const int id = LOWORD(wParam);
    if (st && code == BN_CLICKED && id >= kHeaderIdBase &&
        id - kHeaderIdBase < static_cast<int>(st->headers.size())) {
      auto& head = st->headers[id - kHeaderIdBase];
      if (!st->filter[0] && IsModuleCard(head.card)) {
        head.collapsed = !head.collapsed;
        LayoutContent(*st);
        SetFocus(head.hwnd);
        InvalidateRect(head.hwnd, nullptr, FALSE);
      }
      return 0;
    }
    if (st && code == CBN_DROPDOWN) {
      if (RowRef* row = RowForControlId(*st, id)) {
        EnsureComboListTheme(row->control, *st);
      }
    }
    if (st && code == CBN_CLOSEUP) {
      st->suppressCloseUntil = GetTickCount64() + 50;
      if (RowRef* row = RowForControlId(*st, id)) {
        // Opening the list can stretch the combo HWND over the rows under it.
        // Put the closed control back to one row and repaint what it covered.
        RestoreClosedComboHeight(row->control, *st);
        InvalidateWindowTree(hwnd);
      }
    }
    if (st && parent &&
        (code == CBN_SELCHANGE || code == BN_CLICKED || code == EN_CHANGE || code == kSliderChanged)) {
      if (code == BN_CLICKED && id >= kSwatchIdBase) {
        if (RowRef* row = RowForControlId(*st, id)) {
          PickColor(parent, *st, *row);
        }
        return 0;  // Only a confirmed choice sends EN_CHANGE from the edit control.
      }
      OnSettingChanged(parent, *st, KeyForControl(*st, id));
      if (code == CBN_SELCHANGE || code == EN_CHANGE) {
        if (RowRef* row = RowForControlId(*st, id)) {
          if (row->swatch) {
            InvalidateRect(row->swatch, nullptr, FALSE);
          }
          if (row->control) {
            InvalidateRect(row->control, nullptr, FALSE);
          }
        }
      }
    }
    break;
  }
  default:
    break;
  }
  return DefWindowProcW(hwnd, msg, wParam, lParam);
}

LRESULT CALLBACK ScrollProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
  HWND parent = GetParent(hwnd);
  DialogState* st = parent ? State(parent) : nullptr;
  switch (msg) {
  case WM_VSCROLL: {
    if (!st) {
      break;
    }
    SCROLLINFO si = {};
    si.cbSize = sizeof(si);
    si.fMask = SIF_ALL;
    GetScrollInfo(hwnd, SB_VERT, &si);
    int pos = si.nPos;
    switch (LOWORD(wParam)) {
    case SB_LINEUP:
      pos -= Px(*st, kRowH);
      break;
    case SB_LINEDOWN:
      pos += Px(*st, kRowH);
      break;
    case SB_PAGEUP:
      pos -= static_cast<int>(si.nPage);
      break;
    case SB_PAGEDOWN:
      pos += static_cast<int>(si.nPage);
      break;
    case SB_THUMBTRACK:
    case SB_THUMBPOSITION:
      pos = si.nTrackPos;
      break;
    default:
      break;
    }
    ScrollTo(*st, pos);
    return 0;
  }
  case WM_MOUSEWHEEL: {
    if (!st) {
      break;
    }
    st->wheelRemainder += GET_WHEEL_DELTA_WPARAM(wParam);
    const int steps = st->wheelRemainder / WHEEL_DELTA;
    st->wheelRemainder -= steps * WHEEL_DELTA;
    if (steps != 0) {
      ScrollTo(*st, st->scrollY - steps * Px(*st, 48));
    }
    return 0;
  }
  case WM_SIZE:
    if (st && !st->layingOut) {
      UpdateScrollBar(*st);
      PlaceContent(*st);
    }
    return 0;
  case WM_ERASEBKGND:
    if (st && st->windowBrush) {
      RECT rc = {};
      GetClientRect(hwnd, &rc);
      FillRect(reinterpret_cast<HDC>(wParam), &rc, st->windowBrush);
      return 1;
    }
    break;
  case WM_CTLCOLORSTATIC:
  case WM_CTLCOLOREDIT:
  case WM_CTLCOLORBTN:
  case WM_CTLCOLORLISTBOX:
    if (st) {
      return reinterpret_cast<LRESULT>(HandleCtlColor(*st, reinterpret_cast<HDC>(wParam), reinterpret_cast<HWND>(lParam)));
    }
    break;
  default:
    break;
  }
  return DefWindowProcW(hwnd, msg, wParam, lParam);
}

void SelectCategory(HWND hwnd, DialogState& st, SettingGroup group) {
  st.category = group;
  st.filter[0] = L'\0';
  st.jumpSchemaIndex = static_cast<size_t>(-1);
  KillTimer(hwnd, kFilterTimer);
  if (st.search) {
    UpdateGuard guard(st.updating);
    SetWindowTextW(st.search, L"");
  }
  st.scrollY = 0;
  UpdatePageTitle(st);
  LayoutShell(hwnd, st, false);
  for (NavItem& item : st.nav) {
    InvalidateRect(item.button, nullptr, FALSE);
  }
  if (st.pageTitle) {
    InvalidateRect(st.pageTitle, nullptr, FALSE);
  }
}

INT_PTR CALLBACK SettingsProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
  switch (msg) {
  case WM_INITDIALOG: {
    GetApp().settingsHwnd = hwnd;
    auto* st = new DialogState();
    st->dpi = static_cast<int>(GetDpiForWindow(hwnd));
    if (st->dpi < 96) {
      st->dpi = 96;
    }
    SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(st));
    st->lang = SettingsUiLoc::ResolveLang();
    SetWindowTextW(hwnd, SettingsUiLoc::WindowTitle(st->lang));
    if (HICON icon = LoadIconW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(IDI_APP))) {
      SendMessageW(hwnd, WM_SETICON, ICON_BIG, reinterpret_cast<LPARAM>(icon));
      SendMessageW(hwnd, WM_SETICON, ICON_SMALL, reinterpret_cast<LPARAM>(icon));
    }
    BuildControls(hwnd, *st);
    return TRUE;
  }
  case WM_CTLCOLORDLG:
  case WM_CTLCOLORSTATIC:
  case WM_CTLCOLOREDIT:
  case WM_CTLCOLORBTN:
  case WM_CTLCOLORLISTBOX:
    if (DialogState* st = State(hwnd)) {
      return reinterpret_cast<INT_PTR>(
          HandleCtlColor(*st, reinterpret_cast<HDC>(wParam), reinterpret_cast<HWND>(lParam)));
    }
    break;
  case WM_ERASEBKGND:
    if (DialogState* st = State(hwnd)) {
      RECT rc = {};
      GetClientRect(hwnd, &rc);
      HDC hdc = reinterpret_cast<HDC>(wParam);
      if (st->windowBrush) {
        FillRect(hdc, &rc, st->windowBrush);
      }
      const int footer = rc.bottom - Px(*st, kFooterH);
      RECT nav = {0, 0, Px(*st, kSidebarW), footer};
      if (st->navBrush) {
        FillRect(hdc, &nav, st->navBrush);
      }
      PaintSidebar(hdc, *st);
      HPEN pen = CreatePen(PS_SOLID, 1, st->palette.divider);
      if (pen) {
        HGDIOBJ old = SelectObject(hdc, pen);
        const int split = Px(*st, kSidebarW);
        MoveToEx(hdc, split, 0, nullptr);
        LineTo(hdc, split, footer);
        MoveToEx(hdc, 0, footer, nullptr);
        LineTo(hdc, rc.right, footer);
        SelectObject(hdc, old);
        DeleteObject(pen);
      }
      return TRUE;
    }
    break;
  case WM_GETMINMAXINFO:
      if (DialogState* st = State(hwnd)) {
      RECT minRc = {0, 0, Px(*st, kMinClientW), Px(*st, kMinClientH)};
      const DWORD style = static_cast<DWORD>(GetWindowLongPtrW(hwnd, GWL_STYLE));
      const DWORD exStyle = static_cast<DWORD>(GetWindowLongPtrW(hwnd, GWL_EXSTYLE));
      if (!AdjustWindowRectExForDpi(&minRc, style, FALSE, exStyle, static_cast<UINT>(st->dpi))) {
        minRc.right = Px(*st, kMinClientW) + 16;
        minRc.bottom = Px(*st, kMinClientH) + 48;
      }
      MINMAXINFO* info = reinterpret_cast<MINMAXINFO*>(lParam);
      info->ptMinTrackSize.x = minRc.right - minRc.left;
      info->ptMinTrackSize.y = minRc.bottom - minRc.top;
      return TRUE;
    }
    break;
  case WM_SETTINGCHANGE:
  case WM_THEMECHANGED:
    if (DialogState* st = State(hwnd)) {
      const bool themeChange =
          msg == WM_THEMECHANGED || !lParam ||
          (lParam && _wcsicmp(reinterpret_cast<LPCWSTR>(lParam), L"ImmersiveColorSet") == 0) ||
          (lParam && _wcsicmp(reinterpret_cast<LPCWSTR>(lParam), L"WindowsThemeElement") == 0);
      if (themeChange) {
        RefreshTheme(hwnd, *st);
        return TRUE;
      }
    }
    break;
  case WM_DPICHANGED: {
    DialogState* st = State(hwnd);
    if (!st) {
      break;
    }
    st->dpi = HIWORD(wParam);
    if (st->dpi < 96) {
      st->dpi = 96;
    }
    RebuildFonts(*st);
    TipSetMaxWidth(*st);
    const RECT* suggested = reinterpret_cast<const RECT*>(lParam);
    if (suggested) {
      SetWindowPos(hwnd, nullptr, suggested->left, suggested->top, suggested->right - suggested->left,
                   suggested->bottom - suggested->top, SWP_NOZORDER | SWP_NOACTIVATE);
    }
    LayoutShell(hwnd, *st, false);
    return TRUE;
  }
  case WM_SIZE:
    if (DialogState* st = State(hwnd)) {
      LayoutShell(hwnd, *st, false);
    }
    return TRUE;
  case WM_MOUSEWHEEL:
    if (DialogState* st = State(hwnd); st && st->scroll) {
      SendMessageW(st->scroll, WM_MOUSEWHEEL, wParam, lParam);
      return TRUE;
    }
    break;
  case WM_LBUTTONDOWN:
    if (DialogState* st = State(hwnd)) {
      const POINT point{static_cast<short>(LOWORD(lParam)), static_cast<short>(HIWORD(lParam))};
      if (PtInRect(&st->searchSurface, point)) {
        SetFocus(st->search);
        return TRUE;
      }
    }
    break;
  case WM_TIMER:
    if (wParam == kFilterTimer) {
      KillTimer(hwnd, kFilterTimer);
      if (DialogState* st = State(hwnd)) {
        GetWindowTextW(st->search, st->filter, ARRAYSIZE(st->filter));
        st->scrollY = 0;
        LayoutShell(hwnd, *st, false);
      }
    }
    return TRUE;
  case WM_COMMAND: {
    const WORD id = LOWORD(wParam);
    const WORD code = HIWORD(wParam);
    if (code == EN_CHANGE && id == kIdSearch) {
      if (DialogState* st = State(hwnd); st && !st->updating) {
        SetTimer(hwnd, kFilterTimer, 90, nullptr);
      }
      return TRUE;
    }
    if (id == IDOK) {
      return TRUE;
    }
    DialogState* st = State(hwnd);
    const bool suppressCancel = st && GetTickCount64() < st->suppressCloseUntil;
    if (st && code == BN_CLICKED && id >= kNavIdBase && id < kNavIdBase + static_cast<int>(ARRAYSIZE(kNavOrder))) {
      SelectCategory(hwnd, *st, kNavOrder[id - kNavIdBase]);
      return TRUE;
    }
    if (id == kIdResetDefaults && code == BN_CLICKED) {
      if (st) {
        ResetToFactoryDefaults(hwnd, *st);
      }
      return TRUE;
    }
    if (id == kIdCancelBtn && code == BN_CLICKED) {
      if (!st || suppressCancel) {
        return TRUE;
      }
      RestoreBaseline(*st);
      UpdateEnabled(*st);
      RefreshTheme(hwnd, *st);
      EndDialog(hwnd, IDCANCEL);
      return TRUE;
    }
    if (id == kIdApply && code == BN_CLICKED) {
      if (!st) {
        return TRUE;
      }
      if (SaveFromControls(hwnd, *st)) {
        CaptureBaseline(*st);
        ClearBanner(hwnd, *st);
        RefreshLanguageChrome(hwnd, *st);
      }
      return TRUE;
    }
    if (id == kIdOk && code == BN_CLICKED) {
      if (!st) {
        return TRUE;
      }
      if (SaveFromControls(hwnd, *st)) {
        EndDialog(hwnd, IDOK);
      }
      return TRUE;
    }
    if (id == IDCANCEL) {
      if (suppressCancel) {
        return TRUE;
      }
      if (st) {
        RestoreBaseline(*st);
        UpdateEnabled(*st);
        RefreshTheme(hwnd, *st);
      }
      EndDialog(hwnd, IDCANCEL);
      return TRUE;
    }
    break;
  }
  case WM_DESTROY:
    if (GetApp().settingsHwnd == hwnd) {
      GetApp().settingsHwnd = nullptr;
    }
    if (DialogState* st = State(hwnd)) {
      RemoveSubclasses(*st);
      FreeBrushes(*st);
      if (st->tooltip) {
        DestroyWindow(st->tooltip);
        st->tooltip = nullptr;
      }
      if (st->uiFont) {
        DeleteObject(st->uiFont);
      }
      if (st->navIconFont) DeleteObject(st->navIconFont);
      if (st->headerFont) {
        DeleteObject(st->headerFont);
      }
      if (st->titleFont) {
        DeleteObject(st->titleFont);
      }
      if (st->previewFont) {
        DeleteObject(st->previewFont);
      }
      delete st;
      SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
    }
    return TRUE;
  default:
    break;
  }
  return FALSE;
}

bool RectsOverlap(const RECT& a, const RECT& b) {
  if (a.right <= a.left || a.bottom <= a.top || b.right <= b.left || b.bottom <= b.top) {
    return false;
  }
  return a.left < b.right && b.left < a.right && a.top < b.bottom && b.top < a.bottom;
}

bool RectInside(const RECT& rc, int left, int top, int right, int bottom) {
  return rc.left >= left && rc.top >= top && rc.right <= right && rc.bottom <= bottom && rc.right > rc.left &&
         rc.bottom > rc.top;
}

int ScrollClientForDialog(int dpi, int clientDip) {
  const int clientW = Dip(dpi, clientDip);
  const int outerPad = Dip(dpi, kContentPad);
  const int contentX = Dip(dpi, kSidebarW) + Dip(dpi, 4);
  const int contentW = (std::max)(1, clientW - contentX - outerPad);
  const int scrollbar = Dip(dpi, 17);
  return (std::max)(Dip(dpi, 120), contentW - scrollbar);
}

bool RowFits(const RowPlacement& place, int left, int top, int width) {
  const int right = left + width;
  const int bottom = top + place.rowAdvance;
  if (!RectInside(place.control, left, top, right, bottom)) {
    return false;
  }
  if (place.control.bottom - place.control.top > place.rowAdvance) {
    return false;
  }
  if (place.hasLabel) {
    if (!RectInside(place.label, left, top, right, bottom) || RectsOverlap(place.label, place.control)) {
      return false;
    }
  }
  if (place.hasSwatch) {
    if (!RectInside(place.swatch, left, top, right, bottom) || RectsOverlap(place.control, place.swatch)) {
      return false;
    }
    if (place.swatch.right > right || place.control.right > place.swatch.left) {
      return false;
    }
  }
  if (place.control.right > right || place.control.left < left) {
    return false;
  }
  return true;
}

bool LayoutRowsFit(int dpi, int viewW) {
  const RowBand band = RowBandForView(dpi, viewW);
  const struct Sample {
    SettingType type;
    bool swatch;
  } samples[] = {
      {SettingType::Bool, false}, {SettingType::Enum, false}, {SettingType::Int, false},
      {SettingType::String, false}, {SettingType::String, true},
  };
  int top = Dip(dpi, 40);
  int previousBottom = top;
  for (const Sample& sample : samples) {
    const RowPlacement place = MeasureRow(dpi, sample.type, sample.swatch, band.left, top, band.width);
    if (place.rowAdvance <= 0 || top < previousBottom || !RowFits(place, band.left, top, band.width)) {
      return false;
    }
    if (sample.type == SettingType::Enum &&
        place.control.bottom - place.control.top > Dip(dpi, kControlH)) {
      return false;
    }
    previousBottom = place.control.bottom;
    top += place.rowAdvance;
  }
  return true;
}

COLORREF g_probePixel = CLR_INVALID;

LRESULT CALLBACK PaintProbeProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
  switch (msg) {
  case WM_ERASEBKGND:
    return 1;
  case WM_PAINT: {
    {
      PaintSession session(hwnd);
      if (HDC hdc = session.dc()) {
        RECT rc = {};
        GetClientRect(hwnd, &rc);
        HBRUSH brush = CreateSolidBrush(RGB(18, 52, 86));
        if (brush) {
          FillRect(hdc, &rc, brush);
          DeleteObject(brush);
        }
      }
    }
    HDC hdc = GetDC(hwnd);
    if (hdc) {
      g_probePixel = GetPixel(hdc, 4, 4);
      ReleaseDC(hwnd, hdc);
    }
    return 0;
  }
  default:
    return DefWindowProcW(hwnd, msg, wParam, lParam);
  }
}

bool PaintSessionSelfTest() {
  g_probePixel = CLR_INVALID;
  const wchar_t* className = L"DynamicIslandLux.PaintProbe";
  WNDCLASSEXW wc = {};
  wc.cbSize = sizeof(wc);
  wc.lpfnWndProc = PaintProbeProc;
  wc.hInstance = GetModuleHandleW(nullptr);
  wc.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
  wc.hbrBackground = reinterpret_cast<HBRUSH>(GetStockObject(WHITE_BRUSH));
  wc.lpszClassName = className;
  if (!RegisterClassExW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
    LUX_LOGE(L"Settings dialog self-test failed: paint probe class");
    return false;
  }
  // On a real monitor: off-screen (−3200,−3200) GetPixel often returns CLR_INVALID under DWM.
  POINT probeOrigin = {0, 0};
  if (HMONITOR monitor = MonitorFromPoint(probeOrigin, MONITOR_DEFAULTTOPRIMARY)) {
    MONITORINFO mi = {};
    mi.cbSize = sizeof(mi);
    if (GetMonitorInfoW(monitor, &mi)) {
      probeOrigin.x = mi.rcMonitor.left;
      probeOrigin.y = mi.rcMonitor.top;
    }
  }
  HWND hwnd = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, className, L"", WS_POPUP,
                              probeOrigin.x, probeOrigin.y, 80, 48, nullptr, nullptr, wc.hInstance,
                              nullptr);
  if (!hwnd) {
    UnregisterClassW(className, wc.hInstance);
    LUX_LOGE(L"Settings dialog self-test failed: paint probe window");
    return false;
  }
  SetWindowPos(hwnd, HWND_BOTTOM, probeOrigin.x, probeOrigin.y, 80, 48,
               SWP_NOACTIVATE | SWP_SHOWWINDOW);
  UpdateWindow(hwnd);
  const COLORREF pixel = g_probePixel;
  DestroyWindow(hwnd);
  UnregisterClassW(className, wc.hInstance);
  if (pixel != RGB(18, 52, 86)) {
    LUX_LOGE(L"Settings dialog self-test failed: PaintSession blit before EndPaint (pixel=0x%08lX)",
             static_cast<unsigned long>(pixel));
    return false;
  }
  return true;
}

bool BufferedDcFlushSelfTest() {
  bool createdScreen = false;
  HDC screen = GetDC(nullptr);
  if (!screen) {
    screen = CreateDCW(L"DISPLAY", nullptr, nullptr, nullptr);
    createdScreen = screen != nullptr;
  }
  if (!screen) {
    LUX_LOGE(L"Settings dialog self-test failed: screen DC");
    return false;
  }
  HDC mem = CreateCompatibleDC(screen);
  HBITMAP bmp = mem ? CreateCompatibleBitmap(screen, 24, 24) : nullptr;
  HGDIOBJ old = (mem && bmp) ? SelectObject(mem, bmp) : nullptr;
  bool ok = mem && bmp && old;
  if (ok) {
    RECT rc = {0, 0, 24, 24};
    HBRUSH white = CreateSolidBrush(RGB(255, 255, 255));
    if (white) {
      FillRect(mem, &rc, white);
      DeleteObject(white);
    }
    {
      BufferedDc buffer;
      buffer.Attach(mem, 24, 24);
      HBRUSH ink = CreateSolidBrush(RGB(200, 16, 32));
      if (buffer.dc() && ink) {
        FillRect(buffer.dc(), &rc, ink);
      }
      if (ink) {
        DeleteObject(ink);
      }
      if (GetPixel(mem, 4, 4) != RGB(255, 255, 255)) {
        ok = false;
      }
      buffer.Flush();
      if (GetPixel(mem, 4, 4) != RGB(200, 16, 32)) {
        ok = false;
      }
    }
    if (GetPixel(mem, 4, 4) != RGB(200, 16, 32)) {
      ok = false;
    }
  }
  if (old) {
    SelectObject(mem, old);
  }
  if (bmp) {
    DeleteObject(bmp);
  }
  if (mem) {
    DeleteDC(mem);
  }
  if (createdScreen) {
    DeleteDC(screen);
  } else {
    ReleaseDC(nullptr, screen);
  }
  if (!ok) {
    LUX_LOGE(L"Settings dialog self-test failed: BufferedDc flush");
  }
  return ok;
}

void ReportSettingsSelfTest(const wchar_t* name) {
  fwprintf(stderr, L"Settings dialog self-test failed: %s\n", name ? name : L"");
  LUX_LOGE(L"Settings dialog self-test failed: %s", name);
}

#pragma pack(push, 2)
struct alignas(4) SettingsTemplate {
  DLGTEMPLATE dlg{};
  WORD menu = 0;
  WORD windowClass = 0;
  wchar_t title[1]{};
  SettingsTemplate() {
    dlg.style = WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_THICKFRAME | WS_MAXIMIZEBOX |
                WS_CLIPCHILDREN | WS_CLIPSIBLINGS;
    dlg.cx = 320;
    dlg.cy = 240;
  }
};
#pragma pack(pop)

// Exercise the actual controls in a hidden, unsaved dialog. Geometry tests
// alone cannot detect a collapsed group hiding its own search results.
bool SettingsLayoutSelfTest() {
  SettingsTemplate tpl{};
  HWND dialog = CreateDialogIndirectParamW(GetModuleHandleW(nullptr), &tpl.dlg, nullptr, SettingsProc, 0);
  if (!dialog) return false;
  auto* st = State(dialog);
  bool ok = st && st->ready;
  if (ok) {
    using Card = SettingsUiLoc::SettingsCard;
    auto find = [&](const wchar_t* key) -> RowRef* {
      for (auto& row : st->rows) {
        if (KeyEquals(kSettingSchema[row.schemaIndex].key, key)) return &row;
      }
      return nullptr;
    };
    auto* clock = find(L"Modules.ClockFormat");
    auto* offsetX = find(L"Appearance.OffsetX");
    auto* offsetY = find(L"Appearance.OffsetY");
    auto* accent = find(L"Themes.CustomAccentHex");
    HWND header = HeaderFor(*st, Card::MediaClock);
    ok = clock && offsetX && offsetY && accent && header && st->tooltip;
    if (ok) {
      SelectCategory(dialog, *st, SettingGroup::Modules);
      const auto index = clock->schemaIndex;
      ok = st->rowTop[index] >= 0;
      const int height = st->contentHeight;
      SendMessageW(header, BM_CLICK, 0, 0);
      ok = ok && st->rowTop[index] == -1 && st->contentHeight < height;
      wcscpy_s(st->filter, L"ClockFormat");
      LayoutContent(*st);
      ok = ok && st->rowTop[index] >= 0;
      JumpToSetting(dialog, *st, index);
      ok = ok && !st->filter[0] && st->rowTop[index] >= 0;
      SelectCategory(dialog, *st, SettingGroup::Themes);
      ok = ok && !IsRectEmpty(&accent->editSurface) &&
           (GetWindowLongPtrW(st->preview, GWL_STYLE) & WS_VISIBLE) != 0;
      auto* preset = find(L"Themes.ThemePreset");
      auto* adaptive = find(L"Themes.AdaptiveTheme");
      for (auto* row : {find(L"Themes.PillBgColor"), find(L"Themes.TextPrimaryColor"),
                        find(L"Themes.TextSecondaryColor")}) {
        if (!preset || !adaptive || !row || !row->control || !row->swatch) {
          ok = false;
          break;
        }
        WriteRowValue(*preset, L"nord");
        WriteRowValue(*adaptive, L"1");
        UpdateEnabled(*st);
        ok = ok && IsWindowEnabled(row->control) && IsWindowEnabled(row->swatch);
        SetWindowTextW(row->control, L"#1");
        ok = ok && ReadRowValue(*preset) == L"nord" && ReadRowValue(*adaptive) == L"1";
        SetWindowTextW(row->control, L"#18304A");
        ok = ok && ReadRowValue(*preset) == L"custom" && ReadRowValue(*adaptive) == L"0";
      }
      ok = ok && (st->palette.highContrast || st->palette.pillBg == RGB(0x18, 0x30, 0x4A));
      SelectCategory(dialog, *st, SettingGroup::Appearance);
      for (int width : {720, 1280}) {
        SetWindowPos(dialog, nullptr, 0, 0, Px(*st, width), Px(*st, 620),
                     SWP_NOMOVE | SWP_NOACTIVATE | SWP_NOZORDER);
        const bool paired = st->rowTop[offsetX->schemaIndex] == st->rowTop[offsetY->schemaIndex];
        ok = ok && paired == (width == 1280);
        for (size_t i = 1; i < st->cardRects.size(); ++i) {
          ok = ok && st->cardRects[i].top > st->cardRects[i - 1].bottom;
        }
      }
    }
  }
  DestroyWindow(dialog);
  return ok;
}

bool SettingsDialogSelfTestImpl() {
  bool failed = false;
  auto check = [&](bool condition, const wchar_t* name) {
    if (!condition) {
      ReportSettingsSelfTest(name);
      failed = true;
    }
  };

  check(CardForKey(L"Modules.MediaLikeBridge", SettingGroup::Modules) == SettingsUiLoc::SettingsCard::Media,
        L"like bridge card");
  check(CardForKey(L"Modules.MediaLikeBridgePort", SettingGroup::Modules) == SettingsUiLoc::SettingsCard::Media,
        L"like bridge port card");
  check(CardForKey(L"Events.NewYear", SettingGroup::Events) == SettingsUiLoc::SettingsCard::Events,
        L"new year card");
  check(CardForKey(L"Modules.Notifications", SettingGroup::Modules) == SettingsUiLoc::SettingsCard::DoNotDisturb,
        L"notifications card");
  check(CardForKey(L"Modules.MessengerApps", SettingGroup::Modules) == SettingsUiLoc::SettingsCard::DoNotDisturb,
        L"messenger apps card");
  check(CardForKey(L"Themes.ThemePreset", SettingGroup::Themes) == SettingsUiLoc::SettingsCard::ThemeLook,
        L"preset card");

  const SettingsUiLoc::Lang langs[] = {SettingsUiLoc::Lang::En, SettingsUiLoc::Lang::Uk, SettingsUiLoc::Lang::Ru};
  for (const SettingDef& def : kSettingSchema) {
    if (def.group == SettingGroup::Runtime) {
      continue;
    }
    // Autostart is owned by main.cpp; app.version by SettingsStore/CMake.
    bool consumed = wcscmp(def.key, L"General.LaunchAtStartup") == 0 ||
                    wcscmp(def.key, L"app.version") == 0;
    for (const wchar_t* readKey : kIslandReadKeys) {
      if (wcscmp(def.key, readKey) == 0) {
        consumed = true;
        break;
      }
    }
    if (!consumed) {
      wchar_t detail[192] = {};
      swprintf_s(detail, L"missing LoadSettings consumer for %s", def.key);
      ReportSettingsSelfTest(detail);
      failed = true;
    }
    check(CardRank(CardForKey(def.key, def.group)) < 100, def.key);
    for (SettingsUiLoc::Lang lang : langs) {
      const wchar_t* label = SettingsUiLoc::SettingLabel(lang, def.key);
      if (!label || !label[0] || wcscmp(label, def.key) == 0) {
        wchar_t detail[192] = {};
        swprintf_s(detail, L"missing label %s", def.key);
        ReportSettingsSelfTest(detail);
        failed = true;
      }
      const wchar_t* help = SettingsUiLoc::SettingHelp(lang, def.key);
      if (!help || !help[0] || wcscmp(help, SettingsUiLoc::SettingHelp(lang, L"__missing_setting__")) == 0) {
        wchar_t detail[192] = {};
        swprintf_s(detail, L"missing help %s", def.key);
        ReportSettingsSelfTest(detail);
        failed = true;
      }
    }
  }
  for (SettingGroup group : kNavOrder) {
    for (SettingsUiLoc::Lang lang : langs) {
      const wchar_t* help = SettingsUiLoc::GroupHelp(lang, group);
      if (!help || !help[0]) {
        wchar_t detail[96] = {};
        swprintf_s(detail, L"missing group help %d", static_cast<int>(group));
        ReportSettingsSelfTest(detail);
        failed = true;
      }
    }
  }
  check(wcscmp(SettingsUiLoc::SettingLabel(SettingsUiLoc::Lang::Uk, L"Behavior.AutoHideIdleSeconds"),
               L"Автоприховування") == 0,
        L"autohide label uk");
  SliderState slider;
  slider.autoHide = true;
  slider.maxValue = kMaxAutoHideSeconds + 1;
  for (int position = 0; position <= 61; ++position) {
    slider.value = position;
    const int expected = position == 0 ? -1 : position == 61 ? 0 : position;
    check(slider.SettingValue() == expected && slider.PositionForSetting(expected) == position,
          L"auto-hide slider round trip");
  }
  check(TypedSliderPosition(slider, L"27") == 27 && TypedSliderPosition(slider, L"65") == 60 &&
        TypedSliderPosition(slider, L"") == 61 && TypedSliderPosition(slider, L"5x") == 61,
        L"auto-hide keyboard entry");
  SliderState signedSlider;
  signedSlider.minValue = -5000;
  signedSlider.maxValue = 5000;
  check(TypedSliderPosition(signedSlider, L"-126") == -126 &&
        TypedSliderPosition(signedSlider, L"-9000") == -5000, L"signed slider entry");
  check(slider.PositionForSetting(3600) == 60, L"legacy auto-hide delay capped at one minute");
  check(wcscmp(SettingsUiLoc::SettingLabel(SettingsUiLoc::Lang::En, L"Behavior.UnhideOnHover"),
               L"Show after auto-hide") == 0,
        L"unhide label en");
  {
    const wchar_t* expand = SettingsUiLoc::SettingHelp(SettingsUiLoc::Lang::En, L"Behavior.ExpandMode");
    const wchar_t* unhide = SettingsUiLoc::SettingHelp(SettingsUiLoc::Lang::En, L"Behavior.UnhideOnHover");
    check(expand && unhide && wcscmp(expand, unhide) != 0, L"expand vs unhide help differ");
  }
  check(wcscmp(SettingsUiLoc::SettingLabel(SettingsUiLoc::Lang::En, L"Modules.Notifications"),
               L"Windows notifications") == 0,
        L"notifications en");
  check(wcscmp(SettingsUiLoc::SettingLabel(SettingsUiLoc::Lang::Uk, L"Modules.Notifications"),
               L"Сповіщення Windows") == 0,
        L"notifications uk");
  check(wcscmp(SettingsUiLoc::SettingLabel(SettingsUiLoc::Lang::En, L"Modules.MessengerApps"),
               L"Messenger apps (comma-separated)") == 0,
        L"messenger en");
  check(wcscmp(SettingsUiLoc::SettingLabel(SettingsUiLoc::Lang::Uk, L"Modules.MessengerApps"),
               L"Месенджери (через кому)") == 0,
        L"messenger uk");
  check(wcscmp(SettingsUiLoc::SettingLabel(SettingsUiLoc::Lang::En, L"Modules.MediaLikeBridge"),
               L"Like / Dislike for players (YTMDesktop: Companion Server)") == 0,
        L"like bridge en");
  check(wcscmp(SettingsUiLoc::SettingLabel(SettingsUiLoc::Lang::Uk, L"Modules.MediaLikeBridgePort"),
               L"Порт браузерного моста") == 0,
        L"like bridge port uk");
  check(wcscmp(SettingsUiLoc::SettingLabel(SettingsUiLoc::Lang::Uk, L"Behavior.WheelStep"),
               L"Крок гучності") == 0,
        L"wheel step uk");
  {
    const SettingDef* hideStyle = nullptr;
    for (const SettingDef& def : kSettingSchema) {
      if (wcscmp(def.key, L"Behavior.AutoHideStyle") == 0) {
        hideStyle = &def;
        break;
      }
    }
    check(hideStyle && hideStyle->enumCount >= 2, L"auto-hide style enum");
    check(wcscmp(SettingsUiLoc::EnumLabel(SettingsUiLoc::Lang::Uk, *hideStyle, 0), L"Стандартна") == 0,
          L"hide style standard uk");
    check(wcscmp(SettingsUiLoc::EnumLabel(SettingsUiLoc::Lang::Uk, *hideStyle, 1), L"Святкова") == 0,
          L"hide style seasonal uk");
  }
  {
    const wchar_t* city = SettingsUiLoc::SettingHelp(SettingsUiLoc::Lang::En, L"Modules.WeatherCity");
    const wchar_t* style = SettingsUiLoc::SettingHelp(SettingsUiLoc::Lang::En, L"Animations.AnimationStyle");
    const wchar_t* language = SettingsUiLoc::SettingHelp(SettingsUiLoc::Lang::En, L"General.Language");
    check(city && wcsstr(city, L"IP") != nullptr, L"weather city help mentions IP location");
    check(style && wcsstr(style, L"bouncy") != nullptr && wcsstr(style, L"reduced") == nullptr,
          L"animation style help matches schema");
    check(language && wcsstr(language, L"English") != nullptr, L"language help mentions settings fallback");
  }

  const int dpis[] = {96, 120, 144, 168, 192};
  const int clients[] = {kMinClientW, kDlgClientW, 1280, 1920, 2560};
  for (int dpi : dpis) {
    check(LayoutRowsFit(dpi, Dip(dpi, 160)), L"narrow row fit");
    for (int client : clients) {
      const int viewport = ScrollClientForDialog(dpi, client);
      const RowBand band = RowBandForView(dpi, viewport);
      const ColumnGrid grid = TwoColumns(band, dpi);
      check(grid.left + grid.width < grid.right && grid.right + grid.width <= viewport,
            L"column separation");
      if (!LayoutRowsFit(dpi, viewport)) {
        wchar_t detail[96] = {};
        swprintf_s(detail, L"row fit dpi %d client %d", dpi, client);
        ReportSettingsSelfTest(detail);
        failed = true;
      }
    }
  }

  check(kNavOrder[0] == SettingGroup::General, L"nav general first");
  check(MatchRelevance(L"Launch at startup", L"Launch") < MatchRelevance(L"Media launch", L"Launch"),
        L"relevance starts-with");
  check(MatchRelevance(L"Appearance", L"appear") < MatchRelevance(L"xyzappear", L"appear"),
        L"relevance earlier match");
  check(SettingsUiLoc::SearchResultsTitle(SettingsUiLoc::Lang::En) &&
            SettingsUiLoc::SearchResultsTitle(SettingsUiLoc::Lang::En)[0],
        L"search title");
  check(kDlgClientW >= kMinClientW && kDlgClientH >= kMinClientH && kSidebarW >= 200 && kFooterH > 34,
        L"shell geometry");

  check(BufferedDcFlushSelfTest(), L"buffer flush");
  for (size_t i = 0; i < kSettingSchemaCount; ++i) {
    const auto& def = kSettingSchema[i];
    if (def.enums != kFontFamilyEnums) continue;
    RowRef fontRow;
    fontRow.schemaIndex = i;
    fontRow.control = CreateWindowExW(0, L"COMBOBOX", L"", WS_POPUP | CBS_DROPDOWNLIST,
        0, 0, 200, 200, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
    check(fontRow.control != nullptr, L"font list creation");
    if (fontRow.control) {
      FillEnumItems(fontRow.control, def, SettingsUiLoc::Lang::Uk);
      const auto count = SendMessageW(fontRow.control, CB_GETCOUNT, 0, 0);
      check(count > 1, L"installed font families");
      SelectEnumValue(fontRow.control, def, L"Segoe UI");
      check(ComboEnumValue(fontRow) == L"Segoe UI", L"font selection");
      SelectEnumValue(fontRow.control, def, L"");
      check(ComboEnumValue(fontRow).empty() &&
            SendMessageW(fontRow.control, CB_GETCURSEL, 0, 0) == 0, L"system font reset");
      DestroyWindow(fontRow.control);
    }
  }
  check(PaintSessionSelfTest(), L"paint session");
  check(SettingsLayoutSelfTest(), L"responsive settings and module search");
  return !failed;
}

}  // namespace

bool SettingsDialogSelfTest() {
  return SettingsDialogSelfTestImpl();
}

void OpenSettingsDialog(HWND owner) {
  if (IsWindow(GetApp().settingsHwnd)) {
    SetForegroundWindow(GetApp().settingsHwnd);
    return;
  }
  SettingsTemplate tpl{};
  DialogBoxIndirectParamW(GetModuleHandleW(nullptr), &tpl.dlg, owner, SettingsProc, 0);
}
