/* $Id: config.c,v 1.86 2008/12/02 01:24:59 rramirez Exp $ */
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
#include <TxtGlue.h>
#include "PalmBible.h"
#include "Palmbible_Res.h"
#include "util.h"

#include "DIA.h"

#ifdef OPT_SPEAK
#include "flite.h"
#endif

LimitsType limits;

UInt32 screenDepth = 1;

/* E0 E1 is a single character in Big5, GB2312, EUC-JP, EUC-KR */
#define testDoubleByteBig5GB2312EUCJPKR   0xE0E1

/* 82 BE is a single character in Shift-JIS */
#define testDoubleByteShiftJIS            0x82BE

/* 3B 22 is a single character in JIS and Kuten */
#define testDoubleByteJISKuten            0x3B22


static DmOpenRef configDB;
extern UInt16 currentBookmarkCategory;

YCHConfigType *myconfig = NULL;

static SECT2 UInt16 YCHConfigSize(UInt16 bookCount)
{
    return sizeof(YCHConfigType) + bookCount * sizeof(BookLocation);
}

static SECT2 void importOldYCHConfig(YCHConfigPtr ptr)
{
    struct YCHConfigType_v3_s *old;

    switch (ptr->version) {
        case 3:
            old = (struct YCHConfigType_v3_s *) ptr;
            myconfig->highliteIdx = old->highliteIdx;
            myconfig->highliteRGB = old->highliteRGB;
            myconfig->flags = old->flags;
            myconfig->bookmarkCat = old->bookmarkCat;
            myconfig->reservedByte = old->reservedByte;
            myconfig->searchMode = old->searchMode;
            myconfig->noteLoc = old->noteLoc;
            myconfig->flags2 = old->flags2;
            //myconfig->lastForm     = old->lastForm;
            myconfig->bookCount = old->bookCount;

            MemMove(myconfig->locations, old->locations,
                myconfig->bookCount * sizeof(BookLocation));
            break;

        default:
            lowMem("cfg version");
            break;
    }
}

static SECT2 void setDefaultYCHConfig()
{
    if (myconfig == NULL)       // arpruss 04/05/04: fix crash
        myconfig = MemPtrNew(YCHConfigSize(0));
    if (!myconfig)
        lowMem("allocating default ychconfig");

    myconfig->version = YCH_CURRENT_VERSION;
    myconfig->highliteIdx = 19;
    myconfig->highliteRGB.r = 213;
    myconfig->highliteRGB.g = 213;
    myconfig->highliteRGB.b = 255;
    myconfig->flags = YCH_FLAG_DEFAULT;
    myconfig->bookmarkCat = 0;
    myconfig->reservedByte = 0;
    myconfig->searchMode = 0;
    myconfig->noteLoc = 0;
    myconfig->flags2 = YCH_FLAG2_DEFAULT;
    myconfig->searchType = SEARCH_PHRASE;
    //myconfig->lastForm      = frmMain;
    myconfig->sreserved0 = 0;
    myconfig->graffitiPause = 3;
    myconfig->flags3 = YCH_FLAG3_DEFAULT;
    myconfig->rotate = ROTATE_ZERO;
    myconfig->dividerRatio = DIVIDER_RATIO_MAX / 2;
    myconfig->numKeyboardDefaults = 0;
    myconfig->speechVolume = PB_FLITE_DEFAULT_VOLUME;
    myconfig->sreserved5 = 0;
    myconfig->sreserved6 = 0;
    myconfig->sreserved7 = 0;
    myconfig->sreserved8 = 0;
    myconfig->sreserved9 = 0;
    myconfig->sreserved10 = 0;
    myconfig->sreserved11 = 0;
    myconfig->sreserved12 = 0;
    myconfig->sreserved13 = 0;
    myconfig->sreserved14 = 0;
    myconfig->sreserved15 = 0;
    myconfig->sreserved16 = 0;
    myconfig->lreserved1 = 0;
    myconfig->lreserved2 = 0;
    myconfig->lreserved3 = 0;
    myconfig->lreserved4 = 0;
    myconfig->lreserved5 = 0;
    myconfig->lreserved6 = 0;
    myconfig->lreserved7 = 0;
    myconfig->lreserved8 = 0;
    myconfig->lreserved9 = 0;
    myconfig->lreserved10 = 0;
    myconfig->lreserved11 = 0;
    myconfig->lreserved12 = 0;
    myconfig->lreserved13 = 0;
    myconfig->lreserved14 = 0;
    myconfig->lreserved15 = 0;
    myconfig->lreserved16 = 0;
    myconfig->bookCount = 0;

}

