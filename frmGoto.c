/*
 * $Id: frmGoto.c,v 1.83 2008/12/27 01:22:58 rramirez Exp $
 */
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
#include <TblGlue.h>
#include "PalmBible.h"
#include "PalmBible_res.h"
#include "PalmChars.h"
#include "DIA.h"
#include "sonyjog.h"

extern UInt32 screenDepth;

typedef struct {
    TableItemStyleType itemType;
    FontID fontID;
    Int16 intValue;
    Char *ptr;
} MyPalmTableItemType;

typedef struct {
    UInt16 id;
    RectangleType bounds;
    UInt16 attr;
    Int16 numColumns;
    Int16 numRows;
    Int16 currentRow;
    Int16 currentColumn;
    Int16 topRow;
    TableColumnAttrType *columnAttrs;
    TableRowAttrType *rowAttrs;
    MyPalmTableItemType *items;
//    FieldType currentField;
} MyPalmTableType;



//#define DEBUG_YCH_GOTO
#define HIGHLIGHT_NT

static Boolean localDualView;
static Boolean gotoIndirect = false;

static UInt16 localVersion;
static UInt16 localBook;
static UInt16 localChapter;
static UInt16 localVerse;

static UInt16 localVersion2;

static ListContainPtr versionList = NULL;
static ListContainPtr bookList = NULL;

static MemHandle chapterField = NULL;
static MemHandle verseField = NULL;

static SECT3 void setChapterField()
{
    setFieldValue(fldChapter, chapterField, localChapter);
}

static SECT3 void setChapterScroll()
{
    UInt16 totalChapter;

    totalChapter = InfGetTotalChapter(localVersion, localBook);
    setScroll(sclChapter, &localChapter, totalChapter);
}

static SECT3 void setVerseField()
{
    setFieldValue(fldVerse, verseField, localVerse);
}

static SECT3 void setVerseScroll()
{
    UInt16 totalVerse;

    totalVerse = InfGetTotalVerse(localVersion, localBook, localChapter);
    if (!totalVerse)
        totalVerse = 1;

    setScroll(sclVerse, &localVerse, totalVerse);
}

static SECT3 void setChapter()
{
    setChapterScroll();
    setChapterField();
}

static SECT3 void setVerse()
{
    setVerseScroll();
    setVerseField();
}

static SECT3 void setBookList()
{
    if (bookList) {
        ListPtrFree(bookList);
    }

    bookList = InfGetComplexBookList(localVersion);
    setListChoices(lstBook, bookList);
    setListSelection(lstBook, bookList, localBook);
}

static SECT3 void setVersionList()
{
    ListPtr listPtr;

    versionList = InfGetVersionList();

    listPtr = getObjectPtr(lstMainVer);
    LstSetHeight(listPtr, versionList->totalValue);

    listPtr = getObjectPtr(lstSubVer);
    LstSetHeight(listPtr, versionList->totalValue);

    setListChoices(lstMainVer, versionList);
    setListSelection(lstMainVer, versionList, localVersion);

    setPopUp(popMainVer, lstMainVer);

    setListChoices(lstSubVer, versionList);
    setListSelection(lstSubVer, versionList, localVersion2);

    setPopUp(popSubVer, lstSubVer);
}

static SECT3 void setDualView()
{
    localDualView = getControlValue(chkDualVer);

    if (localDualView) {
        setControlUsable(popSubVer, true);
    } else {
        setControlUsable(popSubVer, false);
    }
}

static SECT3 void closeForm()
{
    if (bookList) {
        ListPtrFree(bookList);
        bookList = NULL;
    }

    if (versionList) {
        ListPtrFree(versionList);
        versionList = NULL;
    }
}

static SECT3 Boolean frmGoto_sclChapter_OnChange(EventPtr event)
{
    localChapter = event->data.sclRepeat.newValue;
    setChapterField();
    localVerse = 1;

    setVerse();
    return false;
}

static SECT3 Boolean frmGoto_sclVerse_OnChange(EventPtr event)
{
    localVerse = event->data.sclRepeat.newValue;
    setVerseField();
    return false;
}

static SECT3 Boolean frmGoto_fldChapter_OnEnter(EventPtr event)
{
    setFieldSelection(fldChapter, 0, 6);
    return true;
}

