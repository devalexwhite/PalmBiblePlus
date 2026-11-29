/*
 * $Id: fastgoto.c,v 1.56 2009/01/01 00:02:15 rramirez Exp $
 */

#include <PalmOS.h>
#include <TblGlue.h>
#include "PalmBible.h"
#include "Palmbible_Res.h"
#include "PalmChars.h"
#include "frmMain.h"
#include "util.h"
#include "DIA.h"
#include "sonyjog.h"

#define MAX_TITLE_LEN 128
#define MAX_COLUMNS       10
#define CELLS            0
#define PAGE             1
#define ROW_TO           2
#define ROW_CHAPTER      3
#define INFO_ONLY_VERSE  4
#define VALUES           5

#define NOT_SAVE_HISTORY	false
#define SAVE_HISTORY      	true
#define KEY_PROCESSED             1
#define KEY_NOT_PROCESSED         2
#define KEY_IGNORED               3

#define AUTO_PAGE  0
#define NEXT_PAGE  0
#define PREV_PAGE  -1

#define VERSE_DATA    true

static Boolean isChapter;
static Char *formTitle = NULL;
static UInt16 localChapter;
static UInt16 localVerse;
static UInt16 frmToGo;

static Boolean HandleTableEvent(EventPtr event) SECT3;

/* --------------------------------------------------
 * Draw the numbers of Chapters/verses
 * --------------------------------------------------*/
static void SECT3 DrawNumbers
    (void *table, Int16 row, Int16 col, RectangleType * bounds)
{
    UInt16 index;

    if ((index = TblGetItemInt(table, row, col))) {
        Char num[4];
        UInt16 offset, len;
        FontID oldFont;

        StrIToA(num, index);
        if (index > 100 && index % 10) {
            *num = ' ';
        }
        len = StrLen(num);
        offset = TblGetColumnWidth(table, 0) - FntCharsWidth(num, len);
        if (col) {
            offset -= 3;
        }
		if (os35 && nightMode){
	    	WinSetTextColor(textNColorIndex);
		}
        oldFont = FntGetFont();
        FntSetFont(HanderaAdjustFont(stdFont));
        WinDrawChars(num, len, bounds->topLeft.x + offset, bounds->topLeft.y);
        FntSetFont(oldFont);
    }
}

/* -----------------12/03/2004 10:06a.---------------
 * Compute de number of usable rows and columns
 * --------------------------------------------------*/
static void SECT3 GetRowColInfo(UInt16 * rows, UInt16 * cols) {
    RectangleType bounds;

    if (romVersion >= 0x04003000) {
        WinGetBounds(WinGetDisplayWindow(), &bounds);
    } else {
        bounds.extent.x = bounds.extent.y = 0;
    }

    if (bounds.extent.x == bounds.extent.y) {
        *cols = MAX_COLUMNS;
        *rows = 11;
    } else if (bounds.extent.x > bounds.extent.y) {
        *cols = MAX_COLUMNS + 4;
        *rows = 11;
    } else {
        *cols = MAX_COLUMNS;
        *rows = 17;
    }
    *cols = MAX_COLUMNS;

}

/* -----------------30/03/2004 08:59a.---------------
 * Initialize the table with zeros
 * --------------------------------------------------*/
static void SECT3 GetTableInfo(TablePtr table, UInt16 * rows, UInt16 * cols) {
    UInt16 col, row;

    *rows = TblGetNumberOfRows(table);
    *cols = TblGlueGetNumberOfColumns(table);

    for (row = 0; row < *rows; row++) {
        for (col = 0; col < *cols; col++) {
            TblSetItemInt(table, row, col, 0);
        }
        TblSetRowUsable(table, row, false);
        TblSetRowHeight(table, row, 0);
    }

    GetRowColInfo(rows, cols);
}

/* -----------------11/03/2004 03:41p.---------------
 * Configure the table
 * --------------------------------------------------*/