void CfgSetChapterVerse(UInt16 book, UInt16 chapter, UInt16 verse)
{
    UInt16 i;
    YCHConfigType *newcfg = NULL;

    if (!myconfig)
        return;

    for (i = 0; i < myconfig->bookCount; i++) {
        if (myconfig->locations[i].book == book) {
            myconfig->locations[i].chapter = chapter;
            myconfig->locations[i].verse = verse;
            return;
        }
    }

    // Grow...
    newcfg = MemPtrNew(YCHConfigSize(myconfig->bookCount + 1));
    if (!newcfg)
        lowMem("growing chapter/verse array");

    MemMove(newcfg, myconfig, YCHConfigSize(myconfig->bookCount));
    MemPtrFree(myconfig);
    myconfig = newcfg;

    myconfig->locations[myconfig->bookCount].book = book;
    myconfig->locations[myconfig->bookCount].chapter = chapter;
    myconfig->locations[myconfig->bookCount].verse = verse;
    myconfig->bookCount++;
}

void CfgGetChapterVerse(UInt16 book, UInt16 * chapter, UInt16 * verse)
{
    UInt16 i;

    if (!myconfig) {
        *chapter = *verse = 1;
        return;
    }

    for (i = 0; i < myconfig->bookCount; i++) {
        if (myconfig->locations[i].book == book) {
            *chapter = myconfig->locations[i].chapter;
            *verse = myconfig->locations[i].verse;
            return;
        }
    }

    *chapter = *verse = 1;
    return;
}


static SECT2 void copyMem(void *source, void *dest, UInt16 bytes)
{
    UInt16 i;
    UInt8 *sourceByte;
    UInt8 *destByte;

    sourceByte = source;
    destByte = dest;

    for (i = 0; i < bytes; i++) {
        destByte[i] = sourceByte[i];
    }
}

static SECT2 void setDefaultVersion()
{
    ListContainPtr books;
    char *searchTextPtr;
    LocalID dbID;

    MemSet(&upperViewer, sizeof(upperViewer), 0);
    upperViewer.version = 1;
    books = InfGetSimpleBookList(upperViewer.version);

    upperViewer.book = books->numList[0];
    upperViewer.chapter = 1;
    upperViewer.verse = 1;
    upperViewer.offset = 0;

    lowerViewer = upperViewer;

    ListPtrFree(books);

    searchVersion = upperViewer.version;

    searchFrom.book = upperViewer.book;
    searchFrom.chapter = upperViewer.chapter;
    searchFrom.verse = upperViewer.verse;

    searchTo.book = upperViewer.book;
    searchTo.chapter = upperViewer.chapter;
    searchTo.verse = upperViewer.verse;

    searchTextPtr = MemHandleLock(searchTextHandle);
    searchTextPtr[0] = 0;
    searchTextPtr[0] = 0;
    MemHandleUnlock(searchTextHandle);

    // because we now save history
    history.currentHistory = 0;
    history.totalForward = 0;
    history.totalBack = 0;

    dbID = DmFindDatabase(0, "PBLPHistory");
    if (dbID)
        DmDeleteDatabase(0, dbID);
}


static SECT2 void setDefaultColors()
{
    if (os35) {
        UInt16 i;

        bookColorIndex = RGBToIndex(0, 69, 169);
        chapterColorIndex = RGBToIndex(96, 96, 192);
        descColorIndex = RGBToIndex(96, 96, 96);
        verseColorIndex = RGBToIndex(192, 0, 0);
		// Night mode
        bookNColorIndex = RGBToIndex(0, 0, 200);
        chapterNColorIndex = RGBToIndex(255, 255, 255);
        descNColorIndex = RGBToIndex(214, 214, 214);
        verseNColorIndex = RGBToIndex(214, 214, 214);
        textNColorIndex = RGBToIndex(214, 214, 214);

        splitLineColorIndex = RGBToIndex(45, 0, 235);
        splitLineSelectedColorIndex = RGBToIndex(0, 0, 0);
        for (i = 0; i < dmRecNumCategories; i++) {
            bookmarksColorsIndex[i] = RGBToIndex(0, 69, 169);
        }

        cmdColorsIndex[COMMAND_INDEX_R] = RGBToIndex(255, 0, 0);
        cmdColorsIndex[COMMAND_INDEX_G] = RGBToIndex(0, 255, 0);
        cmdColorsIndex[COMMAND_INDEX_B] = RGBToIndex(0, 0, 255);

        textColorIndex = UIColorGetTableEntryIndex(UIFieldText);
    } else {
        bookColorIndex = 0;
        chapterColorIndex = 0;
        descColorIndex = 0;
        verseColorIndex = 0;
        textColorIndex = 0;
        splitLineColorIndex = 0;
        splitLineSelectedColorIndex = 1;
    }
}



