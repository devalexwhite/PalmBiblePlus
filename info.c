/* $Id: info.c,v 1.20 2006/05/25 20:00:01 rramirez Exp $ */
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

typedef struct {
    UInt16 bookNum;
    Char name[SIMPLE_NAME_LENGTH];
} SimpleNameType;

static SimpleNameType *simpleNameCache = NULL;
static UInt16 simpleNameCacheVersion;
static UInt16 simpleNameCacheTotalBooks;

static VersionInfoPtr infVersionInfoPtr;
static UInt16 infVersion;
static UInt16 infBook;
static UInt16 infChapter;
static UInt16 infVerse;

static void lockVersionPtr()
{
    infVersionInfoPtr = DmxLockVersionRecord(infVersion, infVerInfoRecord);

    if (!infVersionInfoPtr)
        lowMem("major memory corruption!");
}

static void unlockVersionPtr()
{
    DmxUnlockVersionRecord(infVersion, infVerInfoRecord);
}

static BookInfoPtr lockBookPtr()
{
    BookInfoPtr bookInfo;
    BookInfoPtr resultBookInfo;

    UInt16 totalBooks;

    //UInt16* bookPtr;
    UInt16 i;

    lockVersionPtr();

    totalBooks = infVersionInfoPtr->totalBooks;
    bookInfo = infVersionInfoPtr->bookInfo;

    resultBookInfo = NULL;

    for (i = 0; i < totalBooks; i++) {
        if (bookInfo[i].bookNum == infBook) {
            resultBookInfo = &bookInfo[i];
            break;
        }
    }

    return resultBookInfo;
}

static void unlockBookPtr()
{
    unlockVersionPtr();
}

static char *getVersionInfo(Boolean name)
{
    UInt16 versionInfoLen;
    char *versionInfo;

    lockVersionPtr(infVersion);

    if (name) {
        versionInfoLen = StrLen(infVersionInfoPtr->versionName);
        versionInfo = MemPtrNew(versionInfoLen + 1);
        if (!versionInfo)
            lowMem("version info (name)");
        StrCopy(versionInfo, infVersionInfoPtr->versionName);
    } else {
        versionInfoLen = StrLen(infVersionInfoPtr->versionInfo);
        versionInfo = MemPtrNew(versionInfoLen + 1);
        if (!versionInfo)
            lowMem("version info (anonymous)");
        StrCopy(versionInfo, infVersionInfoPtr->versionInfo);
    }

    unlockVersionPtr();

    return versionInfo;
}

static UInt16 getWordRecord()
{
    UInt16 result;

    lockVersionPtr(infVersion);
    result = infVersionInfoPtr->wordIndex;
    unlockVersionPtr();

    return result;
}

static UInt16 getWordTotal()
{
    UInt16 result;

    lockVersionPtr(infVersion);
    result = infVersionInfoPtr->totalWordRec;
    unlockVersionPtr();

    return result;
}

static UInt16 getBookRecord()
{
    BookInfoPtr bookInfo;
    UInt16 bookRecord;

    //UInt16* chapterInfoPtr;
    //UInt16 totalChapter;
    //UInt16 totalVerse;

    bookInfo = lockBookPtr();
    if (bookInfo != NULL) {
        bookRecord = bookInfo->bookIndex;
    } else {
        bookRecord = 0;
    }
    unlockBookPtr();

    return bookRecord;
}

static UInt16 getBookTotal()
{
    BookInfoPtr bookInfo;
    UInt16 bookRecord;

    //UInt16* chapterInfoPtr;
    //UInt16 totalChapter;
    //UInt16 totalVerse;

    bookInfo = lockBookPtr();
    bookRecord = bookInfo->totalBookRec;
    unlockBookPtr();

    return bookRecord;
}

void CleanSimpleNameCache(void)
{
    if (simpleNameCache != NULL) {
        MemPtrFree(simpleNameCache);
        simpleNameCache = NULL;
    }
}


