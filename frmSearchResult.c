/* $Id: frmSearchResult.c,v 1.44 2009/01/12 01:56:56 rramirez Exp $ */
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
#include <WinGlue.h>
#include "util.h"
#include "PalmBible.h"
#include "PalmBible_res.h"
#include "cpuspeed.h"
#include "DIA.h"

#define ELLIPSES 0x18

static ReaderType fsrReader;
static char *fsrSearchText;
static Boolean fsrPenDowned;
static UInt16 fsrSelectedResult;

extern Boolean transliterateSearch;
extern Int16 searchLanguage;

#ifdef OPT_CPUSPEED
static Boolean turbo = false;
#endif
static Coord fsrResultTop;
static RectangleType fsrResultBound;
static ListContainPtr fsrBookList;
static UInt16 fsrProgressUsable;
static UInt16 RowsInResult;

extern ViewerType *currentViewer;

UInt16 resultLine = 0;

static char *fsrVerseBuffer;

#ifdef OPT_CPUSPEED
static SECT1 void Turbo(Boolean state)
{
    if (!!state == !!turbo)
        return;

    if (state) {
        SpeedFaster();
    } else {
        SpeedRestore();
    }

    turbo = state;
}
#else
# define Turbo( state )
#endif


static SECT1 void drawResultBox()
{
    UInt16 i;

    fsrResultBound.topLeft.y = fsrResultTop;
    for (i = 0; i < RowsInResult; i++) {
        WinEraseRectangle(&fsrResultBound, 0);
        fsrResultBound.topLeft.y += fsrResultBound.extent.y;
    }
}

static SECT1 void initResultBox()
{
    UInt16 objIndex;

    objIndex = FrmGetObjectIndex(currentForm, ggtResult);
    FrmGetObjectBounds(currentForm, objIndex, &fsrResultBound);

    RowsInResult = (fsrResultBound.extent.y > 160 && GetDIAHardware() != DIA_HARDWARE_HANDERA) ?
        totalResultLine : 10;
    fsrResultTop = fsrResultBound.topLeft.y;
    fsrResultBound.extent.y = fsrResultBound.extent.y / RowsInResult;
//    { Char s[44]; StrPrintF(s, "%d %d",RowsInResult, fsrResultBound.extent.y);
//    WinDrawChars(s,StrLen(s),80,80); }

    if (resultLine > RowsInResult) {
        resultLine = RowsInResult;
    }
}


void DrawShiftedText(Char * text, Char * p1, UInt16 length,
    Coord x, Coord y, Coord width)
{
    Coord x1 = width / 3;
    Coord widthToP1;
    Coord ellipsesWidth;

    widthToP1 = FntCharsWidth(text, p1 - text);
    ellipsesWidth = FntCharWidth(ELLIPSES);

    if (widthToP1 <= x1 + ellipsesWidth) {
        WinGlueDrawTruncChars(text, length, x, y, width);
    } else {
        Int16 offset;
        Coord w1;
        Coord w2;

        WinDrawChar(ELLIPSES, x, y);

        x += ellipsesWidth;
        width -= ellipsesWidth;
        w1 = widthToP1 - x1 - ellipsesWidth;

        offset = FntWidthToOffset(text, length, w1, NULL, NULL);

        w2 = FntCharsWidth(text + offset, length - offset);

        if (0 < offset && w2 + ellipsesWidth < width) {
            w1 -= (width - w2);
            if (w1 < 0)
                offset = 0;
            else
                offset = FntWidthToOffset(text, length,
                    w1 + ellipsesWidth, NULL, NULL);
        }

        WinGlueDrawTruncChars(text + offset, length - offset, x, y, width);
    }
}


