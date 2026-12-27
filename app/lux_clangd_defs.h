// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Averixor and contributors.
// See LICENSE, LICENSE-MIT and NOTICE in the repository root.
//
// Forced first include for clangd / compile_flags.txt only (not part of the
// MSVC target). Real builds still get LUX_APP_VERSION_STR from CMake.

#pragma once

#ifndef LUX_APP_VERSION_STR
#define LUX_APP_VERSION_STR "1.2.10"
#endif