static Boolean SECT3 setTable(Boolean chapter, Int16 to) {
    UInt16 from;
    TablePtr table;
    UInt16 row, col, rows, cols, val, mark;
    Int16 markRow, markCol;
	Boolean btnGoBack;

	col = 1;
    from = 1;
    mark = 0;
    markRow = -1;
    markCol = -1;
	btnGoBack = to == PREV_PAGE;

    table = getObjectPtr(tblFastGoto);
    GetTableInfo(table, &rows, &cols);

	TblSetRowID(table, PAGE  , TblGetRowID(table, PAGE) + (btnGoBack? -1: 1) );
    TblSetRowID(table, CELLS, rows * cols);

    /*
     * -----------------11/03/2004 03:44p.---------------
     * It's zero when the user tap button 'more'
     * Get the values of the previous table
     * --------------------------------------------------
     */
    if (btnGoBack || to == AUTO_PAGE || to == NEXT_PAGE) {
        col = 0;
        from = TblGetRowID(table, PAGE) * TblGetRowID(table, CELLS);
        to = TblGetRowID(table, ROW_TO);
		if (from > to){
			col = from = 1;
		}
    }

    /*
     * -----------------15/03/2004 08:22a.---------------
     * Mark the current chapter/verse
     * --------------------------------------------------
     */
    mark = isChapter ? localChapter : localVerse;
    if (isChapter) {
        TblSetRowID(table, ROW_CHAPTER, localChapter);
    }

    /*
     * -----------------11/03/2004 03:45p.---------------
     * The amount of cells to cover
     * --------------------------------------------------
     */
    val = to - from + 1 + col;

    /*
     * -----------------11/03/2004 03:42p.---------------
     *  if all the chapters/verse fit in the table, hide
     *  the buttons
     * --------------------------------------------------
     */
	if (TblGetRowID(table, VALUES) <= TblGetRowID(table, CELLS)){
		setControlUsable(btnForward, false);
		setControlUsable(btnBack, false);
	} else {
        FrmUpdateScrollers(currentForm, getObjectIndex(btnBack),
            getObjectIndex(btnForward), from > 1, val > rows * cols);
	}

    /*
     * -----------------11/03/2004 03:46p.---------------
     * Determine the number of usable rows
     * --------------------------------------------------
     */
    row = val / cols;

    if (row * cols < val) {
        row++;
    }

    rows = row > rows ? rows : row;

    /*
     * -----------------11/03/2004 03:46p.---------------
     * Now, set the data for the table.  Note that the
     * cells without valid number are filled width zero
     * --------------------------------------------------
     */
    TblSetItemInt(table, 0, 0, 0);
    TblSetItemStyle(table, 0, 0, customTableItem);

    for (row = 0; row < rows; row++) {
        for (; col < cols; col++) {
            TblSetItemStyle(table, row, col, customTableItem);
            if (from > to) {
                TblSetItemInt(table, row, col, 0);
            } else {
                if (mark == from) {
                    markRow = row;
                    markCol = col;
                }
                TblSetItemInt(table, row, col, from++);
            }
        }
        col = 0;
        TblSetRowHeight(table, row, FntCharHeight());
        TblSetRowUsable(table, row, true);
        TblSetRowSelectable(table, row, true);
        TblMarkRowInvalid(table, row);
    }

    for (col = 0; col < cols; col++) {
        TblSetColumnUsable(table, col, true);
        TblSetCustomDrawProcedure(table, col, DrawNumbers);
        TblSetColumnSpacing(table, col, HanderaCoord(1));
        TblSetColumnWidth(table, col, HanderaCoord(14));
    }
    TblSetColumnWidth(table, 0, HanderaCoord(16));

    TblSetRowID(table, ROW_TO, to);
    TblDrawTable(table);

    /*
     * -----------------16/03/2004 04:05p.---------------
     * If the chapter is different from the current one
     * for this book, use the first verse
     * --------------------------------------------------
     */
    if (!isChapter && TblGetRowID(table, ROW_CHAPTER) != localChapter) {
        markRow = 0;
        markCol = 1;
        localVerse = 1;
    }

    if (markRow != -1 && markCol != -1) {
        TblUnhighlightSelection(table);
        TblSelectItem(table, markRow, markCol);
    }
	return true;
}

/* -----------------11/03/2004 03:59p.---------------
 * Setup form, title, and data table
 * --------------------------------------------------*/
