/* $Id: viewer.c,v 1.38 2006/10/06 16:06:33 rramirez Exp $ */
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
#include "rotate.h"
#include "DIA.h"

//#define LINESPACE (lineSpace-11+FntCharHeight())
//#define LINESPACE (lineSpace)
#define LINESPACE (lineSpace+lineSpaceAdj)
extern int lineSpaceAdj;
extern Boolean renSkip;
extern Char renSepChar;

// As PalmOS is single threaded, make it global and reserve names
// for cleaner coding. No parameters passing between internal functions.

static ViewerPtr vwrViewer;
static WinDirectionType vwrMoveDir;
static Coord vwrMoveValue;
static RectangleType vwrRedrawBound;
static RectangleType vwrRedrawTestBound;
static UInt16 vwrVerse;
static Boolean vwrVBoldEnable;

static SECT1 void clearVerse()
{
    VersePtr verseEntry;
    VersePtr lastVerseEntry;

    lastVerseEntry = NULL;
    verseEntry = vwrViewer->begin;

    while (verseEntry != NULL) {
        lastVerseEntry = verseEntry;
        verseEntry = verseEntry->next;
        VersePtrFree(lastVerseEntry);
    }

    vwrViewer->begin = NULL;
    vwrViewer->totalLines = 0;
}

static SECT1 void FillVerse()
{
    VersePtr verseEntry;
    VersePtr lastVerseEntry;
    ReaderPtr reader;

    reader = &vwrViewer->reader;

    lastVerseEntry = NULL;
    verseEntry = vwrViewer->begin;

    if (NULL == verseEntry) {
        renLanguage = versionLang[vwrViewer->reader.version - 1];
        verseEntry = vwrViewer->begin =
            RdrGetCurrentVerse(reader, vwrViewer->bound.extent.x);
    }
    if (vwrViewer->totalLines <
        (middleBuffer + assumeLen + vwrViewer->begin->lines)
        || lastVerseEntry == NULL) {

        RdrBookmark(reader);

        while (verseEntry != NULL) {
            RdrMoveNextVerse(reader);
            lastVerseEntry = verseEntry;
            verseEntry = verseEntry->next;
        }

        while (lastVerseEntry == NULL
            || vwrViewer->totalLines <
            (middleBuffer + vwrViewer->begin->lines + lastVerseEntry->lines)) {
            renLanguage = versionLang[vwrViewer->reader.version - 1];
            verseEntry = RdrGetCurrentVerse(reader, vwrViewer->bound.extent.x);

            if (verseEntry != NULL) {
                vwrViewer->totalLines += verseEntry->lines;

                if (lastVerseEntry != NULL) {
                    lastVerseEntry->next = verseEntry;
                    verseEntry->prev = lastVerseEntry;
                } else {
                    vwrViewer->begin = verseEntry;
                }

                RdrMoveNextVerse(reader);
                lastVerseEntry = verseEntry;
            } else {
                break;
            }
        }

        RdrReturn(reader);
    } else if (vwrViewer->totalLines >
        (middleBuffer + assumeLen + vwrViewer->begin->lines)) {

        while (verseEntry != NULL) {
            lastVerseEntry = verseEntry;
            verseEntry = verseEntry->next;
        }

        while (vwrViewer->totalLines >
            (middleBuffer + vwrViewer->begin->lines + lastVerseEntry->lines)) {
            verseEntry = lastVerseEntry->prev;
            verseEntry->next = NULL;
            vwrViewer->totalLines -= lastVerseEntry->lines;
            VersePtrFree(lastVerseEntry);
            lastVerseEntry = verseEntry;
        }
    }
}

static SECT1 Boolean movePrevVerse()
{
    VersePtr prev;

    //VersePtr next;
    VersePtr begin;

    RdrMovePrevVerse(&vwrViewer->reader);
    renLanguage = versionLang[vwrViewer->reader.version - 1];
    prev = RdrGetCurrentVerse(&vwrViewer->reader, vwrViewer->bound.extent.x);

    if (prev != NULL) {
        vwrViewer->chapter = prev->chapter;
        vwrViewer->verse = prev->verse;

        begin = vwrViewer->begin;

        prev->next = begin;
        begin->prev = prev;

        vwrViewer->begin = prev;
        vwrViewer->totalLines += prev->lines;

        if (vwrViewer->totalLines >
            (upperBuffer + assumeLen + vwrViewer->begin->lines)) {
            FillVerse();
        }
        return true;
    } else {
        RdrMoveNextVerse(&vwrViewer->reader);
        return false;
    }
}

