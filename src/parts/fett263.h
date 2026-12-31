//@set OUT props/jmt_fett263_wrapper.h
//@set CLASS JMTFett263Wrapper
//@set BASE SaberFett263Buttons
//@set GUARD PROPS_JMT_FETT263_WRAPPER_H
//@part header
// JMT Extended Fett263 Prop Wrapper
// Copyright (C) 2026 Ryan Taylor (JMT). Licensed under the GNU General Public License v3; see LICENSE.
// This prop extends SaberFett263Buttons without modifying the original implementation,
// layering in additional JMT features such as charge detection, charge-full state tracking,
// chassis detection, gesture enhancements, and controlled blade/config behavior.
//
// It is designed to remain fully compatible with Fett263’s prop, allowing you to drop it
// in without rewriting or maintaining a fork, while enabling more advanced interactions
// and system-level integrations.
//
// Disclaimer:
// This wrapper builds on top of Fett263’s prop and assumes familiarity with how that prop
// behaves. Some features depend on specific hardware wiring (charge detect, chassis detect,
// blade detect, etc.) and may require configuration or tuning. While care has been taken to
// avoid interfering with base functionality, complex configs or edge cases may require
// manual adjustment or debugging. Use at your own discretion when integrating into
// production builds.
// Updated for ProffieOS 8.1 compatibility
// v2.2.2
//@end
//@part base_include
// Base Fett263 button prop
#include "saber_fett263_buttons.h"
//@end
//@part checks
// EXPERIMENTAL: JMT_NO_CHORD. Two-button chords for hilts whose buttons cannot be
// pressed together. 8 of 11 chords restored, 4 confirmed on hardware; behavior may
// change before it is documented.
//
// JMT_NO_CHORD replays Fett263's two-button handlers, which only exist when
// NUM_BUTTONS is 2 or more. On a one-button build the deferred POWER click is
// replayed as EVENT_CLICK_SHORT, and that branch has no handler for it, so
// ignition stops working. The one-button scheme already provides every control
// this restores.
#if defined(JMT_NO_CHORD) && NUM_BUTTONS < 2
#error "JMT_NO_CHORD is for two-button configs. A one-button build already has these controls, and enabling this would break ignition."
#endif

// EXPERIMENTAL: JMT_ARRAY_SKIP_NO_BLADE. Opt-in change to Fett263's manual blade
// array: cycling skips no-blade entries, and with blade detect it refuses while no
// blade is in. Without it, FETT263_MANUAL_BLADE_ARRAY behaves exactly as Fett263 wrote it.
#if defined(JMT_ARRAY_SKIP_NO_BLADE) && !defined(FETT263_MANUAL_BLADE_ARRAY)
#error "JMT_ARRAY_SKIP_NO_BLADE changes the manual blade array, so it needs FETT263_MANUAL_BLADE_ARRAY."
#endif

// Favorites on a one-button hilt, two gestures; blade angle picks the action, as with hold
// AUX on two buttons.
// JMT_FAVORITES: double click, then press and hold the third press until it acts (2 s).
// Fett263's Rehearsal Mode gesture, so not with FETT263_SAVE_CHOREOGRAPHY.
// JMT_TWIST_FAVORITES: hold POWER and turn the hilt, within 2 s of pressing (at 2 s the
// hold opens Scroll Presets). Fett263's Special Abilities gesture, so not with
// FETT263_SPECIAL_ABILITIES.
#if defined(JMT_FAVORITES) && NUM_BUTTONS == 1 && defined(FETT263_SAVE_CHOREOGRAPHY)
  #error "JMT_FAVORITES on a one-button hilt and FETT263_SAVE_CHOREOGRAPHY use the same gesture (double click, then hold). Choose one, or use JMT_TWIST_FAVORITES."
#endif
#if defined(JMT_TWIST_FAVORITES) && defined(FETT263_SPECIAL_ABILITIES)
  #error "JMT_TWIST_FAVORITES and FETT263_SPECIAL_ABILITIES use the same gesture (hold POWER and turn). Choose one, or use JMT_FAVORITES."