static SECT3 Boolean setData(Boolean chap) {
    UInt16 version, book, chapter, to;
    UInt16 rows, cols;
    Char *bookname;
    TablePtr table;

    table = getObjectPtr(tblFastGoto);

    version = upperViewer.version;
    book = upperViewer.book;
    chapter = localChapter;
    TblSetRowID(table, INFO_ONLY_VERSE, false);

    FntSetFont(HanderaAdjustFont(0));
    FrmDrawForm(currentForm);

    /*
     * -----------------11/03/2004 04:00p.---------------
     * * Set the form title to the Book - Chapter
     * * --------------------------------------------------
     */
    bookname = InfGetComplexBookName(version, book);

    if (chap) {
        StrPrintF(formTitle, "%s", bookname);
        to = InfGetTotalChapter(version, book);
        if (to == 1) {
            chap = false;
            isChapter = false;
            TblSetRowID(table, INFO_ONLY_VERSE, true);
        }
    }

    if (!chap) {
        StrPrintF(formTitle, "%s %d", bookname, chapter);
        to = InfGetTotalVerse(version, book, chapter);
    }

    GetTableInfo(table, &rows, &cols);

    TblSetRowID(table, PAGE, (int)((isChapter ? localChapter : localVerse) / (rows * cols)) - 1);
    TblSetRowID(table, VALUES, to);
    TblSetRowID(table, ROW_TO, to);

    FrmSetTitleNightMode(currentForm, formTitle, false);

    setTable(chap, AUTO_PAGE);

    MemPtrFree(bookname);

    return true;
}

static SECT3 Boolean FrmGotoPrevForm(Boolean save) {
    if (save) {

        if ((lastForm != frmGotoYCH || !changedBook) &&
            (upperViewer.chapter != localChapter
                || upperViewer.verse != localVerse)) {
            HtyPushHistory();
        }
        upperViewer.chapter = localChapter;
        upperViewer.verse = localVerse;
    }
    lastForm = frmFastGoto;
    FrmGotoForm(frmToGo);
    return true;
}

static SECT3 Boolean CloseForm()
{
    if (formTitle) {
        MemPtrFree(formTitle);
        formTitle = NULL;
    }
    return false;
}

/* -----------------11/03/2004 04:00p.---------------
 * No comments
 * --------------------------------------------------*/
static SECT3 Boolean OnOpenForm(void)
{

    isChapter = true;
    frmToGo = frmMain;

    /*
     * needed for getObjectPtr() to work: arpruss 06/12/2004
     */
    currentForm = FrmGetActiveForm();

    if (formTitle == NULL) {
        formTitle = MemPtrNew(MAX_TITLE_LEN);
    }

    if (!formTitle) {
        lowMem("Goto Title");
        FrmGotoPrevForm(NOT_SAVE_HISTORY);
    }

    localChapter = upperViewer.chapter;
    localVerse = upperViewer.verse;

    setData(true);

	FrmSetFocus(currentForm, getObjectIndex(tblFastGoto));

    return true;
}

static Boolean SECT3 cmdBackEvent()
{
    if (isChapter || TblGetRowID(getObjectPtr(tblFastGoto), INFO_ONLY_VERSE)) {
        if (lastForm == frmGotoYCH) {
            frmToGo = frmGotoYCH;
        }
        FrmGotoPrevForm(NOT_SAVE_HISTORY);
    } else {
        setData(isChapter = true);
    }
    return true;
}

static void SECT3 SentSelectEvent(Int16 row, Int16 col) {
    EventType eventToAdd;

    MemSet(&eventToAdd, sizeof(EventType), 0);
    eventToAdd.eType = tblSelectEvent;
    eventToAdd.data.tblSelect.tableID = tblFastGoto;
    eventToAdd.data.tblSelect.pTable = getObjectPtr(tblFastGoto);
    eventToAdd.data.tblSelect.row = row;
    eventToAdd.data.tblSelect.column = col;

    HandleTableEvent(&eventToAdd);
    EvtFlushKeyQueue();
}

/* --------------------------------------------------
 * Cursor control support
 * --------------------------------------------------*/
static Char SECT3 KeyEvent(UInt16 keycode, Int16 * row, Int16 * col) {
    Char handled = KEY_NOT_PROCESSED;

    switch (keycode) {
        case chrUpArrow:
            (*row)--;
            break;
        case chrDownArrow:
            (*row)++;
            break;
        case chrLeftArrow:
        case vchrJogDown:
            (*col)--;
            break;
        case chrRightArrow:
        case vchrJogUp:
            (*col)++;
            break;
        case chrLineFeed:
            SentSelectEvent(*row, *col);
            handled = KEY_PROCESSED;
            break;
        case vchrHard1:
        case chrBackspace:
        case vchrJogBack:
            cmdBackEvent();
            handled = KEY_PROCESSED;
            break;
        default:
            handled = KEY_IGNORED;
            break;
    }
    return handled;
}

/* -----------------30/03/2004 09:25a.---------------
 * FiveWay Navigator support
 * --------------------------------------------------*/
