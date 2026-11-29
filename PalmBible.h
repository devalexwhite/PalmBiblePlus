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
#ifndef _PALMBIBLEPLUS_PALMBIBLE_H_
#define _PALMBIBLEPLUS_PALMBIBLE_H_

#define __PALMBIBLEPLUS__

#include "options.h"
#include "sects.h"

// yihchun
//#define debugmsg(x)       { WinDrawChars(x, StrLen(x), 5, 58); SysTaskDelay(SysTicksPerSecond()*3); }
#define debugmsg(z)       { RectangleType rect; FontID oldFont; oldFont = FntSetFont( HanderaAdjustFont( 0 ) ); rect.topLeft.x = HanderaCoord( 5 ); rect.topLeft.y = HanderaCoord( 148 ); rect.extent.x = HanderaCoord( 155 ); rect.extent.y = HanderaCoord( 12 ); WinEraseRectangle(&rect, 0); WinDrawChars(z, StrLen(z), HanderaCoord( 5 ), HanderaCoord( 148 ) ); FntSetFont( oldFont ); }
//#define debugmsg(z)       { RectangleType rect; rect.topLeft.x = 5; rect.topLeft.y = 1; rect.extent.x = 155; rect.extent.y = 12; WinEraseRectangle(&rect, 0); WinDrawChars(z, StrLen(z), 5, 1); }
//#define debugmsg(x) 1;

// Constants

#define maxSkins 30

// Custom events
#define usrCallPPIEvent firstUserEvent  // 0x6000
#define usrEnableUpdateEvent (firstUserEvent+1)
#define usrSharedActionEvent (firstUserEvent+2)

#define SNAPSHOT_TYPE_NAVIGATE  1
#define SNAPSHOT_TYPE_SEARCH    2

// Max length of a form's title
#define MAX_TITLE_LENGTH        30

#define winNull winLeft;        // no move value
#define	viewUpdateCode 100      // update code for update event
#define	colorboxUpdateCode 101
#define bookmarkListAndCategoryUpdateCode     	102     // refresh list on frmBookmark and category selector, after frmAddBookmark call.
#define controllerActCode 103

#define moveTH 2                // move threadshold
#define	isUpperView true        // indicate upperView
#define	isLowerView false       // indicate lowerView
#if 0
#define upperBuffer	16      // lines to buffer in viewer
#define middleBuffer 14         // lines to buffer in viewer
#define lowerBuffer	12      // lines to buffer in viewer
#else
#define upperBuffer  25
#define middleBuffer 25
#define lowerBuffer  25
#endif
#define assumeLen	1       // assume lines of verse

#define minLineSpace 11
#define midLineSpace 13
#define highLineSpace 15

#define defaultLineSpace midLineSpace
#define defaultWordSpace 0
#define defaultprefsSection 0

#define searchVerseWidth 50
#define totalResultLine  17
#define searchBufferSize 2048
#define searchRecordBreak 20

//#define screenHeight 145
//#define maxTitleWidth 64

#define titleStateSeconds 60
#define searchReturnTick 1

#define maxSearchLen 64

#define MAX_SPEAKABLE_TEXT ( 2048 + 128 )

typedef struct {
    IndexedColorType color;
} FormatState;

// Other Components Header

#include "util.h"               //Josh Little, 03-28-2004: taken from Robert O'Connor's version

#include "colorbox.h"
#include "info.h"

#include "recordReader.h"

#include "fastsearch.h"
#include "decode.h"
#include "render.h"

#include "reader.h"
#include "viewer.h"

#include "history.h"
#include "bookmark.h"

#include "Hebrew.h"
#include "config.h"
#include "database.h"

#include "snapshot.h"


#include "frmMain.h"

#include "hires.h"

// Global Variables

Boolean os35;
Boolean multibyteChars;
Boolean isARM;
Boolean restart;
Boolean prefsNeedRestart;

FormPtr currentForm;

RectangleType fullBound;
RectangleType upperBound;
RectangleType lowerBound;
RectangleType splineLineBound;  //Josh Little, 03-28-2004: added to allow detection of taps on dualView split-line

extern ViewerType upperViewer;
extern ViewerType lowerViewer;
extern Char xrefVFSPath[];
extern UInt16 xrefVolRefNum;

UInt16 lastForm;                // moved here from the config... no retention necessary yihchun 4/2/04
Boolean changedBook;

