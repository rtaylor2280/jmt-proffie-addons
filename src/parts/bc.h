//@set OUT props/jmt_bc_wrapper.h
//@set CLASS JMTBCWrapper
//@set BASE SaberBCButtons
//@set GUARD PROPS_JMT_BC_WRAPPER_H
//@part header
// JMT Extended BC Prop Wrapper
// Copyright (C) 2026 Ryan Taylor (JMT). Licensed under the GNU General Public License v3; see LICENSE.
// This prop extends SaberBCButtons without modifying the original implementation,
// layering in additional JMT features such as charge detection, charge-full state tracking,
// chassis detection, blade detect from BladeID, and favorites.
//
// Disclaimer:
// This wrapper builds on top of the BC prop and assumes familiarity with how that prop
// behaves. Some features depend on specific hardware wiring (charge detect, chassis detect,
// blade detect, etc.) and may require configuration or tuning. Use at your own discretion
// when integrating into production builds.
// v2.2.2
//@end
//@part base_include
// Base BC button prop
#include "saber_BC_buttons.h"
//@end
//@part checks
#ifdef JMT_NO_CHORD
#error "JMT_NO_CHORD is not available with the BC prop yet."
#endif

#ifdef JMT_ARRAY_SKIP_NO_BLADE
#error "JMT_ARRAY_SKIP_NO_BLADE is not available with the BC prop yet."
#endif

// Every press-and-hold on a one-button BC hilt is already a BC control, so there is no
// free gesture for favorites there.
#if defined(JMT_FAVORITES) && NUM_BUTTONS == 1
#error "JMT_FAVORITES is not available on a one-button hilt with the BC prop: every one-button hold is a BC control."
#endif

#ifdef JMT_TWIST_FAVORITES
#error "JMT_TWIST_FAVORITES is only available with the Fett263 and Sabersense props."
#endif

//@end
//@part charge_check
//@end
//@part favorites_buttons
	#ifndef JMT_DISABLE_FAVORITES
		if (favorites_ignore_button_ != BUTTON_NONE) {
			if (button == favorites_ignore_button_) {
				if (event == EVENT_RELEASED || event == EVENT_FIRST_RELEASED) {
					favorites_ignore_button_ = BUTTON_NONE;
				}
				return true;
			}
		}

		if (favorites_reset_pending_) {
			if (button == BUTTON_POWER && event == EVENT_FIRST_PRESSED) {
				favorites_ignore_button_ = BUTTON_POWER;
				ConfirmResetFavorites();
				return true;
			}

			if (button == BUTTON_AUX && event == EVENT_FIRST_PRESSED) {
				favorites_ignore_button_ = BUTTON_AUX;
				CancelResetFavorites();
				return true;
			}

			// While reset is armed, swallow everything else.
			return true;
		}

		// Hold AUX 2 s while off. The rest of the press is eaten so a release before
		// 2.5 s does not also send a long click.
		if (EVENTID(button, event, modifiers) ==
			EVENTID(BUTTON_AUX, EVENT_FIRST_HELD_LONG, MODE_OFF)) {
			favorites_ignore_button_ = BUTTON_AUX;
			current_modifiers &= ~BUTTON_AUX;
			HandleFavoriteActionByAngle();
			return true;
		}
	#endif
//@end
//@part event2_remap
//@end
//@part blade_presence
		if (present) {
			SaberBase::RequestMotion();
		}
//@end
