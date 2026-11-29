/* $Id: frmSkinChooser.c,v 1.15 2005/08/16 13:49:49 arpruss Exp $ */
/*****************************************************************************

    Bible+
    Copyright (C) 2003 Yih-Chun Hu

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

*****************************************************************************/

#include <PalmOS.h>
#include "PalmBible.h"
#include "PalmBible_res.h"
#include "DIA.h"

static ListContainPtr enabledVersionList;
static ListContainPtr disabledVersionList;
static LocalID disSkinID[maxSkins];
static UInt16 disSkinCd[maxSkins];
static Boolean skinsChanged;
static LocalID protectedSkinID[maxSkins];
static UInt16 protectedSkinCd[maxSkins];
static UInt16 numProtected = 0;

static struct {
    UInt32 creator;
    UInt32 type;
    Boolean defaultState;
} skinKinds[] = {
    {
    'PBLP', 'skin', true}, {
    'PBLP', 'skid', false}, {
    'Plkr', 'Font', false}
};

#define NUM_SKIN_KINDS ( sizeof skinKinds / sizeof *skinKinds )


static SECT2 Boolean IsProtected(UInt16 card, LocalID id)
{
    UInt16 i;

    for (i = 0; i < numProtected; i++) {
        if (protectedSkinID[i] == id && protectedSkinCd[i] == card) {
            return true;
        }
    }
    return false;
}

/* Is this a default-on or default-off skin? */
static SECT2 Boolean GetDefaultSkinState(UInt16 card, LocalID id)
{
    UInt16 i;
    UInt32 creator;
    UInt32 type;

    DmDatabaseInfo(card, id, NULL, NULL, NULL, NULL, NULL, NULL,
        NULL, NULL, NULL, &type, &creator);
    for (i = 0; i < NUM_SKIN_KINDS; i++) {
        if (type == skinKinds[i].type && creator == skinKinds[i].creator)
            return skinKinds[i].defaultState;
    }
    return false;
}


SECT2 Boolean IsSkinEnabled(UInt16 card, LocalID id)
{
    DmOpenRef dbRef;
    Boolean enabled;
    Boolean defaultState;

    enabled = true;

    defaultState = GetDefaultSkinState(card, id);
    dbRef = DmOpenDatabase(card, id, dmModeReadOnly);
    if (dbRef != NULL) {
        if (defaultState)
            enabled = (0xFFFF == DmFindResource(dbRef, 'disa', 0, NULL));
        else
            enabled = (0xFFFF != DmFindResource(dbRef, 'enab', 0, NULL));
        DmCloseDatabase(dbRef);
    }

    return enabled;
}


static SECT2 void EnableSkin(UInt16 card, LocalID id, Boolean state)
{
    DmOpenRef dbRef;
    UInt16 index;
    Boolean defaultState;

    defaultState = GetDefaultSkinState(card, id);

    dbRef = DmOpenDatabase(card, id, dmModeReadWrite);
    if (dbRef != NULL) {
        index = DmFindResource(dbRef, defaultState ? 'disa' : 'enab', 0, NULL);
        if (state) {
            /*
             * enable skin 
             */
            if (defaultState && index != 0xFFFF)
                DmRemoveResource(dbRef, index);
            else if (!defaultState && index == 0xFFFF)
                DmReleaseResource(DmNewResource(dbRef, 'enab', 0, 1));
        } else {
            /*
             * disable skin 
             */
            if (defaultState && index == 0xFFFF)
                DmReleaseResource(DmNewResource(dbRef, 'disa', 0, 1));
            else if (!defaultState && index != 0xFFFF)
                DmRemoveResource(dbRef, index);
            if (!IsProtected(card, id) && numProtected < maxSkins) {
                protectedSkinCd[numProtected] = card;
                protectedSkinID[numProtected] = id;
                numProtected++;
            }
        }
        DmCloseDatabase(dbRef);
    }
}

Err SECT2 GetNextSkin(Boolean start, DmSearchStateType * state,
    UInt16 * skinCard, LocalID * skinID)
{
    static UInt16 kind;
    Err err;

    if (!start && NUM_SKIN_KINDS <= kind)
        return dmErrCantFind;
    if (start)
        kind = 0;
    do {
        err = DmGetNextDatabaseByTypeCreator(start, state, skinKinds[kind].type,
            skinKinds[kind].creator, false, skinCard, skinID);
        start = true;
    } while (err == dmErrCantFind && ++kind < NUM_SKIN_KINDS);
    return err;
}


