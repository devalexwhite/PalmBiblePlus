/*
 * $Id: bookmark.c,v 1.24 2006/10/05 19:05:59 rramirez Exp $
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
#include "PalmBible.h"
#include "Palmbible_Res.h"

static DmOpenRef bookmarkDB;
extern UInt16 currentBookmarkCategory;


DmOpenRef getBookmarkDB()
{
    return bookmarkDB;
}

static SECT1 Int16 compareValue(UInt16 value1, UInt16 value2)
{
    if (value1 < value2) {
        return -1;
    } else if (value1 > value2) {
        return 1;
    } else {
        return 0;
    }
}

static SECT1 Int16 compareBookmark(void *rec1, void *rec2, Int16 other,
    SortRecordInfoPtr rec1SortInfo, SortRecordInfoPtr rec2SortInfo,
    MemHandle appInfoH)
{
    Int16 result;
    BookmarkPtr bm1, bm2;

    bm1 = rec1;
    bm2 = rec2;

    result = compareValue(bm1->book, bm2->book);
    if (result == 0) {
        result = compareValue(bm1->chapter, bm2->chapter);
        if (result == 0) {
            result = compareValue(bm1->verse, bm2->verse);
        }
    }

    return result;
}

// Public Functions

typedef struct {
    AppInfoType appInfo;
    UInt16 myCustomAppInfo;
} MyAppInfoType;

void BmkOpenBookmark()
{
    Err error = errNone;
    UInt16 cardNo;
    UInt16 attrib;
    MemHandle h;
    LocalID dbID;
    LocalID appInfoID;
    MyAppInfoType *appInfoP;

    // Create the database.
    //debugmsg("creating");
    error = DmCreateDatabase(0, "PBLPBookmarks", 'PBLP', 'bkmk', false);
    if (error == dmErrAlreadyExists) {
        bookmarkDB =
            DmOpenDatabaseByTypeCreator('bkmk', 'PBLP', dmModeReadWrite);
        DmOpenDatabaseInfo(bookmarkDB, &dbID, NULL, NULL, &cardNo, NULL);
        DmDatabaseInfo(cardNo, dbID, NULL, &attrib, NULL, NULL, NULL,
            NULL, NULL, NULL, NULL, NULL, NULL);
        attrib |= dmHdrAttrBackup;
        DmSetDatabaseInfo(cardNo, dbID, NULL, &attrib, NULL, NULL, NULL,
            NULL, NULL, NULL, NULL, NULL, NULL);
        return;
    }

    if (error)
        return;

    // Open the database.
    //debugmsg("opening");
    bookmarkDB = DmOpenDatabaseByTypeCreator('bkmk', 'PBLP', dmModeReadWrite);

    // Get database local ID and card number. We need these to
    // initialize app info block.
    //debugmsg("gettingid");
    if (DmOpenDatabaseInfo(bookmarkDB, &dbID, NULL, NULL, &cardNo, NULL))
        return;

    // Allocate app info in storage heap.
    //debugmsg("heap alloc");
    h = DmNewHandle(bookmarkDB, sizeof(MyAppInfoType));
    if (!h)
        return;

    // Associate app info with database.
    //debugmsg("assoc");
    appInfoID = MemHandleToLocalID(h);
    DmDatabaseInfo(cardNo, dbID, NULL, &attrib, NULL, NULL, NULL,
        NULL, NULL, NULL, NULL, NULL, NULL);
    attrib |= dmHdrAttrBackup;
    DmSetDatabaseInfo(cardNo, dbID, NULL, &attrib, NULL, NULL, NULL,
        NULL, NULL, &appInfoID, NULL, NULL, NULL);

    // Initialize app info block to 0.
    //debugmsg("zero appinfo");
    appInfoP = MemHandleLock(h);
    DmSet(appInfoP, 0, sizeof(MyAppInfoType), 0);

    // Initialize the categories.
    //debugmsg("catinit");
    CategoryInitialize((AppInfoPtr) appInfoP, catBookmarks);

    // Unlock the app info block.
    //debugmsg("unlock");
    MemPtrUnlock(appInfoP);
}

void BmkCloseBookmark()
{
    DmCloseDatabase(bookmarkDB);
}

ListContainPtr BmkGetBookmarkList()
{
    ListContainPtr bookmarkList;
    BookmarkPtr bookmarkPtr;
    UInt16 totalBookmark;
    char *formattedVerse;
    UInt16 i, j, attr;

    j = 0;

    totalBookmark = DmNumRecords(bookmarkDB);
    if (currentBookmarkCategory == dmAllCategories) {
        bookmarkList = ListPtrNew(totalBookmark);
    } else {
        for (i = 0; i < totalBookmark; i++) {
            DmRecordInfo(bookmarkDB, i, &attr, NULL, NULL);
            if ((attr & dmRecAttrCategoryMask) == currentBookmarkCategory)
                j++;
        }
        bookmarkList = ListPtrNew(j);
        j = 0;
    }

    if (totalBookmark > 0) {
        DmQuickSort(bookmarkDB, &compareBookmark, 0);
    }

    for (i = 0; i < totalBookmark; i++) {
        if (currentBookmarkCategory != dmAllCategories) {
            DmRecordInfo(bookmarkDB, i, &attr, NULL, NULL);
            if ((attr & dmRecAttrCategoryMask) != currentBookmarkCategory)
                continue;
        }

        bookmarkPtr = DmxLockRecord(bookmarkDB, i);

        if (MemPtrSize(bookmarkPtr) == sizeof(BookmarkType)) {
            formattedVerse =
                InfGetComplexFormattedVerse(upperViewer.version,
                bookmarkPtr->book, bookmarkPtr->chapter, bookmarkPtr->verse);
        } else {
            formattedVerse =
                InfGetSimpleFormattedVerse(upperViewer.version,
                bookmarkPtr->book, bookmarkPtr->chapter, bookmarkPtr->verse);
        }

        bookmarkList->numList[j] = i;

        if (formattedVerse != NULL) {
            bookmarkList->nameList[j] = formattedVerse;
            if (MemPtrSize(bookmarkPtr) > sizeof(BookmarkType)) {
                int fvl = StrLen(formattedVerse);
                int ovr = MemPtrSize(bookmarkPtr) - sizeof(BookmarkType);
                int sz = 4 + fvl + ovr;
                char *tmp;

                if ((tmp = StrChr(bookmarkPtr->comment, '\n'))) {
                    ovr = tmp - bookmarkPtr->comment;
                    sz = 4 + fvl + ovr;
                }

                bookmarkList->nameList[j] = MemPtrNew(sz);
                if (!bookmarkList->nameList[j])
                    lowMem("allocating bookmark list");
                bookmarkList->nameList[j][sz - 1] = 0;
                StrCopy(bookmarkList->nameList[j], formattedVerse);
                StrCopy(&bookmarkList->nameList[j][fvl], " - ");
                StrNCopy(&bookmarkList->nameList[j][fvl + 3],
                    bookmarkPtr->comment, ovr);
                MemPtrFree(formattedVerse);
            }
        } else {
            bookmarkList->nameList[j] = MemPtrNew(9);
            if (!bookmarkList->nameList[j])
                lowMem("allocating bookmark list");
            StrCopy(bookmarkList->nameList[j], "--------");
        }

        j++;

        DmxUnlockRecord();
    }

    return bookmarkList;
}

void BmkExportBookmarks()
{
    ListContainPtr bookmarkList = BmkGetBookmarkList();
    MemHandle memoRec;
    BookmarkPtr bookmarkPtr;
    UInt16 recIndex = dmMaxRecordIndex;
    UInt16 pos, i, size;
    void *dstP;
    DmOpenRef memoDB;
    char loc[25];

    memoDB = DmOpenDatabaseByTypeCreator('DATA', sysFileCMemo, dmModeReadWrite);
	if (!memoDB) {
		return;
	}

    memoRec = DmNewRecord(memoDB, &recIndex, 1);
    dstP = MemHandleLock(memoRec);
    DmWrite(dstP, 0, "?", 1);
    MemHandleUnlock(memoRec);
    pos = 0;

    for (i = 0; i < bookmarkList->totalValue; i++) {
        bookmarkPtr = DmxLockRecord(bookmarkDB, bookmarkList->numList[i]);
        StrPrintF(loc, "%d,%d,%d,", bookmarkPtr->book,
            bookmarkPtr->chapter, bookmarkPtr->verse);
        size = StrLen(loc);
        memoRec = DmResizeRecord(memoDB, recIndex, pos + size);
        dstP = MemHandleLock(memoRec);
        DmWrite(dstP, pos, loc, size);
        MemHandleUnlock(memoRec);
        pos += size;
        DmxUnlockRecord();

        size = StrLen(bookmarkList->nameList[i]) + 1;
        memoRec = DmResizeRecord(memoDB, recIndex, pos + size+1);
        dstP = MemHandleLock(memoRec);

        DmWrite(dstP, pos, bookmarkList->nameList[i], size - 1);
        DmWrite(dstP, pos + size - 1, "\n\0", 2);

        MemHandleUnlock(memoRec);
        pos += size;
    }

    DmReleaseRecord(memoDB, recIndex, true);
    DmCloseDatabase(memoDB);
    ListPtrFree(bookmarkList);
}

UInt16 BmkAddBookmark(UInt16 book, UInt16 chapter, UInt16 verse)
{
    BookmarkType bookmarkRecord;
    UInt16 bookmarkIndex, attr;

    bookmarkRecord.book = book;
    bookmarkRecord.chapter = chapter;
    bookmarkRecord.verse = verse;
    //bookmarkRecord.commentLen = 0;

    bookmarkIndex = DmNumRecords(bookmarkDB);   //dmMaxRecordIndex;
    DmxAddRecord(bookmarkDB, bookmarkIndex, &bookmarkRecord,
        sizeof(BookmarkType));
    if (currentBookmarkCategory != dmAllCategories) {
        DmRecordInfo(bookmarkDB, bookmarkIndex, &attr, NULL, NULL);
        attr = (attr & ~dmRecAttrCategoryMask) | currentBookmarkCategory;
        DmSetRecordInfo(bookmarkDB, bookmarkIndex, &attr, NULL);
    }

    return bookmarkIndex;
}

void BmkDelBookmark(UInt16 bookmark)
{
    DmRemoveRecord(bookmarkDB, bookmark);
}

Boolean BmkHandlePaste(UInt16 bookmark)
{
    MemHandle bkmHandle;
    MemHandle clpHandle;
    void *bkmPtr;
    void *clpPtr;
    UInt32 sz;
    UInt16 length;

    // get clipboard text
    clpHandle = ClipboardGetItem(clipboardText, &length);
    if (!clpHandle || !length)
        return true;

    // get bookmark handle and length
    bkmHandle = DmGetRecord(bookmarkDB, bookmark);
    sz = MemHandleSize(bkmHandle);

    // resize the record
    bkmHandle = DmResizeRecord(bookmarkDB, bookmark, sz + length);

    // lock records and write
    bkmPtr = MemHandleLock(bkmHandle);
    clpPtr = MemHandleLock(clpHandle);
    DmWrite(bkmPtr, sz, clpPtr, length);

    // Clean up locks
    MemHandleUnlock(bkmHandle);
    MemHandleUnlock(clpHandle);
    DmReleaseRecord(bookmarkDB, bookmark, false);

    return true;
}

Boolean BmkHandleCopy(UInt16 bookmark)
{
    MemHandle handle;
    UInt32 sz;
    BookmarkType *ptr;

    handle = DmGetRecord(bookmarkDB, bookmark);
    sz = MemHandleSize(handle) - sizeof(BookmarkType);
    ptr = MemHandleLock(handle);
    ptr++;
    ClipboardAddItem(clipboardText, ptr, sz);
    MemHandleUnlock(handle);
    DmReleaseRecord(bookmarkDB, bookmark, false);

    return true;
}

Boolean BmkHandleKey(UInt16 bookmark, EventPtr evt)
{
    MemHandle handle;
    UInt32 sz;
    void *ptr;
    char c = evt->data.keyDown.chr & 0xff;

    if (evt->data.keyDown.chr & ~0xff)
        return false;

    handle = DmGetRecord(bookmarkDB, bookmark);
    sz = MemHandleSize(handle);

    if (evt->data.keyDown.chr == backspaceChr) {
        if (sz > sizeof(BookmarkType))
            handle = DmResizeRecord(bookmarkDB, bookmark, sz - 1);
    } else {
        handle = DmResizeRecord(bookmarkDB, bookmark, sz + 1);
        ptr = MemHandleLock(handle);
        DmWrite(ptr, sz, &c, 1);
        MemHandleUnlock(handle);
    }

    DmReleaseRecord(bookmarkDB, bookmark, false);

    return true;
}

BookmarkType BmkGetBookmark(UInt16 bookmark)
{
    BookmarkType bookmarkRecord;
    BookmarkPtr bookmarkPtr;

    bookmarkPtr = DmxLockRecord(bookmarkDB, bookmark);
    bookmarkRecord = *bookmarkPtr;
    DmxUnlockRecord();

    return bookmarkRecord;
}

static UInt16 bmkAnnoteEdit;

void BmkEditAnnotation(UInt16 bookmark)
{
    bmkAnnoteEdit = bookmark;
    FrmPopupForm(frmAnnoteEdit);
}

void BmkSetAnnotation(const char *txt)
{
    MemHandle bkmHandle;
    void *bkmPtr;
    UInt32 sz;
    UInt16 length;

    length = StrLen(txt);
    bkmHandle = DmGetRecord(bookmarkDB, bmkAnnoteEdit);

    sz = sizeof(BookmarkType);
    bkmHandle = DmResizeRecord(bookmarkDB, bmkAnnoteEdit, sz + length);

    bkmPtr = MemHandleLock(bkmHandle);
    DmWrite(bkmPtr, sz, txt, length);

    MemHandleUnlock(bkmHandle);
    DmReleaseRecord(bookmarkDB, bmkAnnoteEdit, false);
}

void BmkGetAnnotation(char *txt)
{
    MemHandle handle;
    UInt32 sz;
    BookmarkType *ptr;

    handle = DmGetRecord(bookmarkDB, bmkAnnoteEdit);
    sz = MemHandleSize(handle) - sizeof(BookmarkType);
    ptr = MemHandleLock(handle);
    ptr++;
    if (sz > MAX_MEMO_SIZE)
        sz = MAX_MEMO_SIZE;
    MemMove(txt, ptr, sz);
    txt[sz] = '\0';
    MemHandleUnlock(handle);
    DmReleaseRecord(bookmarkDB, bmkAnnoteEdit, false);
}

#if 0
void BmkInitHighlighting(ViewerPtr vwrViewer, VersePtr vrs)
{
    return;
}

Boolean BmkHighlightVerse(ViewerPtr vwrViewer, VersePtr vrs)
{
    Boolean ret = false;
    BookmarkPtr bookmarkPtr;
    UInt16 totalBookmark;
    UInt16 i;

    totalBookmark = DmNumRecords(bookmarkDB);
    for (i = 0; i < totalBookmark; i++) {

        bookmarkPtr = DmxLockRecord(bookmarkDB, i);

        if (bookmarkPtr->book == vwrViewer->book &&
            bookmarkPtr->chapter == vrs->chapter &&
            bookmarkPtr->verse == vrs->verse) {

            ret = true;
        }


        DmxUnlockRecord();
    }

    return ret;
}
#else

// this is faster (and it works now!)

static UInt16 totalBookmark;
static UInt16 currBookmark;

SECT1 void BmkInitHighlighting(ViewerPtr vwrViewer, VersePtr vrs)
{
    BookmarkType bmt;

    totalBookmark = DmNumRecords(bookmarkDB);

    if (totalBookmark > 0)
        DmQuickSort(bookmarkDB, &compareBookmark, 0);

    bmt.book = vwrViewer->book;
    bmt.chapter = vrs->chapter;
    bmt.verse = vrs->verse;

    currBookmark = DmFindSortPosition(bookmarkDB, &bmt, 0, &compareBookmark, 0);

    if (currBookmark)
        currBookmark--;
}

SECT1 Boolean BmkHighlightVerse
    (ViewerPtr vwrViewer, VersePtr vrs, IndexedColorType * color)
{
    Boolean ret = false;
    Boolean last = false;
    BookmarkPtr bookmarkPtr;
    UInt16 attr, category;

    *color = 0;

    if (currBookmark >= totalBookmark)
        return false;

    // 2004-05-11 rramirez: I've added !ret

    while (!last && !ret && currBookmark < totalBookmark) {
        bookmarkPtr = DmxLockRecord(bookmarkDB, currBookmark);

        if (bookmarkPtr->book != vwrViewer->book) {
            last = bookmarkPtr->book > vwrViewer->book;
            goto next;
        }

        if (bookmarkPtr->chapter != vrs->chapter) {
            last = bookmarkPtr->chapter > vrs->chapter;
            goto next;
        }

        if (bookmarkPtr->verse != vrs->verse) {
            last = bookmarkPtr->verse > vrs->verse;
            goto next;
        }

        ret = true;
        DmRecordInfo(bookmarkDB, currBookmark, &attr, NULL, NULL);
        category = attr & dmRecAttrCategoryMask;
        *color = bookmarksColorsIndex[category];

      next:
        DmxUnlockRecord();
        currBookmark++;
    }


    if (!ret)
        currBookmark--;

    return ret;
}

#endif

SECT1 Int16 BmkSeek(UInt16 book, UInt16 chapter, UInt16 verse)
{
    BookmarkType bmk;
	Int16 currBookmark, totalBmk;

    bmk.book = book;
    bmk.chapter = chapter;
    bmk.verse = verse;
	currBookmark = -1;

	totalBmk = DmNumRecordsInCategory(bookmarkDB, dmAllCategories);
	if (totalBmk)
	{
    	currBookmark = DmFindSortPosition(bookmarkDB, &bmk, 0, &compareBookmark, 0);

		if ( currBookmark > totalBmk )
		{
			currBookmark = -1;
		}
    	if (currBookmark > 0)
		{
			currBookmark--;
		}
    	if (currBookmark != -1)
		{
			BookmarkPtr bmkPtr;

    	    bmkPtr = DmxLockRecord(bookmarkDB, currBookmark);
    	    if (!(bmkPtr->book == book && bmkPtr->chapter == chapter && bmkPtr->verse == verse))
			{
				currBookmark = -1;
			}

    	    DmxUnlockRecord();
		}
	}

	return currBookmark;
}