static char *getBookName(Boolean complex)
{
    BookInfoPtr bookInfo;

    UInt16 bookNameLen;
    char *bookName;

    //UInt16 i;

    if (!complex && simpleNameCache != NULL &&
        infVersion == simpleNameCacheVersion) {
        UInt16 i;

        for (i = 0; i < simpleNameCacheTotalBooks; i++) {
            if (simpleNameCache[i].bookNum == infBook) {
                bookName = MemPtrNew(StrLen(simpleNameCache[i].name) + 1);
                StrCopy(bookName, simpleNameCache[i].name);
                return bookName;
            }
        }
        return NULL;
    }

    if (simpleNameCache != NULL && infVersion != simpleNameCacheVersion)
        CleanSimpleNameCache();

    bookInfo = lockBookPtr(infVersion, infBook);

    if (bookInfo == NULL) {
        bookName = NULL;
    } else {
        if (complex) {
            bookNameLen = StrLen(bookInfo->complexName);
            bookName = MemPtrNew(bookNameLen + 1);
            if (!bookName)
                lowMem("bookname (complex)");
            StrCopy(bookName, bookInfo->complexName);
        } else {
            bookNameLen = StrLen(bookInfo->simpleName);
            bookName = MemPtrNew(bookNameLen + 1);
            if (!bookName)
                lowMem("bookname (simple)");
            StrCopy(bookName, bookInfo->simpleName);
            simpleNameCacheTotalBooks = infVersionInfoPtr->totalBooks;
            simpleNameCache = MemPtrNew(sizeof(SimpleNameType) *
                simpleNameCacheTotalBooks);
            if (simpleNameCache != NULL) {
                UInt16 i;

                simpleNameCacheVersion = infVersion;

                for (i = 0; i < simpleNameCacheTotalBooks; i++) {
                    simpleNameCache[i].bookNum =
                        infVersionInfoPtr->bookInfo[i].bookNum;
                    StrCopy(simpleNameCache[i].name,
                        infVersionInfoPtr->bookInfo[i].simpleName);
                }
            }
        }
    }

    unlockBookPtr();

    return bookName;
}

static UInt16 getTotalBook()
{
    UInt16 totalBooks;

    lockVersionPtr(infVersion);
    totalBooks = infVersionInfoPtr->totalBooks;
    unlockVersionPtr();

    return totalBooks;
}

static UInt16 getMinBook()
{
    BookInfoPtr bookInfoPtr;
    UInt16 min;
    lockVersionPtr(infVersion);
    bookInfoPtr = infVersionInfoPtr->bookInfo;
    min = bookInfoPtr[0].bookNum;
    unlockVersionPtr();
    return min;
}

static UInt16 getMaxBook()
{
    BookInfoPtr bookInfoPtr;
    UInt16 max;
    lockVersionPtr(infVersion);
    bookInfoPtr = infVersionInfoPtr->bookInfo;
    max = bookInfoPtr[infVersionInfoPtr->totalBooks-1].bookNum;
    unlockVersionPtr();
    return max;
}

static ListContainPtr getBookList(Boolean complex)
{
    BookInfoPtr bookInfoPtr;
    ListContainPtr list;

    UInt16 bookNameLen;
    char *bookName;

    UInt16 totalBooks;
    UInt16 i;

    lockVersionPtr(infVersion);
    totalBooks = infVersionInfoPtr->totalBooks;
    bookInfoPtr = infVersionInfoPtr->bookInfo;

    list = ListPtrNew(totalBooks);

    for (i = 0; i < totalBooks; i++) {
        if (complex) {
            bookNameLen = StrLen(bookInfoPtr[i].complexName);
            bookName = MemPtrNew(bookNameLen + 1);
            if (!bookName)
                lowMem("bookname (complex)");
            StrCopy(bookName, bookInfoPtr[i].complexName);
        } else {
            bookNameLen = StrLen(bookInfoPtr[i].simpleName);
            bookName = MemPtrNew(bookNameLen + 1);
            if (!bookName)
                lowMem("bookname (simple)");
            StrCopy(bookName, bookInfoPtr[i].simpleName);
        }

        list->nameList[i] = bookName;
        list->numList[i] = bookInfoPtr[i].bookNum;
    };

    unlockVersionPtr();

    return list;
}

char *getFormattedVerse(Boolean complex)
{
    char *bookText;
    char *currentText;
    char *resultText;

    bookText = getBookName(complex);

    if (bookText == NULL) {
        resultText = NULL;
    } else {
        currentText = MemPtrNew(128);
        if (!currentText)
            lowMem("formatted verse (cons)");

        StrPrintF(currentText, "%s %d%s%d", bookText, infChapter, ":",
            infVerse);

        resultText = MemPtrNew(StrLen(currentText) + 1);
        if (!resultText)
            lowMem("formatted verse (ret)");
        StrCopy(resultText, currentText);

        MemPtrFree(currentText);
        MemPtrFree(bookText);
    }

    return resultText;
}

