/*
 * $Id: keyboard.h,v 1.8 2005/08/16 12:35:39 arpruss Exp $
 *
 * Code imported from BIBLE project.  Copyright (c) 2003-2004.
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA  02111-1307, USA.
 *
 */

#ifndef PALMBIBLE_KEYBOARD_H
#define PALMBIBLE_KEYBOARD_H

typedef SharedActionType KeyActionType;

typedef struct {
    WChar key;
    UInt16 modifier;
    KeyActionType action;
} KeyMapType;

/* look up the key and get the action */
extern KeyActionType GetKeyboardAction(WChar key, UInt16 modifier)
    KEYBOARD_SECTION;

/* load in the keyboard map database */
extern void OpenKeyboardMap(void) KEYBOARD_SECTION;

/* close the keyboard map database */
extern void CloseKeyboardMap(void) KEYBOARD_SECTION;

/* Get length of keyboard data */
extern UInt16 GetKeyboardMapLength(void) KEYBOARD_SECTION;

/* Get all keyboard map data */
extern void GetKeyboardMap(KeyMapType * dest) KEYBOARD_SECTION;

/* Set all keyboard map data */
extern void SetKeyboardMap(KeyMapType * src, UInt16 size) KEYBOARD_SECTION;

/* Get length of default keyboard data */
extern UInt16 GetDefaultKeyboardMapLength(void) KEYBOARD_SECTION;

/* Get default keyboard map data */
extern void GetDefaultKeyboardMap(KeyMapType * dest) KEYBOARD_SECTION;

#define FAKE_KEY_NAV_UP                 0xFFF0
#define FAKE_KEY_NAV_DOWN               0xFFF1
#define FAKE_KEY_NAV_LEFT               0xFFF2
#define FAKE_KEY_NAV_RIGHT              0xFFF3
#define FAKE_KEY_NAV_PRESS              0xFFF4
#define FAKE_KEY_GESTURE_LEFT           0xFFF5
#define FAKE_KEY_GESTURE_RIGHT          0xFFF6
#define FAKE_KEY_GESTURE_DIAGONAL_LEFT  0xFFF7
#define FAKE_KEY_GESTURE_DIAGONAL_RIGHT 0xFFF8
#define FAKE_KEY_DIVIDER_TAP            0xFFF9
#define FAKE_KEY_BTN_SWAPVER            0xFFFA
#define FAKE_KEY_BTN_SETVER             0xFFFB
#define FAKE_KEY_BTN_GOTO               0xFFFC
#define FAKE_KEY_BTN_SEARCH             0xFFFD
#define FAKE_KEY_BTN_BOOKMARK           0xFFFE
#define FAKE_KEY_BTN_SNAPSHOT           0xFFE0
#define FAKE_KEY_BTN_TOGGLE_DUAL        0xFFE1
#define FAKE_KEY_INVALID                0xFFE2
#define FAKE_KEY_TAP                    0xFFE9

#endif
