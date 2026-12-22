// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Averixor and contributors.
// See LICENSE, LICENSE-MIT and NOTICE in the repository root.

#pragma once

// Standalone entry for `--test-json`. The classifier and 3-zone layout live in
// the island translation unit stays in one place.
bool IslandZoneSelfTest(const wchar_t** failure);