static SECT2 void PopulateVersionLists()
{
    UInt16 disVerLen = 0;
    UInt16 i;
    char str[128];
    UInt16 skinCard;
    LocalID skinID;

    {
        DmSearchStateType state;

        if (GetNextSkin(true, &state, &skinCard, &skinID)
            == errNone) {
            if (!IsSkinEnabled(skinCard, skinID)) {
                disSkinCd[disVerLen] = skinCard;
                disSkinID[disVerLen++] = skinID;
            }
            while (skinDBct < maxSkins &&
                GetNextSkin(false, &state, &skinCard, &skinID) == errNone) {
                if (!IsSkinEnabled(skinCard, skinID)) {
                    disSkinCd[disVerLen] = skinCard;
                    disSkinID[disVerLen++] = skinID;
                }
            }
        }
    }

    enabledVersionList = ListPtrNew(skinDBct);
    disabledVersionList = ListPtrNew(disVerLen);

    for (i = 0; i < skinDBct; i++) {
        DmOpenDatabaseInfo(skinDB[i], &skinID, NULL, NULL, &skinCard, NULL);
        DmDatabaseInfo(skinCard, skinID, str, NULL, NULL, NULL, NULL, NULL,
            NULL, NULL, NULL, NULL, NULL);
        debugmsg(str);
        enabledVersionList->nameList[i] = MemPtrNew(StrLen(str) + 1);
        StrCopy(enabledVersionList->nameList[i], str);
        enabledVersionList->numList[i] = i;
    }

    for (i = 0; i < disVerLen; i++) {
        DmDatabaseInfo(disSkinCd[i], disSkinID[i], str, NULL, NULL, NULL,
            NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        disabledVersionList->nameList[i] = MemPtrNew(StrLen(str) + 1);
        StrCopy(disabledVersionList->nameList[i], str);
        disabledVersionList->numList[i] = i;
    }

    setListChoices(lstEnabled, enabledVersionList);
    setListChoices(lstDisabled, disabledVersionList);

    currentForm = FrmGetActiveForm();
    FrmDrawForm(currentForm);
}

static SECT2 Boolean frmSkinChooser_cmdEnable_OnSelect(EventPtr event)
{
    UInt16 selection = LstGetSelection(getObjectPtr(lstDisabled));
    UInt16 i;

    if (selection == noListSelection)
        return true;

    if (skinDBct >= maxSkins)
        return true;

    i = disabledVersionList->numList[selection];
    EnableSkin(disSkinCd[i], disSkinID[i], true);

    skinDB[skinDBct++] = DmOpenDatabase(disSkinCd[i], disSkinID[i],
        dmModeReadOnly);

    ListPtrFree(enabledVersionList);
    ListPtrFree(disabledVersionList);
    PopulateVersionLists();

    skinsChanged = true;

    return true;
}

static SECT2 Boolean frmSkinChooser_cmdDelete_OnSelect(EventPtr event)
{
    UInt16 selection = LstGetSelection(getObjectPtr(lstDisabled));
    UInt16 i;

    if (selection == noListSelection)
        return true;

    i = disabledVersionList->numList[selection];

    if (!IsProtected(disSkinCd[i], disSkinID[i])) {
        DmDeleteDatabase(disSkinCd[i], disSkinID[i]);

        ListPtrFree(enabledVersionList);
        ListPtrFree(disabledVersionList);
        PopulateVersionLists();
    }

    return true;
}

static SECT2 Boolean frmSkinChooser_cmdDisable_OnSelect(EventPtr event)
{
    UInt16 selection = LstGetSelection(getObjectPtr(lstEnabled));
    UInt16 i;
    DmOpenRef toclose;
    UInt16 skinCard;
    LocalID skinID;

    if (selection == noListSelection)
        return true;

    i = enabledVersionList->numList[selection];
    toclose = skinDB[i];
    skinDBct--;
    while (i < skinDBct) {
        skinDB[i] = skinDB[i + 1];
        i++;
    }

    DmOpenDatabaseInfo(toclose, &skinID, NULL, NULL, &skinCard, NULL);
    DmCloseDatabase(toclose);
    EnableSkin(skinCard, skinID, false);

    ListPtrFree(enabledVersionList);
    ListPtrFree(disabledVersionList);
    PopulateVersionLists();

    skinsChanged = true;

    return true;
}

static SECT2 Boolean frmSkinChooser_cmdClose_OnSelect(EventPtr event)
{
    ListPtrFree(enabledVersionList);
    ListPtrFree(disabledVersionList);

    if (skinsChanged) {
        NeedRestart();
    } else {
        FrmReturnToForm(frmMain);
    }
    return true;
}

static SECT2 Boolean frmSkinChooser_OnClose(EventPtr event)
{
    return false;
}

static SECT2 Boolean frmSkinChooser_OnOpen(EventPtr event)
{
    currentForm = FrmGetActiveForm();
    FrmDrawForm(currentForm);

    skinsChanged = false;

    PopulateVersionLists();

    return true;
}

Boolean frmSkinChooser_HandleEvent(EventPtr event)
{
    Boolean handled = false;

    handled = ResizeHandleEvent(event);
    if (handled)
        return handled;

    switch (event->eType) {
        case frmOpenEvent:
            handled = frmSkinChooser_OnOpen(event);
            break;
        case ctlSelectEvent:
            switch (event->data.ctlSelect.controlID) {
                case cmdClose:
                    handled = frmSkinChooser_cmdClose_OnSelect(event);
                    break;
                case cmdDisable:
                    handled = frmSkinChooser_cmdDisable_OnSelect(event);
                    break;
                case cmdEnable:
                    handled = frmSkinChooser_cmdEnable_OnSelect(event);
                    break;
                case cmdDelete:
                    handled = frmSkinChooser_cmdDelete_OnSelect(event);
                    break;
            }
            break;
        case frmCloseEvent:
            handled = frmSkinChooser_OnClose(event);
            break;
        default:
            break;
    }

    return handled;
}