// Public Functions

void InfOpenInfo()
{
}

void InfCloseInfo()
{
}

UInt16 InfGetTotalVersion()
{
    return DmxGetTotalVersions();
}

char InfGetSepChar(UInt16 version)
{
    UInt16 result;

    lockVersionPtr(version);
    result = infVersionInfoPtr->sepChar;
    unlockVersionPtr();

    return result;
}

Boolean InfGetRightAligned(UInt16 version)
{
    UInt8 result;

    infVersion = version;

    lockVersionPtr(version);
    result = infVersionInfoPtr->versionAttrib;
    unlockVersionPtr();

    return result & infRightAligned;
}

Boolean InfGetCopyProtected(UInt16 version)
{
    UInt8 result;

    infVersion = version;

    lockVersionPtr(version);
    result = infVersionInfoPtr->versionAttrib;
    unlockVersionPtr();

    return result & infCopyProtected;
}

Boolean InfGetByteShifted(UInt16 version)
{
    UInt8 result;

    infVersion = version;

    lockVersionPtr(version);
    result = infVersionInfoPtr->versionAttrib;
    unlockVersionPtr();

    return !(result & infByteNotShifted);
}

char *InfGetVersionInfo(UInt16 version)
{
    infVersion = version;
    return getVersionInfo(false);
}

char *InfGetVersionName(UInt16 version)
{
    infVersion = version;
    return getVersionInfo(true);
}

ListContainPtr InfGetVersionList()
{
    ListContainPtr list;
    UInt16 totalVersion;
    UInt16 i;

    totalVersion = DmxGetTotalVersions();

#ifdef ANNOTE_VER
    list = ListPtrNew(totalVersion + 1);
#else
    list = ListPtrNew(totalVersion);
#endif

    for (i = 0; i < totalVersion; i++) {
        infVersion = i + 1;
        list->nameList[i] = getVersionInfo(true);
        list->numList[i] = i + 1;
    }

#ifdef ANNOTE_VER
    // i18n ???
    list->nameList[i] = MemPtrNew(5);
    StrCopy(list->nameList[i], "Bkmk");
    list->numList[i] = 0xffff;
#endif

    sortListPtr(list, true, true);

    return list;
}

UInt16 InfGetTotalBook(UInt16 version)
{
    infVersion = version;

    return getTotalBook();
}

char *InfGetSimpleBookName(UInt16 version, UInt16 book)
{
    infVersion = version;
    infBook = book;

    return getBookName(false);
}

char *InfGetComplexBookName(UInt16 version, UInt16 book)
{
    infVersion = version;
    infBook = book;

    return getBookName(true);
}

ListContainPtr InfGetSimpleBookList(UInt16 version)
{
    infVersion = version;
    return getBookList(false);
}

ListContainPtr InfGetComplexBookList(UInt16 version)
{
    infVersion = version;
    return getBookList(true);
}

UInt16 InfGetBookRecordIndex(UInt16 version, UInt16 book)
{
    infVersion = version;
    infBook = book;

    return getBookRecord();
}

//#include "DIA.h"
UInt16 FixVersionNumber(UInt16 version, UInt16 book)
{
    UInt16 lim, min, max, idx;
    ListContainPtr versionList;
    //char buf[256];

    infVersion = version;
    infBook = book;

    if (getBookRecord())
        return version;    // this version has the book, nothing further

    //debugmsg("Getting started...");
    versionList = InfGetVersionList(); // suspect this breaks infVersion
    idx = getListIndex(versionList, version);

    infVersion = version;
    min = getMinBook();
    max = getMaxBook();

    if (book < min) {
        idx--;
        for (lim = min; idx; idx--) {
	    infVersion = versionList->numList[idx];

	    min = getMinBook();
	    max = getMaxBook();

#if 0
	    StrPrintF(buf, "T- %s ([%d]%d) [%d %d %d] %d",
		      versionList->nameList[idx], idx, infVersion,
		      min, max, lim, book);
	    debugmsg(buf);
#endif

	    if (max >= lim)
	        break; // failure
	    if (min <= book) {
	        if (getBookRecord()) {
		    ListPtrFree(versionList);
		    return infVersion;
	        }
		break;
	    }
	    lim = min;
	}
    } else if (book > max) {
        idx++;
	for (lim = max; idx < versionList->totalValue; idx++) {
	    infVersion = versionList->numList[idx];
	    min = getMinBook();
	    max = getMaxBook();

#if 0
	    StrPrintF(buf, "T+ %s ([%d]%d) [%d %d %d] %d",
		      versionList->nameList[idx], idx, infVersion,
		      lim, min, max, book);
	    debugmsg(buf);
#endif

	    if (min <= lim)
	        break; // failure
	    if (max >= book) {
	        if (getBookRecord()) {
		    ListPtrFree(versionList);
		    return infVersion;
	        }
		break;
	    }
	    lim = max;
	}
#if 0
    } else {
	    StrPrintF(buf, "OOS %s ([%d] %d=%d) [%d %d] %d",
		      versionList->nameList[idx], idx, infVersion, version,
		      min, max, book);
	    debugmsg(buf);
#endif
    }


    ListPtrFree(versionList);
    return version;
}

