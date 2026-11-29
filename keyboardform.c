/*
 * $Id: keyboardform.c,v 1.14 2007/01/26 16:21:29 arpruss Exp $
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
#include <TxtGlue.h>
#include "sonyjog.h"
#include "PalmBible.h"
#include "Palmbible_Res.h"
#include "keyboard.h"
#include "resize.h"
#include "tw.h"


/***********************************************************************
 *
 *      Local functions
 *
 ***********************************************************************/
static void AddToKeyList(WChar key, UInt16 modifier, KeyActionType action)
    KEYBOARDFORM_SECTION;
static KeyActionType LookupInKeyList(WChar key, UInt16 modifier)
    KEYBOARDFORM_SECTION;
static void KeyboardFormInit(void) KEYBOARDFORM_SECTION;
static void ShowSelections(void) KEYBOARDFORM_SECTION;
static void SetSelections(void) KEYBOARDFORM_SECTION;
static void ReleaseActionList(void);
static void ReleaseKeyList(void);
static void ClearMap(void);



/***********************************************************************
 *
 *      Private variables
 *
 ***********************************************************************/
static WChar specialKeyList[] = {
    chrLineFeed,
    chrHorizontalTabulation,
    chrUpArrow,
    chrDownArrow,
    chrLeftArrow,
    chrRightArrow,
    chrBackspace,
    pageUpChr,
    pageDownChr,
    vchrHard1,
    vchrHard2,
    vchrHard3,
    vchrHard4,
    FAKE_KEY_NAV_UP,
    FAKE_KEY_NAV_DOWN,
    FAKE_KEY_NAV_LEFT,
    FAKE_KEY_NAV_RIGHT,
    FAKE_KEY_NAV_PRESS,
    vchrJogUp,
    vchrJogDown,
    vchrJogPush,
    vchrJogPushedUp,
    vchrJogPushedDown,
    vchrJogBack,
    FAKE_KEY_GESTURE_LEFT,
    FAKE_KEY_GESTURE_RIGHT,
    FAKE_KEY_GESTURE_DIAGONAL_LEFT,
    FAKE_KEY_GESTURE_DIAGONAL_RIGHT,
    FAKE_KEY_DIVIDER_TAP,
    FAKE_KEY_BTN_SWAPVER,
    FAKE_KEY_BTN_SETVER,
    FAKE_KEY_BTN_GOTO,
    FAKE_KEY_BTN_SEARCH,
    FAKE_KEY_BTN_BOOKMARK,
    FAKE_KEY_BTN_SNAPSHOT,
    FAKE_KEY_BTN_TOGGLE_DUAL,
    vchrFunction,
    vchrTriggerLeft,
    vchrTriggerRight,
    vchrActionUp,
    vchrActionRight,
    vchrActionDown,
    vchrActionLeft,
    FAKE_KEY_TAP
};

#define KEY_LIST_LENGTH ( sizeof( keyList ) / sizeof( keyList[ 0 ] )

static KeyMapType *keyboardMap = NULL;
static UInt16 length = 0;

static KeyActionType specialKeyAction;
static KeyActionType stdKeyAction;
static UInt16 specialKeyIndex;
static FieldType *fldPtr;
static WChar stdKey;
static MemHandle actionHandle;
static MemHandle actionList;
static UInt16 numberOfActionStrings;
static MemHandle keyHandle;
static MemHandle keyList;
static UInt16 numberOfKeyStrings;



/* set a keyboard action */
static void AddToKeyList(WChar key,     /* key to set */
    UInt16 modifier,            /* currently should be 0 */
    KeyActionType action        /* action to assign */
    ) {
    KeyMapType *newKeyboardMap;
    KeyMapType entry;
    UInt16 i;

    if (key == 0)
        return;

    for (i = 0; i < length; i++)
        if (keyboardMap[i].key == key && keyboardMap[i].modifier == modifier)
            break;

    entry.key = key;
    entry.modifier = modifier;
    entry.action = action;

    if (i == length) {
        if (action == SHARED_ACTION_NONE)
            return;
        newKeyboardMap = SafeMemPtrNew((length + 1) * sizeof(KeyMapType));
        if (length != 0)
            MemMove(newKeyboardMap, keyboardMap, length * sizeof(KeyMapType));
        newKeyboardMap[length] = entry;
        length++;
        if (keyboardMap != NULL)
            SafeMemPtrFree(keyboardMap);
        keyboardMap = newKeyboardMap;
    } else if (action != SHARED_ACTION_NONE)
        keyboardMap[i] = entry;
    else {
        /*
         * take out entry, and shift down
         */
        for (; i < length - 1; i++)
            keyboardMap[i] = keyboardMap[i + 1];
        length--;
        if (length == 0) {
            keyboardMap = NULL;
            return;
        }
        newKeyboardMap = SafeMemPtrNew(length * sizeof(KeyMapType));
        MemMove(newKeyboardMap, keyboardMap, length * sizeof(KeyMapType));
        SafeMemPtrFree(keyboardMap);
        keyboardMap = newKeyboardMap;
    }
}



