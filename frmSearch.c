/* $Id: frmSearch.c,v 1.43 2009/01/12 01:56:56 rramirez Exp $ */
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
#include "DIA.h"
#include "BooleanSearch.h"

#define NUM_SELECTABLE_SEARCH_MODES 2

//static Char* searchModeList[ NUM_SELECTABLE_SEARCH_MODES ];

static char *dummy[1] = { "" };
static ListContainPtr fshBookList;
static MemHandle chapFromField;
static MemHandle verseFromField;
static MemHandle chapToField;
static MemHandle verseToField;

static UInt16 scrollNotUpdate;
static Boolean showChapterVerse;


extern ViewerType *currentViewer;

#if 0
void SEARCH_SECTION SrcOpenSearch()
{
    writeString(strCaseSensitive, searchModeList);
    writeString(strCaseInsensitive, searchModeList + 1);
}

void SEARCH_SECTION SrcCloseSearch()
{
    MemPtrFree(searchModeList[0]);
    MemPtrFree(searchModeList[1]);
}
#endif

static SEARCH_SECTION void setBook()
{
    UInt16 book;

    setListSelection(lstFromBook, fshBookList, searchFrom.book);
    book = getListSelection(lstFromBook, fshBookList);
    if (book != searchFrom.book) {
        searchFrom.book = book;
        searchFrom.chapter = 1;
        searchFrom.verse = 1;
    }

    setListSelection(lstToBook, fshBookList, searchTo.book);
    book = getListSelection(lstToBook, fshBookList);
    if (book != searchTo.book) {
        searchTo.book = book;
        searchTo.chapter = InfGetTotalChapter(searchVersion, searchTo.book);
        searchTo.verse = InfGetTotalVerse(searchVersion, searchTo.book,
            searchTo.chapter);
    }
}

static SEARCH_SECTION void setScrollField(UInt16 scrollID, UInt16 fieldID,
    MemHandle fieldHandle, UInt16 * value, UInt16 totalValue)
{
    //UInt16 min, max;

    if (scrollID != scrollNotUpdate) {
        setScroll(scrollID, value, totalValue);
    }
    setFieldValue(fieldID, fieldHandle, *value);
}

static SEARCH_SECTION void setChapVerse()
{
    UInt16 totalChap, totalVerse;

    //UInt16 min, max;
    Boolean enable = GET_FLAG_SHOW_CHAPTER_VERSE_IN_SEARCH();

    setControlUsable(sclFromVerse, enable);
    setControlUsable(sclFromChap, enable);
    setControlUsable(sclToVerse, enable);
    setControlUsable(sclToChap, enable);
    setControlUsable(fldFromVerse, enable);
    setControlUsable(fldFromChap, enable);
    setControlUsable(fldToVerse, enable);
    setControlUsable(fldToChap, enable);
    setControlUsable(lblVerse1, enable);
    setControlUsable(lblChapter1, enable);
    setControlUsable(lblVerse2, enable);
    setControlUsable(lblChapter2, enable);

    if (!enable)
        return;

    totalChap = InfGetTotalChapter(searchVersion, searchFrom.book);
    if (showChapterVerse)
        setScrollField(sclFromChap, fldFromChap, chapFromField,
            &searchFrom.chapter, totalChap);

    totalVerse =
        InfGetTotalVerse(searchVersion, searchFrom.book, searchFrom.chapter);
    if (!totalVerse)
        totalVerse = 1;
    if (showChapterVerse)
        setScrollField(sclFromVerse, fldFromVerse, verseFromField,
            &searchFrom.verse, totalVerse);

    if (searchTo.book < searchFrom.book) {
        searchTo.book = searchFrom.book;
        searchTo.chapter = InfGetTotalChapter(searchVersion, searchTo.book);
        searchTo.verse = InfGetTotalVerse(searchVersion,
            searchTo.book, searchTo.chapter);
        setBook();
    } else if (searchTo.book == searchFrom.book) {
        if (searchTo.chapter < searchFrom.chapter) {
            searchTo.chapter = searchFrom.chapter;
            searchTo.verse = searchFrom.verse;
        } else if (searchTo.chapter == searchFrom.chapter &&
            searchTo.verse < searchFrom.verse) {
            searchTo.verse = searchFrom.verse;
        }
    }

    totalChap = InfGetTotalChapter(searchVersion, searchTo.book);
    if (showChapterVerse)
        setScrollField(sclToChap, fldToChap, chapToField,
            &searchTo.chapter, totalChap);

    totalVerse =
        InfGetTotalVerse(searchVersion, searchTo.book, searchTo.chapter);
    if (!totalVerse)
        totalVerse = 1;
    if (showChapterVerse)
        setScrollField(sclToVerse, fldToVerse, verseToField,
            &searchTo.verse, totalVerse);
}

