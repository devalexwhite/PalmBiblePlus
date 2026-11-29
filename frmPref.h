/*****************************************************************************

    Bible Reader for Palm
    Copyright (C) 2001  Ho Chuen Poon
    Modifications (C) 2003 Yih-Chun Hu

    This program is free software; you can redistribute it and/or
    modify it under the terms of the GNU General Public License
    as published by the Free Software Foundation; either version 2
    of the License, or (at your option) any later version.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with this program; if not, write to the Free Software
    Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA  02111-1307, USA.

    You may contact Ho Chuen Poon at poetry@hongkong.com

*****************************************************************************/

#ifndef _PALMBIBLEPLUS_FRMPREF_H_
#define _PALMBIBLEPLUS_FRMPREF_H_

#define FRMPREF_SECTION         SECT3

// The number of objects on the preferences 'section' with the most objects.
#define MAX_OBJECTS  37
#define EOL          0xFFFF

/* The ActionType combines two forms of responses from the sections into one
   general definition. Specifically, AVAILABLE and SHOWFIRST will return either
   true or false depending on the circumstances. Everything else will just
   return true if something happened during that procedural call. */
typedef enum {
    AVAILABLE = 0,              /* Is this section available to the user? */
    SHOWFIRST,                  /* Does this section want to be shown first? */
    LOAD,                       /* Load this section into memory. */
    DISPLAY,                    /* Display this section on the device. */
    CLEAR,                      /* Clear the display. */
    SAVE,                       /* Save the data into the preferences. */
    RELEASE,                    /* Release any used MemHandles or MemPtrs */
    SPEAK_VOLUME                /* Speak the current volume setting */
} ActionType;


/* Open a specific section onto the form */
extern void PrefsOpenSection(UInt16 thisRow) FRMPREF_SECTION;

/* Hide specific objects from the display based upon the provided list */
extern void PrefsHideSection(UInt16 list[][MAX_OBJECTS],
    UInt16 thisRow) FRMPREF_SECTION;

/* Show specific objects from the display based upon the provided list */
extern void PrefsShowSection(UInt16 list[][MAX_OBJECTS],
    UInt16 thisRow) FRMPREF_SECTION;

/* Set the display to match the list/popup selection */
extern void SetListToSelection(UInt16 listID, UInt16 popupID,
    UInt16 selection) FRMPREF_SECTION;

/* Ensure everything looks as it should */
extern void AffirmControlImage(UInt16 selected, UInt16 firstCtlObjectID,
    UInt16 firstImageObjectID) FRMPREF_SECTION;

/* Open the popup for the SharedActionType lists, and return the users' new value */
extern SharedActionType SetActionForSelectedButton(UInt16 listObjectID,
    UInt16 controlID) FRMPREF_SECTION;

/* Return the value for prefsSection */
extern UInt16 GetCurrentSection(void) FRMPREF_SECTION;

/* Set a new value for prefsSection */
extern void SetCurrentSection(UInt16 thisSection) FRMPREF_SECTION;

/* Goto the previous section in the preferences */
extern void PrefsPreviousSection(void) FRMPREF_SECTION;

/* Goto the next section in the preferences */
extern void PrefsNextSection(void) FRMPREF_SECTION;

/* Event handler for the preference form */
extern Boolean frmPref_HandleEvent(EventType * event);

/* Failover function to handle missing sections */
extern Boolean PrefsNULLPreferenceEvent(ActionType action) FRMPREF_SECTION;

/* Failover function to handle missing sections */
extern Boolean PrefsNULLPalmEvent(EventType * event) FRMPREF_SECTION;

extern void frmPref_EraseBox(void) FRMPREF_SECTION;


#endif