static SECT3 Boolean frmGoto_fldVerse_OnEnter(EventPtr event)
{
    setFieldSelection(fldVerse, 0, 6);
    return true;
}

static SECT3 Boolean frmGoto_lstBook_OnSelect(EventPtr event)
{
    localBook = getListSelection(lstBook, bookList);

    CfgGetChapterVerse(localBook, &localChapter, &localVerse);

    //localChapter = 1;
    //localVerse = 1;

    setChapter();
    setVerse();

    return false;
}

static Boolean frmGoto_popMainVer_OnSelect(EventPtr event)
{
    UInt16 selectedVersion;

    selectedVersion = getListSelection(lstMainVer, versionList);

    if (selectedVersion != localVersion) {
        localVersion = selectedVersion;
        setBookList();
    }
    localBook = getListSelection(lstBook, bookList);
    setPopUp(popMainVer, lstMainVer);

    setChapter();
    setVerse();

    return true;
}

static SECT3 Boolean frmGoto_popSubVer_OnSelect(EventPtr event)
{
    localVersion2 = getListSelection(lstSubVer, versionList);
    setPopUp(popSubVer, lstSubVer);

    return true;
}

static SECT3 Boolean frmGoto_chkDualVer_OnSelect(EventPtr event)
{
    setDualView();
    return true;
}

static Boolean frmGoto_cmdOK_OnSelect(EventPtr event)
{
    Boolean changed = false;
    UInt16 localOffset = upperViewer.offset;

    if (gotoIndirect) {
        changed = true;
        gotoIndirect = false;
    }

    localDualView = getControlValue(chkDualVer);

    if (dualView != localDualView) {
        changed = true;
    }

    if (upperViewer.version != localVersion) {
        localOffset = 0;
        changed = true;
    }

    if (localDualView && lowerViewer.version != localVersion2) {
        changed = true;
    }

    if (upperViewer.book != localBook) {
        localOffset = 0;
        changed = true;
    }

    if (localChapter > 0 && upperViewer.chapter != localChapter) {
        localOffset = 0;
        changed = true;
    }

    if (localVerse > 0 && upperViewer.verse != localVerse) {
        localOffset = 0;
        changed = true;
    }

    if (changed) {
        DmxUncacheVersion(upperViewer.version);
        if (dualView) {
            DmxUncacheVersion(lowerViewer.version);
        }

        HtyPushHistory();

        dualView = localDualView;
        upperViewer.version = localVersion;
        lowerViewer.version = localVersion2;
        upperViewer.book = localBook;
        upperViewer.chapter = localChapter;
        upperViewer.verse = localVerse;
        upperViewer.offset = localOffset;
        UpdateMain();
    }

    FrmGotoForm(frmMain);

    return true;
}

static SECT3 Boolean frmGoto_cmdCancel_OnSelect(EventPtr event)
{
    FrmGotoForm(frmMain);
    return true;
}

static SECT3 Boolean frmGoto_OnPenDown(EventPtr event)
{
    setFieldSelection(fldChapter, 0, 0);
    setFieldSelection(fldVerse, 0, 0);

    releaseFieldFocus(fldChapter);
    releaseFieldFocus(fldVerse);

    localChapter = getFieldValue(fldChapter, chapterField);
    localVerse = getFieldValue(fldVerse, verseField);

    setChapter();
    setVerse();

    return false;
}

static SECT3 Boolean frmGoto_OnClose(EventPtr event)
{
    closeForm();
    return false;
}

static SECT3 Boolean frmGoto_OnOpen(EventPtr event)
{
    currentForm = FrmGetActiveForm();
    FrmDrawForm(currentForm);

    chapterField = MemHandleNew(8);
    verseField = MemHandleNew(8);
    if (!chapterField || !verseField)
        lowMem("chapter/verse field");

    localDualView = dualView;

    localVersion = upperViewer.version;
    localVersion2 = lowerViewer.version;

    localBook = upperViewer.book;
    localChapter = upperViewer.chapter;
    localVerse = upperViewer.verse;

    setControlValue(chkDualVer, localDualView);

    setChapter();
    setVerse();

    setVersionList();
    setBookList();
    setDualView();

    setControlUsable(lstBook, true);
    setControlUsable(sclChapter, true);
    setControlUsable(sclVerse, true);

    CfgSetChapterVerse(localBook, localChapter, localVerse);

    if (gotoIndirect)
        FrmHideObject(currentForm, getObjectIndex(cmdCancel));

    return true;
}