static SECT1 Boolean MoveNextVerse()
{
    //VersePtr prev;
    VersePtr next;
    VersePtr begin;

    RdrMoveNextVerse(&vwrViewer->reader);
    next = vwrViewer->begin->next;

    if (next != NULL) {
        vwrViewer->chapter = next->chapter;
        vwrViewer->verse = next->verse;

        begin = vwrViewer->begin;

        next->prev = NULL;
        vwrViewer->begin = next;
        vwrViewer->totalLines -= begin->lines;

        VersePtrFree(begin);

        if (vwrViewer->totalLines <
            (lowerBuffer + assumeLen + vwrViewer->begin->lines)) {
            FillVerse();
        }
        return true;
    } else {
        RdrMovePrevVerse(&vwrViewer->reader);
        return false;
    }
}

static SECT1 void setViewerByViewer(ViewerPtr relViewer)
{
    UInt16 versePixels, relVersePixels; //, i;

    //Int16 moveDir;
    Boolean cont;

    vwrMoveValue = -vwrViewer->offset;

    cont = true;
    versePixels = vwrViewer->begin->lines * LINESPACE;
    while (vwrViewer->chapter > relViewer->chapter && cont) {
        cont = movePrevVerse();
        versePixels = vwrViewer->begin->lines * LINESPACE;
        vwrMoveValue -= versePixels;
    }

    cont = true;
    while (vwrViewer->chapter < relViewer->chapter && cont) {
        versePixels = vwrViewer->begin->lines * LINESPACE;
        vwrMoveValue += versePixels;
        cont = MoveNextVerse();
    }

    cont = true;
    while (vwrViewer->verse > relViewer->verse
        && vwrViewer->chapter == relViewer->chapter && cont) {
        cont = movePrevVerse();
        versePixels = vwrViewer->begin->lines * LINESPACE;
        vwrMoveValue -= versePixels;
    }

    cont = true;
    while (vwrViewer->verse < relViewer->verse
        && vwrViewer->chapter == relViewer->chapter && cont) {
        versePixels = vwrViewer->begin->lines * LINESPACE;
        vwrMoveValue += versePixels;
        cont = MoveNextVerse();
    }

    versePixels = vwrViewer->begin->lines * LINESPACE;
    if (vwrViewer->chapter == relViewer->chapter
        && vwrViewer->verse == relViewer->verse && relViewer->begin != NULL) {

        relVersePixels = relViewer->begin->lines * LINESPACE;

        if (relVersePixels != 0) {
            vwrViewer->offset =
                (UInt32) relViewer->offset * (UInt32) versePixels /
                (UInt32) relVersePixels;
        } else {
            vwrViewer->offset = 0;
        }
    } else {
        vwrViewer->offset = 0;
    }
    vwrMoveValue += vwrViewer->offset;

    if (vwrMoveValue < 0) {
        vwrMoveDir = winDown;
        vwrMoveValue = -vwrMoveValue;
    } else {
        vwrMoveDir = winUp;
    }
}

static SECT1 void SetViewerByMove()
{
    Int16 versePixels;
    Int16 scroll;
    Int16 newOffSet;
	Boolean nextVerse;

	nextVerse = true;
	scroll = 0;
    newOffSet = vwrViewer->offset;

    if (vwrMoveDir == winDown) {
        newOffSet -= vwrMoveValue;

        while (newOffSet < 0 && movePrevVerse()) {
            versePixels = vwrViewer->begin->lines * LINESPACE;
            newOffSet += versePixels;
        }

        if (newOffSet < 0) {
            scroll = vwrMoveValue + newOffSet;
            newOffSet = 0;
        } else {
            scroll = vwrMoveValue;
        }
    } else {
        newOffSet += vwrMoveValue;
        versePixels = vwrViewer->begin->lines * LINESPACE;
        while (newOffSet > versePixels && (nextVerse = MoveNextVerse())) {
            newOffSet -= versePixels;
            versePixels = vwrViewer->begin->lines * LINESPACE;
        }

        if (newOffSet > versePixels + 1) {
            scroll = newOffSet - vwrMoveValue;
            newOffSet = versePixels;
        } else {
            scroll = vwrMoveValue;
        }
    }
	if (!nextVerse){
        DoAutoScroll(AUTOSCROLL_OFF);
	} else {
    	vwrViewer->offset = newOffSet;
    	vwrMoveValue = scroll;
	}
}

