/* $Id: frmAbout.c,v 1.17 2007/01/26 16:21:29 arpruss Exp $ */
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
#include "PalmChars.h"
#include "DIA.h"

#define vchrJogUp				(0x1700)
#define vchrJogDown				(0x1701)
#define vchrThumbWheelBack		         0x0131
#define vchrFunction                             vchrThumbWheelBack

Boolean frmVersionInfo_About_OnKeyDown(EventPtr event, UInt16 fldID, UInt16 sclID);

static SECT2 Boolean frmAbout_sclGPL_OnChange(EventPtr event)
{
    Int16 scrollValue;

    scrollValue = event->data.sclRepeat.newValue - event->data.sclRepeat.value;

    if (scrollValue < 0) {
        scrollField(fldGPL, -scrollValue, winUp);
    } else {
        scrollField(fldGPL, scrollValue, winDown);
    }

    return false;
}

static SECT1 Boolean frmAbout_cmdClose_OnSelect(EventPtr event)
{
    setField(fldGPL, NULL);
    FrmReturnToForm(frmMain);
    return true;
}

static SECT1 Boolean frmAbout_OnClose(EventPtr event)
{
    setField(fldGPL, NULL);
    return false;
}

static SECT1 Boolean frmAbout_OnOpen(EventPtr event)
{
    MemHandle h;

    currentForm = FrmGetActiveForm();
    FrmDrawForm(currentForm);

    h = DmGetResource( 'tSTR', strGPL );

    if ( h != NULL ) {
        setField(fldGPL, h);
        setFieldScrollValue(fldGPL, sclGPL);
        DmReleaseResource(h);
        setControlUsable(sclGPL, true);
		FrmSetFocus(currentForm, getObjectIndex(fldGPL));
    }

    return true;
}

/*
 * Replace with frmVersionInfo_About_OnKeyDown
 * I don't like to make the same changes in two places
 *
static Boolean frmAbout_OnKeyDown(EventPtr event)
{
    if (NavDirectionPressed(event, Up) || event->data.keyDown.chr == vchrJogUp) {
        scrollField(fldGPL, 10, winUp);
        setFieldScrollValue(fldGPL, sclGPL);
    }

    if (NavDirectionPressed(event, Down)
        || event->data.keyDown.chr == vchrJogDown) {
        scrollField(fldGPL, 10, winDown);
        setFieldScrollValue(fldGPL, sclGPL);
    }

    return false;
}
 */


Boolean frmAbout_HandleEvent(EventPtr event)
{
    //FormPtr form;
    Boolean handled = false;


    handled = ResizeHandleEvent(event);
    if (handled)
        return handled;

    switch (event->eType) {
        case frmOpenEvent:
            handled = frmAbout_OnOpen(event);
            break;
        case keyDownEvent:
			if (FrmGetFocus(currentForm) != noFocus &&
			    FrmGetObjectId(currentForm, FrmGetFocus(currentForm)) == fldGPL){
					handled = frmVersionInfo_About_OnKeyDown(event, fldGPL, sclGPL);
			}
            break;
        case sclRepeatEvent:
            switch (event->data.ctlSelect.controlID) {
                case sclGPL:
                    handled = frmAbout_sclGPL_OnChange(event);
                    break;
            }
            break;
        case ctlSelectEvent:
            switch (event->data.ctlSelect.controlID) {
                case cmdOK:
                case cmdClose:
                    handled = frmAbout_cmdClose_OnSelect(event);
                    break;
            }
            break;
        case frmCloseEvent:
            handled = frmAbout_OnClose(event);
            break;
        default:
            break;
    }

    return handled;
}