Boolean frmGoto_HandleEvent(EventPtr event)
{
    Boolean handled = false;


    handled = ResizeHandleEvent(event);
    if (handled)
        return handled;

    switch (event->eType) {
        case sclRepeatEvent:
            switch (event->data.ctlSelect.controlID) {
                case sclChapter:
                    handled = frmGoto_sclChapter_OnChange(event);
                    break;
                case sclVerse:
                    handled = frmGoto_sclVerse_OnChange(event);
                    break;
            }
            break;
        case fldEnterEvent:
            switch (event->data.ctlSelect.controlID) {
                case fldChapter:
                    handled = frmGoto_fldChapter_OnEnter(event);
                    break;
                case fldVerse:
                    handled = frmGoto_fldVerse_OnEnter(event);
                    break;
            }
            break;
        case popSelectEvent:
            switch (event->data.ctlSelect.controlID) {
                case popMainVer:
                    handled = frmGoto_popMainVer_OnSelect(event);
                    break;
                case popSubVer:
                    handled = frmGoto_popSubVer_OnSelect(event);
                    break;
            }
            break;
        case lstSelectEvent:
            switch (event->data.ctlSelect.controlID) {
                case lstBook:
                    handled = frmGoto_lstBook_OnSelect(event);
                    break;
            }
            break;
        case ctlSelectEvent:
            switch (event->data.ctlSelect.controlID) {
                case chkDualVer:
                    handled = frmGoto_chkDualVer_OnSelect(event);
                    break;
                case cmdOK:
                    handled = frmGoto_cmdOK_OnSelect(event);
                    break;
                case cmdCancel:
                    handled = frmGoto_cmdCancel_OnSelect(event);
                    break;
            }
            break;
        case penDownEvent:
            handled = frmGoto_OnPenDown(event);
            break;
        case frmCloseEvent:
            handled = frmGoto_OnClose(event);
            break;
        case frmOpenEvent:
            handled = frmGoto_OnOpen(event);
            break;
        default:
            break;
    }

    return handled;
}

///////////////////////////////////// New selector

#define MAX_BOOK_COL 30
#define MAX_BOOK_ROW 45
#define maxInLen 8

static char bknm[maxInLen + 1];
static UInt16 inlen = 0;
static UInt16 match;

static SECT3 Boolean uniqueMatch()
{
    int i;
    Boolean set = false;

    for (i = 0; i < bookList->totalValue; i++) {
        if (!StrNCaselessCompare(bookList->nameList[i], bknm, inlen)) {
            if (set)
                return false;
            set = true;
            match = i;
        }
    }
    return set;
}

static SECT3 Boolean finalMatch()
{
    int i;
    Boolean set = false;

    bknm[inlen] = '\0';
    for (i = 0; i < bookList->totalValue; i++) {
        if (!StrCaselessCompare(bookList->nameList[i], bknm)) {
            if (set)
                return false;
            set = true;
            match = i;
        }
    }
    return set;
}


static int bookTableCols = 0;

#if 1
Int16 bookTableWidths(int *width, int sz, UInt16 totwidth) {
    int j, eltw;

    FntSetFont(HanderaAdjustFont(0));
    MemSet(width, sizeof(int) * sz, 0);
    for (j = 0; j < bookList->totalValue; j++) {
        eltw =
            FntCharsWidth(bookList->nameList[j], StrLen(bookList->nameList[j]));
        if (width[j % sz] < eltw)
            width[j % sz] = eltw;
    }
    eltw = sz;
    for (j = 0; j < sz; j++)
        eltw += width[j];

    return totwidth - eltw;
}

//static UInt16 getColumn(int idx) {
//  return idx%bookTableCols;
//}
//
//static UInt16 getRow(int idx) {
//  return idx/bookTableCols;
//}