UInt16 InfGetBookTotalRecord(UInt16 version, UInt16 book)
{
    infVersion = version;
    infBook = book;

    return getBookTotal();
}

UInt16 InfGetWordRecordIndex(UInt16 version)
{
    infVersion = version;

    return getWordRecord();
}

UInt16 InfGetWordTotalRecord(UInt16 version)
{
    infVersion = version;

    return getWordTotal();
}

UInt16 InfGetTotalChapter(UInt16 version, UInt16 book)
{
    //BookInfoPtr bookInfo;
    UInt16 bookRecord;
    UInt16 *chapterInfoPtr;
    UInt16 totalChapter;

    infVersion = version;
    infBook = book;

    bookRecord = getBookRecord();
    chapterInfoPtr = DmxLockVersionRecord(infVersion, bookRecord);
    totalChapter = chapterInfoPtr[0];
    DmxUnlockVersionRecord(infVersion, bookRecord);

    return totalChapter;
}

UInt16 InfGetTotalVerse(UInt16 version, UInt16 book, UInt16 chapter)
{
    UInt16 bookRecord;
    UInt16 *chapterInfoPtr;
    UInt16 totalChapter;
    UInt16 totalVerse;

    infVersion = version;
    infBook = book;

    bookRecord = getBookRecord();

    chapterInfoPtr = DmxLockVersionRecord(infVersion, bookRecord);
    totalChapter = chapterInfoPtr[0];
    if (chapter <= totalChapter) {
        totalVerse = chapterInfoPtr[chapter];
        totalVerse -= (chapter == 1) ? 0 : chapterInfoPtr[chapter - 1];
    } else {
        totalVerse = 0;
    }
    DmxUnlockVersionRecord(infVersion, bookRecord);

#if 0
    {
        char buf[256];

        StrPrintF(buf, "IGTV %d %d %d -> %d-%d = %d", version, book, chapter,
            chapterInfoPtr[chapter], chapterInfoPtr[chapter - 1], totalVerse);
        debugmsg(buf);
    }
#endif

    return totalVerse;
}

char *InfGetSimpleFormattedVerse(UInt16 version, UInt16 book, UInt16 chapter,
    UInt16 verse)
{
    infVersion = version;
    infBook = book;
    infChapter = chapter;
    infVerse = verse;

    return getFormattedVerse(false);
}

char *InfGetComplexFormattedVerse(UInt16 version, UInt16 book, UInt16 chapter,
    UInt16 verse)
{
    infVersion = version;
    infBook = book;
    infChapter = chapter;
    infVerse = verse;

    return getFormattedVerse(true);
}

UInt16 InfGetBookOffset(UInt16 version, UInt16 book, Int16 delta)
{
    BookInfoPtr bookInfo;
    UInt16 totalBooks;

    //UInt16* bookPtr;
    UInt16 i;
    UInt16 ret = book;

    lockVersionPtr();

    totalBooks = infVersionInfoPtr->totalBooks;
    bookInfo = infVersionInfoPtr->bookInfo;

    for (i = 0; i < totalBooks; i++)
        if (bookInfo[i].bookNum == book)
            break;

    if ((i + delta < totalBooks) && (i + delta >= 0))
        ret = bookInfo[i + delta].bookNum;

    unlockVersionPtr();

    return ret;
}