static SECT2 void SetDefaultConfig0(void)
{
    lineSpace = defaultLineSpace;
    wordSpace = defaultWordSpace;
    dualView = false;

    noBlankNormal = false;
    noBlankDual = true;
    boldBook = true;
    boldDesc = false;
    boldChapter = true;
    boldVerse = true;
    boldText = false;
    useVBold = true;
    nightMode = false;
    prefsSection = defaultprefsSection;
    setDefaultVersion();
}


static SECT2 void setDefaultConfig()
{
    SetDefaultConfig0();
    setDefaultYCHConfig();
}


static SECT2 void saveConfig()
{
    char *searchTextPtr;

    ConfigType configRecord;

    configRecord.lineSpace = lineSpace;
    configRecord.wordSpace = wordSpace;

    configRecord.noBlankNormal = noBlankNormal;
    configRecord.noBlankDual = noBlankDual;

    if (os35) {
        UInt16 i;

        WinIndexToRGB(bookColorIndex, &configRecord.bookColor);
        WinIndexToRGB(descColorIndex, &configRecord.descColor);
        WinIndexToRGB(chapterColorIndex, &configRecord.chapterColor);
        WinIndexToRGB(verseColorIndex, &configRecord.verseColor);
        WinIndexToRGB(textColorIndex, &configRecord.textColor);
//{ Char s[55]; StrPrintF(s, " %d = %d %d %d ", textColorIndex, configRecord.textColor.r, configRecord.textColor.g, configRecord.textColor.b ); SysFatalAlert(s); }

        WinIndexToRGB(bookNColorIndex, &configRecord.bookNColor);
        WinIndexToRGB(descNColorIndex, &configRecord.descNColor);
        WinIndexToRGB(chapterNColorIndex, &configRecord.chapterNColor);
        WinIndexToRGB(verseNColorIndex, &configRecord.verseNColor);
        WinIndexToRGB(textNColorIndex, &configRecord.textNColor);

        WinIndexToRGB(splitLineColorIndex, &configRecord.splitLineColor);
        WinIndexToRGB(splitLineSelectedColorIndex,
            &configRecord.splitLineSelectedColor);
        for (i = 0; i < dmRecNumCategories; i++) {
            WinIndexToRGB(bookmarksColorsIndex[i],
                &(configRecord.bookmarksColors[i]));
        }
        for (i = 0; i < NUM_COMMAND_CHAR; i++) {
            WinIndexToRGB(cmdColorsIndex[i], &(configRecord.cmdColors[i]));
        }

    } else {
        configRecord.bookColor.r = 0;
        configRecord.chapterColor.r = 0;
        configRecord.descColor.r = 0;
        configRecord.verseColor.r = 0;
        configRecord.textColor.r = 0;

        configRecord.bookColor.g = 0;
        configRecord.chapterColor.g = 0;
        configRecord.descColor.g = 0;
        configRecord.verseColor.g = 0;
        configRecord.textColor.g = 0;

        configRecord.bookColor.b = 0;
        configRecord.chapterColor.b = 0;
        configRecord.descColor.b = 0;
        configRecord.verseColor.b = 0;
        configRecord.textColor.b = 0;
    }

    configRecord.boldBook = boldBook;
    configRecord.boldDesc = boldDesc;
    configRecord.boldChapter = boldChapter;
    configRecord.boldVerse = boldVerse;
    configRecord.boldText = boldText;
    configRecord.useVBold = useVBold;
    configRecord.prefsSection = prefsSection;

    configRecord.dualView = dualView;
    configRecord.upperViewer = upperViewer;
    configRecord.lowerViewer = lowerViewer;
    configRecord.nightMode = nightMode;

    configRecord.inSearch = inSearch;
    configRecord.searchVersion = searchVersion;
    configRecord.searchFrom = searchFrom;
    configRecord.searchTo = searchTo;
    configRecord.searchProgress = searchProgress;
    configRecord.resultLine = resultLine;
    copyMem(result, configRecord.result,
        sizeof(BookmarkType) * totalResultLine);

    configRecord.lastTotalVersion = DmxGetTotalVersions();

    DmxAddRecord(configDB, dmMaxRecordIndex, &configRecord, sizeof(ConfigType));

    searchTextPtr = MemHandleLock(searchTextHandle);
    searchTextPtr[maxSearchLen - 1] = '\0';
    DmxAddRecord(configDB, dmMaxRecordIndex, searchTextPtr,
        StrLen(searchTextPtr) + 1);
    MemHandleUnlock(searchTextHandle);

    myconfig->bookmarkCat = (currentBookmarkCategory + 1) & 0xff;
    myconfig->searchMode = searchMode;
    myconfig->searchType = searchType;

    //if ( IsSilkMinimized() || IsPINClosed() )
    //      ACTIVATE_FLAG_SILK_MINIMIZED();
    //else
    //      DEACTIVATE_FLAG_SILK_MINIMIZED();

    DmxAddRecord(configDB, dmMaxRecordIndex, myconfig,
        YCHConfigSize(myconfig->bookCount));

    DmxAddRecord(configDB, dmMaxRecordIndex, memoText, StrLen(memoText) + 1);
}

