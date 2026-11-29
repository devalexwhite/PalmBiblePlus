/*
 *   $Id: prefsbookmarkscolors.c,v 1.4 2008/12/27 01:22:58 rramirez Exp $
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

#include <PalmOS.h>
#include "PalmBible.h"
#include "PalmBible_res.h"
#include "prefsbookmarkscolors.h"

/***********************************************************************
 *
 *      Private variables
 *
 ***********************************************************************/
static Boolean showFirst = false;
static ColorBoxType bookmarksColorsBox[dmRecNumCategories];
static ColorBoxPtr updateColorBox;
DmOpenRef getBookmarkDB();

// Split CbxInitColorBox from CbxDrawColorBox, since switching sections doesn't require redraw.
static FRMPREF_SECTION void RedrawColorBoxes(void)
{
    UInt16 i;
    DmOpenRef db;
    Char categoryName[dmCategoryLength];

    db = getBookmarkDB();

    // This stuff has to be done somewhere when things are drawn initially
    for (i = 0; i < dmRecNumCategories; i++) {
        CategoryGetName(db, i, categoryName);
        if (StrLen(categoryName) > 0) {
            CbxDrawColorBox(&bookmarksColorsBox[i]);
            WinDrawChars(categoryName, StrLen(categoryName),
                bookmarksColorsBox[i].bound.topLeft.x +
                bookmarksColorsBox[i].bound.extent.x + 3,
                bookmarksColorsBox[i].bound.topLeft.y);
        }
    }
}

// Split CbxInitColorBox from CbxDrawColorBox, since switching sections doesn't require redraw.
static FRMPREF_SECTION void EraseColorBoxes(void)
{
    UInt16 i;

    // This stuff has to be done somewhere when things are drawn initially
    for (i = 0; i < dmRecNumCategories; i++) {
        CbxEraseColorBox(&bookmarksColorsBox[i]);
    }
}

// I guess this sets color boxes of a the popped up dialog.
static FRMPREF_SECTION Boolean OnUpdate(EventPtr event) {
    switch (event->data.frmUpdate.updateCode) {
        case colorboxUpdateCode:
			NightMode(UPDATE_NIGHT_MODE);
            CbxSetColorBox(updateColorBox, returnColorIndex);
            // The PickColor can fire an event of this type.

        case viewUpdateCode:
            FrmDrawForm(currentForm);
            RedrawColorBoxes();
            return true;
        default:
            return false;
    }
}

static FRMPREF_SECTION void PickColor(void)
{
    returnColorIndex = updateColorBox->color;
    UIPickColor(&returnColorIndex, NULL, UIPickColorStartRGB, NULL, NULL);
	NightModeForceUpdate();
    FrmUpdateForm(frmPref, colorboxUpdateCode);
}


static FRMPREF_SECTION Boolean OnPenUp(EventPtr event) {
    UInt16 i;

    for (i = 0; i < dmRecNumCategories; i++) {
        if (CbxReleaseColorBox(&bookmarksColorsBox[i], event)) {
            updateColorBox = &bookmarksColorsBox[i];
            PickColor();
            break;
        }
    }

    return i < dmRecNumCategories;
}

static FRMPREF_SECTION Boolean OnPenDown(EventPtr event) {
    UInt16 objIndex;
    UInt16 i;

    objIndex = FrmGetControlGroupSelection(currentForm, 3);

    CbxReset();

    for (i = 0; i < dmRecNumCategories; i++) {
        CbxHitColorBox(&bookmarksColorsBox[i], event);
    }

    if (CbxIsSet()) {
        return true;
    } else {
        return false;
    }
}

/* Handle the Hardcopy preferences */
Boolean PrefsBookmarksColorsPreferenceEvent(ActionType action) {
    Boolean handled;
    UInt16 i;

    handled = false;

    switch (action) {
        case AVAILABLE:
            /*
             * Always available
             */
            handled = true;
            break;

        case SHOWFIRST:
            handled = showFirst;
            showFirst = false;
            break;

        case LOAD:
            currentForm = FrmGetActiveForm();

            // The inits of color boxes
            for (i = 0; i <= (ggtColor0f - ggtColor00); i++) {
                CbxInitColorBox(&bookmarksColorsBox[i], ggtColor00 + i,
                    bookmarksColorsIndex[i]);
            }

            handled = true;
            break;

        case DISPLAY:
            // Redraw the color boxes everytime the Color section is reselected.
            RedrawColorBoxes();
            handled = true;
            break;

            // The PrefsBookmarksColors has a CLEAR event as there is cruft remaining from drawing
            // rectangles around the color boxes. Those rectangles need to be manually
            // erased, as they won't hide when the rest of the color gadget is hidden.
        case CLEAR:
            // Using handled=false, not true, so that will fall through to parent
            // event handler and do the rest of the usual clear stuff, like hiding the
            // normal controls.
            EraseColorBoxes();
            frmPref_EraseBox();
            handled = false;
            break;

        case SAVE:
            currentForm = FrmGetActiveForm();
            // Colors

            for (i = 0; i <= (ggtColor0f - ggtColor00); i++) {
                bookmarksColorsIndex[i] = bookmarksColorsBox[i].color;
            }
            handled = true;
            break;

        default:
            handled = false;
            break;
    }
    return handled;
}

/* Nominate the Hardcopy section to be shown first when the prefsform loads */
void PrefsBookmarksColorsShowFirst(void)
{
    showFirst = false;
}

/* Event handler for the Hardcopy preference */
Boolean PrefsBookmarksColorsPalmEvent(EventType * event /* pointer to an EventType structure */
    ) {
    Boolean handled;

    handled = false;

    switch (event->eType) {
        case penUpEvent:
            handled = OnPenUp(event);
            break;
        case penDownEvent:
            handled = OnPenDown(event);
            break;
        case frmUpdateEvent:
            handled = OnUpdate(event);
            break;
        default:
            handled = false;
    }

    return handled;
}