static SECT1 void drawRawText(char *verseText, UInt16 line)
{
    char *verseNumText;

    verseNumText = InfGetSimpleFormattedVerse(searchVersion, result[line].book,
        result[line].chapter, result[line].verse);

    FntSetFont(HanderaAdjustFont(stdFont));

    WinGlueDrawTruncChars(verseNumText, StrLen(verseNumText),
        fsrResultBound.topLeft.x + 1,
        fsrResultBound.topLeft.y + 1, searchVerseWidth);

    DrawShiftedText(verseText, verseText + findPosition[line],
        StrLen(verseText), fsrResultBound.topLeft.x + searchVerseWidth + 1,
        fsrResultBound.topLeft.y + 1,
        fsrResultBound.extent.x - searchVerseWidth - 1);

    MemPtrFree(verseNumText);
}

static SECT1 void drawText(char *verseText, UInt16 line, Boolean inverse)
{
    IndexedColorType orgTextColor, orgForeColor, orgBackColor;

    orgTextColor = orgForeColor = orgBackColor = 0;

    fsrResultBound.topLeft.y = fsrResultTop + (fsrResultBound.extent.y) * line;

    if (os35) {
        if (inverse) {
            orgForeColor =
                WinSetForeColor(UIColorGetTableEntryIndex(UIMenuSelectedFill));

            WinDrawRectangle(&fsrResultBound, 3);

            orgBackColor =
                WinSetBackColor(UIColorGetTableEntryIndex(UIMenuSelectedFill));

            orgTextColor = WinSetTextColor(orgBackColor);
        } else {
            WinEraseRectangle(&fsrResultBound, 3);
        }

        drawRawText(verseText, line);

        if (inverse) {
            WinSetBackColor(orgBackColor);
            WinSetTextColor(orgTextColor);
            WinSetForeColor(orgForeColor);
        }
    } else {
        if (inverse) {
            WinInvertRectangle(&fsrResultBound, 3);
        } else {
            WinEraseRectangle(&fsrResultBound, 3);
            drawRawText(verseText, line);
        }
    }
}

static SECT1 void drawVerse(UInt16 i, Boolean inverse)
{
    RdrSeekVerse(&fsrReader, searchVersion,
        result[i].book, result[i].chapter, result[i].verse);

    RdrGetCurrentVerseAsString(&fsrReader, fsrVerseBuffer);

    if (transliterateSearch) {
        transliterate(fsrVerseBuffer);
    }

    drawText(fsrVerseBuffer, i, inverse);
}

static SECT1 void redrawVerse()
{
    UInt16 i;

    for (i = 0; i < resultLine; i++) {
        drawVerse(i, false);
    }
}

#if 0
static SECT1 Boolean getNextVerse()
{
    UInt16 bookIndex, newBook;
    VersePtr verse;

    if (searchProgress.book > searchTo.book) {
        return false;
    } else if (searchProgress.book < searchFrom.book) {
        return false;
    } else if (searchProgress.book == searchTo.book &&
        searchProgress.chapter > searchTo.chapter) {
        return false;
    } else if (searchProgress.book == searchTo.book &&
        searchProgress.chapter == searchTo.chapter &&
        searchProgress.verse > searchTo.verse) {
        return false;
    }

    result[resultLine].book = searchProgress.book;
    result[resultLine].chapter = fsrReader.chapter;
    result[resultLine].verse = fsrReader.verse;

    if (!RdrGetCurrentVerseAsString(&fsrReader, fsrVerseBuffer)) {
        bookIndex = getListIndex(fsrBookList, searchProgress.book);
        newBook = getListItem(fsrBookList, bookIndex + 1);

        if (newBook < searchProgress.book) {
            return false;
        }

        searchProgress.book = newBook;
        searchProgress.chapter = 1;
        searchProgress.verse = 1;

        result[resultLine].book = searchProgress.book;
        result[resultLine].chapter = 1;
        result[resultLine].verse = 1;

        RdrSeekVerse(&fsrReader, searchVersion,
            searchProgress.book, searchProgress.chapter, searchProgress.verse);

        RdrGetCurrentVerseAsString(&fsrReader, fsrVerseBuffer);
    }
    RdrMoveNextVerse(&fsrReader);

    searchProgress.book = fsrReader.book;
    searchProgress.chapter = fsrReader.chapter;
    searchProgress.verse = fsrReader.verse;

    return true;
}
#endif