#else
Int16 bookTableWidths(int *width, int sz, UInt16 totwidth)
{
    int j, eltw, rows, k;

    MemSet(width, sizeof(int) * sz, 0);
    k = 0;
    for (j = 0; j < sz; j++) {
        rows = bookList->totalValue / sz;
        if (bookList->totalValue % sz < j)
            rows++;

        while (rows--) {
            eltw = FntCharsWidth(bookList->nameList[k],
                StrLen(bookList->nameList[k]));
            if (width[j] < eltw)
                width[j] = eltw;
            k++;
        }
    }
    eltw = 0;
    for (j = 0; j < sz; j++)
        eltw += width[j];
    return totwidth - eltw;
}
#endif

static void *MyTblGetItemPtr(const TableType * tableP, Int16 row, Int16 col)
{
    if (os35)
        return TblGetItemPtr(tableP, row, col);
    else {
        MyPalmTableItemType *items;

        items = ((MyPalmTableType *) tableP)->items;
        return items[col + ((MyPalmTableType *) tableP)->numColumns * row].ptr;
    }
}

static void drawTableElement(void *tableP, Int16 row, Int16 col,
    RectangleType * bounds)
{
    Char *str;
    int booknum;
    FontID oldFont;

    str = MyTblGetItemPtr(tableP, row, col);

	if (!str)
        return;

    booknum = TblGetItemInt(tableP, row, col);

    oldFont = FntGetFont();

#ifdef HIGHLIGHT_NT
    if (os35)
        WinPushDrawState();
#endif

	if (os35 && nightMode){
    	WinSetTextColor(textNColorIndex);
	}

    if (os35 && inlen && !StrNCaselessCompare(str, bknm, inlen)){
        WinSetBackColor(myconfig->highliteIdx);
		if (nightMode){
    		WinSetTextColor(textColorIndex);
		}
	}

    if (os35 && 8 <= screenDepth && booknum >= 470 && booknum <= 730)
        WinSetTextColor(125);

    FntSetFont(HanderaAdjustFont(stdFont));
    WinDrawChars(str, StrLen(str), bounds->topLeft.x, bounds->topLeft.y);

#ifdef HIGHLIGHT_NT
    if (os35)
        WinPopDrawState();
#endif

    FntSetFont(oldFont);
}

#define TBL_BOOK_SCROLLABLE 0
#define TBL_BOOK_FROM       1
#define TBL_BOOK_TO         2
#define TBL_BOOK_MAX_ROWS   3

void TblBooksScroll(UInt16 dir) {
    TablePtr tbl;

    tbl = getObjectPtr(tblBook);
    if (TblGetRowID(tbl, TBL_BOOK_SCROLLABLE)) {
        Int16 rowToHide, rowToShow, row, col;
        Boolean scrollableUp, scrollableDown;

        TblGetSelection(tbl, &row, &col);
        TblUnhighlightSelection(tbl);
        rowToHide = 0;
        rowToShow = 0;
        scrollableUp = false;
        scrollableDown = false;
        switch (dir) {
            case btnForward:
                scrollableUp = true;
                rowToHide = TblGetRowID(tbl, TBL_BOOK_FROM);
                rowToShow = TblGetRowID(tbl, TBL_BOOK_TO) + 1;

                if (rowToShow >= TblGetRowID(tbl, TBL_BOOK_MAX_ROWS)) {
                    rowToHide = rowToShow;
                } else {
                    scrollableDown = true;
                    TblSetRowID(tbl, TBL_BOOK_FROM, rowToHide + 1);
                    TblSetRowID(tbl, TBL_BOOK_TO, rowToShow);
                }
                if ((rowToShow + 1) == TblGetRowID(tbl, TBL_BOOK_MAX_ROWS)) {
                    scrollableDown = false;
                }
                break;
            case btnBack:
                scrollableDown = true;
                rowToHide = TblGetRowID(tbl, TBL_BOOK_TO);
                rowToShow = TblGetRowID(tbl, TBL_BOOK_FROM) - 1;
                if (rowToShow < 0) {
                    rowToHide = rowToShow;
                } else {
                    scrollableUp = true;
                    TblSetRowID(tbl, TBL_BOOK_FROM, rowToShow);
                    TblSetRowID(tbl, TBL_BOOK_TO, rowToHide - 1);
                }
                if (rowToShow == 0) {
                    scrollableUp = false;
                }
                break;
        }

        if (rowToHide == rowToShow) {
            TblGlueSetSelection(tbl, row, col);
        } else {
            if (row == rowToHide) {
                row += row == 0 ? 1 : -1;
            }
            TblSetRowUsable(tbl, rowToShow, true);
            TblSetRowUsable(tbl, rowToHide, false);
            TblMarkTableInvalid(tbl);
            TblRedrawTable(tbl);
            TblSelectItem(tbl, row, col);
        }
        FrmUpdateScrollers(FrmGetActiveForm(), getObjectIndex(btnBack),
            getObjectIndex(btnForward), scrollableUp, scrollableDown);
    }
}