static SECT2 void loadColors()
{
    ConfigPtr configPtr;
    RGBColorType color;

    configPtr = DmxLockRecord(configDB, 0);
    if (MemPtrSize(configPtr) == sizeof(*configPtr)) {

        if (os35) {
            UInt16 i;

            color = configPtr->bookColor;
            bookColorIndex = WinRGBToIndex(&color);
            color = configPtr->descColor;
            descColorIndex = WinRGBToIndex(&color);
            color = configPtr->chapterColor;
            chapterColorIndex = WinRGBToIndex(&color);
            color = configPtr->verseColor;
            verseColorIndex = WinRGBToIndex(&color);
            color = configPtr->textColor;
            textColorIndex = WinRGBToIndex(&color);
            color = configPtr->bookNColor;
            bookNColorIndex = WinRGBToIndex(&color);
            color = configPtr->descNColor;
            descNColorIndex = WinRGBToIndex(&color);
            color = configPtr->chapterNColor;
            chapterNColorIndex = WinRGBToIndex(&color);
            color = configPtr->verseNColor;
            verseNColorIndex = WinRGBToIndex(&color);
            color = configPtr->textNColor;
            textNColorIndex = WinRGBToIndex(&color);

            //{ Char s[55]; StrPrintF(s, " %d = %d %d %d ", textColorIndex, color.r, color.g, color.b ); SysFatalAlert(s); }
            color = configPtr->splitLineColor;
            splitLineColorIndex = WinRGBToIndex(&color);
            color = configPtr->splitLineSelectedColor;
            splitLineSelectedColorIndex = WinRGBToIndex(&color);

            for (i = 0; i < dmRecNumCategories; i++) {
                color = configPtr->bookmarksColors[i];
                bookmarksColorsIndex[i] = WinRGBToIndex(&color);
            }

            for (i = 0; i < NUM_COMMAND_CHAR; i++) {
                color = configPtr->cmdColors[i];
                cmdColorsIndex[i] = WinRGBToIndex(&color);
            }
        } else {
            UInt16 i;

            bookColorIndex = 0;
            chapterColorIndex = 0;
            descColorIndex = 0;
            verseColorIndex = 0;
            textColorIndex = 0;
            splitLineColorIndex = 0;
            splitLineSelectedColorIndex = 0;
            for (i = 0; i < dmRecNumCategories; i++) {
                bookmarksColorsIndex[i] = 0;
            }
            for (i = 0; i < NUM_COMMAND_CHAR; i++) {
                cmdColorsIndex[i] = 0;
            }
        }
    } else {
        setDefaultColors();
    }

    DmxUnlockRecord();
}

