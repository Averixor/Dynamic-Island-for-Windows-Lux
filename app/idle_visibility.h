// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Averixor and contributors.
// See LICENSE, LICENSE-MIT and NOTICE in the repository root.

#pragma once

// Render-thread clock. Explicit show temporarily overrides immediate hiding,
// but its grace period must never restart a timed delay.
struct IdleVisibility {
    double lastInteraction;
    bool wasActive = false;

    constexpr bool Update(double now, int delay, bool active, double showUntil) {
        if (active || wasActive) {
            lastInteraction = now;
        }
        wasActive = active;
        return delay != 0 && !active && now >= NextHide(delay, showUntil);
    }

    constexpr double NextHide(int delay, double showUntil) const {
        if (wasActive || delay == 0) {
            return 0.0;
        }
        const double deadline = lastInteraction + delay;
        return delay < 0 || showUntil > deadline ? showUntil : deadline;
    }
};