/* get a keyboard action */
static KeyActionType LookupInKeyList(WChar key, /* key to get */
    UInt16 modifier             /* currently should be 0 */
    ) {
    int i;

    for (i = 0; i < length; i++)
        if (keyboardMap[i].key == key && keyboardMap[i].modifier == modifier)
            break;
    if (i == length)
        return SHARED_ACTION_NONE;

    return keyboardMap[i].action;
}



/* Show everything that has been selected, looking things up in the
   lists, and setting stdKey */
static void ShowSelections(void)
{
    ControlType *ctl;
    ListType *list;

    stdKey = 0;
    TxtGlueGetNextChar(FldGetTextPtr(fldPtr), 0, &stdKey);
    stdKeyAction = LookupInKeyList(stdKey, 0);
    specialKeyAction = LookupInKeyList(specialKeyList[specialKeyIndex], 0);

    list = GetObjectPtr(frmKeyboardStdKeyActionList);
    ctl = GetObjectPtr(frmKeyboardStdKeyActionPopup);
    LstSetSelection(list, stdKeyAction);
    CtlSetLabel(ctl, LstGetSelectionText(list, stdKeyAction));

    list = GetObjectPtr(frmKeyboardSpecialKeyActionList);
    ctl = GetObjectPtr(frmKeyboardSpecialKeyActionPopup);
    LstSetSelection(list, specialKeyAction);
    CtlSetLabel(ctl, LstGetSelectionText(list, specialKeyAction));

    list = GetObjectPtr(frmKeyboardSpecialKeyList);
    ctl = GetObjectPtr(frmKeyboardSpecialKeyPopup);
    LstSetSelection(list, specialKeyIndex);
    CtlSetLabel(ctl, LstGetSelectionText(list, specialKeyIndex));

}



/* stdKeyAction or specialKeyAction have changed: put the changes into the
   key list */
static void SetSelections(void)
{
    stdKey = 0;
    TxtGlueGetNextChar(FldGetTextPtr(fldPtr), 0, &stdKey);
    AddToKeyList(stdKey, 0, stdKeyAction);
    AddToKeyList(specialKeyList[specialKeyIndex], 0, specialKeyAction);
}



static Char **GetActionStrings(void)
{
    static Char **actionStrings;

    if (actionHandle == NULL) {
        MemPtr actionTable;
        UInt16 prefixLen;

        actionHandle = DmGetResource('tSTL', strTblActions);
        actionTable = MemHandleLock(actionHandle);

        prefixLen = StrLen((Char *) actionTable);
        numberOfActionStrings = (*((UInt8 *) (actionTable +
                    prefixLen + 1)) << 8) |
            *((UInt8 *) (actionTable + prefixLen + 2));
        actionList = SysFormPointerArrayToStrings(actionTable + prefixLen + 3,
            numberOfActionStrings);
        actionStrings = MemHandleLock(actionList);
    }
    return actionStrings;
}


void InitializeActionList(UInt16 listID)
{
    ListType *list;
    Char **actions;

    list = GetObjectPtr(listID);

    actions = GetActionStrings();

    LstSetListChoices(list, actions, numberOfActionStrings);
    LstSetHeight(list, numberOfActionStrings);
}



static void ReleaseActionList(void)
{
    if (actionHandle != NULL) {
        MemHandleUnlock(actionList);
        MemHandleFree(actionList);

        MemHandleUnlock(actionHandle);
        DmReleaseResource(actionHandle);
        actionHandle = NULL;
    }
}



static Char **GetKeyStrings(void)
{
    static Char **keyStrings;

    if (keyHandle == NULL) {
        MemPtr keyTable;
        UInt16 prefixLen;

        keyHandle = DmGetResource('tSTL', strTblKeys);
        keyTable = MemHandleLock(keyHandle);

        prefixLen = StrLen((Char *) keyTable);
        numberOfKeyStrings = (*((UInt8 *) (keyTable +
                    prefixLen + 1)) << 8) |
            *((UInt8 *) (keyTable + prefixLen + 2));
        keyList = SysFormPointerArrayToStrings(keyTable + prefixLen + 3,
            numberOfKeyStrings);
        keyStrings = MemHandleLock(keyList);
    }
    return keyStrings;
}


void InitializeKeyList(UInt16 listID)
{
    ListType *list;
    Char **keys;

    list = GetObjectPtr(listID);

    keys = GetKeyStrings();

    LstSetListChoices(list, keys, numberOfKeyStrings);
    LstSetHeight(list, numberOfKeyStrings);
}