static SECT2 void loadConfig()
{
    ConfigPtr configPtr;
    char *storeTextPtr;
    char *searchTextPtr;
    int len;

    configPtr = DmxLockRecord(configDB, 0);

    if (MemPtrSize(configPtr) == sizeof(*configPtr)) {
        lineSpace = configPtr->lineSpace;
        wordSpace = configPtr->wordSpace;

        noBlankNormal = configPtr->noBlankNormal;
        noBlankDual = configPtr->noBlankDual;
        boldBook = configPtr->boldBook;
        boldDesc = configPtr->boldDesc;
        boldChapter = configPtr->boldChapter;
        boldVerse = configPtr->boldVerse;
        boldText = configPtr->boldText;
        useVBold = configPtr->useVBold;
        prefsSection = configPtr->prefsSection;

        dualView = configPtr->dualView;
        upperViewer = configPtr->upperViewer;
        lowerViewer = configPtr->lowerViewer;
        nightMode = configPtr->nightMode;

        upperViewer.totalLines = 0;
        upperViewer.begin = NULL;

        lowerViewer.totalLines = 0;
        lowerViewer.begin = NULL;

        if (configPtr->lastTotalVersion != DmxGetTotalVersions() ||
            configPtr->lastTotalVersion < upperViewer.version ||
            configPtr->lastTotalVersion < lowerViewer.version) {
            setDefaultVersion();
        }

        inSearch = configPtr->inSearch;
        searchVersion = configPtr->searchVersion;
        searchFrom = configPtr->searchFrom;
        searchTo = configPtr->searchTo;
        searchProgress = configPtr->searchProgress;
        resultLine = configPtr->resultLine;
        // 19/04/2004 09:48a GMT -5 rramirez:
        // * Do a search that produces some result
        // * Close Bible+
        // * Open Bible+
        // * Select Search
        // * Select a previous result -> goes no where
        // This solves the problem
        if (inSearch) {
            resultVersion = searchVersion;
        }

        copyMem(configPtr->result, result,
            sizeof(BookmarkType) * totalResultLine);
    } else {
        SetDefaultConfig0();
    }

    DmxUnlockRecord();

    storeTextPtr = DmxLockRecord(configDB, 1);
    searchTextPtr = MemHandleLock(searchTextHandle);
    len = StrLen(storeTextPtr);
    if (len >= maxSearchLen)
        len = maxSearchLen - 1;
    copyMem(storeTextPtr, searchTextPtr, len + 1);
    MemHandleUnlock(searchTextHandle);
    DmxUnlockRecord();

    if (DmNumRecords(configDB) < 3) {
        setDefaultVersion();
        setDefaultYCHConfig();
    } else {
        YCHConfigPtr ptr = DmxLockRecord(configDB, 2);
        UInt16 desiredSize;
        UInt16 size;

        desiredSize = YCHConfigSize(ptr->bookCount);
        myconfig = MemPtrNew(desiredSize);
        if (!myconfig)
            lowMem("loading ychconfig");

        size = MemPtrSize(ptr);
        if (size > desiredSize)
            size = desiredSize;

        setDefaultYCHConfig();

        if (ptr->version != YCH_CURRENT_VERSION)
            importOldYCHConfig(ptr);
        else
            MemMove(myconfig, ptr, YCHConfigSize(ptr->bookCount));

        DmxUnlockRecord();

        if (!(myconfig->flags & YCH_FLAG_LEAST_RESERV)) {
            UInt16 mask;
            int i;

            for (i = 15; i >= 0; i--)
                if (myconfig->flags & (1 << i))
                    break;

            if (i < 0) {
                myconfig->flags = YCH_FLAG_DEFAULT;
            } else {
                myconfig->flags ^= 1 << i;
                mask = (1 << i) - 1;
                myconfig->flags |= YCH_FLAG_DEFAULT & ~mask;
            }

            if (myconfig->highliteIdx == 121)
                myconfig->highliteIdx = 108;
        }

        if (!(myconfig->flags & YCH_FLAG2_LEAST_RESERV)
            || myconfig->flags2 > YCH_FLAG2_LEAST_RESERV) {
            UInt16 mask;
            int i;

            for (i = 15; i >= 0; i--)
                if (myconfig->flags2 & (1 << i))
                    break;

            if (i < 0 || (YCH_FLAG2_LEAST_RESERV < (1 << i))) {
                myconfig->flags2 = YCH_FLAG2_DEFAULT;
            } else {
                myconfig->flags2 ^= 1 << i;
                mask = (1 << i) - 1;
                myconfig->flags2 |= YCH_FLAG2_DEFAULT & ~mask;
            }
        }
//{ Char s[ 55 ]; StrPrintF( s, " %x %x ", myconfig->flags3, myconfig->flags3 & YCH_FLAG3_LEAST_RESERV ); SysFatalAlert(s); }
        if (!(myconfig->flags3 & YCH_FLAG3_LEAST_RESERV)
            || myconfig->flags3 > YCH_FLAG3_LEAST_RESERV) {
            UInt16 mask;
            int i;

            for (i = 15; i >= 0; i--)
                if (myconfig->flags3 & (1 << i))
                    break;

            if (i < 0 || (YCH_FLAG3_LEAST_RESERV < (1 << i))) {
                myconfig->flags3 = YCH_FLAG3_DEFAULT;
            } else {
                myconfig->flags3 ^= 1 << i;
                mask = (1 << i) - 1;
                myconfig->flags3 |= YCH_FLAG3_DEFAULT & ~mask;
            }
        }
    }
    if (myconfig->bookmarkCat)
        currentBookmarkCategory = myconfig->bookmarkCat - 1;
    else
        currentBookmarkCategory = dmAllCategories;

    if (DmNumRecords(configDB) >= 4) {
        char *rec = DmxLockRecord(configDB, 3);

        MemMove(memoText, rec, MemPtrSize(rec));
        DmxUnlockRecord();
    }
#ifdef OPT_SPEAK
    if (myconfig->speechVolume == 0)
        myconfig->speechVolume = PB_FLITE_DEFAULT_VOLUME;
#endif
}


