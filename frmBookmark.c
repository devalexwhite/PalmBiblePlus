/* $Id: frmBookmark.c,v 1.36 2008/12/02 01:24:59 rramirez Exp $ */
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
#define vchrJogPush				(0x1705)

static BookmarkType fbmBookmark;
static UInt16 fbmTapCount;
static ListContainPtr fbmBookmarkList;
UInt16 currentBookmarkCategory = dmAllCategories;
static Char *formTitle;

DmOpenRef getBookmarkDB();

Int16 LookUpBookMark(UInt16 book, UInt16 chapter, UInt16 verse)
{
	UInt16 i;
	Int16 found = -1;

	for ( i=0; i < fbmBookmarkList->totalValue; i++)
	{
        fbmBookmark = BmkGetBookmark(fbmBookmarkList->numList[i]);

		if ( book == fbmBookmark.book && chapter == fbmBookmark.chapter &&
			 verse == fbmBookmark.verse )
		{
			found = i;
			break;
		}
	}
	return found;
}

static FRMBOOKMARK_SECTION void LookUpCurrentBookMark()
{
	Int16 index;

	index = LookUpBookMark(upperViewer.book, upperViewer.chapter,
	                           upperViewer.verse);

	if (index != -1)
	{
		setListSelection(lstBookmark, NULL, index);
	}
}

static FRMBOOKMARK_SECTION void setTrigger()
{
    static Char categoryName[dmCategoryLength];
    ControlType *ctl;

    CategoryGetName(getBookmarkDB(), currentBookmarkCategory, categoryName);
    ctl =
        FrmGetObjectPtr(currentForm, FrmGetObjectIndex(currentForm,
            trgSelector));
    CategorySetTriggerLabel(ctl, categoryName);
}


static FRMBOOKMARK_SECTION void closeForm()
{
    ListPtrFree(fbmBookmarkList);
    MemPtrFree(formTitle);
}


static FRMBOOKMARK_SECTION void setFbmBookmarkList()
{
    // Clears any old selection of bookmark.
    setListSelection(lstBookmark, NULL, -1);

    // Clears the list of bookmarks if isn't null
    if (fbmBookmarkList != NULL) {
        ListPtrFree(fbmBookmarkList);
    }
    // Fill the list control with the bookmarks
    fbmBookmarkList = BmkGetBookmarkList();
    setListChoices(lstBookmark, fbmBookmarkList);
}


static FRMBOOKMARK_SECTION void gotoBookmark()
{
    UInt16 selection;
    char *selectionText;

    selectionText = getListSelectionText(lstBookmark, NULL);

    if (StrNCompare(selectionText, "--------", 8) != 0) {
        selection = getListSelection(lstBookmark, NULL);
        HtyPushHistory();
        fbmBookmark = BmkGetBookmark(fbmBookmarkList->numList[selection]);

        upperViewer.book = fbmBookmark.book;
        upperViewer.chapter = fbmBookmark.chapter;
        upperViewer.verse = fbmBookmark.verse;
        upperViewer.offset = 0;

        // FrmUpdateForm(frmMain, viewUpdateCode);
        UpdateMain();
        closeForm();
        FrmReturnToForm(frmMain);
    }
}


static FRMBOOKMARK_SECTION Boolean frmBookmark_lstBookmark_OnSelect(EventPtr
    event)
{
    if (fbmTapCount > 1) {
        gotoBookmark();
    }
    return true;
}


static FRMBOOKMARK_SECTION Boolean frmBookmark_cmdNew_OnSelect(EventPtr event)
{
    isNewBookmark = true;
    lastForm = frmBookmark;
    FrmPopupForm(frmAddBookmark);
    return true;
}


static FRMBOOKMARK_SECTION Boolean frmBookmark_cmdDetails_OnSelect(EventPtr
    event)
{
    UInt16 selection;

    selection = getListSelection(lstBookmark, NULL);
    if (selection != -1) {
        isNewBookmark = false;
        // Note that the unless the current category displayed is 'All', then
        // the index of the bookmark in the db isn't the index of the list
        // currently displayed the bookmark list. Instead, it is the numList[selection].
        editingBookmarkIndex = fbmBookmarkList->numList[selection];
        lastForm = frmBookmark;
        FrmPopupForm(frmAddBookmark);
    } else {
        FrmAlert(altNoItemSelected);
    }

    return true;
}


static FRMBOOKMARK_SECTION Boolean frmBookmark_cmdGo_OnSelect(EventPtr event)
{
    UInt16 selection;

    selection = getListSelection(lstBookmark, NULL);
    if (selection != -1) {
        gotoBookmark();
    } else {
        FrmAlert(altNoItemSelected);
    }

    return true;
}


