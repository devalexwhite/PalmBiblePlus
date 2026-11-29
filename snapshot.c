/* $Id: snapshot.c,v 1.18 2007/12/17 01:57:21 arpruss Exp $ */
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
#include "PalmBible.h"
#include "Palmbible_res.h"
//#include "snapshot.h"

DmOpenRef snapshotDB;
extern UInt16 *versionChecksums;
UInt16 versionCount;

#define ADD_NEW_RECORD    0x8000
#define CURRENT_BOOK      0x7FFF

typedef union {
    SnapshotType s;
    NavSnapshotType ns;
    SearchSnapshotType ss;
} AllShots;

static AllShots curr;
static UInt16 currSize;
static UInt16 snapshotPrevForm;

static SECT1 UInt16 findVersion(UInt16 sum)
{
    UInt16 i;

    for (i = versionCount; i; i--) {
        if (versionChecksums[i - 1] == sum)
            break;
    }
    return i;
}

static SECT1 UInt16 checksum(UInt16 loc, const char *str)
{
    UInt16 ret;
    UInt16 count, curr;

    ret = count = 0;

    while ((curr = *str)) {
        count = (count + 1) & 0x00ff;
        curr = (curr ^ count) << (count & 15);
        ret = (ret + curr) & 0x07ff;
        str++;
    }

    ret |= (loc & 31) << 11;

    return ret;
}

static SECT1 void PopulateSearchSnapshot(SearchSnapshotType * ss)
{
    char *search = MemHandleLock(searchTextHandle);

    ss->searchFrom = searchFrom;
    ss->searchTo   = searchTo;
    ss->searchMode = searchMode;

    MemSet(ss->searchFor, maxSearchLen, 0);
    StrNCopy(ss->searchFor, search, maxSearchLen);
    MemHandleUnlock(searchTextHandle);
}

static SECT1 void PopulateNavSnapshot(NavSnapshotType * ns)
{
    ns->version = versionChecksums[upperViewer.version - 1];
    ns->book = upperViewer.book;
    ns->chapter = upperViewer.chapter;
    ns->verse = upperViewer.verse;
    ns->offset = upperViewer.offset;
    ns->version2 = versionChecksums[lowerViewer.version - 1];
    ns->dualView = dualView;
}

void SnpOpenSnapshots()
{
    ListContainPtr versionList;
    int i;

    snapshotDB = DmxOpenConfig("PBLPSnapshot");

    versionList = InfGetVersionList();
    versionCount = versionList->totalValue;
    for (i = 0; i < versionCount; i++)
        versionChecksums[versionList->numList[i] - 1] =
            checksum(versionList->numList[i] - 1, versionList->nameList[i]);
    ListPtrFree(versionList);
}

void SnpCloseSnapshots()
{
    DmCloseDatabase(snapshotDB);
}

void SnpSelectSnapshot(UInt16 recnum, int type)
{
    if (recnum & ADD_NEW_RECORD) {
        UInt16 total;

        //UInt16 cbsz, size;
        //MemHandle clpHandle;
        //void *clpPtr;

        total = DmNumRecords(snapshotDB);
        recnum ^= ADD_NEW_RECORD;
        if (recnum == total) {
            switch (type) {
                case SNAPSHOT_TYPE_NAVIGATE:
                    currSize = sizeof(NavSnapshotType);
                    snapshotPrevForm = frmMain;
                    break;
                case SNAPSHOT_TYPE_SEARCH:
                    currSize = sizeof(SearchSnapshotType);
                    snapshotPrevForm = frmSearch;
                    break;
                default:
                    currSize = 0;
                    break;
            }

            curr.s.type = type;
            /// PRELIMINARY
            MemSet(curr.s.name, maxNameLength, 0);
#ifdef USE_NAME_FORM
            FrmPopupForm(frmSnapshotName);
#else

#if 0
            clpHandle = ClipboardGetItem(clipboardText, &cbsz);
            if (cbsz >= maxNameLength)
                cbsz = maxNameLength - 1;
            if (cbsz) {
                clpPtr = MemHandleLock(clpHandle);
                MemMove(curr.s.name, clpPtr, cbsz);
                MemHandleUnlock(clpHandle);
            }
            /// PRELIMINARY
#endif

            alertOpen = true;
            if (!FrmCustomResponseAlert(altSnapshotName, "", "",
                    "", curr.s.name, maxNameLength - 1, NULL))
                DmxAddRecord(snapshotDB, dmMaxRecordIndex, &curr, currSize);
            alertOpen = false;
#endif
        } else {
            DmRemoveRecord(snapshotDB, recnum);
        }
    } else if (recnum == CURRENT_BOOK) {
        searchTo.book = searchFrom.book = upperViewer.book;
        searchFrom.chapter = searchFrom.verse = 1;

        searchTo.chapter = InfGetTotalChapter(searchVersion, searchTo.book);
        searchTo.verse = InfGetTotalVerse(searchVersion, searchTo.book,
            searchTo.chapter);
        FrmDrawForm(currentForm);
    } else {
        AllShots *rec;
        char *search;

        rec = DmxLockRecord(snapshotDB, recnum);

        switch (rec->s.type) {
            case SNAPSHOT_TYPE_NAVIGATE:{
				UInt16 lversion, version;

                // validate?
                if ((lversion = findVersion(rec->ns.version)) &&
					 (version = findVersion(rec->ns.version2)) ) {

					UInt16 book, chapter, verse;
					Boolean dualChk;

					book = rec->ns.book;
					chapter = rec->ns.chapter;
					verse = rec->ns.verse;
					dualChk = true;
					if (rec->ns.dualView && lowerViewer.version != lversion){
						dualChk = false;
					}
					if (!(dualChk && upperViewer.version == version &&
							upperViewer.book == book &&
							upperViewer.chapter == chapter &&
							upperViewer.verse == verse)){

						HtyPushHistory();
						upperViewer.version = findVersion(rec->ns.version);
                    	upperViewer.book = rec->ns.book;
                    	upperViewer.chapter = rec->ns.chapter;
                    	upperViewer.verse = rec->ns.verse;
                    	upperViewer.offset = rec->ns.offset;
                    	lowerViewer.version = findVersion(rec->ns.version2);
                    	dualView = rec->ns.dualView;
                		UpdateMain();
					}
                } else {
                    DmxUnlockRecord();
                    DmRemoveRecord(snapshotDB, recnum);
                    return;
                }
				}
                break;
            case SNAPSHOT_TYPE_SEARCH:
                searchFrom = rec->ss.searchFrom;
                searchTo = rec->ss.searchTo;
                searchMode = rec->ss.searchMode;

                if (rec->ss.searchFor[0]) {
                    search = MemHandleLock(searchTextHandle);
                    MemMove(search, rec->ss.searchFor, maxSearchLen);
                    MemHandleUnlock(searchTextHandle);
                }

                FrmDrawForm(currentForm);
                break;
            default:
                break;
        }

        DmxUnlockRecord();
    }
}