static void SECT3 setBookTable()
{
    TableType *tbl = getObjectPtr(tblBook);
    RectangleType rp;
    int cols, resid, i, bookfound, rowH, row;
    int width[MAX_BOOK_COL + 1];
    int works[MAX_BOOK_COL + 1];
    UInt16 visibleRows;

    /*
     * arpruss 08/12/2005: cannot destroy old list until have
     * updated all item pointers
     */
    ListContainPtr oldBookList;

    TblUnhighlightSelection(tbl);

    oldBookList = bookList;

    MemSet(works, sizeof(works), 0);

    bookfound = -1;
    TblGetBounds(tbl, &rp);
    bookList = InfGetSimpleBookList(localVersion);

    if (GET_FLAG_SORT_BOOKNAMES())
        sortListPtr(bookList, true, true);

    for (cols = 1; cols <= MAX_BOOK_COL; cols++){
        if (bookTableWidths(width, cols, rp.extent.x) >= 0)
            works[cols] = 1;
	}

    for (cols = MAX_BOOK_COL; cols; cols--){
        if (works[cols])
            break;
	}
    cols++;

    if (cols > 1) {
        cols--;
        resid = bookTableWidths(width, cols, rp.extent.x);
        while (resid--) {
            width[resid % cols]++;
        }
    } else {
        width[0] = rp.extent.x;
    }

#ifdef DEBUG_YCH_GOTO
    // debugging
    ListPtrFree(bookList);
    bookList = InfGetSimpleBookList(localVersion);
    debugmsg("Decided on col count");
#endif

    for (i = 0; i < MAX_BOOK_COL; i++) {
        if (i < cols) {
            TblSetColumnWidth(tbl, i, width[i]);
            TblSetColumnSpacing(tbl, i, 0);
            TblSetColumnUsable(tbl, i, true);
            TblSetCustomDrawProcedure(tbl, i, drawTableElement);
        } else {
            TblSetColumnUsable(tbl, i, false);
        }
    }

#ifdef DEBUG_YCH_GOTO
    // debugging
    ListPtrFree(bookList);
    bookList = InfGetSimpleBookList(localVersion);
    debugmsg("Fixed up table cols");
#endif

    rowH = bookList->totalValue > 66 ? (FntCharHeight() - 1) : FntCharHeight();
    visibleRows = rp.extent.y / rowH;

	TblSetColumnUsable(tbl, cols, false);

    for (i = 0; i < MAX_BOOK_ROW; i++) {
            TblSetRowUsable(tbl, i, false);
	}

    for (i = 0; i < bookList->totalValue && i < MAX_BOOK_ROW * cols; i++) {
#ifdef DEBUG_YCH_GOTO
        {
            char buf[256];

            StrPrintF(buf, "Putting in %s book %d row %d",
                bookList->nameList[i], i, i / cols);
            ListPtrFree(bookList);
            bookList = InfGetSimpleBookList(localVersion);
            debugmsg(buf);
        }
#endif

        if (!(i % cols)) {
            TblSetRowUsable(tbl, i / cols, true);
            TblSetRowHeight(tbl, i / cols, rowH);
            TblSetRowStaticHeight(tbl, i / cols, true);
        }

        TblSetItemStyle(tbl, i / cols, i % cols, customTableItem);

        TblSetItemPtr(tbl, i / cols, i % cols, bookList->nameList[i]);
        TblSetItemInt(tbl, i / cols, i % cols, bookList->numList[i]);
        if (bookList->numList[i] == localBook) {
            bookfound = i;
            //TblSelectItem(tbl, i/cols, i%cols);
        }
#ifdef DEBUG_YCH_GOTO
        {
            char buf[256];

            StrPrintF(buf, "**Put in %s book %d row %d",
                bookList->nameList[i], i, i / cols);
            ListPtrFree(bookList);
            bookList = InfGetSimpleBookList(localVersion);
            debugmsg(buf);
        }
#endif
    }

    while (i % cols) {
        TblSetItemStyle(tbl, i / cols, i % cols, customTableItem);
        TblSetItemPtr(tbl, i / cols, i % cols, NULL);
        i++;
    }
    row = i / cols;

    for (i = visibleRows; i < MAX_BOOK_ROW; i++) {
        TblSetRowUsable(tbl, i, false);
    }

    /*
     * --------------------------------------------------
     * * Here we need to implement more than 78 books
     * * --------------------------------------------------
     */

    if (TblRowUsable(tbl, visibleRows - 2)) {
        TblSetRowID(tbl, TBL_BOOK_FROM, 0);
        TblSetRowID(tbl, TBL_BOOK_TO, visibleRows - 1);
        TblSetRowID(tbl, TBL_BOOK_MAX_ROWS, row);
        TblSetRowID(tbl, TBL_BOOK_SCROLLABLE, true);
        setControlUsable(btnForward, true);
        setControlUsable(btnBack, true);
        TblBooksScroll(btnBack);
    } else {
        TblSetRowID(tbl, TBL_BOOK_SCROLLABLE, false);
        setControlUsable(btnForward, false);
        setControlUsable(btnBack, false);
    }

    //TblSetRowUsable(tbl, 1, false);
    //TblSelectItem(tbl, localBook/cols, localBook%cols);
    TblMarkTableInvalid(tbl);
    TblRedrawTable(tbl);
    TblUnhighlightSelection(tbl);

    if (bookfound < 0) {
        localChapter = localVerse = 1;
        localBook = bookList->numList[0];
        TblSelectItem(tbl, 0, 0);
    } else {
        i = bookfound / cols;
        if (i > visibleRows - 2) {
            while (i != TblGetRowID(tbl, TBL_BOOK_TO)) {
                TblBooksScroll(btnForward);
            }
        }
        TblSelectItem(tbl, i, bookfound % cols);
    }

    bookTableCols = cols;
    //setListChoices(lstBook, bookList);
    //setListSelection(lstBook, bookList, localBook);

    if (oldBookList != NULL)
        ListPtrFree(oldBookList);
}