static SECT1 Boolean getNextVerse()
{
    UInt16 bookIndex, newBook;

    if (!RdrGetCurrentVerseAsString(&fsrReader, fsrVerseBuffer)) {
        bookIndex = getListIndex(fsrBookList, searchProgress.book);
        newBook = getListItem(fsrBookList, bookIndex + 1);

        if (newBook < searchProgress.book) {
            return false;
        }

        searchProgress.book = newBook;
        searchProgress.chapter = 1;
        searchProgress.verse = 1;

        result[resultLine].book = searchProgress.book;
        result[resultLine].chapter = 1;
        result[resultLine].verse = 1;

        RdrSeekVerse(&fsrReader, searchVersion,
            searchProgress.book, searchProgress.chapter, searchProgress.verse);

        RdrGetCurrentVerseAsString(&fsrReader, fsrVerseBuffer);
    }

    if (fsrVerseBuffer[0]) {
        if (searchProgress.book > searchTo.book) {
            return false;
        } else if (searchProgress.book < searchFrom.book) {
            return false;
        } else if (GET_FLAG_SHOW_CHAPTER_VERSE_IN_SEARCH()) {
            if (searchProgress.book == searchTo.book &&
                searchProgress.chapter > searchTo.chapter) {
                return false;
            } else if (searchProgress.book == searchTo.book &&
                searchProgress.chapter == searchTo.chapter &&
                searchProgress.verse > searchTo.verse) {
                return false;
            }
        }

        result[resultLine].book = searchProgress.book;
        result[resultLine].chapter = fsrReader.chapter;
        result[resultLine].verse = fsrReader.verse;
    }

    RdrMoveNextVerse(&fsrReader);

    searchProgress.book = fsrReader.book;
    searchProgress.chapter = fsrReader.chapter;
    searchProgress.verse = fsrReader.verse;

    return true;
}


static SECT1 void search()
{
    UInt16 i, lastBook;
    char *bookName;
    Boolean labelUsable;

    lastBook = 0;
    labelUsable = searching;

    Turbo(true);

    inSearch = true;

    setControlUsable(lblProgress, fsrProgressUsable);
    fsrProgressUsable++;

    if (fsrProgressUsable > 4) {
        fsrProgressUsable = 0;
        EvtResetAutoOffTimer();
    }

    RdrSeekVerse(&fsrReader, searchVersion,
        searchProgress.book, searchProgress.chapter, searchProgress.verse);

    if (resultLine == RowsInResult) {
        resultLine = 0;

        drawResultBox();
    }

    if (searchProgress.book > searchTo.book ||
        searchProgress.book < searchFrom.book ||
        (GET_FLAG_SHOW_CHAPTER_VERSE_IN_SEARCH() && (
                (searchProgress.book == searchTo.book &&
                    searchProgress.chapter > searchTo.chapter) ||
                (searchProgress.book == searchTo.book &&
                    searchProgress.chapter == searchTo.chapter &&
                    searchProgress.verse > searchTo.verse)))) {
        searching = false;
        goto cleanup;
    }

    for (i = 0; i < searchRecordBreak && resultLine < RowsInResult; i++) {
        searching = true;

        if (getNextVerse()) {
            Int16 position;

            if (searchProgress.book != lastBook) {
                bookName =
                    InfGetComplexBookName(searchVersion, searchProgress.book);
                FrmCopyLabel(currentForm, lblProgBookname, bookName);
                lastBook = searchProgress.book;
                MemPtrFree(bookName);
            }

            if (!labelUsable) {
                setControlUsable(lblProgBookname, true);
                labelUsable = true;
            }

            if (transliterateSearch)
                transliterate(fsrVerseBuffer);

            position = MatchVerse(fsrVerseBuffer, fsrSearchText);

            if (0 <= position) {

                findPosition[resultLine] = position;

                if (resultLine == RowsInResult - 1) {
                    setControlUsable(lblProgress, false);
                    setControlUsable(lblProgBookname, false);
                }

                drawText(fsrVerseBuffer, resultLine, false);
                resultLine++;
            }
        } else {
            searching = false;
            i = searchRecordBreak;
        }
    }

    if (i < searchRecordBreak || resultLine == RowsInResult) {
        searching = false;
    }

  cleanup:
    if (!searching) {
        Turbo(false);
        setControlUsable(lblProgress, false);
        if (resultLine) {
            setControlUsable(lblProgBookname, false);
        } else {
            char *strNotFound;

            writeString(strSearchNotFound, &strNotFound);
            FrmCopyLabel(currentForm, lblProgBookname, strNotFound);
            MemPtrFree(strNotFound);
        }
    }
}

