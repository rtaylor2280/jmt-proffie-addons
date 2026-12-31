//@set OUT props/jmt_sabersense_wrapper.h
//@set CLASS JMTSabersenseWrapper
//@set BASE SabersenseButtons
//@set GUARD PROPS_JMT_SABERSENSE_WRAPPER_H
//@part header
// JMT Extended Sabersense Prop Wrapper
// Copyright (C) 2026 Ryan Taylor (JMT). Licensed under the GNU General Public License v3; see LICENSE.
// This prop extends SabersenseButtons without modifying the original implementation,
// layering in additional JMT features such as charge detection, charge-full state tracking,
// chassis detection, blade detect from BladeID, favorites, and twist off with no postoff.
//
// Disclaimer:
// This wrapper builds on top of the Sabersense prop and assumes familiarity with how that prop
// behaves. Some features depend on specific hardware wiring (charge detect, chassis detect,
// blade detect, etc.) and may require configuration or tuning. Use at your own discretion
// when integrating into production builds.
// v2.2.2
//@end
//@part base_include
// Base Sabersense button prop
#include "saber_sabersense_buttons.h"
//@end
//@part checks
#ifdef JMT_NO_CHORD
#error "JMT_NO_CHORD is not available with the Sabersense prop yet."
#endif

#ifdef JMT_ARRAY_SKIP_NO_BLADE
#error "JMT_ARRAY_SKIP_NO_BLADE is not available with the Sabersense prop yet."
#endif

// Favorites twist: hold POWER and twist, within 2 s of pressing, before the hold goes on to
// Sabersense's hot skip. JMT_FAVORITES uses it on one button; JMT_TWIST_FAVORITES adds it on two.

// Sabersense's own blade selection replaces the periodic BladeID scan that JMT blade detect and
// chassis detect read from.
#if (defined(SABERSENSE_BLADE_ID) || defined(SABERSENSE_ARRAY_SELECTOR)) && (defined(JMT_BLADE_DETECT) || defined(JMT_CHASSIS_DETECT_RANGE))
#error "SABERSENSE_BLADE_ID and SABERSENSE_ARRAY_SELECTOR are not available with JMT_BLADE_DETECT or JMT_CHASSIS_DETECT_RANGE yet: both JMT features read the regular BladeID scan, which these Sabersense options replace."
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
		#if NUM_BUTTONS == 1
			// One button: click confirms, holding until the cancel sound cancels.
			// An armed reset left alone expires, so a later click just ignites.
			if (millis() - favorites_reset_armed_millis_ > JMT_FAVORITES_RESET_TIMEOUT_MS) {
				favorites_reset_pending_ = false;
			} else {
				if (button == BUTTON_POWER && event == EVENT_FIRST_CLICK_SHORT) {
					ConfirmResetFavorites();
					return true;
				}
				if (button == BUTTON_POWER && event == EVENT_FIRST_HELD_LONG) {
					favorites_ignore_button_ = BUTTON_POWER;
					current_modifiers &= ~BUTTON_POWER;
					CancelResetFavorites();
					return true;
				}
				return true;
			}
		#else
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
		#endif
		}

		switch (EVENTID(button, event, modifiers)) {
		#ifdef JMT_TWIST_FAVORITES
			// Hold POWER and twist. Sabersense does not use it with the blade off. The rest
			// of the press is eaten so the hold does not go on to the hot skip.
			case EVENTID(BUTTON_NONE, EVENT_TWIST, MODE_OFF | BUTTON_POWER):
				favorites_ignore_button_ = BUTTON_POWER;
				current_modifiers &= ~BUTTON_POWER;
				HandleFavoriteActionByAngle();
				return true;
		#endif
		#if NUM_BUTTONS >= 2 && defined(JMT_FAVORITES)
			// Hold AUX 2 s while off. Sabersense puts its preset hot skip on a hold of either
			// button; this takes the AUX hold, and a POWER hold still hot skips. The rest of
			// the press is eaten so the release does not reach the prop.
			case EVENTID(BUTTON_AUX, EVENT_FIRST_HELD_LONG, MODE_OFF):
				favorites_ignore_button_ = BUTTON_AUX;
				current_modifiers &= ~BUTTON_AUX;
				HandleFavoriteActionByAngle();
				return true;
		#endif
		}
	#endif
//@end
//@part event2_remap
	#ifdef JMT_TWIST_OFF_NO_POSTOFF
		// Twist off with a fast retraction and no postoff, as Fett263's FETT263_TWIST_OFF_NO_POSTOFF
		// (credit Fett263, Fernando da Rosa). Sabersense keeps its twist timers private, so the
		// wrapper keeps its own with the same guards: 3 s between twist offs, and the twist that
		// turned the blade off cannot turn it straight back on.
		{
			static uint32_t jmt_last_twist_ms = 0;
			if (EVENTID(button, event, modifiers) == EVENTID(BUTTON_NONE, EVENT_TWIST, MODE_ON)) {
				if (millis() - jmt_last_twist_ms > 3000) {
					Off(OFF_FAST);
					jmt_last_twist_ms = millis();
				}
				return true;
			}
			if (EVENTID(button, event, modifiers) == EVENTID(BUTTON_NONE, EVENT_TWIST, MODE_OFF)) {
				if (millis() - jmt_last_twist_ms < 1000) return true;
				jmt_last_twist_ms = millis();
			}
		}
	#endif
//@end
//@part blade_presence
		if (present) {
			SaberBase::RequestMotion();
		}
//@end
