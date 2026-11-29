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

#ifndef _PALMBIBLEPLUS_CONFIG_H_        //Josh Little, 03-28-2004: taken from Robert O'Connor's version
#define _PALMBIBLEPLUS_CONFIG_H_        //Josh Little, 03-28-2004: taken from Robert O'Connor's version

#include "flags.h"

// Structure Definition

#define COMMAND_CHAR      14
#define COMMAND_CHAR_R    'r'
#define COMMAND_CHAR_G    'g'
#define COMMAND_CHAR_B    'b'
#define COMMAND_INDEX_R    0
#define COMMAND_INDEX_G    1
#define COMMAND_INDEX_B    2
#define NUM_COMMAND_CHAR   3

typedef struct ConfigType {
    UInt16 lineSpace;
    UInt16 wordSpace;
    Boolean noBlankNormal;
    Boolean noBlankDual;
    Boolean nothing;

    RGBColorType bookColor;
    RGBColorType descColor;
    RGBColorType chapterColor;
    RGBColorType verseColor;
    RGBColorType textColor;

	Boolean boldBook;
    Boolean boldDesc;
    Boolean boldChapter;
    Boolean boldVerse;
    Boolean boldText;
    Boolean useVBold;

    Boolean dualView;
    ViewerType upperViewer;
    ViewerType lowerViewer;

    Boolean inSearch;
    UInt16 searchVersion;
    BookmarkType searchFrom;
    BookmarkType searchTo;
    BookmarkType searchProgress;
    UInt16 resultLine;
    BookmarkType result[totalResultLine];

    UInt16 lastTotalVersion;
    RGBColorType splitLineColor;
    RGBColorType splitLineSelectedColor;
    RGBColorType bookmarksColors[dmRecNumCategories];
    Char prefsSection;
    RGBColorType cmdColors[NUM_COMMAND_CHAR];

    Boolean nightMode;
    RGBColorType bookNColor;
    RGBColorType descNColor;
    RGBColorType chapterNColor;
    RGBColorType verseNColor;
    RGBColorType textNColor;
} ConfigType;
typedef ConfigType *ConfigPtr;

typedef struct BookLocation_s {
    UInt16 book;
    UInt16 chapter;
    UInt16 verse;
} BookLocation;

/* for forward-compat, the least-significant reserved flag will always be set.
 * when you see a flag that does not set the least-significant reserved flag,
 * you know that the flag belongs to an old config file.
 * Set the unconfigured flags to the default flag, and set the new
 * LEAST_RESERV flag.
 */

struct YCHConfigType_v3_s {
    UInt16 version;
    UInt16 highliteIdx;         // Index of the highlite color (pre-OS4)
    RGBColorType highliteRGB;   // RGB of the highlite color (post-OS4)
    UInt16 flags;               // see ych_flag_*

    /*
     * reserved for future use
     */
    UInt8 bookmarkCat;
    UInt8 reservedByte;
    UInt16 searchMode;
    UInt16 noteLoc;
    UInt16 flags2;              // see ych_flag2_*
    UInt16 searchType;
    UInt16 lastForm;            // For returning to a last form for dialogs which can be called from different forms.
    // -->e.g. The frmAddBookmark which can be either called by frmMain or from frmBookmark.

    UInt16 bookCount;
    BookLocation locations[0];
};

typedef enum {
    ROTATE_ZERO = 0,
    ROTATE_MINUS90,
    ROTATE_PLUS90
} RotateType;

/* The only things that should live here are things which need to persist
 * from invocation to invocation. Globals live in PalmBible.h yihchun 4/2/04
 */
#define YCH_CURRENT_VERSION      4

/* Where the divider line goes */
#define DIVIDER_RATIO_MAX 32768u