static SECT1 Boolean frmSearchResult_cmdNext_OnSelect(EventPtr event)
{
    if (!searching) {
        search();
    }
    return true;
}

static SECT1 Boolean frmSearchResult_cmdNew_OnSelect(EventPtr event)
{
    inSearch = false;
    searching = false;
    Turbo(false);
    FrmGotoForm(frmSearch);
    return true;
}

static SECT1 Boolean frmSearchResult_cmdClose_OnSelect(EventPtr event)
{
    searching = false;
    Turbo(false);
    FrmGotoForm(frmMain);
    UpdateMain();
    return true;
}

void gotoResult()
{
    if (resultVersion != currentViewer->version || !resultLine)
        return;

    if (currResult >= resultLine)
        currResult--;

    upperViewer.book = result[currResult].book;
    upperViewer.chapter = result[currResult].chapter;
    upperViewer.verse = result[currResult].verse;
    upperViewer.offset = 0;
}

static SECT1 Boolean frmSearchResult_OnPenUp(EventPtr event)
{
    UInt16 i = fsrSelectedResult;

    if (i < resultLine) {
        drawVerse(i, false);

        fsrResultBound.topLeft.y = fsrResultTop + fsrResultBound.extent.y * i;
        if (RctPtInRectangle(event->screenX, event->screenY, &fsrResultBound)) {
            HtyPushHistory();

            currResult = i;
            gotoResult();

            Turbo(false);
            FrmGotoForm(frmMain);
            UpdateMain();
            // FrmUpdateForm(frmMain, viewUpdateCode);
        }
    }

    fsrPenDowned = false;
    return true;
}

static SECT1 Boolean frmSearchResult_OnPenDown(EventPtr event)
{
    UInt16 i;

    for (i = 0; i < resultLine; i++) {

        fsrResultBound.topLeft.y = fsrResultTop + fsrResultBound.extent.y * i;

        if (RctPtInRectangle(event->screenX, event->screenY, &fsrResultBound)) {
            fsrSelectedResult = i;

            drawVerse(i, true);

            fsrPenDowned = true;
            return true;
        }
    }
    fsrSelectedResult = RowsInResult;
    fsrPenDowned = false;

    return false;
}

static SECT1 Boolean frmSearchResult_OnNil(EventPtr event)
{
    if (searching) {
		currResult = 0;
        search();
    }
    return true;
}

static SECT1 Boolean frmSearchResult_OnClose(EventPtr event)
{
    searching = false;
    MemPtrFree(fsrVerseBuffer);
    MemHandleUnlock(searchTextHandle);
    RdrCloseReader(&fsrReader);
    ListPtrFree(fsrBookList);

    return false;
}

static SECT1 Boolean frmSearchResult_OnOpen(EventPtr event)
{
    currentForm = FrmGetActiveForm();
    FrmDrawForm(currentForm);

    fsrVerseBuffer = MemPtrNew(searchBufferSize);
    if (!fsrVerseBuffer)
        lowMem("search results verse");

    fsrBookList = InfGetComplexBookList(searchVersion);

    initResultBox();
    fsrSearchText = MemHandleLock(searchTextHandle);

    RdrOpenReader(&fsrReader);
    fsrProgressUsable = 1;

    if (startSearch) {
        if (!GET_FLAG_SHOW_CHAPTER_VERSE_IN_SEARCH()) {
            searchFrom.chapter = 1;
            searchFrom.verse = 1;
        }
        searchProgress = searchFrom;
        resultLine = 0;
        resultVersion = searchVersion;
        searchLanguage = versionLang[searchVersion - 1];
        transliterateSearch = searchMode || (searchLanguage == RenLangHebrew)
            || (searchLanguage == RenLangGreek);
        drawResultBox();
        search();
    } else {
        searchLanguage = versionLang[resultVersion - 1];
        transliterateSearch = searchMode || (searchLanguage == RenLangHebrew)
            || (searchLanguage == RenLangGreek);
        drawResultBox();
        redrawVerse();
    }

    fsrSelectedResult = RowsInResult;
    fsrPenDowned = false;

    return true;
}