UInt16 lineSpace;
UInt16 wordSpace;
Boolean dualView;

Boolean noBlankNormal;
Boolean noBlankDual;
Boolean nightMode;

Boolean boldBook;
Boolean boldDesc;
Boolean boldChapter;
Boolean boldVerse;
Boolean boldText;

Boolean useVBold;
Boolean vBold;
Char prefsSection;

HistoryEntryType historyEntry[backHistory];
HistoryType history;

IndexedColorType bookColorIndex;
IndexedColorType descColorIndex;
IndexedColorType chapterColorIndex;
IndexedColorType verseColorIndex;
IndexedColorType textColorIndex;
IndexedColorType bookNColorIndex;
IndexedColorType descNColorIndex;
IndexedColorType chapterNColorIndex;
IndexedColorType verseNColorIndex;
IndexedColorType textNColorIndex;
IndexedColorType splitLineColorIndex;

IndexedColorType splitLineSelectedColorIndex;
IndexedColorType bookmarksColorsIndex[dmRecNumCategories];
IndexedColorType cmdColorsIndex[NUM_COMMAND_CHAR];

IndexedColorType returnColorIndex;

Boolean startSearch;
Boolean searching;
UInt16 searchMode;              /* transliterate? */
SearchType searchType;

Boolean inSearch;
UInt16 searchVersion, resultVersion;
BookmarkType searchFrom;
BookmarkType searchTo;
BookmarkType searchProgress;
UInt16 resultLine;
UInt16 currResult;
BookmarkType result[totalResultLine];
UInt16 findPosition[totalResultLine];

MemHandle searchTextHandle;

Boolean alertOpen;
extern Boolean ignoreNextChange;

// Which bookmark is being edited
UInt16 editingBookmarkIndex;

// Is it a new bookmark?
Boolean isNewBookmark;

#define MAX_MEMO_SIZE 4095
char *memoText;

extern DmOpenRef skinDB[maxSkins];
extern int skinDBct;

#ifdef OPT_SPEAK
extern Boolean speaking;
extern Boolean haveFlite;
#endif

// see armtrans.c if you change any of this...
SearchModeConvertType *searchModeConvert;

extern Int16 *versionLang;

Boolean doubleBuffered;

// Global Functions (located in main.c)

void NeedRestart( void );

void gotoSearch() SECT1;

SECT2 Boolean HandleSwipeGesture(void);

UInt16 getObjectIndex(UInt16 objID) SECT1;
void *getObjectPtr(UInt16 objID) SECT1;

void setControlValue(UInt16 objID, UInt16 value) SECT1;
Boolean getControlValue(UInt16 objID) SECT1;

void setPopUp(UInt16 popID, UInt16 listID) SECT1;

void setScroll(UInt16 sclID, UInt16 * value, UInt16 total) SECT1;

void setFieldSelection(UInt16 fldID, UInt16 start, UInt16 length) SECT1;
void setFieldScrollValue(UInt16 fldID, UInt16 sclID) SECT1;

void releaseFieldFocus(UInt16 objID) SECT1;
void scrollField(UInt16 fldID, UInt16 lines, WinDirectionType direction) SECT1;

void setControlUsable(UInt16 objID, Boolean value) SECT1;

void setListChoices(UInt16 objID, ListContainPtr list) SECT1;

void setListSelection(UInt16 objID, ListContainPtr list,
    Int16 selectValue) SECT1;
Int16 getListSelection(UInt16 objID, ListContainPtr list) SECT1;
char *getListSelectionText(UInt16 listID, ListContainPtr list) SECT1;

void setField(UInt16 objID, MemHandle fieldText) SECT1;
void setFieldValue(UInt16 objID, MemHandle field, UInt16 value) SECT1;
UInt16 getFieldValue(UInt16 objID, MemHandle field) SECT1;

Int16 getListItem(ListContainPtr list, Int16 index) SECT1;
Int16 getListIndex(ListContainPtr list, Int16 item) SECT1;

void ListPtrFree(ListContainPtr list) SECT1;
ListContainPtr ListPtrNew(UInt16 totalValue) SECT1;

void VersePtrFree(VersePtr verse) SECT1;
VersePtr VersePtrNew() SECT1;

void sortListPtr(ListContainPtr list, Boolean name, Boolean acc) SECT1;

Boolean IsSilkMinimized(void);

// Event Functions

