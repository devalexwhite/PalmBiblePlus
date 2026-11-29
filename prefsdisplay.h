/*
 *   $Id: prefsdisplay.h,v 1.2 2004/04/06 14:05:17 arpruss Exp $
 *
 *   Bible Reader for Palm
 *   Copyright (C) 2001  Ho Chuen Poon
 *   Modifications (C) 2003 Yih-Chun Hu
 *
 *   This program is free software; you can redistribute it and/or
 *   modify it under the terms of the GNU General Public License
 *   as published by the Free Software Foundation; either version 2
 *   of the License, or (at your option) any later version.
 *
 *   This program is distributed in the hope that it will be useful,
 *   but WITHOUT ANY WARRANTY; without even the implied warranty of
 *   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *   GNU General Public License for more details.
 *
 *   You should have received a copy of the GNU General Public License
 *   along with this program; if not, write to the Free Software
 *   Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA  02111-1307, USA.
 *
 *   You may contact Ho Chuen Poon at poetry@hongkong.com
 *
 *   These work have been taken from the initial work of Rober O'Connor
 *
 */

#ifndef _PALMBIBLEPLUS_PREFSDISPLAY_H_
#define _PALMBIBLEPLUS_PREFSDISPLAY_H_

#include "frmPref.h"
#include "PalmBible.h"

/* Handle the Hardcopy preferences */
extern Boolean PrefsDisplayPreferenceEvent(ActionType action) FRMPREF_SECTION;

/* Nominate the Hardcopy section to be shown first when the prefsform loads */
extern void PrefsDisplayShowFirst(void) FRMPREF_SECTION;

/* Event handler for the Hardcopy preferences */
extern Boolean PrefsDisplayPalmEvent(EventType * event) FRMPREF_SECTION;

/* Change window ratio */
extern void ChangeWindowSize(Int16 direction) FRMPREF_SECTION;

#endif