static SECT3 Boolean OnKeyDown(EventPtr event) {
    Boolean handled = false;
    TablePtr table = getObjectPtr(tblFastGoto);
    Int16 row, col, rows, cols;
    UInt16 key = 0;
    Char ret;

    TblGetSelection(table, &row, &col);

    if (EvtKeydownIsVirtual(event) &&
        (event->data.keyDown.chr == vchrNavChange) &&
        ((event->data.keyDown.keyCode & (navBitsAll | navChangeBitsAll)) ==
            navChangeSelect)) {
        key = chrLineFeed;
    } else {
        key = ArrowKeyTranslate(event);
    }

    ret = KeyEvent(key, &row, &col);
    if (ret == KEY_PROCESSED) {
        return true;
    } else if (ret == KEY_IGNORED) {
        return false;
    }

    GetRowColInfo(&rows, &cols);
    cols--;
    rows = TblGetLastUsableRow(table);

    if (row > rows && col < cols) {
        row = 0;
        col++;
        return false;
    }
    if (row > rows && col == cols) {
        row = 0;
        col = 0;
        return false;
    }
    if (row < 0 && col > 0) {
        row = rows;
        col--;
    }
    if (row < 0 && col == 0) {
        row = rows;
        col = cols;
    }
    if (col < 0 && row == 0) {
        col = cols;
        row = rows;
    }
    if (col < 0) {
        col = cols;
        row--;
    }
    if (row < 0) {
        row = 0;
    }
    if (col > cols) {
        col = 0;
        row++;
    }
    if (row > rows) {
        row = 0;
        col = 0;
    }
	if (!TblGetItemInt(table, row, col)){
        return false;
	}

    while (!TblGetItemInt(table, row, col)) {
        col--;
    }

    TblSelectItem(table, row, col);

    handled = true;

    return handled;
}

/* -----------------30/03/2004 09:37a.---------------
 * Handle Event for table events
 * --------------------------------------------------*/
static Boolean SECT3 HandleTableEvent(EventPtr event) {
    Boolean handled = false;
    UInt16 row, col, id;

    row = event->data.tblSelect.row;
    col = event->data.tblSelect.column;
    TblSelectItem(event->data.tblSelect.pTable, row, col);

    id = TblGetItemInt(event->data.tblSelect.pTable, row, col);

    /*
     * -----------------30/03/2004 09:38a.---------------
     * * if id, the user selected a valid number
     * * --------------------------------------------------
     */
    if (!id) {
        handled = true;
    } else {
        if (isChapter) {
            if (localChapter != id) {
                upperViewer.offset = 0;
                localChapter = id;
            }
            isChapter = false;
            handled = setData(false);
        } else {
            if (localVerse != id) {
                upperViewer.offset = 0;
                localVerse = id;
            }
            handled = FrmGotoPrevForm(SAVE_HISTORY);
        }
    }

    return handled;
}

/* -----------------30/03/2004 09:46a.---------------
 * Main event handler
 * --------------------------------------------------*/

Boolean frmFastGoto_HandleEvent(EventPtr event) {
    Boolean handled = false;

    handled = ResizeHandleEvent(event);
    if (handled)
        return handled;

    switch (event->eType) {
        case tblSelectEvent:
            handled = HandleTableEvent(event);
            break;

        case ctlEnterEvent:
            switch (event->data.ctlEnter.controlID) {
                case btnForward:
                    handled = setTable(VERSE_DATA, NEXT_PAGE);
                    break;
                case btnBack:
                    handled = setTable(VERSE_DATA, PREV_PAGE);
                    break;
            }
            break;
        case ctlSelectEvent:
            switch (event->data.ctlSelect.controlID) {
                case cmdBack:
                    handled = cmdBackEvent();
                    break;
                case cmdOK:
                    handled = FrmGotoPrevForm(SAVE_HISTORY);
                    break;
                case cmdCancel:
                    handled = FrmGotoPrevForm(NOT_SAVE_HISTORY);
                    break;
            }
            break;
        case keyDownEvent:
			if (FrmGetFocus(currentForm) != noFocus &&
			    FrmGetObjectId(currentForm, FrmGetFocus(currentForm)) == tblFastGoto){
					handled = OnKeyDown(event);
			}
            break;

        case frmCloseEvent:
            handled = CloseForm();
            break;

        case frmOpenEvent:
            handled = OnOpenForm();
            break;
        default:
            break;
    }

    return handled;
}
