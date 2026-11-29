/*
 * $Id: keyboard.c,v 1.18 2008/12/02 01:24:59 rramirez Exp $
 *
 * Code imported from Plucker project.  Copyright (c) 2003-2004.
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

#include <PalmOS.h>
#include "sonyjog.h"
#include "tw.h"
#include "PalmBible.h"
#include "Palmbible_Res.h"

#include "keyboard.h"

/***********************************************************************
 *
 *      Private variables
 *
 ***********************************************************************/
static DmOpenRef dbKeyboard;
static Char keyboardMapName[] = "PBLPKeyboardMap";

/* If you delete entries from this list, the auto-update of the defaults
   will fail.  Ideally we should only add new entries, in which case the
   new defaults will get entered when the new Bible+ program is first run. */
static KeyMapType defaultMainformMap[] = {
    {chrHorizontalTabulation, 0, SHARED_ACTION_COMMAND_STROKE},
    {chrLeftArrow, 0, SHARED_ACTION_PREVIOUS_CHAPTER},
    {chrRightArrow, 0, SHARED_ACTION_NEXT_CHAPTER},
    {pageUpChr, 0, SHARED_ACTION_FULL_PAGE_UP},
    {pageDownChr, 0, SHARED_ACTION_FULL_PAGE_DOWN},
    {'z', 0, SHARED_ACTION_SHOW_GOTO_FORM},
    {'Z', 0, SHARED_ACTION_SHOW_GOTO_FORM},
    {'j', 0, SHARED_ACTION_SHOW_BOOK_FORM},
    {'J', 0, SHARED_ACTION_SHOW_BOOK_FORM},
    {'m', 0, SHARED_ACTION_SHOW_PERSONAL_NOTE_FORM},
    {'M', 0, SHARED_ACTION_SHOW_PERSONAL_NOTE_FORM},
    {'n', 0, SHARED_ACTION_TOGGLE_FOOTNOTES},
    {'N', 0, SHARED_ACTION_TOGGLE_FOOTNOTES},
    {'f', 0, SHARED_ACTION_SHOW_FIND_FORM},
    {'F', 0, SHARED_ACTION_SHOW_FIND_FORM},
    {'a', 0, SHARED_ACTION_ADD_BOOKMARK},
    {'A', 0, SHARED_ACTION_ADD_BOOKMARK},
    {'k', 0, SHARED_ACTION_SHOW_BOOKMARKS_FORM},
    {'K', 0, SHARED_ACTION_SHOW_BOOKMARKS_FORM},
    {'d', 0, SHARED_ACTION_SPLIT_UNSPLIT_WINDOW},
    {'D', 0, SHARED_ACTION_SPLIT_UNSPLIT_WINDOW},
    {'u', 0, SHARED_ACTION_SHOW_SELECT_BIBLE_POPUP},
    {'U', 0, SHARED_ACTION_SHOW_SELECT_BIBLE_POPUP},
    {'v', 0, SHARED_ACTION_SHOW_SELECT_BIBLE_POPUP},
    {'V', 0, SHARED_ACTION_SHOW_SELECT_BIBLE_POPUP},
    {'w', 0, SHARED_ACTION_SWAP_SPLIT_WINDOWS},
    {'W', 0, SHARED_ACTION_SWAP_SPLIT_WINDOWS},
    {' ', 0, SHARED_ACTION_NEXT_CHAPTER},
    {'-', 0, SHARED_ACTION_NEXT_CHAPTER},
    {chrBackspace, 0, SHARED_ACTION_PREVIOUS_CHAPTER},
    {FAKE_KEY_NAV_UP, 0, SHARED_ACTION_FULL_PAGE_UP},
    {FAKE_KEY_NAV_DOWN, 0, SHARED_ACTION_FULL_PAGE_DOWN},
    {FAKE_KEY_NAV_LEFT, 0, SHARED_ACTION_PREVIOUS_CHAPTER},
    {FAKE_KEY_NAV_RIGHT, 0, SHARED_ACTION_NEXT_CHAPTER},
    {FAKE_KEY_NAV_PRESS, 0, SHARED_ACTION_SHOW_BOOK_FORM},
    {vchrJogUp, 0, SHARED_ACTION_FULL_PAGE_UP},
    {vchrJogDown, 0, SHARED_ACTION_FULL_PAGE_DOWN},
    {vchrJogPush, 0, SHARED_ACTION_SHOW_BOOK_FORM},
    {vchrJogBack, 0, SHARED_ACTION_GO_BACK},
    {vchrJogPushedUp, 0, SHARED_ACTION_PREVIOUS_CHAPTER},
    {vchrJogPushedDown, 0, SHARED_ACTION_NEXT_CHAPTER},
    {'c', 0, SHARED_ACTION_COPY_VERSE_REFERENCE},
    {'C', 0, SHARED_ACTION_COPY_VERSE_REFERENCE},
    {'.', 0, SHARED_ACTION_VERSE_SEPARATOR},
    {vchrHard1, 0, SHARED_ACTION_GO_BACK},
    {vchrHard2, 0, SHARED_ACTION_GO_FORWARD},
    {vchrHard4, 0, SHARED_ACTION_SHOW_PERSONAL_NOTE_FORM},
    {FAKE_KEY_GESTURE_LEFT, 0, SHARED_ACTION_PREVIOUS_CHAPTER},
    {FAKE_KEY_GESTURE_RIGHT, 0, SHARED_ACTION_NEXT_CHAPTER},
    {FAKE_KEY_GESTURE_DIAGONAL_LEFT, 0, SHARED_ACTION_PREVIOUS_VERSE},
    {FAKE_KEY_GESTURE_DIAGONAL_RIGHT, 0, SHARED_ACTION_NEXT_VERSE},
    {FAKE_KEY_DIVIDER_TAP, 0, SHARED_ACTION_SWAP_SPLIT_WINDOWS},
    {FAKE_KEY_BTN_SWAPVER, 0, SHARED_ACTION_SWAP_SPLIT_WINDOWS},
    {FAKE_KEY_BTN_SETVER, 0, SHARED_ACTION_SHOW_SELECT_BIBLE_POPUP},
    {FAKE_KEY_BTN_GOTO, 0, SHARED_ACTION_SHOW_BOOK_FORM},
    {FAKE_KEY_BTN_SEARCH, 0, SHARED_ACTION_SHOW_FIND_FORM},
    {FAKE_KEY_BTN_BOOKMARK, 0, SHARED_ACTION_SHOW_BOOKMARKS_FORM},
    {FAKE_KEY_BTN_SNAPSHOT, 0, SHARED_ACTION_SHOW_SNAPSHOT_NAVIGATE_POPUP},
    {FAKE_KEY_BTN_TOGGLE_DUAL, 0, SHARED_ACTION_SPLIT_UNSPLIT_WINDOW},
    {vchrFunction, 0, SHARED_ACTION_SHOW_PERSONAL_NOTE_FORM},
    {vchrTriggerLeft, 0, SHARED_ACTION_FULL_PAGE_UP},
    {vchrTriggerRight, 0, SHARED_ACTION_FULL_PAGE_DOWN},
    {vchrActionUp, 0, SHARED_ACTION_SPLIT_UNSPLIT_WINDOW},
    {vchrActionRight, 0, SHARED_ACTION_GO_FORWARD},
    {vchrActionDown, 0, SHARED_ACTION_SHOW_SELECT_BIBLE_POPUP},
    {vchrActionLeft, 0, SHARED_ACTION_GO_BACK},
    {FAKE_KEY_TAP, 0, SHARED_ACTION_NONE}, /* too confusing for new users yihchun 12/24/05 */
    {'s', 0, SHARED_ACTION_TOGGLE_AUTOSCROLL},
    {'S', 0, SHARED_ACTION_TOGGLE_AUTOSCROLL},
    {'i', 0, SHARED_ACTION_TOGGLE_NIGHTMODE},
    {'I', 0, SHARED_ACTION_TOGGLE_NIGHTMODE}
};