static SEARCH_SECTION void setBookList()
{
    fshBookList = InfGetComplexBookList(currentViewer->version);
    setListChoices(lstFromBook, fshBookList);
    setListChoices(lstToBook, fshBookList);
}

static SEARCH_SECTION Boolean frmSearch_sclFromChap_OnChange(EventPtr event)
{
    searchFrom.chapter = event->data.sclRepeat.newValue;
    scrollNotUpdate = sclFromChap;

    searchFrom.verse = 1;

    setChapVerse();
    return false;
}

static SEARCH_SECTION Boolean frmSearch_sclFromVerse_OnChange(EventPtr event)
{
    searchFrom.verse = event->data.sclRepeat.newValue;
    scrollNotUpdate = sclFromVerse;
    setChapVerse();
    return false;
}

static SEARCH_SECTION Boolean frmSearch_sclToChap_OnChange(EventPtr event)
{
    searchTo.chapter = event->data.sclRepeat.newValue;
    scrollNotUpdate = sclToChap;

    searchTo.verse = InfGetTotalVerse(searchVersion, searchTo.book,
        searchTo.chapter);

    setChapVerse();
    return false;
}

static SEARCH_SECTION Boolean frmSearch_sclToVerse_OnChange(EventPtr event)
{
    searchTo.verse = event->data.sclRepeat.newValue;
    scrollNotUpdate = sclToVerse;
    setChapVerse();
    return false;
}

static SEARCH_SECTION Boolean frmSearch_fldFromChap_OnEnter(EventPtr event)
{
    setFieldSelection(fldFromChap, 0, 8);
    return true;
}

static SEARCH_SECTION Boolean frmSearch_fldFromVerse_OnEnter(EventPtr event)
{
    setFieldSelection(fldFromVerse, 0, 8);
    return true;
}

static SEARCH_SECTION Boolean frmSearch_fldToChap_OnEnter(EventPtr event)
{
    setFieldSelection(fldToChap, 0, 8);
    return true;
}

static SEARCH_SECTION Boolean frmSearch_fldToVerse_OnEnter(EventPtr event)
{
    setFieldSelection(fldToVerse, 0, 8);
    return true;
}

static SEARCH_SECTION Boolean frmSearch_lstFromBook_OnSelect(EventPtr event)
{
    searchFrom.book = getListSelection(lstFromBook, fshBookList);

    searchFrom.chapter = 1;
    searchFrom.verse = 1;

    if (getListSelection(lstToBook, fshBookList) < (Int16) searchFrom.book) {
        setListSelection(lstToBook, fshBookList, searchFrom.book);
        searchTo.book = searchFrom.book;
        searchTo.chapter = InfGetTotalChapter(searchVersion, searchTo.book);
        searchTo.verse = InfGetTotalVerse(searchVersion, searchTo.book,
            searchTo.chapter);
    }

    scrollNotUpdate = NULL;
    setChapVerse();
    return true;
}

