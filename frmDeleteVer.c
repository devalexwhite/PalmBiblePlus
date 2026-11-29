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

#include <PalmOS.h>
#include "PalmBible.h"
#include "PalmBible_res.h"
#include "DIA.h"

static Boolean deletedVersion;
static ListContainPtr fdvVersionList;
static UInt16 totalVerstion;

static SECT2 Boolean frmDeleteVer_cmdDelete_OnSelect(EventPtr event)
{
    UInt16 selection, i;

    selection = getListSelection(lstVersion, fdvVersionList);

    alertOpen = true;
    if (totalVerstion > 1) {
        if (selection > 0) {    //Josh Little, 03-28-2004: taken from Robert O'Connor's version
            if (FrmAlert(altDelete) == 0) {     //Josh Little, 03-28-2004: taken from Robert O'Connor's version
                DmxDeleteVersion(selection);
                deletedVersion = true;

                i = getListIndex(fdvVersionList, selection);
                fdvVersionList->numList[i] = 0;
                StrCopy(fdvVersionList->nameList[i], "-");

                setListChoices(lstVersion, fdvVersionList);

                totalVerstion--;
            }
        } else {                //Josh Little, 03-28-2004: taken from Robert O'Connor's version
            FrmAlert(altNoItemSelected);        //Josh Little, 03-28-2004: taken from Robert O'Connor's version
        }                       //Josh Little, 03-28-2004: taken from Robert O'Connor's version
    } else {
        FrmAlert(altLastVersion);
    }

    alertOpen = false;
    return true;
}

static SECT2 Boolean frmDeleteVer_cmdClose_OnSelect(EventPtr event)
{
    ListPtrFree(fdvVersionList);

    if (deletedVersion) {
//        CfgSetDefaultVersion();
        NeedRestart();
    } else {
        FrmReturnToForm(frmMain);
    }

    return true;
}

static SECT2 Boolean frmDeleteVer_OnClose(EventPtr event)
{
    return false;
}

static SECT2 Boolean frmDeleteVer_OnOpen(EventPtr event)
{
    currentForm = FrmGetActiveForm();
    FrmDrawForm(currentForm);

    deletedVersion = false;

    fdvVersionList = InfGetVersionList();
    totalVerstion = fdvVersionList->totalValue;

    setListChoices(lstVersion, fdvVersionList);
    setListSelection(lstVersion, fdvVersionList, -1);

    return true;
}

Boolean frmDeleteVer_HandleEvent(EventPtr event)
{
    Boolean handled = false;

    handled = ResizeHandleEvent(event);
    if (handled)
        return handled;

    switch (event->eType) {
        case frmOpenEvent:
            handled = frmDeleteVer_OnOpen(event);
            break;
        case ctlSelectEvent:
            switch (event->data.ctlSelect.controlID) {
                case cmdClose:
                    handled = frmDeleteVer_cmdClose_OnSelect(event);
                    break;
                case cmdDelete:
                    handled = frmDeleteVer_cmdDelete_OnSelect(event);
                    break;
            }
            break;
        case frmCloseEvent:
            handled = frmDeleteVer_OnClose(event);
            break;
        default:
            break;
    }

    return handled;
}