static FRMBOOKMARK_SECTION Boolean frmBookmark_trgSelector_OnSelect(EventPtr
    event)
{
    UInt16 selection;
    Boolean edited;
    static Char categoryName[dmCategoryLength];

    selection = getListSelection(lstBookmark, NULL);

    CategoryGetName(getBookmarkDB(), currentBookmarkCategory, categoryName);

    edited = CategorySelect(getBookmarkDB(), currentForm,
        trgSelector, lstSelector, true,
        &currentBookmarkCategory, categoryName,
        1, categoryDefaultEditCategoryString);

    setFbmBookmarkList();
    setTrigger();

    return true;
}


static FRMBOOKMARK_SECTION Boolean frmBookmark_cmdClose_OnSelect(EventPtr event)
{
    // FrmUpdateForm(frmMain, viewUpdateCode);
    closeForm();
    FrmReturnToForm(frmMain);

    return true;
}


static FRMBOOKMARK_SECTION Boolean
frmBookmark_btnBookmarkFormHelp_OnSelect(EventPtr event)
{
    FrmHelp(strBookmarkFormHelp);
    return true;
}


static FRMBOOKMARK_SECTION Boolean frmBookmark_OnPenDown(EventPtr event)
{
    fbmTapCount = event->tapCount;
    return false;
}


static FRMBOOKMARK_SECTION Boolean frmBookmark_OnClose(EventPtr event)
{
    closeForm();
    return false;
}

static FRMBOOKMARK_SECTION Boolean frmBookmark_OnOpen(EventPtr event)
{
    currentForm = FrmGetActiveForm();

    setTrigger();

    // Move title rightward to make room for help icon.
    formTitle = MemPtrNew(MAX_TITLE_LENGTH);
    StrPrintF(formTitle, "      %s", FrmGetTitle(currentForm));
    FrmSetTitleNightMode(currentForm, formTitle, true);

    fbmTapCount = 0;
    fbmBookmarkList = NULL;
    setFbmBookmarkList();
	LookUpCurrentBookMark();

    // So the AddBookmark form knows where to return to.
    lastForm = frmBookmark;
    return true;
}

static FRMBOOKMARK_SECTION Boolean frmBookmark_OnKeyDown(EventPtr event)
{
    ListType* list   = getObjectPtr(lstBookmark);
    UInt16 selection = getListSelection(lstBookmark, NULL);
    Boolean ret = false;

    if (selection != -1) {
        UInt16 record = fbmBookmarkList->numList[selection];

        if (event->data.keyDown.chr == pageUpChr ||
            event->data.keyDown.chr == upArrowChr ||
            event->data.keyDown.chr == vchrJogUp) {
            if (selection > 0)
                setListSelection(lstBookmark, NULL, selection - 1);
            return true;
        } else if (event->data.keyDown.chr == pageDownChr ||
            event->data.keyDown.chr == downArrowChr ||
            event->data.keyDown.chr == vchrJogDown) {
            if (fbmBookmarkList->totalValue > selection + 1)
                setListSelection(lstBookmark, NULL, selection + 1);
            return true;
        } else if (event->data.keyDown.chr == '\n' ||
            event->data.keyDown.chr == rightArrowChr ||
            event->data.keyDown.chr == vchrJogPush ||
            NavSelectPressed(event) || NavDirectionPressed(event, Right)) {
            gotoBookmark();
            return true;
        } else if (event->data.keyDown.chr == leftArrowChr ||
            NavDirectionPressed(event, Left)) {
            setListSelection(lstBookmark, NULL, -1);
            return true;
        }

        setListSelection(lstBookmark, NULL, -1);
        ListPtrFree(fbmBookmarkList);
        fbmBookmarkList = NULL;
        ret = BmkHandleKey(record, event);
        setFbmBookmarkList();
        setListSelection(lstBookmark, NULL, selection);
    } else if (event->data.keyDown.chr == pageUpChr ||
        event->data.keyDown.chr == upArrowChr) {
        LstScrollList(list, winUp,
            LstGetVisibleItems(list));
        return true;
    } else if (event->data.keyDown.chr == pageDownChr ||
        event->data.keyDown.chr == downArrowChr) {
        LstScrollList(list, winDown,
            LstGetVisibleItems(list));
        return true;
    } else if ((event->data.keyDown.chr == '\n' ||
        event->data.keyDown.chr == rightArrowChr ||
        NavSelectPressed(event) ||
        NavDirectionPressed(event, Right) ||
        NavSelectPressed(event) || event->data.keyDown.chr == vchrJogPush)&&
            0 < LstGetNumberOfItems(list)) {

        if (romVersion < sysMakeROMVersion(4, 0, 0, sysROMStageRelease, 0)) {
            setListSelection(lstBookmark, NULL, 0);
        } else {
            setListSelection(lstBookmark, NULL,
                LstGetTopItem(list));
        }

        return true;
    } else if (event->data.keyDown.chr == leftArrowChr ||
        NavDirectionPressed(event, Left) ||
		event->data.keyDown.chr == backspaceChr) {
        // FrmUpdateForm(frmMain, viewUpdateCode);
        closeForm();
        FrmReturnToForm(frmMain);

        return true;
    }

    return ret;
}