static Boolean frmGotoYCH_OnOpen(EventPtr event)
{
    static Char formTitle[MAX_TITLE_LENGTH];

    currentForm = FrmGetActiveForm();
    FntSetFont(HanderaAdjustFont(0));

    if (StrNCompare(FrmGetTitle(currentForm), "      ", 6)) {
        StrPrintF(formTitle, "      %s", FrmGetTitle(currentForm));
        FrmSetTitleNightMode(currentForm, formTitle, true);
    }

    inlen = 0;

    localDualView = dualView;

    localVersion = upperViewer.version;
    localVersion2 = lowerViewer.version;

    localBook = upperViewer.book;
    localChapter = upperViewer.chapter;
    localVerse = upperViewer.verse;

    setControlValue(chkDualVer, localDualView);

    setVersionList();
    setBookTable();
    setDualView();

    CfgSetChapterVerse(localBook, localChapter, localVerse);

    return true;
}

static SECT3 Boolean frmGotoYCH_cmdOK_OnSelect(EventPtr event)
{
    Boolean changed = false;
    UInt16 localOffset = upperViewer.offset;

    localDualView = getControlValue(chkDualVer);

    if (dualView != localDualView) {
        changed = true;
    }

    if (upperViewer.version != localVersion) {
        localOffset = 0;
        changed = true;
    }

    if (localDualView && lowerViewer.version != localVersion2) {
        changed = true;
    }

    if (upperViewer.book != localBook) {
        localOffset = 0;
        changed = true;
    }

    if (changed) {
        DmxUncacheVersion(upperViewer.version);
        if (dualView) {
            DmxUncacheVersion(lowerViewer.version);
        }

        HtyPushHistory();
        dualView = localDualView;
        upperViewer.version = localVersion;
        lowerViewer.version = localVersion2;
        upperViewer.book = localBook;
        upperViewer.offset = localOffset;
        upperViewer.chapter = localChapter;
        upperViewer.verse = localVerse;
        UpdateMain();
    }
    //closeForm();

    if (GET_FLAG_DUAL_GOTO()) {
        gotoIndirect = true;
        changedBook = changed;
        lastForm = frmGotoYCH;
        DoSharedAction(SHARED_ACTION_SHOW_GOTO_FORM);
    } else {
        FrmGotoForm(frmMain);
    }

    return true;
}

