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

// arpruss: 04/01/04: simplified code by creating actions array
static struct {
    UInt16 id;
    SharedActionType action;
} menuActions[] = {
    {
    mnuVersionInfo, SHARED_ACTION_SHOW_ABOUT_BIBLES_FORM}, {
    mnuDeleteVer, SHARED_ACTION_DELETE_VERSION_FORM}, {
    mnuSearch, SHARED_ACTION_SHOW_FIND_FORM}, {
    mnuBack, SHARED_ACTION_GO_BACK}, {
    mnuForward, SHARED_ACTION_GO_FORWARD}, {
    mnuGoto, SHARED_ACTION_SHOW_GOTO_FORM}, {
    mnuGotoYCH, SHARED_ACTION_SHOW_BOOK_FORM}, {
    mnuBookmark, SHARED_ACTION_SHOW_BOOKMARKS_FORM}, {
    mnuAddBookmark, SHARED_ACTION_ADD_BOOKMARK}, {
    mnuPreferences, SHARED_ACTION_SHOW_PREFERENCES_FORM}, {
    mnuToggleFootnotes, SHARED_ACTION_TOGGLE_FOOTNOTES}, {
    mnuCopyVerse, SHARED_ACTION_COPY_VERSE}, {
    mnuCopyScreen, SHARED_ACTION_COPY_SCREEN}, {
    mnuNotes, SHARED_ACTION_SHOW_PERSONAL_NOTE_FORM}, {
    mnuSkinChooser, SHARED_ACTION_SHOW_SKINS_FORM}, {
    mnuSplitUnsplitWindow, SHARED_ACTION_SPLIT_UNSPLIT_WINDOW}, {
    mnuSwapSplitWindows, SHARED_ACTION_SWAP_SPLIT_WINDOWS}, {
    mnuKeyboard, SHARED_ACTION_SHOW_CONTROLS_FORM}, {
    mnuAutoscroll, SHARED_ACTION_TOGGLE_AUTOSCROLL}, {
    mnuVersionOrder, SHARED_ACTION_VERSION_ORDER},
#ifdef OPT_SPEAK
    {
    mnuSpeak, SHARED_ACTION_SPEAK_TEXT},
#endif
    {
    mnuNightMode, SHARED_ACTION_TOGGLE_NIGHTMODE},
};

#define NUM_MENU_ACTIONS ( sizeof( menuActions ) / sizeof( *menuActions ) )


static MENU_SECTION Boolean mnuAbout_OnSelect(UInt16 menuID)
{
    FrmPopupForm(frmAbout);
    return true;
}

static MENU_SECTION Boolean mnuCopy_OnSelect(UInt16 menuID)     //Josh Little, 03-28-2004: taken from Robert O'Connor's version
{
    FldCopy(getObjectPtr(fldText));
    setFieldScrollValue(fldText, sclText);
    return true;
}

static MENU_SECTION Boolean mnuCut_OnSelect(UInt16 menuID)
{
    FldCut(getObjectPtr(fldText));
    setFieldScrollValue(fldText, sclText);
    return true;
}

static MENU_SECTION Boolean mnuPaste_OnSelect(UInt16 menuID)
{
    FldPaste(getObjectPtr(fldText));
    setFieldScrollValue(fldText, sclText);
    return true;
}

static MENU_SECTION Boolean mnuUndo_OnSelect(UInt16 menuID)
{
    FldUndo(getObjectPtr(fldText));
    setFieldScrollValue(fldText, sclText);
    return true;
}

void ExportText();
static MENU_SECTION Boolean mnuExport_OnSelect(UInt16 menuID)
{
    ExportText();
    return true;
}

static MENU_SECTION Boolean mnuSelectAll_OnSelect(UInt16 menuID)
{
    FieldType *fldP = getObjectPtr(fldText);

    FldSetSelection(fldP, 0, FldGetTextLength(fldP));
    setFieldScrollValue(fldText, sclText);

    return true;
}

static MENU_SECTION Boolean mnuExportBookmarks_OnSelect(UInt16 menuID)
{
    BmkExportBookmarks();
    return true;
}

Boolean ApplicationHandleMenu(UInt16 menuID)
{
    Boolean handled = false;

    MenuEraseStatus(NULL);

    switch (menuID) {
        case mnuAbout:
            handled = mnuAbout_OnSelect(menuID);
            break;
        case mnuCopy:
            handled = mnuCopy_OnSelect(menuID); //Josh Little, 03-28-2004: taken from Robert O'Connor's version
            break;
        case mnuCut:
            handled = mnuCut_OnSelect(menuID);
            break;
        case mnuPaste:
            handled = mnuPaste_OnSelect(menuID);
            break;
        case mnuExport:
            handled = mnuExport_OnSelect(menuID);
            break;
        case mnuExportBookmarks:
            handled = mnuExportBookmarks_OnSelect(menuID);
            break;
        case mnuUndo:
            handled = mnuUndo_OnSelect(menuID);
            break;
        case mnuCopyAnnote:
            handled = mnuCopyAnnote_OnSelect(menuID);
            break;
        case mnuPasteAnnote:
            handled = mnuPasteAnnote_OnSelect(menuID);
            break;
        case mnuSelectAll:
            handled = mnuSelectAll_OnSelect(menuID);
            break;
        case mnuShowKeyboard:
            SysKeyboardDialog(kbdDefault);
            handled = true;
            break;
        default:{
                UInt16 i;

                for (i = 0; i < NUM_MENU_ACTIONS; i++) {
                    if (menuActions[i].id == menuID) {
                        handled = DoSharedAction(menuActions[i].action);
                        break;
                    }
                }
                break;
            }
    }

    return handled;
}