static SECT1 void drawTextLine(char *textLine, Coord offset)
{
    PointType vwrTextLineTL;
    RotateType oldRotate;

    vwrTextLineTL = vwrViewer->bound.topLeft;
    vwrTextLineTL.y += offset;

    oldRotate = myconfig->rotate;
    myconfig->rotate = ROTATE_ZERO;
    RenDrawLine(textLine, vwrVerse, 0, 0, 300, vwrTextLineTL.y, vwrVBoldEnable,
        vwrViewer->rightAligned, false, 0);
    myconfig->rotate = oldRotate;
}

static SECT1 void refillViewer();


static SECT1 void ClipboardAppendSafe(Char * p)
/* append without commands */
{

    while (*p) {
        Char *q;

        q = p;

        while (*q && *q != COMMAND_CHAR)
            q++;
        if (p < q) {
            ClipboardAppendItem(clipboardText, p, q - p);
        }
        p = q;
        if (*p == COMMAND_CHAR) {
            p++;
            while (*p && *p != COMMAND_CHAR)
                p++;
            if (*p == COMMAND_CHAR)
                p++;
        }
    }
}


void CopyViewerToClipboard(ViewerPtr viewer, Boolean screen, Boolean append,
    Boolean verseNum)
{
    VersePtr verseEntry;
    Boolean cont = true;
    char buf[32];
    char *txtptr;
    UInt16 baseX, baseY, offset;
    int i;
    int j = 0;
    int len;

    vwrViewer = viewer;

    verseEntry = vwrViewer->begin;

    baseX = vwrViewer->bound.topLeft.x;
    baseY = vwrViewer->bound.topLeft.y;

    vwrRedrawTestBound = vwrViewer->bound;
    vwrRedrawTestBound.topLeft.y -= LINESPACE;
    vwrRedrawTestBound.extent.y += LINESPACE;

    while (cont && verseEntry != NULL) {
        if (verseNum) {
            StrPrintF(buf, "(%d:%d) ", verseEntry->chapter, verseEntry->verse);
        } else
            *buf = 0;
        if (!append) {
            ClipboardAddItem(clipboardText, buf, StrLen(buf));
            append = true;
        } else {
            ClipboardAppendItem(clipboardText, buf, StrLen(buf));
        }

        for (i = 0; i < verseEntry->lines; i++) {
            txtptr = verseEntry->textLines[i];
            if (*txtptr == 's')
                txtptr++;
            txtptr++;

            len = StrLen(txtptr);
            if (len) {
                if (vwrViewer->reader.decoder.sepChar != 0)
                    ClipboardAppendSafe(txtptr);
                else
                    ClipboardAppendItem(clipboardText, txtptr, len);
                //ClipboardAppendItem(clipboardText, " ", 1);
            } else {
                ClipboardAppendItem(clipboardText, "\n", 1);
            }

            offset = j * LINESPACE - vwrViewer->offset;

            if (cont) {
                if (!screen)
                    cont = false;
                if (!RctPtInRectangle(baseX, baseY + offset,
                        &vwrRedrawTestBound))
                    cont = false;
            }

            j++;
        }
        verseEntry = verseEntry->next;
    }
}

/* Draw the text */
static SECT1 void drawViewer(Boolean erase)
{
    VersePtr verseEntry;
    UInt16 i, j;
    UInt16 baseX, baseY, offset;
    Boolean drawn, cont, hilite;
    IndexedColorType color;

    if (renSkip)
        return;

    hilite = false;
    baseX = vwrViewer->bound.topLeft.x;
    baseY = vwrViewer->bound.topLeft.y;

    vwrVBoldEnable = vwrViewer->reader.decoder.sepChar == 0;

    renSepChar = vwrViewer->reader.decoder.sepChar;

    RotSetClip(&(vwrViewer->bound));

    if (erase)
        RotEraseRectangle(&vwrRedrawBound, 0);

    vwrRedrawTestBound.topLeft.y -= LINESPACE;
    vwrRedrawTestBound.extent.y += LINESPACE;

    verseEntry = vwrViewer->begin;

    BmkInitHighlighting(vwrViewer, verseEntry);

    drawn = false;
    cont = true;
    j = 0;

    renLanguage = versionLang[vwrViewer->reader.version - 1];

    while (cont && verseEntry != NULL) {
        vwrVerse = verseEntry->verse;

        if (drawn && verseEntry->lines)
            hilite = BmkHighlightVerse(vwrViewer, verseEntry, &color);

        for (i = 0; i < verseEntry->lines; i++) {
            offset = j * LINESPACE - vwrViewer->offset;

            if (RctPtInRectangle(baseX, baseY + offset, &vwrRedrawTestBound)) {
                if (!drawn) {
                    hilite = BmkHighlightVerse(vwrViewer, verseEntry, &color);
                }

                RenDrawLine(verseEntry->textLines[i], vwrVerse,
                    verseEntry->chapter, baseX, baseY + offset,
                    vwrViewer->bound.extent.x, vwrVBoldEnable,
                    vwrViewer->rightAligned, hilite, color);
                if (renSkip)
                    break;
                drawn = true;

            } else {
                if (drawn) {
                    cont = false;
                }
            }

            j++;
        }
        verseEntry = verseEntry->next;
    }

    WinResetClip();
}