typedef struct YCHConfigType_s {
    UInt16 version;             // how long user has to enter another char
    UInt16 highliteIdx;         // Index of the highlite color (pre-OS4)
    RGBColorType highliteRGB;   // RGB of the highlite color (post-OS4)
    UInt16 flags;               // see ych_flag_*

    /*
     * reserved for future use
     */
    UInt8 bookmarkCat;
    UInt8 reservedByte;
    UInt16 searchMode;
    UInt16 noteLoc;
    UInt16 flags2;              // see ych_flag2_*
    UInt16 searchType;
    UInt16 sreserved0;

    UInt16 graffitiPause;
    UInt16 flags3;

    UInt16 rotate;
    UInt16 dividerRatio;
    UInt16 numKeyboardDefaults;
    UInt16 speechVolume;

    UInt16 sreserved5;
    UInt16 sreserved6;
    UInt16 sreserved7;
    UInt16 sreserved8;
    UInt16 sreserved9;
    UInt16 sreserved10;
    UInt16 sreserved11;
    UInt16 sreserved12;
    UInt16 sreserved13;
    UInt16 sreserved14;
    UInt16 sreserved15;
    UInt16 sreserved16;

    UInt32 lreserved1;
    UInt32 lreserved2;
    UInt32 lreserved3;
    UInt32 lreserved4;
    UInt32 lreserved5;
    UInt32 lreserved6;
    UInt32 lreserved7;
    UInt32 lreserved8;
    UInt32 lreserved9;
    UInt32 lreserved10;
    UInt32 lreserved11;
    UInt32 lreserved12;
    UInt32 lreserved13;
    UInt32 lreserved14;
    UInt32 lreserved15;
    UInt32 lreserved16;

    UInt16 bookCount;
    BookLocation locations[0];
    /*
     * You absolutely postively cannot place anything after this.
     * * yihchun 4/2/04
     */
    //UInt16       searchType;
} YCHConfigType;
typedef YCHConfigType *YCHConfigPtr;

typedef enum {
    TYPE_PROTOCANONICAL_OT = 0,
    TYPE_DEUTEROCANONICAL_OT,
    TYPE_NT,
    TYPE_OTHER,
    TYPE_RESERVED1,
    TYPE_RESERVED2,
    TYPE_RESERVED3,
    TYPE_RESERVED4,
    TYPE_RESERVED5,
    TYPE_RESERVED6,
    TYPE_RESERVED7,
    TYPE_RESERVED8
} BookType;
#define NUM_BOOK_TYPES ( TYPE_RESERVED8 + 1 )

typedef struct {
    Char databaseName[ dmDBNameLength ];
    UInt32 lastUsedTime;
    UInt32 timeChosen; /* in seconds */
    UInt16 entryNum;
    UInt16 scrollPosition;
    UInt16 version[ NUM_BOOK_TYPES ];
} LectionaryConfigType;

LectionaryConfigType lectionary;