static SEARCH_SECTION Boolean frmSearch_lstToBook_OnSelect(EventPtr event)
{
    searchTo.book = getListSelection(lstToBook, fshBookList);

    searchTo.chapter = InfGetTotalChapter(searchVersion, searchTo.book);
    searchTo.verse = InfGetTotalVerse(searchVersion, searchTo.book,
        searchTo.chapter);

    if ((Int16) searchTo.book < getListSelection(lstFromBook, fshBookList)) {
        setListSelection(lstFromBook, fshBookList, searchTo.book);
        searchFrom.book = searchTo.book;
        searchFrom.chapter = 1;
        searchFrom.verse = 1;
    }

    scrollNotUpdate = NULL;
    setChapVerse();

    return true;
}

static SEARCH_SECTION Boolean frmSearch_cmdSearch_OnSelect(EventPtr event)
{
    char *fieldContent;

    fieldContent = MemHandleLock(searchTextHandle);
    searchMode = !CtlGetValue(getObjectPtr(chkSearchMode));
    searchType = LstGetSelection(getObjectPtr(lstSearchType));

    if (StrLen(fieldContent) > 0) {
        startSearch = true;
        if (searchMode)
            StrToLower(fieldContent, fieldContent);
#ifdef OPT_BOOLEAN
        if (searchType == SEARCH_BOOLEAN) {
            PNType *p;

            p = CompileString(fieldContent, !InfGetSepChar(searchVersion));

            if (p == NULL || p->programSize == 0) {
                FrmAlert(altErrorParsing);
                DestroyPN(p);
                MemHandleUnlock(searchTextHandle);
                return true;
            }
            DestroyPN(p);
        }
#endif
        FrmGotoForm(frmSearchResult);
    }

    MemHandleUnlock(searchTextHandle);

    InitSearch();

    return true;
}

static SEARCH_SECTION Boolean frmSearch_cmdClose_OnSelect(EventPtr event)
{
    FrmGotoForm(frmMain);
    return true;
}

static SEARCH_SECTION Boolean frmSearch_trgSnapshot_OnSelect(EventPtr event)
{
    Int16 ret;
    ListContainPtr snapshotList;

    snapshotList = SnpGetSnapshotList(SNAPSHOT_TYPE_SEARCH);
    setListChoices(lstSnapshot, snapshotList);
    setListSelection(lstSnapshot, snapshotList, snapshotList->numList[0]);

    ret = LstPopupList(getObjectPtr(lstSnapshot));
    if (ret > -1) {
        SnpSelectSnapshot(snapshotList->numList[ret], SNAPSHOT_TYPE_SEARCH);

        setBook();
        setChapVerse();
    }

    LstSetListChoices(getObjectPtr(lstSnapshot), dummy, 0);
    if (snapshotList)
        ListPtrFree(snapshotList);

    return true;
}

static SEARCH_SECTION Boolean frmSearch_OnPenDown(EventPtr event)
{
    setFieldSelection(fldFromChap, 0, 0);
    setFieldSelection(fldFromVerse, 0, 0);
    setFieldSelection(fldToChap, 0, 0);
    setFieldSelection(fldToVerse, 0, 0);

    releaseFieldFocus(fldFromChap);
    releaseFieldFocus(fldFromVerse);
    releaseFieldFocus(fldToChap);
    releaseFieldFocus(fldToVerse);

    if (showChapterVerse) {
        searchFrom.chapter = getFieldValue(fldFromChap, chapFromField);
        searchFrom.verse = getFieldValue(fldFromVerse, verseFromField);
        searchTo.chapter = getFieldValue(fldToChap, chapToField);
        searchTo.verse = getFieldValue(fldToVerse, verseToField);
    }

    scrollNotUpdate = NULL;
    setChapVerse();

    return false;
}

