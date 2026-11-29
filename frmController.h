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

#ifndef _PALMBIBLEPLUS_FRMCONTROLLER_H_
#define _PALMBIBLEPLUS_FRMCONTROLLER_H_

// Public Functions

typedef enum {
    CONTROLLER_NOP = 0,
    CONTROLLER_POPUP,
    CONTROLLER_GOTO,
    CONTROLLER_RETURN
} ControllerActionType;

SECT3 void SendControllerAction(ControllerActionType action, UInt16 argument);

SECT3 Boolean frmController_HandleEvent(EventPtr event);

#endif