#endif
#if NUM_BUTTONS == 1 && (defined(JMT_FAVORITES) || defined(JMT_TWIST_FAVORITES))
  #ifndef JMT_FAVORITES_RESET_TIMEOUT_MS
    #define JMT_FAVORITES_RESET_TIMEOUT_MS 8000
  #endif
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
		#if NUM_BUTTONS == 1
			// Double click, then hold. Acts at the 2 s mark while still held; the
			// rest of the press is eaten so the release does not also play
			// Fett263's battery level (third click long).
		#ifdef JMT_TWIST_FAVORITES
			// Hold POWER and turn the hilt either way. Inside a menu the same turn is
			// Fett263's (jump by 5, track player), so Fett263 gets it first, and a turn
			// while a menu prompt plays is left to it too. The rest of the press is eaten
			// so the hold does not go on to open Scroll Presets.
			case EVENTID(BUTTON_NONE, EVENT_TWIST_RIGHT, MODE_OFF | BUTTON_POWER):
			case EVENTID(BUTTON_NONE, EVENT_TWIST_LEFT, MODE_OFF | BUTTON_POWER):
				if (wav_player && wav_player->isPlaying()) break;
				if (SaberFett263Buttons::Event2(button, event, modifiers)) return true;
				favorites_ignore_button_ = BUTTON_POWER;
				current_modifiers &= ~BUTTON_POWER;
				HandleFavoriteActionByAngle();
				return true;
		#else
			case EVENTID(BUTTON_POWER, EVENT_THIRD_HELD_LONG, MODE_OFF):
				favorites_ignore_button_ = BUTTON_POWER;
				current_modifiers &= ~BUTTON_POWER;
				HandleFavoriteActionByAngle();
				return true;
		#endif
		#else
			case EVENTID(BUTTON_AUX, EVENT_FIRST_HELD_LONG, MODE_OFF):
				HandleFavoriteActionByAngle();
				return true;
		#endif
		}
	#endif