#ifdef SUPPORT_DIA_HANDERA
UInt16 getHanderaButton(UInt16 normalButton) SECT1;
UInt16 getNormalButton(UInt16 h) SECT1;
#else
#define getHanderaButton(x) (x)
#define getNormalButton(x) (x)
#endif

Boolean ApplicationHandleMenu(UInt16 menuID);
Boolean frmMain_HandleEvent(EventPtr event);
Boolean frmGoto_HandleEvent(EventPtr event) SECT1;
Boolean frmFastGoto_HandleEvent(EventPtr event) SECT1;
Boolean frmGotoYCH_HandleEvent(EventPtr event) SECT1;
Boolean frmPref_HandleEvent(EventPtr event) SECT1;
Boolean frmSearch_HandleEvent(EventPtr event) SECT1;
Boolean frmSearchResult_HandleEvent(EventPtr event) SECT1;
Boolean frmBookmark_HandleEvent(EventPtr event) SECT1;
Boolean frmAddBookmark_HandleEvent(EventPtr event) SECT1;
Boolean frmAbout_HandleEvent(EventPtr event) SECT1;
Boolean frmDeleteVer_HandleEvent(EventPtr event) SECT2;
Boolean frmVersionInfo_HandleEvent(EventPtr event) SECT1;
Boolean frmMemoEdit_HandleEvent(EventPtr event);
Boolean frmSkinChooser_HandleEvent(EventPtr event) SECT1;
Boolean frmAnnoteEdit_HandleEvent(EventPtr event) SECT2;
Boolean frmExportToMemo_HandleEvent(EventPtr event) SECT2;
Boolean frmVersionOrder_HandleEvent(EventPtr event) SECT2;

#ifdef OPT_SHARED_ACTION_QUEUE
void EnqueueSharedAction(SharedActionType action);
#endif

// snapshot
ListContainPtr SnpGetSnapshotList(int type);
void SnpSelectSnapshot(UInt16 recnum, int type);

// xref
ListContainPtr xrefMakeList(UInt16 book, UInt16 chap, UInt16 verse) SECT4;
void xrefGoto(Int16 point) SECT4;
void xrefOpen() SECT4;
void xrefClose() SECT4;

// search
void SrcOpenSearch();
void SrcCloseSearch();
void gotoResult();

// charmap
void initChars(char *args);

// main
void lowMem();
void FatalError(UInt16 id);
void writeString(UInt16 messageID, char **handle);
UInt16 forwardLookup(UInt16 * numLookupList, UInt16 totalValue, UInt16 value);
UInt16 reverseLookup(UInt16 * numLookupList, UInt16 totalValue, UInt16 value);
UInt32 romVersion;

// Skin support
SECT2 Boolean IsSkinEnabled(UInt16 card, LocalID id);
Err SECT2 GetNextSkin(Boolean start, DmSearchStateType * state,
    UInt16 * skinCard, LocalID * skinID);

void SetAutoOff(void);
void UnSetAutoOff(void);

Boolean IsPalmTX( void );

#define BibleAppID 'PBLP'
#define appCreator BibleAppID
#define BibleKeyboardMapType 'keyb'
#define resizePrefsID 2
#define limitsPrefsID 3
#define resizePrefsVersion 0

#define MinimizeScreen()
#define generic_OnOpen(e,f) true
#define generic_OnWinEnter() true
#define ResetScreen( r )
#define pinAvailable 1


#define FTR_WORD_CACHE_START    1100

extern WordCacheInfo wordCacheInfo;

#ifndef MemZero
#define MemZero( p, s )  MemSet( ( p ), ( s ), 0 )
#endif

#define INIT_NIGHT_MODE    0
#define UPDATE_NIGHT_MODE  1
#define SET_DAY_COLOR      2
#define SET_TITLE_VISIBLE  3
#define RESTORE_DAY_COLORS 4
#define UPDATE_DAY_COLORS  5
#define FAKE_UPDATE_NIGHT_MODE  6

void NightModeForceUpdate(void);
void NightMode(Char mode);
void LightModeOn(Boolean keylight, UInt16 lightModeP);
void LightModeOff();
void SaveLightSate(Boolean *keylight, UInt16 *lightModeP);
void hsExSetCapability(void);
void FrmSetTitleNightMode(FormType *formP, Char *newTitle, Boolean bDrawForm);

#endif                          // _PALMBIBLEPLUS_PALMBIBLE_H_
