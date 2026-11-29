/* $Id: frmController.c,v 1.3 2005/08/16 12:35:39 arpruss Exp $ */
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
#include "Palmbible_Res.h"
#include "resize.h"

static ControllerActionType action = CONTROLLER_NOP;
static UInt16 argument;

void SendControllerAction(ControllerActionType newAction, UInt16 newArgument)
{
    action = newAction;
    argument = newArgument;
}

static void Act(void)
{
    switch (action) {
        case CONTROLLER_POPUP:
            FrmPopupForm(argument);
            break;
        case CONTROLLER_GOTO:
            FrmGotoForm(argument);
            break;
        case CONTROLLER_RETURN:
            FrmReturnToForm(0);
        case CONTROLLER_NOP:
            break;
    }
    action = CONTROLLER_NOP;
}

Boolean frmController_HandleEvent(EventPtr event)
{
    Boolean handled = false;


    handled = ResizeHandleEvent(event);
    if (handled)
        return handled;

    switch (event->eType) {
        case winEnterEvent:
            Act();
            break;
        case frmOpenEvent:
            FrmDrawForm(FrmGetActiveForm());
            handled = true;
            break;
        case frmCloseEvent:
            handled = false;
            break;
        case frmUpdateForm:
            if (event->data.frmUpdate.updateCode == controllerActCode) {
                Act();
                handled = true;
            }
            break;
        default:
            break;
    }

    return handled;
}