static SECT1 Boolean frmSearchResult_OnKeyDown(EventPtr event)
{
	Boolean handled = false;

    if (event->data.keyDown.chr == rightArrowChr) {
        if (currResult == resultLine) {
            if (resultLine == RowsInResult)
                currResult = 0;
            frmSearchResult_cmdNext_OnSelect(NULL);
        } else if (resultLine) {
            if (currResult)
                currResult++;
            gotoResult();
            Turbo(false);
            FrmGotoForm(frmMain);
            UpdateMain();
            // FrmUpdateForm(frmMain, viewUpdateCode);
        }

        return true;
    }
	if (resultLine && FrmGetObjectId(currentForm,FrmGetFocus(currentForm)) == ggtResult){

		Int16 row;

		switch (event->data.keyDown.chr){
			case vchrRockerUp:

				row = currResult--;
				drawVerse(row, false);
				if ( row - 1 < 0 ){
					currResult = row;
				} else {
					drawVerse(currResult, true);
    				handled = true;
				}
				break;
			case vchrRockerDown:
				row = currResult++;
				drawVerse(row, false);
				if ( currResult >= resultLine ){
					currResult = row;
				} else {
					drawVerse(currResult, true);
    				handled = true;
				}
				break;
			case vchrRockerCenter:
				HtyPushHistory();
            	gotoResult();
            	Turbo(false);
            	FrmGotoForm(frmMain);
            	UpdateMain();
				break;
			default:
				break;
		}
	}

    return handled;
}

Boolean frmSearchResult_HandleEvent(EventPtr event)
{
    Boolean handled = false;

    handled = ResizeHandleEvent(event);
    if (handled)
        return handled;

    switch (event->eType) {
        case frmUpdateEvent:
            frmSearchResult_OnClose(event);
            handled = frmSearchResult_OnOpen(event);
            break;
        case frmOpenEvent:
            handled = frmSearchResult_OnOpen(event);
            break;
        case ctlSelectEvent:
            switch (event->data.ctlSelect.controlID) {
                case cmdNext:
                    handled = frmSearchResult_cmdNext_OnSelect(event);
                    break;
                case cmdNew:
                    handled = frmSearchResult_cmdNew_OnSelect(event);
                    break;
                case cmdClose:
                    handled = frmSearchResult_cmdClose_OnSelect(event);
                    break;
            }
            break;
        case penUpEvent:
            handled = frmSearchResult_OnPenUp(event);
            break;
        case penDownEvent:
            handled = frmSearchResult_OnPenDown(event);
            break;
        case keyDownEvent:
            handled = frmSearchResult_OnKeyDown(event);
            break;
        case nilEvent:
            handled = frmSearchResult_OnNil(event);
            break;
        case frmCloseEvent:
            Turbo(false);
            handled = frmSearchResult_OnClose(event);
            break;
		case frmObjectFocusTakeEvent:
			if (resultLine && event->data.frmObjectFocusTake.objectID == ggtResult){
				FrmSetFocus(currentForm, FrmGetObjectIndex(currentForm, ggtResult));
    			drawVerse(currResult, true);
    			handled = true;
			}
            break;
		case frmObjectFocusLostEvent:
			if (resultLine && event->data.frmObjectFocusTake.objectID == ggtResult){
    			drawVerse(currResult, false);
    			handled = true;
			}
            break;

        default:
            break;
    }

    return handled;
}