Boolean mnuPasteAnnote_OnSelect(UInt16 menuID)
{
    UInt16 selection = getListSelection(lstBookmark, NULL);
    Boolean ret = false;

    if (selection != -1) {
        UInt16 record = fbmBookmarkList->numList[selection];

        setListSelection(lstBookmark, NULL, -1);
        ListPtrFree(fbmBookmarkList);
        fbmBookmarkList = NULL;
        ret = BmkHandlePaste(record);
        setFbmBookmarkList();
        setListSelection(lstBookmark, NULL, selection);
    }

    return ret;
}


Boolean mnuCopyAnnote_OnSelect(UInt16 menuID)
{
    UInt16 selection = getListSelection(lstBookmark, NULL);
    Boolean ret = false;

    if (selection != -1) {
        UInt16 record = fbmBookmarkList->numList[selection];

        ret = BmkHandleCopy(record);
    }

    return ret;
}


Boolean frmBookmark_OnUpdate(EventPtr event)
{

/*
	if (event->data.frmUpdate.updateCode == viewUpdateCode){
		currentForm = FrmGetActiveForm();
		FrmDrawForm(currentForm);
		setFbmBookmarkList();
		setTrigger();

		return true;
	}
    return false;
*/
    Boolean handled = false;

    //SysFatalAlert("Debug: Entering frmBookmark_OnUpdate");

    switch (event->data.frmUpdate.updateCode) {
        case viewUpdateCode:
            currentForm = FrmGetActiveForm();
            FrmDrawForm(currentForm);
            setFbmBookmarkList();
            setTrigger();
            handled = true;
            break;
        case bookmarkListAndCategoryUpdateCode:
            //FrmSetActiveForm(FrmGetFormPtr(frmBookmark));
            currentForm = FrmGetActiveForm();
            setFbmBookmarkList();
            //SysFatalAlert("Debug: Setting Trigger");
            setTrigger();
            //SysFatalAlert("Debug: Set Trigger");
            //handled = true;
            handled = false;
            break;
        default:
            handled = false;
            break;
    }

    return handled;
}


Boolean frmBookmark_HandleEvent(EventPtr event)
{
    //FormPtr form;
    Boolean handled = false;


    handled = ResizeHandleEvent(event);
    if (handled)
        return handled;

    switch (event->eType) {
        case frmOpenEvent:
            handled = frmBookmark_OnOpen(event);
            break;

        case penDownEvent:
            handled = frmBookmark_OnPenDown(event);
            break;
        case frmUpdateEvent:
            currentForm = FrmGetActiveForm();
            handled = frmBookmark_OnUpdate(event);
            break;
        case lstSelectEvent:
            switch (event->data.ctlSelect.controlID) {
                case lstBookmark:
                    handled = frmBookmark_lstBookmark_OnSelect(event);
                    break;
            }
            break;
        case ctlSelectEvent:
            switch (event->data.ctlSelect.controlID) {
                case cmdNew:
                    handled = frmBookmark_cmdNew_OnSelect(event);
                    break;
                case cmdDetails:
                    handled = frmBookmark_cmdDetails_OnSelect(event);
                    break;
                case cmdGo:
                    handled = frmBookmark_cmdGo_OnSelect(event);
                    break;
                case cmdClose:
                    handled = frmBookmark_cmdClose_OnSelect(event);
                    break;
                case trgSelector:
                    handled = frmBookmark_trgSelector_OnSelect(event);
                    break;
                case btnBookmarkFormHelp:
                    handled = frmBookmark_btnBookmarkFormHelp_OnSelect(event);
                    break;
            }
            break;
        case frmCloseEvent:
            handled = frmBookmark_OnClose(event);
            break;
        case keyDownEvent:
            handled = frmBookmark_OnKeyDown(event);
            break;
        default:
            break;
    }

    return handled;
}