void ReleaseKeyList(void)
{
    if (keyHandle != NULL) {
        MemHandleUnlock(keyList);
        MemHandleFree(keyList);

        MemHandleUnlock(keyHandle);
        DmReleaseResource(keyHandle);
        keyHandle = NULL;
    }
}



/* initialize the keyboard customization form */
static void KeyboardFormInit(void)
{
    FormType *keyboardForm;

    keyboardForm = FrmGetFormPtr(frmKeyboard);

    length = GetKeyboardMapLength();
    if (0 < length) {
        keyboardMap = SafeMemPtrNew(length * sizeof(KeyMapType));
        GetKeyboardMap(keyboardMap);
    } else
        keyboardMap = NULL;

    InitializeActionList(frmKeyboardStdKeyActionList);
    InitializeActionList(frmKeyboardSpecialKeyActionList);
    InitializeKeyList(frmKeyboardSpecialKeyList);

    specialKeyIndex = 0;

    fldPtr = GetObjectPtr(frmKeyboardStdKey);

    FldInsert(fldPtr, " ", 1);
    FldSetSelection(fldPtr, 0, 1);

    ShowSelections();

    FrmDrawForm(keyboardForm);
}




/* empty the keyboard map */
static void ClearMap(void)
{
    if (length != 0) {
        SafeMemPtrFree(keyboardMap);
        keyboardMap = NULL;
        length = 0;
    }
}



void CleanupKeyboardForm(void)
{
    ClearMap();
    ReleaseKeyList();
    ReleaseActionList();
}



static void KeyboardFormClose(void)
{
    ClearMap();
}


/* handler for keyboard customization form */
Boolean KeyboardFormHandleEvent(EventType * event       /* pointer to an EventType structure */
    ) {
    Boolean handled;

    handled = ResizeHandleEvent(event);
    if (handled)
        return handled;

    switch (event->eType) {
        case ctlSelectEvent:
            switch (event->data.ctlEnter.controlID) {
                case frmKeyboardOK:
                    SetKeyboardMap(keyboardMap, length);
                    FrmReturnToForm(0);
                    UpdateMain();
                    KeyboardFormClose();
                    handled = true;
                    break;

                case frmKeyboardCancel:
                    FrmReturnToForm(0);
                    KeyboardFormClose();
                    handled = true;
                    break;

                case frmKeyboardDefault:
                    ClearMap();
                    length = GetDefaultKeyboardMapLength();
                    if (length != 0) {
                        keyboardMap =
                            SafeMemPtrNew(length * sizeof(KeyMapType));
                        GetDefaultKeyboardMap(keyboardMap);
                    }
                    ShowSelections();
                    handled = true;
                    break;

                case frmKeyboardClear:
                    ClearMap();
                    ShowSelections();
                    handled = true;
                    break;

                default:
                    break;
            }
            break;

        case popSelectEvent:
            {
                Int16 selection;

                selection = event->data.popSelect.selection;
                if (selection != noListSelection) {
                    ControlType *ctl;
                    ListType *list;
                    Char *label;
                    UInt16 controlID;

                    list = event->data.popSelect.listP;
                    controlID = event->data.popSelect.controlID;
                    ctl = GetObjectPtr(controlID);
                    label = LstGetSelectionText(list, selection);

                    CtlSetLabel(ctl, label);
                    LstSetSelection(list, selection);

                    switch (controlID) {
                        case frmKeyboardSpecialKeyPopup:
                            specialKeyIndex = selection;
                            ShowSelections();
                            break;

                        case frmKeyboardSpecialKeyActionPopup:
                            specialKeyAction = selection;
                            SetSelections();
                            ShowSelections();
                            break;

                        case frmKeyboardStdKeyActionPopup:
                            stdKeyAction = selection;
                            SetSelections();
                            ShowSelections();
                            break;

                        default:
                            break;
                    }
                    handled = true;
                }
                break;
            }

        case keyDownEvent:{
				FormType *keyboardForm;

				keyboardForm = FrmGetFormPtr(frmKeyboard);

				if (FrmGetObjectPtr(keyboardForm, FrmGetFocus(keyboardForm)) != fldPtr){
            		ShowSelections();
				} else {
            		handled = FldHandleEvent(fldPtr, event);
            		ShowSelections();
            		if (stdKey != 0)
            		    FldSetSelection(fldPtr, 0, 1);
				}
			}
			break;

        case frmOpenEvent:
            KeyboardFormInit();
            handled = true;
            break;

        case frmCloseEvent:
            KeyboardFormClose();
            handled = false;
            break;

        default:
            handled = false;
    }
    return handled;
}