ListContainPtr SnpGetSnapshotList(int type)
{
    ListContainPtr snapshotList;
    UInt16 i, j, count, total, cmpamt, match;
    AllShots *rec;

    match = total = DmNumRecords(snapshotDB);
    count = 1;
    j = 0;

    switch (type) {
        case SNAPSHOT_TYPE_NAVIGATE:
            PopulateNavSnapshot(&curr.ns);
            cmpamt = sizeof(NavSnapshotType) - sizeof(SnapshotType);
            break;
        case SNAPSHOT_TYPE_SEARCH:
            PopulateSearchSnapshot(&curr.ss);
            cmpamt = sizeof(SearchSnapshotType) - sizeof(SnapshotType);
            count++;            //current book
            break;
        default:
            return NULL;
            break;
    }

    for (i = 0; i < total; i++) {
        rec = DmxLockRecord(snapshotDB, i);
        if (rec->s.type != type)
            goto next;

        if (!MemCmp(rec->s.extra, curr.s.extra, cmpamt))
            match = i;

        count++;

      next:
        DmxUnlockRecord();
    }

    snapshotList = ListPtrNew(count);

    switch (type) {
        case SNAPSHOT_TYPE_SEARCH:
            snapshotList->numList[j] = CURRENT_BOOK;
            writeString(strCurrBook, &snapshotList->nameList[j]);
            j++;
            break;
        default:
            break;
    }

    for (i = 0; i < total; i++) {
        rec = DmxLockRecord(snapshotDB, i);
        if (rec->s.type != type)
            goto next2;

        snapshotList->numList[j] = i;
        snapshotList->nameList[j] = MemPtrNew(StrLen(rec->s.name) + 1);
        if (!snapshotList->nameList[j])
            lowMem("snapshot name");
        StrCopy(snapshotList->nameList[j], rec->s.name);
        j++;

      next2:
        DmxUnlockRecord();
    }

    snapshotList->numList[j] = ADD_NEW_RECORD | match;
    if (match == total) {
        writeString(strAddSnapshot, &snapshotList->nameList[j]);
    } else {
        writeString(strDelSnapshot, &snapshotList->nameList[j]);
    }

    return snapshotList;
}


#ifdef USE_NAME_FORM
static MemHandle fsnSnapname = NULL;

static SECT1 void clearSnapname()
{
    char *ptr;

    if (fsnSnapname) {
        setField(fldSnapshotName, NULL);
        ptr = MemHandleLock(fsnSnapname);
        StrNCopy(curr.s.name, ptr, maxNameLength);
        MemHandleUnlock(fsnSnapname);
        MemHandleFree(fsnSnapname);
        fsnSnapname = NULL;
        DmxAddRecord(snapshotDB, dmMaxRecordIndex, &curr, currSize);
    }
}


static SECT1 Boolean frmSnapshotName_OnOpen(EventPtr event)
{
    char *ptr;

    currentForm = FrmGetActiveForm();
    FrmDrawForm(currentForm);

    fsnSnapname = MemHandleNew(maxNameLength);
    if (!fsnSnapname)
        lowMem("snapshot naming buffer");

    ptr = MemHandleLock(fsnSnapname);
    *ptr = '\0';
    MemHandleUnlock(fsnSnapname);
    setField(fldSnapshotName, fsnSnapname);
}

static SECT1 Boolean frmSnapshotName_OnClose(EventPtr event)
{
    clearSnapname();
}

Boolean frmSnapshotName_HandleEvent(EventPtr event)
{
    Boolean handled = false;

    switch (event->eType) {
        case frmOpenEvent:
            handled = frmSnapshotName_OnOpen(event);
            break;
        case frmCloseEvent:
            handled = frmSnapshotName_OnClose(event);
            break;
        case ctlSelectEvent:
            clearSnapname();
            FrmReturnToForm(snapshotPrevForm);
            break;
    }

    return handled;
}
#endif
