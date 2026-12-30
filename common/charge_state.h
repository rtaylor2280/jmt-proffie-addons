// JMT Charge Detect Support
// Copyright (C) 2026 Ryan Taylor (JMT). Licensed under the GNU General Public License v3; see LICENSE.
// This header declares a shared global flag used by JMT charge detection logic
// to indicate when a charging session has reached a fully charged state.
// It allows different parts of ProffieOS (styles, props, and logic handlers)
// to reference a consistent “charge complete” condition during runtime.
// v1.0.0
#ifndef CHARGE_STATE_H
#define CHARGE_STATE_H

// Global flag for "charging session is fully charged".
extern bool g_charge_full;

#endif