// List of shared actions assigned to menus, gui buttons, hardware buttons, graffiti strokes, etc.
//Josh Little, 03-28-2004: taken from Robert O'Connor's version
typedef enum {
    SHARED_ACTION_NONE = 0,
    SHARED_ACTION_FULL_PAGE_UP,
    SHARED_ACTION_FULL_PAGE_DOWN,
    SHARED_ACTION_PREVIOUS_CHAPTER,
    SHARED_ACTION_NEXT_CHAPTER,
    SHARED_ACTION_PREVIOUS_VERSE,
    SHARED_ACTION_NEXT_VERSE,
    SHARED_ACTION_GO_BACK,
    SHARED_ACTION_GO_FORWARD,
    SHARED_ACTION_DELETE_VERSION_FORM,
    SHARED_ACTION_SHOW_BOOK_FORM,
    SHARED_ACTION_SHOW_GOTO_FORM,
    SHARED_ACTION_SHOW_BOOKMARKS_FORM,
    SHARED_ACTION_ADD_BOOKMARK,
    SHARED_ACTION_SHOW_PERSONAL_NOTE_FORM,
    // Bit of a misnomer here, since it shows either find form or results form.
    SHARED_ACTION_SHOW_FIND_FORM,
    SHARED_ACTION_TOGGLE_FOOTNOTES,
    SHARED_ACTION_SPLIT_UNSPLIT_WINDOW,
    SHARED_ACTION_SWAP_SPLIT_WINDOWS,
    SHARED_ACTION_COPY_SCREEN,
    SHARED_ACTION_COPY_VERSE,
    SHARED_ACTION_SHOW_PREFERENCES_FORM,
    SHARED_ACTION_SHOW_CONTROLS_FORM,
    // Navigation snapshots are on main form. Search snapshots on Find form.
    SHARED_ACTION_SHOW_SNAPSHOT_NAVIGATE_POPUP,
    SHARED_ACTION_SHOW_SELECT_BIBLE_POPUP,
    // SHOW_SKINS_FORM last, since will roll into prefs form.
    SHARED_ACTION_SHOW_SKINS_FORM,
    // SHOW_ABOUT_BIBLES also going last, since likely will be replace as roll into Library.
    SHARED_ACTION_SHOW_ABOUT_BIBLES_FORM,
    SHARED_ACTION_COMMAND_STROKE,
    SHARED_ACTION_MENU,
    SHARED_ACTION_BRIGHTNESS_ADJUST,
    SHARED_ACTION_TOGGLE_BACKLIGHT,
    SHARED_ACTION_CONTRAST_ADJUST,
    SHARED_ACTION_NEXT_SEARCH_RESULT,
    SHARED_ACTION_PREVIOUS_SEARCH_RESULT,
    SHARED_ACTION_CROSSREFERENCE,
    SHARED_ACTION_VERSE_SEPARATOR,
    SHARED_ACTION_COPY_VERSE_REFERENCE,
    SHARED_ACTION_TOGGLE_SONY_STATUS_BAR,
    SHARED_ACTION_ROTATE_CW,
    SHARED_ACTION_ROTATE_CCW,
    SHARED_ACTION_SWAP_SPLIT_TYPE,
    SHARED_ACTION_WINDOW_DECREASE,
    SHARED_ACTION_WINDOW_INCREASE,
    SHARED_ACTION_CHANGE_ACTIVE,
    SHARED_ACTION_TOGGLE_AUTOSCROLL,
    SHARED_ACTION_PREVIOUS_BOOK,
    SHARED_ACTION_NEXT_BOOK,
    SHARED_ACTION_SPEAK_TEXT,
    SHARED_ACTION_SPEAK_VERSE,
    SHARED_ACTION_SPEAK_LABELED_VERSE,
    SHARED_ACTION_COPY_VERSE_AT,
    SHARED_ACTION_VERSION_ORDER,
	SHARED_ACTION_TOGGLE_NIGHTMODE,
} SharedActionType;             // This is a "SelectType" in Plucker source.

YCHConfigPtr myconfig;

// Public Functions

Boolean CfgOpenConfig() SECT1;
void CfgCloseConfig() SECT1;
void CfgSetDefaultVersion() SECT1;
void CfgSetChapterVerse(UInt16 book, UInt16 chapter, UInt16 verse);
void CfgGetChapterVerse(UInt16 book, UInt16 * chapter, UInt16 * verse);
void CfgSaveConfig();

typedef struct {
    UInt16 dmxVersionLimit;
    UInt16 AutoOffTime;
    UInt16 prevAutoOffTime;
    UInt32 AutoScrollSpeed;
    UInt32 AutoScrollTime;
    Boolean AutoScroll;
    Boolean statusbar;
    Boolean searchLauncher;
    UInt16 dmCategory;
} LimitsType;

extern LimitsType limits;
LimitsType *Limits(void);

void LoadLimits(void);
void SaveLimits(void);

#define NUM_VERSION_LIMITS  7
extern UInt16 versionLimits[];

#define DEFAULT_AUTOOFF_TIME  255
#define NUM_AUTOOFF_TYPES  6
extern UInt16 autoffLimits[];

#define PREF_LIMITS 3

typedef enum {
    AUTOSCROLL_ON = 0,
    AUTOSCROLL_OFF,
    AUTOSCROLL_TOGGLE,
    AUTOSCROLL_IS_ON,
    AUTOSCROLL_LAP,
    AUTOSCROLL_UPDATE_TICKS,
    AUTOSCROLL_INC_SPEED,
    AUTOSCROLL_DEC_SPEED
} AutoScrollType;

Int32 DoAutoScroll(AutoScrollType mode);

#endif                          //Josh Little, 03-28-2004: taken from Robert O'Connor's version