static SEARCH_SECTION Boolean frmSearch_OnClose(EventPtr event)
{
    /*
     * 20/04/2004 04:49p. GMT -5 rramirez
     *
     * The next line corrects this problem:
     *
     * From a new installation
     * - Search
     * - Close
     * - Search
     * ==> Fatal
     *
     */
    inSearch = false;
    searchMode = !CtlGetValue(getObjectPtr(chkSearchMode));
    searchType = LstGetSelection(getObjectPtr(lstSearchType));
    ListPtrFree(fshBookList);

    setFieldValue(fldSearchText, NULL, 0);
    return false;
}


static SEARCH_SECTION void SetListHeight(UInt16 list, Coord height)
{
    ListType *listP = getObjectPtr(list);
    UInt16 listIndex = getObjectIndex(list);
    RectangleType bounds;
    FontID oldFont   = FntSetFont(HanderaAdjustFont(stdFont));
    Coord  fontHeight;

    fontHeight = FntLineHeight();
    FntSetFont(oldFont);

    FrmGetObjectBounds(currentForm, listIndex, &bounds);
    bounds.extent.y = height;
    FrmSetObjectBounds(currentForm, listIndex, &bounds);

    LstSetHeight(listP, height / fontHeight);
}


static SEARCH_SECTION void SetBookListHeight(void)
{
    UInt16 ggt;
    RectangleType ggtBounds;

    if (GET_FLAG_SHOW_CHAPTER_VERSE_IN_SEARCH()) {
        ggt = ggtShortBookLists;
    } else {
        ggt = ggtLongBookLists;
    }

    FrmGetObjectBounds(currentForm, getObjectIndex(ggt), &ggtBounds);

    SetListHeight(lstFromBook, ggtBounds.extent.y);
    SetListHeight(lstToBook, ggtBounds.extent.y);
}

static SEARCH_SECTION Boolean frmSearch_OnOpen(EventPtr event)
{
    FieldPtr fieldPtr;

    currentForm = FrmGetActiveForm();
    FrmDrawForm(currentForm);

    if (!os35) {
        CtlSetLabel(getObjectPtr(btnSnapshot), "Sn");
    }

    showChapterVerse = GET_FLAG_SHOW_CHAPTER_VERSE_IN_SEARCH();

    if (showChapterVerse) {
        chapFromField = MemHandleNew(8);
        verseFromField = MemHandleNew(8);

        chapToField = MemHandleNew(8);
        verseToField = MemHandleNew(8);

        if (!chapFromField || !chapToField || !verseFromField || !verseToField)
            lowMem("chapter/verse to/from field");
    }

    searchVersion = currentViewer->version;

    SetBookListHeight();
    setBookList();
    setBook();

    setControlUsable(lstFromBook, true);
    setControlUsable(lstToBook, true);

    setChapVerse();

    fieldPtr = getObjectPtr(fldSearchText);
    FldSetTextHandle(fieldPtr, searchTextHandle);
    FldSetSelection(fieldPtr, 0, FldGetTextLength(fieldPtr));
    FldDrawField(fieldPtr);

#if 0
    LstSetListChoices(getObjectPtr(lstSearchMode), searchModeList,
        NUM_SELECTABLE_SEARCH_MODES);
    LstSetSelection(getObjectPtr(lstSearchMode), searchMode);
    setPopUp(trgSearchMode, lstSearchMode);
#endif
    CtlSetValue(getObjectPtr(chkSearchMode), !searchMode);

    LstSetSelection(getObjectPtr(lstSearchType), searchType);
    setPopUp(trgSearchType, lstSearchType);

    FrmSetFocus(currentForm, getObjectIndex(fldSearchText));
	currResult = 0;

    return true;
}