//@end
//@part event2_remap
	#ifdef JMT_NO_CHORD
		// Defer the POWER click so multi-click sequences can form.
		//
		// button_base.h sends a click immediately and only queues a saved copy
		// (BUTTON_DOUBLE_CLICK_TIMEOUT later) if the prop declines the first
		// one. Fett263's one-button branch declines and acts on the saved
		// event, which is what lets a second or third press mean something.
		// The two-button branch claims the immediate event, so the first press
		// commits and no sequence can form.
		//
		// Declining here and replaying the saved event into Fett263 moves only
		// WHEN the prop is told. Its own handlers still run, so menus, colour
		// change and choreography behave exactly as they do now.
		//
		// PropBase::Event calls Event2 twice -- once with the live modifiers,
		// once with MODE_ANY_BUTTON -- and saves the click only if both decline,
		// so each decline is matched in both forms. MODE_OFF is 0, so it cannot
		// be tested as a mask.
		{
			const uint32_t jmt_id = EVENTID(button, event, modifiers);

			if (jmt_id == EVENTID(BUTTON_POWER, EVENT_CLICK_SHORT, MODE_OFF) ||
				jmt_id == EVENTID(BUTTON_POWER, EVENT_CLICK_SHORT, MODE_ANY_BUTTON)) {
				return false;
			}
			if (jmt_id == EVENTID(BUTTON_POWER, EVENT_FIRST_CLICK_SHORT, MODE_ON) ||
				jmt_id == EVENTID(BUTTON_POWER, EVENT_FIRST_CLICK_SHORT, MODE_ANY_BUTTON | MODE_ON)) {
				return false;
			}

			if (jmt_id == EVENTID(BUTTON_POWER, EVENT_FIRST_SAVED_CLICK_SHORT, MODE_OFF)) {
				return SaberFett263Buttons::Event2(BUTTON_POWER, EVENT_CLICK_SHORT, modifiers);
			}
			if (jmt_id == EVENTID(BUTTON_POWER, EVENT_FIRST_SAVED_CLICK_SHORT, MODE_ON)) {
				return SaberFett263Buttons::Event2(BUTTON_POWER, EVENT_FIRST_CLICK_SHORT, modifiers);
			}

			// Lightning block on a click then press-and-hold of POWER while
			// ignited, replayed as the two-button chord. Fett263's own handler
			// runs, clearing the blast state the wrapper cannot reach.
			if (jmt_id == EVENTID(BUTTON_POWER, EVENT_SECOND_HELD, MODE_ON)) {
				return SaberFett263Buttons::Event2(BUTTON_AUX, EVENT_CLICK_SHORT, MODE_ON | BUTTON_POWER);
			}

			// That lockup ends on an AUX release, which this hilt cannot send.
			// Releasing POWER replays it, and only while a lightning block is
			// the active lockup so a clash lockup is left alone.
			if ((jmt_id == EVENTID(BUTTON_POWER, EVENT_SECOND_RELEASED, MODE_ON) ||
				 jmt_id == EVENTID(BUTTON_POWER, EVENT_SECOND_RELEASED, MODE_ANY_BUTTON | MODE_ON)) &&
				SaberBase::Lockup() == SaberBase::LOCKUP_LIGHTNING_BLOCK) {
				return SaberFett263Buttons::Event2(BUTTON_AUX, EVENT_RELEASED, MODE_ANY_BUTTON | MODE_ON);
			}

			// The remaining two-button chords, each claimed on the event
			// Fett263's one-button branch uses and replayed as the chord its
			// two-button branch handles. Every slot below is unused on a
			// two-button build, so nothing is displaced.
			//
			// Where two chords share one event (blade array vs copy preset,
			// BladeID vs change font) the active one is whichever the config
			// compiles, exactly as on a one-button build.

			// Edit Mode
			if (jmt_id == EVENTID(BUTTON_POWER, EVENT_SECOND_HELD_LONG, MODE_OFF)) {
				return SaberFett263Buttons::Event2(BUTTON_AUX, EVENT_HELD_LONG, MODE_OFF | BUTTON_POWER);
			}

			// Next blade array, or copy preset. The two share one chord in
			// Fett263 and carry different guards, so this compiles if either
			// target exists.
		#if defined(FETT263_MANUAL_BLADE_ARRAY) || !defined(FETT263_DISABLE_COPY_PRESET)
			if (jmt_id == EVENTID(BUTTON_POWER, EVENT_FOURTH_HELD_LONG, MODE_OFF)) {
			#ifdef JMT_ARRAY_SKIP_NO_BLADE
				return JmtNextBladeArray();
			#else
				return SaberFett263Buttons::Event2(BUTTON_AUX, EVENT_CLICK_LONG, MODE_OFF | BUTTON_POWER);
			#endif
			}
		#endif

			// Trigger BladeID, or change font. Same shared chord, same rule.
		#if defined(FETT263_MANUAL_BLADE_ID) || !defined(FETT263_DISABLE_CHANGE_FONT)
			if (jmt_id == EVENTID(BUTTON_POWER, EVENT_FOURTH_CLICK_LONG, MODE_OFF)) {
				return SaberFett263Buttons::Event2(BUTTON_POWER, EVENT_CLICK_LONG, MODE_OFF | BUTTON_AUX);
			}
		#endif

			// Change style number, while ignited
		#ifndef FETT263_DISABLE_CHANGE_STYLE
			if (jmt_id == EVENTID(BUTTON_POWER, EVENT_FOURTH_CLICK_LONG, MODE_ON)) {
				return SaberFett263Buttons::Event2(BUTTON_POWER, EVENT_CLICK_LONG, MODE_ON | BUTTON_AUX);
			}
		#endif

			// Power save, while ignited
			if (jmt_id == EVENTID(BUTTON_POWER, EVENT_FOURTH_CLICK_SHORT, MODE_ON)) {
				return SaberFett263Buttons::Event2(BUTTON_POWER, EVENT_CLICK_SHORT, MODE_ON | BUTTON_AUX);
			}
		}

		// POWER+CLASH while off opens the volume menu unless the tip is below
		// 45 degrees. Falling through on the tip-down case leaves Fett263's
		// two-button handler to toggle gestures.
		//
		// Fett263 compiles these as separate behaviours: the one-button branch
		// angle-splits this event between volume and gestures, the two-button
		// branch spends it entirely on gestures and puts volume on POWER+AUX.
		// This restores the one-button split on a two-button build.
		if (EVENTID(button, event, modifiers) ==
			EVENTID(BUTTON_NONE, EVENT_CLASH, MODE_OFF | BUTTON_POWER)) {
			if (fusor.angle1() >= - M_PI / 4) {
				StartMenu(MENU_VOLUME);
				if (SFX_vmbegin) {
					sound_library_.SayEnterVolumeMenu();
				} else {
					sound_library_.SayEditVolume();
				}
				return true;
			}
		}

		// Battery level on a triple click and hold of POWER while off. The
		// two-button branch puts this on POWER + AUX; the event used here is
		// unused outside Fett263's one-button branch, so nothing is displaced.
		if (EVENTID(button, event, modifiers) ==
			EVENTID(BUTTON_POWER, EVENT_THIRD_CLICK_LONG, MODE_OFF)) {
			SaberBase::DoEffect(EFFECT_BATTERY_LEVEL, 0);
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