static Boolean IsDoubleByteSingleChar(UInt16 word)
{
    Char s[32];

    MemSet(s, 32, 0);
    s[0] = word >> 8;
    s[1] = word & 0xFF;
    return 1 < TxtGlueGetNextChar(s, 0, NULL);
}


static Boolean DetectMultibyteChars(void)
{
    UInt32 charEncoding;
    Err err;

    if (IsDoubleByteSingleChar(testDoubleByteBig5GB2312EUCJPKR) ||
        IsDoubleByteSingleChar(testDoubleByteShiftJIS)
        || IsDoubleByteSingleChar(testDoubleByteJISKuten)) {
        return true;
    }
    err = FtrGet(sysFtrCreator, sysFtrNumEncoding, &charEncoding);
    return err == errNone && charEncodingPalmLatin < charEncoding;
}


/* Returns true if it has set the screen mode. */
Boolean CfgOpenConfig()
{
    UInt16 totalConfig;
    UInt32 processorType;
    Boolean setScreenMode;

    setScreenMode = false;
    os35 = romVersion >= 0x03503000;

    multibyteChars = DetectMultibyteChars();

    searchTextHandle = MemHandleNew(maxSearchLen);
    if (!searchTextHandle)
        lowMem("search text");

    memoText = MemPtrNew(MAX_MEMO_SIZE + 1);
    if (!memoText)
        lowMem("memo text");
    memoText[0] = '\0';

    configDB = DmxOpenConfig("PBLPConfig");
    totalConfig = DmNumRecords(configDB);

    // arpruss - Sept 18 2004 - moved color saving/loading after depth fetch
    if (totalConfig > 0) {
        loadConfig();
    } else {
        setDefaultConfig();
    }

    if (os35 && GET_FLAG_FORCE_MAXIMUM_DEPTH()) {
        UInt32 depths;
        Int16 depth;

        WinScreenMode(winScreenModeGetSupportedDepths, NULL, NULL, &depths,
            NULL);
        for (depth = 31; 0 <= depth; depth--) {
            if ((1 << depth) & depths)
                break;
        }
        depth++;
        depths = depth;
        WinScreenMode(winScreenModeGet, NULL, NULL, &depths, NULL);
        if (depths != depth) {
            depths = depth;
            WinScreenMode(winScreenModeSet, NULL, NULL, &depths, NULL);
            setScreenMode = true;
        }
    }

    if (os35) {
        WinScreenMode(winScreenModeGet, NULL, NULL, &screenDepth, NULL);
    }

    if (totalConfig > 0) {
        loadColors();
    } else {
        setDefaultColors();
        saveConfig();
    }

    DmCloseDatabase(configDB);

    doubleBuffered = false;

    searchMode = myconfig->searchMode;
    searchType = myconfig->searchType;
    searchModeConvert = MemPtrNew(sizeof(SearchModeConvertType));
    if (!searchModeConvert)
        lowMem("translit tables");

    initChars(searchModeConvert->table);
// arpruss: 04/06/04: removed as caused crash when updating config
//      InitSearch();

    FtrGet(sysFileCSystem, sysFtrNumProcessorID, &processorType);
    isARM = sysFtrNumProcessorIsARM(processorType);

    return setScreenMode;
}