static SECT3 Boolean frmGotoYCH_btnGotoYCHFormHelp_OnSelect(EventPtr event)
{
    FrmHelp(strGotoYCHFormHelp);
    return true;
}

static Boolean frmGotoYCH_tblBook_OnSelect(EventPtr event)
{
    UInt16 val = event->data.tblSelect.row * bookTableCols +
        event->data.tblSelect.column;

    if (!bookList || !bookList->numList || bookList->totalValue <= val) {
        TblSelectItem(getObjectPtr(tblBook),
            (bookList->totalValue - 1) / bookTableCols,
            (bookList->totalValue - 1) % bookTableCols);
        return true;
    } else {
        localBook = bookList->numList[val];
    }

    if (upperViewer.book != localBook) {
        CfgGetChapterVerse(localBook, &localChapter, &localVerse);
        //localChapter = localVerse = 1;
    }

    frmGotoYCH_cmdOK_OnSelect(NULL);

    return true;
}

static SECT3 Boolean frmGotoYCH_popMainVer_OnSelect(EventPtr event)
{
    UInt16 selectedVersion;
    int i;

    selectedVersion = getListSelection(lstMainVer, versionList);

    if (selectedVersion != localVersion) {
        TablePtr tbl = getObjectPtr(tblBook);

        localVersion = selectedVersion;
        for (i = 0; i < MAX_BOOK_ROW; i++)
            TblSetRowUsable(tbl, i, false);
        setBookTable();
    }
    setPopUp(popMainVer, lstMainVer);

    return true;
}

static SECT3 Boolean frmGotoYCH_popSubVer_OnSelect(EventPtr event)
{
    localVersion2 = getListSelection(lstSubVer, versionList);
    setPopUp(popSubVer, lstSubVer);

    return true;
}


static Boolean SECT3 KeyEvent(UInt16 keycode, Int16 * newloc) {
    Boolean handle = true;

    switch (keycode) {
        case chrUpArrow:
            (*newloc) -= bookTableCols;
            break;
        case chrDownArrow:
            (*newloc) += bookTableCols;
            break;
        case chrLeftArrow:
        case vchrJogDown:
            (*newloc)--;
            break;
        case chrRightArrow:
        case vchrJogUp:
            (*newloc)++;
            break;
        case vchrHard1:
            frmGoto_cmdCancel_OnSelect((EventPtr) NULL);
            break;
        case chrBackspace:
        case vchrJogBack:
            if (inlen) {
                handle = false;
            } else {
                frmGoto_cmdCancel_OnSelect((EventPtr) NULL);
            }
            break;

        default:
            handle = false;
            break;
    }
    return handle;
}


static SECT3 Boolean IsMoveEvent(EventPtr event, Int16 * newloc)
{
    return KeyEvent(ArrowKeyTranslate(event), newloc);
}