Boolean SEARCH_SECTION SearchMenu(UInt16 itemID)
{
    Boolean handled = true;
	FieldType *fld  = getObjectPtr(fldSearchText);

	switch (itemID){
		case mnuUndoSearch:
			FldUndo(fld);
            break;
		case mnuCutSearch:
    		FldCut(fld);
            break;
		case mnuCopySearch:
    		FldCopy(fld);
            break;
		case mnuPasteSearch:
    		FldPaste(fld);
            break;
		case mnuSelectAllSearch:
			FldSetSelection(fld, 0, FldGetTextLength(fld));
            break;
		default:
			handled = false;
	}
	return handled;

}


Boolean frmSearch_HandleEvent(EventPtr event)
{
    //FormPtr form;
    Boolean handled = false;

    handled = ResizeHandleEvent(event);
    if (handled)
        return handled;

    switch (event->eType) {
        case frmOpenEvent:
            handled = frmSearch_OnOpen(event);
            break;
        case winDisplayChangedEvent:
            SetBookListHeight();
            break;
        case sclRepeatEvent:
            switch (event->data.ctlSelect.controlID) {
                case sclFromChap:
                    handled = frmSearch_sclFromChap_OnChange(event);
                    break;
                case sclFromVerse:
                    handled = frmSearch_sclFromVerse_OnChange(event);
                    break;
                case sclToChap:
                    handled = frmSearch_sclToChap_OnChange(event);
                    break;
                case sclToVerse:
                    handled = frmSearch_sclToVerse_OnChange(event);
                    break;
            }
            break;
        case fldEnterEvent:
            switch (event->data.ctlSelect.controlID) {
                case fldFromChap:
                    handled = frmSearch_fldFromChap_OnEnter(event);
                    break;
                case fldFromVerse:
                    handled = frmSearch_fldFromVerse_OnEnter(event);
                    break;
                case fldToChap:
                    handled = frmSearch_fldToChap_OnEnter(event);
                    break;
                case fldToVerse:
                    handled = frmSearch_fldToVerse_OnEnter(event);
                    break;
            }
            break;
        case lstSelectEvent:
            switch (event->data.ctlSelect.controlID) {
                case lstFromBook:
                    handled = frmSearch_lstFromBook_OnSelect(event);
                    break;
                case lstToBook:
                    handled = frmSearch_lstToBook_OnSelect(event);
                    break;
            }
            break;
        case ctlSelectEvent:
            switch (event->data.ctlSelect.controlID) {
                case cmdSearch:
                    handled = frmSearch_cmdSearch_OnSelect(event);
                    break;
                case cmdClose:
                    handled = frmSearch_cmdClose_OnSelect(event);
                    break;
                case btnSnapshot:
                    handled = frmSearch_trgSnapshot_OnSelect(event);
                    break;
                case trgSnapshot:
                    handled = frmSearch_trgSnapshot_OnSelect(event);
                    break;
                case btnFormHelp:
					FrmHelp(strSearchFormHelp);
                    break;
            }
            break;
        case penDownEvent:
            handled = frmSearch_OnPenDown(event);
            break;
        case frmCloseEvent:
            handled = frmSearch_OnClose(event);
            break;

/* The following handler is a workaround for a Handera problem: crash on back button.
   The source of the crash is unclear.  If one removes the snapshot button from
   the form or makes it be non-graphical, the crash disappears.  Mysterious. */
#ifdef SUPPORT_DIA_HANDERA
        case keyDownEvent:
			if (GetDIAHardware() == DIA_HARDWARE_HANDERA) {
            	UInt16 fieldID;

            	fieldID = FrmGetObjectId(currentForm,FrmGetFocus(currentForm));

            	switch (fieldID) {
            	    case fldFromVerse:
            	    case fldToVerse:
            	    case fldFromChap:
            	    case fldToChap:
            	        break;
            	    default:
            	        fieldID = fldSearchText;
            	        break;
            	}

            	FldHandleEvent(GetObjectPtr(fieldID),event);

            	handled = true;
        		}
                break;
#endif
        case menuEvent:
			handled = SearchMenu(event->data.menu.itemID);

            break;
        default:
            break;
    }

    return handled;
}