static SECT1 void scrollViewer()
{
    if (vwrMoveValue > 0) {
        RotSetClip(&(vwrViewer->bound));
        RotScrollRectangle(&(vwrViewer->bound), vwrMoveDir, vwrMoveValue,
            &vwrRedrawBound);

        vwrRedrawTestBound = vwrRedrawBound;

        drawViewer(true);
        WinResetClip();
    }
}

static SECT1 void drawMessage(UInt16 messageID)
{
    MemHandle messageHandle;
    char *messagePtr;
    char *messageNPtr;

    messageHandle = DmGetResource('tSTR', messageID);
    messagePtr = MemHandleLock(messageHandle);
    messageNPtr = MemPtrNew(StrLen(messagePtr) + 2);
    if (!messageNPtr)
        lowMem("loading str resource");
    messageNPtr[0] = 'd';
    StrCopy(&messageNPtr[1], messagePtr);

    drawTextLine(messageNPtr, LINESPACE);

    MemHandleUnlock(messageHandle);
    MemPtrFree(messageNPtr);
}

static SECT1 void refillViewer()
{
    vwrRedrawBound = vwrViewer->bound;
    vwrRedrawTestBound = vwrViewer->bound;

    //debugmsg("clearing Verse");
    clearVerse();

    if (vwrViewer->version != 0 && !InfGetCopyProtected(vwrViewer->version)) {
        if (RdrSeekVerse(&(vwrViewer->reader), vwrViewer->version,
                vwrViewer->book, vwrViewer->chapter, vwrViewer->verse)) {

            vwrViewer->rightAligned = InfGetRightAligned(vwrViewer->version);
            //debugmsg("filling Verse");
            FillVerse();
            vwrViewer->enabled = true;
        } else {
            drawMessage(strBookNotFound);
            vwrViewer->enabled = false;
        }
    } else {
        RotEraseRectangle(&vwrRedrawBound, 0);

        drawMessage(strCannotReadBible);
        vwrViewer->enabled = false;
    }
}

// public functions

void VwrOpenViewer(ViewerPtr viewer)
{
    //UInt16 error;
    //char sepChar;

    if (viewer->begin != NULL) {
        vwrViewer = viewer;
        clearVerse();
    }

    viewer->totalLines = 0;
    viewer->begin = NULL;
    RdrOpenReader(&(viewer->reader));
};

void VwrCloseViewer(ViewerPtr viewer)
{
    RdrCloseReader(&(viewer->reader));
    vwrViewer = viewer;
    clearVerse();
}

void VwrScrollViewer(ViewerPtr viewer, WinDirectionType moveDir,
    Coord moveValue)
{
    if (viewer->enabled) {
        vwrViewer = viewer;
        vwrMoveDir = moveDir;
        vwrMoveValue = moveValue;
        SetViewerByMove();
        scrollViewer();
        FillVerse();
    }
}

void VwrRelScrollViewer(ViewerPtr viewer, ViewerPtr relViewer)
{
    if (viewer->enabled) {
        vwrViewer = viewer;

        setViewerByViewer(relViewer);
        scrollViewer();
        FillVerse();
    }
}

void VwrRedrawViewer(ViewerPtr viewer, Boolean erase)
{
    if (!viewer) {
        //debugmsg("Redrawing NULL viewer!");
        return;
    }

    vwrViewer = viewer;

    //debugmsg("refilling Viewer");
    refillViewer();
    if (vwrViewer->enabled) {
        //debugmsg("drawing Viewer");
        drawViewer(erase);
    }
    //debugmsg("finished refilling Viewer");
}

void VwrRelRedrawViewer(ViewerPtr viewer, ViewerPtr relViewer, Boolean refresh)
{
    vwrViewer = viewer;

    refillViewer();
    if (vwrViewer->enabled) {
        if (refresh)
            setViewerByViewer(relViewer);
        drawViewer(refresh);
    }
}

void VwrCopyFromViewer(ViewerPtr viewer, UInt16 x, UInt16 y)
{
    vwrViewer = viewer;

    refillViewer();
    drawViewer(false);
}
