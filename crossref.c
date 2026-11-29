/* $Id: crossref.c,v 1.23 2005/12/12 17:40:42 yihchun Exp $ */
/*****************************************************************************

    Bible+
    Copyright (C) 2003 Yih-Chun Hu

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

*****************************************************************************/

#include <PalmOS.h>
#include <VFSMgr.h>
#include "PalmBible.h"
#include "PalmBible_Res.h"
#include "unzip.h"
#include "zfile.h"

static ZFileRef xrefFile;
static Boolean xrefInit = false;
static UInt32 xrefLoc;
static MemHandle xrefHand;
static void *xrefRec;
static UInt16 xrefRecLoc;
static UInt16 recordSize;

static SECT1 void cardInitXrefDB(UInt16 volRefNum,const char *path)
{
    UInt32 fType, fCreator;

    if (ZOpen(&xrefFile, 0, NULL, volRefNum, path, READ_ONLY))
        return;

    if (ZInfo(&xrefFile, NULL, NULL, NULL, &fType, &fCreator) ||
        fType != 'xref' || fCreator != 'PBLP') {
        ZClose(&xrefFile);
        return;
    }
    xrefInit = true;
}

static SECT1 UInt32 getBookLoc(UInt16 book)
{
    int i;
    UInt32 *rec;
    UInt32 ret = 0;
    MemHandle handle;

    handle = ZGetRecord(&xrefFile, 0);
    if (handle == NULL)
        lowMem("getting VFS record (xref)");
    rec = MemHandleLock(handle);

    for (i = 0; i < *rec; i++)
        if (book == rec[i * 2 + 1]) {
            ret = rec[i * 2 + 2];
            break;
        }

    MemHandleUnlock(handle);
    ZReleaseRecord(&xrefFile, handle);

    return ret;
}

#define MAKE_READ_VALUE(type, size) 	{				\
        if ( ( offset / recordSize ) + 1 != xrefRecLoc ) {              \
	    MemHandleUnlock( xrefHand );                                \
	    ZReleaseRecord( &xrefFile, xrefHand );                      \
	    xrefRecLoc = ( offset / recordSize ) + 1;                   \
            xrefHand = ZGetRecord( &xrefFile, xrefRecLoc );\
            if ( xrefHand == NULL )                                     \
                lowMem("getting VFS record (xref)");                    \
            xrefRec = MemHandleLock(xrefHand);		                \
        }                                                               \
	return ( ( type* )xrefRec )[(offset % recordSize)/size]; }

static SECT1 UInt32 readValue(UInt32 offset) MAKE_READ_VALUE(UInt32, 4)

static SECT1 UInt16 readValue16(UInt32 offset) MAKE_READ_VALUE(UInt16, 2)

static SECT1 UInt8 readValue8(UInt32 offset) MAKE_READ_VALUE(UInt8, 1)

SECT4 void xrefOpen()
{
    DmOpenRef xrefDB;

    if (GET_FLAG_NO_XREF())
        return;

    xrefDB = DmOpenDatabaseByTypeCreator('xref', 'PBLP', dmModeReadOnly);
    if (!xrefDB) {
        cardInitXrefDB(xrefVolRefNum,xrefVFSPath);
    } else {
        xrefInit = true;
        ZFileRefMake(&xrefFile, xrefDB, NULL);
    } 
    if (xrefInit) {
        xrefHand = ZGetRecord(&xrefFile, 1);
        if (xrefHand == NULL)
            lowMem("getting VFS record (xref init)");
        xrefRec = MemHandleLock(xrefHand);

        xrefRecLoc = 1;

        recordSize = MemHandleSize(xrefHand);
    }
}

SECT4 void xrefClose()
{
    if (xrefInit) {
        MemHandleUnlock(xrefHand);
        ZReleaseRecord(&xrefFile, xrefHand);
        ZClose(&xrefFile);
        xrefInit = false;
    }
}

SECT4 ListContainPtr xrefMakeList(UInt16 book, UInt16 chap, UInt16 verse)
{
    ListContainPtr xrefList;
    UInt32 loc;
    UInt32 len, i;
    UInt16 bk, ch, vs;
    char *formattedVerse;

    if (!xrefInit)
        return NULL;

    loc = getBookLoc(book);

    if (!loc || readValue(loc) < chap)
        return NULL;

    loc = readValue(loc + chap * 4);
    if (readValue(loc) < verse)
        return NULL;

    len = readValue(loc + verse * 4 + 4);
    xrefLoc = loc = readValue(loc + verse * 4);
    len = (len - loc) / 4;

    if (!len)
        return NULL;

    xrefList = ListPtrNew(len);
    for (i = 0; i < len; i++) {
        bk = readValue16(loc);
        loc += 2;
        ch = readValue8(loc++);
        vs = readValue8(loc++);

        formattedVerse = InfGetSimpleFormattedVerse(upperViewer.version,
            bk, ch, vs);

        if (formattedVerse) {
            xrefList->nameList[i] = formattedVerse;
        } else {
            xrefList->nameList[i] = MemPtrNew(9);
            if (!xrefList->nameList[i])
                lowMem("allocating crossref list");
            StrCopy(xrefList->nameList[i], "--------");
        }

        xrefList->numList[i] = i;
    }

    return xrefList;
}

SECT4 void xrefGoto(Int16 point)
{
    UInt32 loc = xrefLoc + 4 * point;

    if (!InfGetBookRecordIndex(upperViewer.version, readValue16(loc)))
        return;

    if (InfGetTotalChapter(upperViewer.version, readValue16(loc)) <
        readValue8(loc + 2))
        return;

    if (InfGetTotalVerse(upperViewer.version, readValue16(loc),
            readValue8(loc + 2)) < readValue8(loc + 3))
        return;

    HtyPushHistory();
    upperViewer.book = readValue16(loc);
    upperViewer.chapter = readValue8(loc + 2);
    upperViewer.verse = readValue8(loc + 3);
    upperViewer.offset = 0;

    UpdateMain();
}