void CfgSaveConfig()
{
	NightMode(RESTORE_DAY_COLORS);

    configDB = DmxOpenConfig("PBLPConfig");
    if (DmNumRecords(configDB) > 3)
        DmRemoveRecord(configDB, 3);
    if (DmNumRecords(configDB) > 2)
        DmRemoveRecord(configDB, 2);
    if (DmNumRecords(configDB) > 1)
        DmRemoveRecord(configDB, 1);
    if (DmNumRecords(configDB) > 0)
        DmRemoveRecord(configDB, 0);
    saveConfig();
    DmCloseDatabase(configDB);
}

void CfgCloseConfig()
{
    CfgSaveConfig();

    MemHandleFree(searchTextHandle);

    if (myconfig)
        MemPtrFree(myconfig);

    MemPtrFree(searchModeConvert);

    MemPtrFree(memoText);

    CloseSearch();
}

void CfgSetDefaultVersion()
{
    setDefaultVersion();
}


LimitsType *Limits(void)
{
    return &limits;
}


void LoadLimits(void)
{
    UInt16 size;

    limits.dmxVersionLimit = 48;
    limits.AutoOffTime = DEFAULT_AUTOOFF_TIME;
    limits.prevAutoOffTime = DEFAULT_AUTOOFF_TIME;
    limits.AutoScrollSpeed = 10;
    limits.AutoScrollTime = TimGetTicks();
    limits.AutoScroll = false;
    limits.statusbar = true;
    limits.searchLauncher = true;
    limits.dmCategory = 0;

    size = 0;

    if (noPreferenceFound == PrefGetAppPreferences(BibleAppID, limitsPrefsID,
            NULL, &size, true)) {
        return;
    }

    if (sizeof(limits) < size) {
        size = sizeof(limits);
    }

    PrefGetAppPreferences(BibleAppID, limitsPrefsID, &limits, &size, true);
    limits.AutoScroll = false;
    limits.AutoScrollTime = TimGetTicks();
}

void SaveLimits(void)
{
    PrefSetAppPreferences(BibleAppID, limitsPrefsID, 0, &limits, sizeof(limits),
        true);
}

void SetAutoOff(void)
{
    if (limits.AutoOffTime != DEFAULT_AUTOOFF_TIME) {
        limits.prevAutoOffTime = SysSetAutoOffTime(limits.AutoOffTime);
    }
}

void UnSetAutoOff(void)
{
    if (limits.prevAutoOffTime != DEFAULT_AUTOOFF_TIME) {
        SysSetAutoOffTime(limits.prevAutoOffTime);
    }
}

Int32 DoAutoScroll(AutoScrollType mode)
{
    Int32 retval;

    retval = limits.AutoScroll;
    switch (mode) {
        case AUTOSCROLL_ON:
            limits.AutoScroll = true;
            limits.AutoScrollTime = TimGetTicks();
            break;
        case AUTOSCROLL_OFF:
            limits.AutoScroll = false;
            break;
        case AUTOSCROLL_TOGGLE:
            limits.AutoScroll = !limits.AutoScroll;
            limits.AutoScrollTime = TimGetTicks();
            break;
        case AUTOSCROLL_LAP:
            retval =
                Limits()->AutoScrollTime + Limits()->AutoScrollSpeed -
                TimGetTicks();
            break;
        case AUTOSCROLL_UPDATE_TICKS:
            Limits()->AutoScrollTime = TimGetTicks();
            EvtSetNullEventTick(Limits()->AutoScrollTime);
            break;
        case AUTOSCROLL_IS_ON:
            retval = limits.AutoScroll;
            break;
        case AUTOSCROLL_DEC_SPEED:
            SndPlaySystemSound(sndClick);
            Limits()->AutoScroll = true;
            limits.AutoScrollSpeed += 10;
            break;
        case AUTOSCROLL_INC_SPEED:{
                Int16 gap = limits.AutoScrollSpeed - 10;

                Limits()->AutoScroll = true;
                if (gap <= 0) {
                    limits.AutoScrollSpeed = 0;
                } else {
                    limits.AutoScrollSpeed = gap;
                    SndPlaySystemSound(sndClick);
                }
            }
            break;
    }
    return retval;
}