#define NUM_KEYBOARD_DEFAULTS   ( sizeof defaultMainformMap / sizeof *defaultMainformMap )

/*
 * The 'key' is set for English only. Here can be changed them.
 */
void SetLocale(void)
{
    MemHandle handle;
    char *str;
    UInt16 i;

    handle = DmGetResource('tSTR', strLang);
    str = MemHandleLock(handle);
	if (!StrCompare(str, "es")){

        for ( i = 0 ; i < NUM_KEYBOARD_DEFAULTS ; i++ ) {
             if ( defaultMainformMap[ i ].action == SHARED_ACTION_SHOW_FIND_FORM ) {
				if (defaultMainformMap[ i ].key == 'f'){
					defaultMainformMap[ i ].key = 'b';
				} else if (defaultMainformMap[ i ].key == 'F'){
					defaultMainformMap[ i ].key = 'B';
				}
				break;
             }
        }
	}
    MemHandleUnlock(handle);
    DmReleaseResource(handle);
}

/* Load in the keyboard control database */
void OpenKeyboardMap(void)
{
    LocalID keyboardID;
    UInt16 cardNo;

	SetLocale();

    if ( IsPalmTX() ) {
        UInt16 i;

        for ( i = 0 ; i < NUM_KEYBOARD_DEFAULTS ; i++ ) {
             if ( defaultMainformMap[ i ].key == vchrHard1 ) {
                 defaultMainformMap[ i ].key = FAKE_KEY_INVALID;
                 break;
             }
        }
    }

    dbKeyboard = NULL;
    cardNo = 0;
    keyboardID = DmFindDatabase(cardNo, keyboardMapName);

    if ( keyboardID != NULL ) {
        Err err;
        UInt16 attr;

        err = DmDatabaseInfo(cardNo, keyboardID, NULL, &attr, NULL, NULL,
                  NULL, NULL, NULL, NULL, NULL, NULL, NULL);

        if (err == errNone) {
            attr |= dmHdrAttrBackup;
            DmSetDatabaseInfo(cardNo, keyboardID, NULL, &attr, NULL, NULL,
                  NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        }

        dbKeyboard = DmOpenDatabase(cardNo, keyboardID, dmModeReadWrite);

        if ( dbKeyboard == NULL )
            return;
    }

    if ( keyboardID == 0 || DmNumRecords( dbKeyboard ) == 0 ) {
        Err err;
        UInt16 index;
        MemHandle handle;
        KeyMapType *map;

        if ( keyboardID == 0 ) {
            err = DmCreateDatabase(cardNo, keyboardMapName, BibleAppID,
                BibleKeyboardMapType, false);
            if (err != errNone)
                return;
            keyboardID = DmFindDatabase(cardNo, keyboardMapName);
            if (keyboardID == 0)
                return;
            dbKeyboard = DmOpenDatabase(cardNo, keyboardID, dmModeReadWrite);
            if (dbKeyboard == NULL)
                return;
        }

        index = 0;

        handle = DmNewRecord(dbKeyboard, &index, sizeof(defaultMainformMap));
        if (handle == NULL) {
            DmCloseDatabase(dbKeyboard);
            DmDeleteDatabase(cardNo, keyboardID);
            dbKeyboard = NULL;
            return;
        }
        map = MemHandleLock(handle);

        DmWrite(map, 0, defaultMainformMap, sizeof(defaultMainformMap));

        MemHandleUnlock(handle);
        DmReleaseRecord(dbKeyboard, index, true);
    } else {
        UInt16 i;
        UInt16 addCount;
        UInt16 currentLength;
        UInt16 newLength;
        KeyMapType *newMap;

        // arpruss 04/07/04: update default entries when upgrading
        addCount = 0;
        for (i = myconfig->numKeyboardDefaults; i < NUM_KEYBOARD_DEFAULTS; i++) {
            if (GetKeyboardAction(defaultMainformMap[i].key,
                    defaultMainformMap[i].modifier)
                == SHARED_ACTION_NONE ) {
                addCount++;
            }
        }
        if (0 < addCount) {
            currentLength = GetKeyboardMapLength();
            newLength = currentLength + addCount;
            newMap = SafeMemPtrNew(newLength * sizeof(*newMap));
            GetKeyboardMap(newMap);
            addCount = 0;
            for (i = myconfig->numKeyboardDefaults; i < NUM_KEYBOARD_DEFAULTS;
                i++) {
                if (GetKeyboardAction(defaultMainformMap[i].key,
                        defaultMainformMap[i].modifier)
                    == SHARED_ACTION_NONE ) {
                    newMap[currentLength + addCount] = defaultMainformMap[i];
                    addCount++;
                }
            }
            SetKeyboardMap(newMap, newLength);
            SafeMemPtrFree(newMap);
        }
    }
    myconfig->numKeyboardDefaults = NUM_KEYBOARD_DEFAULTS;
}



/* Close the keyboard control database */
void CloseKeyboardMap(void)
{
    if (dbKeyboard != NULL) {
        DmCloseDatabase(dbKeyboard);
        dbKeyboard = NULL;
    }
}


/* look up the key and get the action */
KeyActionType GetKeyboardAction(WChar key,      /* key to look up */
    UInt16 modifier             /* modifier: currently ignored */
    ) {
    MemHandle handle;
    UInt16 length;
    UInt16 i;
    KeyMapType *keyboardMap;
    KeyActionType action;

    if (dbKeyboard == NULL)
        return -1;

    handle = DmQueryRecord(dbKeyboard, 0);

    if (handle == NULL)
        return SHARED_ACTION_NONE;

    /*
     * currently modifiers are ignored
     */
    modifier = 0;

    length = MemHandleSize(handle) / sizeof(KeyMapType);
    keyboardMap = MemHandleLock(handle);

    action = SHARED_ACTION_NONE;

    for (i = 0; i < length; i++) {
        if (keyboardMap[i].key == key && keyboardMap[i].modifier == modifier) {
            action = keyboardMap[i].action;
            break;
        }
    }
    MemHandleUnlock(handle);

    return action;
}



/* Get length of keyboard data */
UInt16 GetKeyboardMapLength(void)
{
    MemHandle handle;

    if (dbKeyboard == NULL)
        return 0;

    handle = DmQueryRecord(dbKeyboard, 0);

    if (handle == NULL)
        return 0;

    return MemHandleSize(handle) / sizeof(KeyMapType);
}



/* Get all keyboard map data */
void GetKeyboardMap(KeyMapType * dest   /* where to put keyboard map data */
    ) {
    MemHandle handle;
    KeyMapType *keyboardMap;
    UInt16 length;

    if (dbKeyboard == NULL)
        return;

    handle = DmQueryRecord(dbKeyboard, 0);

    if (handle == NULL)
        return;

    length = GetKeyboardMapLength();

    if (length == 0)
        return;

    keyboardMap = MemHandleLock(handle);

    MemMove(dest, keyboardMap, length * sizeof(KeyMapType));

    MemHandleUnlock(handle);
}





/* Set all keyboard map data */
void SetKeyboardMap(KeyMapType * src,   /* where to get keyboard map data from */
    UInt16 length               /* size of table */
    ) {
    MemHandle handle;
    KeyMapType *keyboardMap;

    if (dbKeyboard == NULL)
        return;

    handle = DmResizeRecord(dbKeyboard, 0, length * sizeof(KeyMapType));

    if (handle == NULL || length == 0)
        return;

    keyboardMap = MemHandleLock(handle);

    DmWrite(keyboardMap, 0, src, length * sizeof(KeyMapType));

    MemHandleUnlock(handle);
    DmReleaseRecord(dbKeyboard, 0, true);
}





/* Get default keyboard map length */
UInt16 GetDefaultKeyboardMapLength(void)
{
    return sizeof(defaultMainformMap) / sizeof(KeyMapType);
}



/* Get default keyboard map */
void GetDefaultKeyboardMap(KeyMapType * dest    /* where to put keyboard map data */
    ) {
    MemMove(dest, defaultMainformMap, sizeof(defaultMainformMap));
	}

Boolean MemoKeyboardAction(WChar key)
{
	return GetKeyboardAction(key, 0) == SHARED_ACTION_SHOW_PERSONAL_NOTE_FORM;
}

