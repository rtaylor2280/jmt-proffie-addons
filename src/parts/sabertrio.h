//@set OUT props/jmt_sabertrio_wrapper.h
//@set CLASS JMTSabertrioWrapper
//@set BASE SaberSabertrioOS8Buttons
//@set GUARD PROPS_JMT_SABERTRIO_WRAPPER_H
//@part header
// JMT Extended Sabertrio Prop Wrapper
// Copyright (C) 2026 Ryan Taylor (JMT). Licensed under the GNU General Public License v3; see LICENSE.
// This prop extends SaberSabertrioOS8Buttons (Sabertrio's prop, modified to build on an
// unmodified ProffieOS 8 tree) without modifying it, layering in JMT features such as the
// swing-on block.
//
// Disclaimer:
// This wrapper builds on top of the Sabertrio prop and assumes familiarity with how that prop
// behaves. Some features depend on specific hardware wiring (charge detect, chassis detect)
// that a stock Sabertrio does not have. Use at your own discretion when integrating into
// production builds.
// v2.2.2
//@end
//@part base_include
// Base Sabertrio prop for ProffieOS 8
#include "saber_sabertrio_os8_buttons.h"
//@end
//@part checks
#ifdef JMT_NO_CHORD
#error "JMT_NO_CHORD is not available with the Sabertrio prop."
#endif

#ifdef JMT_ARRAY_SKIP_NO_BLADE
#error "JMT_ARRAY_SKIP_NO_BLADE is not available with the Sabertrio prop."
#endif

#if defined(JMT_FAVORITES) && NUM_BUTTONS == 1
#error "JMT_FAVORITES is not available on a one-button hilt with the Sabertrio prop, which is two-button only."
#endif

#ifdef JMT_TWIST_FAVORITES
#error "JMT_TWIST_FAVORITES is only available with the Fett263 and Sabersense props."
#endif

//@end
//@part charge_check
#if defined(JMT_CHARGE_LOCKOUT) && !defined(FETT263_SAVE_GESTURE_OFF)
#warning "JMT_CHARGE_LOCKOUT without FETT263_SAVE_GESTURE_OFF will not preserve full prior gesture state."
#endif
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

		// A POWER press that is already part of another control (hold POWER and twist toggles
		// gestures; AUX with POWER held copies a preset or opens volume) is not a favorites hold.
		static bool power_press_used = false;
		if (button == BUTTON_POWER && event == EVENT_FIRST_PRESSED) {
			power_press_used = false;
		} else if (button != BUTTON_POWER && (modifiers & BUTTON_POWER)) {
			power_press_used = true;
		}

		// Hold POWER 2 s while off, outside every menu. Hold AUX is the Sabertrio preset menu,
		// and hold POWER otherwise only ignites, which a click already does. The rest of the
		// press is eaten so the release does nothing.
		if (EVENTID(button, event, modifiers) ==
				EVENTID(BUTTON_POWER, EVENT_FIRST_HELD_LONG, MODE_OFF) &&
			!power_press_used && !menu_ && !in_menu_ && !preset_menu_) {
			favorites_ignore_button_ = BUTTON_POWER;
			current_modifiers &= ~BUTTON_POWER;
			HandleFavoriteActionByAngle();
			return true;
		}
	#endif
//@end
//@part event2_remap
	#ifdef JMT_TWIST_OFF_NO_POSTOFF
		// Twist off with a fast retraction and no postoff. Credit to Fett263 (Fernando da Rosa):
		// this is his FETT263_TWIST_OFF_NO_POSTOFF from the Fett263 prop, which the Sabertrio prop
		// accepts but does not act on. It runs the Sabertrio twist-off handler with Off(OFF_FAST).
		// Whether twist off is on is still the saved setting (FETT263_TWIST_OFF sets its default,
		// and the settings menu turns it on or off); this only changes how it retracts.
		if (EVENTID(button, event, modifiers) == EVENTID(BUTTON_NONE, EVENT_TWIST, MODE_ON)) {
			if (!saved_gesture_control.gestureon) return true;
			if (!saved_gesture_control.twistoff) return true;
			if (menu_ || CheckShowColorCC()) return true;
			if (millis() - last_twist_ > 1000) {
				check_blast_ = false;
				swing_blast_ = false;
				battle_mode_ = false;
				Off(OFF_FAST);
				last_twist_ = millis();
			}
			saber_off_time_millis_ = millis();
			battle_mode_ = false;
			return true;
		}
	#endif
//@end
//@part blade_presence
		if (present) {
			#ifdef FETT263_SAVE_GESTURE_OFF
				RestoreGestureState();
			#else
				saved_gesture_control.gestureon = true;
			#endif

			SaberBase::RequestMotion();
		} else {
			#ifdef FETT263_SAVE_GESTURE_OFF
				SaveGestureState();
			#endif
				saved_gesture_control.gestureon = false;
		}
//@end