static SECT3 Boolean frmGotoYCH_OnKeyDown(EventPtr event)
{
    TableType *tbl = getObjectPtr(tblBook);
    UInt16 row, col, loc;
    Int16 newloc;

    TblGetSelection(tbl, &row, &col);
    newloc = loc = row * bookTableCols + col;
    if (IsMoveEvent(event, &newloc)) {

        if (newloc < 0) {
            newloc = 0;
        }

        if (newloc >= bookTableCols * MAX_BOOK_ROW)
            newloc = bookTableCols * MAX_BOOK_ROW;

        if (newloc >= bookList->totalValue)
            newloc = bookList->totalValue - 1;

        row = newloc / bookTableCols;

        if (loc != newloc) {
            if (!TblRowUsable(tbl, row)) {
                TblBooksScroll(newloc < loc ? btnBack : btnForward);
            }
            TblSelectItem(tbl, row, newloc % bookTableCols);
            localBook = bookList->numList[newloc];
            CfgGetChapterVerse(localBook, &localChapter, &localVerse);
            //localChapter = localVerse = 1;
        }

        return true;
    } else if (event->data.keyDown.chr == backspaceChr) {
        if (inlen)
            inlen--;

        TblMarkTableInvalid(tbl);
        TblRedrawTable(tbl);

        return true;
    } else if ((event->data.keyDown.chr >= '0' &&
            event->data.keyDown.chr <= '9') ||
        event->data.keyDown.chr == ' ' ||
        (event->data.keyDown.chr >= 'a' &&
            event->data.keyDown.chr <= 'z') ||
        (event->data.keyDown.chr >= 'A' && event->data.keyDown.chr <= 'Z')) {
        if (inlen < maxInLen) {
            bknm[inlen++] = event->data.keyDown.chr;
            if (uniqueMatch()) {
                localBook = bookList->numList[match];
                CfgGetChapterVerse(localBook, &localChapter, &localVerse);
                frmGotoYCH_cmdOK_OnSelect(NULL);
            } else {
                TblMarkTableInvalid(tbl);
                TblRedrawTable(tbl);
            }
        }
        return true;
    } else if (ArrowKeyTranslate(event) == chrLineFeed) {
        if (finalMatch()) {
            localBook = bookList->numList[match];
            CfgGetChapterVerse(localBook, &localChapter, &localVerse);
            frmGotoYCH_cmdOK_OnSelect(NULL);
        } else if (!inlen) {
            frmGotoYCH_cmdOK_OnSelect(NULL);
        }
        return true;
    }

    return false;
}


Boolean frmGotoYCH_HandleEvent(EventPtr event)
{
    Boolean handled = false;

    handled = ResizeHandleEvent(event);
    if (handled)
        return handled;

    switch (event->eType) {
        case frmUpdateEvent:
            // 05/04/2005 10:23a. rramirez: This is necesary cause in
            // PalmOS 3.5 a call to UpdateMain results here
            if (event->data.frmUpdate.formID == frmGotoYCH) {
                frmGoto_OnClose(event);
                handled = frmGotoYCH_OnOpen(event);
            }
            break;
        case frmCloseEvent:
            handled = frmGoto_OnClose(event);
            break;
        case frmOpenEvent:
            handled = frmGotoYCH_OnOpen(event);
            break;
        case popSelectEvent:
            switch (event->data.ctlSelect.controlID) {
                case popMainVer:
                    handled = frmGotoYCH_popMainVer_OnSelect(event);
                    break;
                case popSubVer:
                    handled = frmGotoYCH_popSubVer_OnSelect(event);
                    break;
            }
            break;
        case ctlEnterEvent:
            switch (event->data.ctlEnter.controlID) {
                case btnForward:
                case btnBack:
                    TblBooksScroll(event->data.ctlEnter.controlID);
                    handled = false;
                    break;
            }
            break;
        case keyDownEvent:
//          handled = frmGotoYCH_cmdOK_OnSelect(event);
            handled = frmGotoYCH_OnKeyDown(event);
            break;
        case tblSelectEvent:
            if (event->data.tblSelect.tableID == tblBook)
                handled = frmGotoYCH_tblBook_OnSelect(event);
            break;
        case ctlSelectEvent:
            switch (event->data.ctlSelect.controlID) {
                case chkDualVer:
                    handled = frmGoto_chkDualVer_OnSelect(event);
                    break;
                case cmdOK:
                    handled = frmGotoYCH_cmdOK_OnSelect(event);
                    break;
                case cmdCancel:
                    handled = frmGoto_cmdCancel_OnSelect(event);
                    break;
                case btnGotoYCHFormHelp:
                    handled = frmGotoYCH_btnGotoYCHFormHelp_OnSelect(event);
                    break;
            }
            break;
        default:
            break;
    }

    return handled;
}

