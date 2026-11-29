/*
 * $Id: frmMain.c,v 1.241 2013/12/03 13:48:09 arpruss Exp $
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
#include <WinGlue.h>
#include <FrmGlue.h>
#ifdef SUPPORT_DIA_HANDERA
#include <TrgChars.h>
#endif
#include "sonyjog.h"
#include "tw.h"
#include "PalmBible.h"
#include "PalmBible_res.h"
#include "PalmChars.h"
#include "keyboard.h"
#include "rotate.h"
#include "prefsdisplay.h"
#include "DIA.h"
#include "hires.h"
#ifdef OPT_SPEAK
#include "flite.h"
#endif
#include "hsExt.h"

// #define TEST_SPEAK  // For testing speech without Moose

#define handeraJogUp               vchrPrevField
#define handeraJogDown             vchrNextField
#define handeraJogRelease          chrCarriageReturn
#define handeraJogBack             chrEscape

#ifndef vchrRockerUp

/* OS6 and Tapwave */
#define vchrRockerUp               0x0132
#define vchrRockerDown             0x0133
#define vchrRockerLeft             0x0134
#define vchrRockerRight            0x0135
#define vchrRockerCenter           0x0136

#endif

ViewerType upperViewer;
Boolean upperViewerOpen;
ViewerType lowerViewer;
Boolean lowerViewerOpen;
ViewerType *currentViewer;

static FormPtr form;

#ifdef OPT_SPEAK
Boolean speaking = false;
Boolean haveFlite = false;
static ReaderType speakReader;
static Char *speechBuffer = NULL;
static UInt16 fliteRefNum;
#endif
static Boolean updateMainOnReentry = false;
static Coord lastX;
static Coord lastY;
static Boolean upperView = true;
static Boolean penDowned = false;
static UInt16 redrawTitle = 0;
static WinHandle bufferWin;
static Boolean disableUpdate = false;
static RectangleType dividerBound;
static Boolean checkForSingleTap = false;
static UInt32 singleTapTime = 0;
static UInt32 penDownTime = 0;

static char *fmnTitle;

static UInt16 lastChapter, lastVerse;
static UInt16 screenHeight;

#define DOUBLETAP_SPATIAL_TOLERANCE   6
#define DOUBLETAP_TEMPORAL_TOLERANCE 70

#define INPUT_STATE_NULL    0
#define INPUT_STATE_ADJ_TOP 1
#define INPUT_STATE_ADJ_BOT 2
#define INPUT_STATE_SET_CH  3
#define INPUT_STATE_SET_VS  4

static UInt16 numInput = 0;
static UInt16 inputState = INPUT_STATE_NULL;
static UInt32 lastCharTim = 0;
extern Int16 lineSpaceAdj;

static char *dummy[1] = { "" };

static UInt16 maxTitleWidth = 64;
static UInt16 maxTitleRscWidth = 0;

#define MAX_COLORS_TO_CHANGE 19

typedef struct {
	RGBColorType color[MAX_COLORS_TO_CHANGE];
	IndexedColorType book;
    IndexedColorType chapter;
    IndexedColorType desc;
    IndexedColorType verse;
    IndexedColorType text;
	Boolean keylight;
	UInt16 lightMode;
} UINightModeType;

static UINightModeType UINightMode;

static FRMMAIN_SECTION Boolean HandleKeyboardAction(WChar ch);
static FRMMAIN_SECTION Boolean frmMain_Redraw(EventPtr event);
static FRMMAIN_SECTION void drawDivider(void);
FRMMAIN_SECTION void CopyVerse(void);
static FRMMAIN_SECTION void XRef(UInt16 chapter, UInt16 verse);

typedef struct {
    UInt16 key;
    UInt16 id;
    Boolean active;
    Char *altText;
} IconMapType;

static IconMapType iconMap[] = {
    {0, MainBatteryLevelGadget, 0, "Bt"},
    {0, MainSignalLevelGadget , 0, "Sg"},
    {0, MainBluetoothGadget   , 0, "Bl"},
    {FAKE_KEY_BTN_TOGGLE_DUAL, btnToggleDual, 0, "Tg"},
    {FAKE_KEY_BTN_SNAPSHOT, btnSnapshot, 0, "Sn"},
    {FAKE_KEY_BTN_BOOKMARK, btnBookmark, 0, "BM"},
    {FAKE_KEY_BTN_SEARCH, btnSearch, 0, "Fd"},
    {FAKE_KEY_BTN_GOTO, btnGoto, 0, "Go"},
    {FAKE_KEY_BTN_SETVER, btnSetVer, 0, "Vr"},
    {FAKE_KEY_BTN_SWAPVER, btnSwapVer, 0, "Sw"},
    {0, btnForward, 1, ">"},
    {0, btnBack, 1, "<"}
};

#define NUM_ICONS ( sizeof( iconMap ) / sizeof( iconMap[ 0 ] ))
#define NUM_CUSTOMIZABLE_ICONS ( NUM_ICONS - 2)

static int handeraButton[][2] = {
 { btnToggleDual, btnToggleDualHandera },
 { btnSnapshot, btnSnapshotHandera },
 { btnBookmark, btnBookmarkHandera },
 { btnSearch, btnSearchHandera },
 { btnGoto, btnGotoHandera },
 { btnSetVer, btnSetVerHandera },
 { btnSwapVer, btnSwapVerHandera },
 { btnForward, btnForwardHandera },
 { btnBack, btnBackHandera } };

#define NUM_HANDERA_BUTTONS (sizeof( handeraButton ) / sizeof( *handeraButton ))

#define TITLELEN 128

static Coord prevX = -1 - DOUBLETAP_SPATIAL_TOLERANCE;
static Coord prevY = -1 - DOUBLETAP_SPATIAL_TOLERANCE;

Boolean DetectDoubleTap(Coord x, Coord y)
{
    static UInt32 prevTime = 0;
    Int32 d2;

    d2 = (x - prevX) * (Int32) (x - prevX) + (y - prevY) * (Int32) (y - prevY);

    if (DOUBLETAP_SPATIAL_TOLERANCE * DOUBLETAP_SPATIAL_TOLERANCE < d2
        || (UInt32)DOUBLETAP_TEMPORAL_TOLERANCE * SysTicksPerSecond() < 100l * (TimGetTicks() - prevTime)) {
        prevX = x;
        prevY = y;
        prevTime = TimGetTicks();
        return false;
    } else {
        prevX = -1 - DOUBLETAP_SPATIAL_TOLERANCE;
        prevY = -1 - DOUBLETAP_SPATIAL_TOLERANCE;
        prevTime = 0;
        return true;
    }
}

/* Update the main form */
void UpdateMain(void)
{
    EventType e;

    MemSet(&e, sizeof(EventType), 0);
    e.eType = frmUpdateEvent;
    e.data.frmUpdate.formID = frmMain;
    e.data.frmUpdate.updateCode = viewUpdateCode;
    EvtAddUniqueEventToQueue(&e, 0, true);
}

void UpdateMainOnReentry(void)
{
    updateMainOnReentry = true;
}

/* Handle a keyboard press via the keyboard map */
Boolean HandleKeyboardAction(WChar ch   /* character to handle */
    )
{
    SharedActionType action;

    RotateArrowKeys(&ch);
    action = GetKeyboardAction(ch, 0);
    if (action == SHARED_ACTION_NONE)
        return false;
    DoSharedAction(action);
    return true;
}

/* clean up positioning code : arpruss 04/13/04 */
static FRMMAIN_SECTION void PositionControlsRight(void)
{
	Boolean bGadgetCapability;
    Coord rightMostControlX;
    UInt16 i;
    Coord extentX;
    UInt16 index;

    FrmCopyTitle(form, "                  ");

    WinGetDisplayExtent(&extentX, NULL);

    rightMostControlX = extentX - 1;

	bGadgetCapability = hsExtGadgetCapability();

	for (i = 0; i <= 2; i++) {
		iconMap[i].active = bGadgetCapability;
	}

    if (GetDIAHardware() == DIA_HARDWARE_HANDERA) {
        for (i = 0 ; i < NUM_HANDERA_BUTTONS ; i++)
             FrmHideObject(form, FrmGetObjectIndex(form, handeraButton[i][0]));
    }
    else {
        for (i = 0 ; i < NUM_HANDERA_BUTTONS ; i++)
             FrmHideObject(form, FrmGetObjectIndex(form, handeraButton[i][1]));
    }

    for (i = 0; i < NUM_ICONS; i++) {
        index = FrmGetObjectIndex(form, getHanderaButton(iconMap[i].id));
        if (index <0)
            continue;
        if (i > 2 && i < NUM_CUSTOMIZABLE_ICONS) {
            iconMap[i].active = (GetKeyboardAction(iconMap[i].key, 0) != SHARED_ACTION_NONE);
            if (!iconMap[i].active) {
                FrmHideObject(form, index);
            }
        }
        if (iconMap[i].active) {
            Coord x, y;
            RectangleType bounds;

            if (!os35) {
                CtlSetLabel(FrmGetObjectPtr(form, index), iconMap[i].altText);
            }
            FrmGetObjectBounds(form, index, &bounds);
            rightMostControlX -= bounds.extent.x;
            FrmGetObjectPosition(form, index, &x, &y);
            if (x != rightMostControlX)
                FrmHideObject(form, index);
        }
    }

    rightMostControlX = extentX - 1;

    for (i = 0; i < NUM_ICONS; i++) {
        if (iconMap[i].active) {
            Coord x, y;
            RectangleType bounds;

            index = FrmGetObjectIndex(form, getHanderaButton(iconMap[i].id));

            FrmGetObjectBounds(form, index, &bounds);
            rightMostControlX -= bounds.extent.x;
            FrmGetObjectPosition(form, index, &x, &y);

            if (x != rightMostControlX) {
                FrmSetObjectPosition(form, index, rightMostControlX, y);
            }
            if (i < NUM_CUSTOMIZABLE_ICONS ||
                (iconMap[i].id == btnForward && history.totalForward > 0)
                || (iconMap[i].id == btnBack && history.totalBack > 0)) {
                FrmShowObject(form, index);
            }
        }
		if (bGadgetCapability && iconMap[i].id == MainBluetoothGadget){
			rightMostControlX -= 2;
		}
    }
    maxTitleWidth = rightMostControlX > maxTitleRscWidth? maxTitleRscWidth: rightMostControlX;
}

static FRMMAIN_SECTION void drawTitle(char *title)
{
    RectangleType fmnTitleBound;
    IndexedColorType orgTextColor, orgForeColor, orgBackColor;

    orgTextColor = orgForeColor = orgBackColor = 0;

    if (GET_FLAG_HIRES_TITLE()) {
        static char thetitle[TITLELEN + 1];
        UInt16 i;

//              RectangleType patch;

        fmnTitleBound.topLeft.x = 0;
        fmnTitleBound.topLeft.y = 0;

        fmnTitleBound.extent.x = maxTitleWidth;
        fmnTitleBound.extent.y = 16 - 3;

        i = StrLen(title);
        if (i > TITLELEN)
            i = TITLELEN;

        FntSetFont(HanderaAdjustFont(1));
        for (; i; i--)
            if (FntCharsWidth(title, i) <= maxTitleWidth - 6)
                break;

        StrNCopy(thetitle, title, i);
        thetitle[i] = '\0';

        /*
         * if (os35) {
         * orgForeColor = WinSetForeColor(
         * UIColorGetTableEntryIndex(
         * UIMenuSelectedFill));
         *
         * orgBackColor = WinSetBackColor(
         * UIColorGetTableEntryIndex(
         * UIMenuSelectedFill));
         *
         * orgTextColor = WinSetTextColor(orgBackColor);
         * }
         * WinEraseRectangle(&fmnTitleBound, 0);
         *
         * fmnTitleBound.extent.x = FntCharsWidth(title, i)+6;
         *
         * WinDrawRectangle(&fmnTitleBound, 3);
         *
         * patch.extent.x = patch.extent.y = 3;
         * patch.topLeft.x = 0;
         * patch.topLeft.y = fmnTitleBound.extent.y-3;
         * WinDrawRectangle(&patch, 0);
         * patch.topLeft.x += fmnTitleBound.extent.x-3;
         * WinDrawRectangle(&patch, 0);
         *
         */
        /*
         * rramirez 2004/04/01
         * There is a problem when the current title is shorter than
         * the previous, FrmCopyTitle does the job, but not
         * FrmSetTitle, so I changed again and set the title in
         * the resource of grater size
         */
		if (os35 && nightMode){
         	orgForeColor = WinSetTextColor(RGBToIndex(255,255,255));
         	WinEraseRectangle(&fmnTitleBound, 0);
			WinDrawChars(thetitle, i, 3, 2);
         	WinSetTextColor(orgForeColor);
		}else{
        	FrmCopyTitle(form, thetitle);
		}
        /*
         * if (os35) {
         * WinSetForeColor(orgForeColor);
         * WinSetBackColor(orgBackColor);
         * WinSetTextColor(orgTextColor);
         * }
         */
        FntSetFont(HanderaAdjustFont(0));

    } else {
        WinHandle titleWin;
        WinHandle drawWin;
        UInt16 titleWidth;
        UInt16 error;
        FontID font;
        UInt16 charHeight;

        if (GET_FLAG_BUSY_TITLE())
            font = HanderaAdjustFont(0);
        else
            font = HanderaAdjustFont(1);
        FntSetFont(font);

        charHeight = FntCharHeight();
        if (charHeight < 11)
            charHeight = 11;

        fmnTitleBound.topLeft.x = 0;
        fmnTitleBound.topLeft.y = 0;

        fmnTitleBound.extent.x = maxTitleWidth;
        fmnTitleBound.extent.y = FntCharHeight() + 6;

        titleWin =
            WinCreateOffscreenWindow(maxTitleWidth, charHeight + 4,
            screenFormat, &error);
        drawWin = WinSetDrawWindow(titleWin);

        FntSetFont(font);

        titleWidth = FntCharsWidth(title, StrLen(title));

        WinEraseRectangle(&fmnTitleBound, 0);

        if (titleWidth < maxTitleWidth - 5)
            fmnTitleBound.extent.x = titleWidth + 5;

        if (os35) {
            orgForeColor =
                WinSetForeColor(UIColorGetTableEntryIndex(UIMenuSelectedFill));

            orgBackColor =
                WinSetBackColor(UIColorGetTableEntryIndex(UIMenuSelectedFill));

            orgTextColor = WinSetTextColor(orgBackColor);

            WinDrawRectangle(&fmnTitleBound, 3);
            WinGlueDrawTruncChars(title, StrLen(title), 3, 2,
                maxTitleWidth - 5);
            //WinDrawTruncChars(title, StrLen(title), 0, 2,
            //                  maxTitleWidth);

            WinSetForeColor(orgForeColor);
            WinSetBackColor(orgBackColor);
            WinSetTextColor(orgTextColor);
        } else {
            WinGlueDrawTruncChars(title, StrLen(title), 3, 2,
                maxTitleWidth - 5);
            //WinDrawTruncChars(title, StrLen(title), 0, 2,
            //                  maxTitleWidth);
            WinInvertRectangle(&fmnTitleBound, 3);
        }

        fmnTitleBound.extent.x = maxTitleWidth;
        if (GetDIAHardware() == DIA_HARDWARE_HANDERA)
            fmnTitleBound.extent.y = charHeight + 4;
        else
            fmnTitleBound.extent.y = charHeight + 2;

        WinCopyRectangle(titleWin, drawWin, &fmnTitleBound, 0, 0, winPaint);
        WinSetDrawWindow(drawWin);

        WinDeleteWindow(titleWin, false);

        FntSetFont(HanderaAdjustFont(0));
    }
}

static Boolean dontDrawTitleVerse = false;

static FRMMAIN_SECTION void drawTitleVerse()
{
    char *verseText;
    char *lowerVerName;
    char *upperVerName;
    char buffer[512];

    if (dontDrawTitleVerse)
        return;
    dontDrawTitleVerse = true;

    verseText =
        InfGetSimpleFormattedVerse(upperViewer.version, upperViewer.book,
        upperViewer.chapter, upperViewer.verse);

    upperVerName = InfGetVersionName(upperViewer.version);

	if (verseText != NULL){
    	if (GET_FLAG_BUSY_TITLE()) {
    	    if (dualView) {
    	        lowerVerName = InfGetVersionName(lowerViewer.version);

    	        StrPrintF(buffer, "%s(%s/%s)", verseText, upperVerName,
    	            lowerVerName);
    	        MemPtrFree(lowerVerName);
    	    } else {
    	        StrPrintF(buffer, "%s(%s)", verseText, upperVerName);
    	    }

    	    drawTitle(buffer);
    	} else {
    	    drawTitle(verseText);
    	}

    	MemPtrFree(verseText);
	}
    MemPtrFree(upperVerName);

    dontDrawTitleVerse = false;
}

static FRMMAIN_SECTION void drawDivider(void)
{
    IndexedColorType oldColor;
    IndexedColorType color1;
    IndexedColorType color2;

    // arpruss: 04/04/04
    if (!dualView)
        return;

    // arpruss: 06/15/04: clear area

    RotEraseRectangle(&dividerBound, 0);

    if (upperView) {
        color1 = splitLineSelectedColorIndex;
        color2 = splitLineColorIndex;
    } else {
        color1 = splitLineColorIndex;
        color2 = splitLineSelectedColorIndex;
    }
    oldColor = SafeWinSetForeColor(color1);
    if (GET_FLAG_SPLIT_HORIZONTALLY()) {
        RotDrawLine(upperViewer.bound.topLeft.x + upperViewer.bound.extent.x +
            1, upperViewer.bound.topLeft.y,
            upperViewer.bound.topLeft.x + upperViewer.bound.extent.x + 1,
            upperViewer.bound.topLeft.y + upperViewer.bound.extent.y);
        SafeWinSetForeColor(color2);
        RotDrawLine(upperViewer.bound.topLeft.x + upperViewer.bound.extent.x +
            2, upperViewer.bound.topLeft.y,
            upperViewer.bound.topLeft.x + upperViewer.bound.extent.x + 2,
            upperViewer.bound.topLeft.y + upperViewer.bound.extent.y);
    } else {
        RotDrawLine(upperViewer.bound.topLeft.x,
            upperViewer.bound.topLeft.y + upperViewer.bound.extent.y + 1,
            upperViewer.bound.topLeft.x + upperViewer.bound.extent.x,
            upperViewer.bound.topLeft.y + upperViewer.bound.extent.y + 1);
        SafeWinSetForeColor(color2);
        RotDrawLine(upperViewer.bound.topLeft.x,
            upperViewer.bound.topLeft.y + upperViewer.bound.extent.y + 2,
            upperViewer.bound.topLeft.x + upperViewer.bound.extent.x,
            upperViewer.bound.topLeft.y + upperViewer.bound.extent.y + 2);
    }
    SafeWinSetForeColor(oldColor);
}

/*-----------------16/12/2008 02:22p.---------------
 * Forn ninght Mode support
 * --------------------------------------------------*/
void FrmSetTitleNightMode(FormType *formP, Char *newTitle, Boolean bDrawForm)
{
	if (nightMode){
		FrmDrawForm(formP);
		NightMode(SET_TITLE_VISIBLE);
	}

	FrmSetTitle(formP, newTitle);

	if (nightMode){
		NightMode(UPDATE_NIGHT_MODE);

	} else if (bDrawForm){
		FrmDrawForm(formP);

	}
}

void NightModeForceUpdate(void)
{
	NightMode(FAKE_UPDATE_NIGHT_MODE);
	NightMode(UPDATE_NIGHT_MODE);
}

void NightMode(Char mode)
{
 	RGBColorType color;
	static Char _mode = FAKE_UPDATE_NIGHT_MODE + 1;
	static Boolean _n = false;

	if ( _mode == mode && _n == nightMode){
		return;
	}
	_mode = mode;
	_n = nightMode;

    if (os35){
		UInt8 i;
		// Don't change this order!
		UInt8 colorsToChange[] = {
			/* black */
			UIDialogFill, UIFieldBackground, UIFieldTextHighlightForeground, UIFormFill, UIFormFrame,
			UIMenuFill, UIObjectFill,

			/* verseNColorIndex */
			UIObjectSelectedForeground,
			UIMenuSelectedFill,

			/* textNColorIndex */
			UIDialogFrame, UIFieldCaret, UIFieldText, UIMenuForeground, UIMenuFrame,
			UIObjectForeground, UIObjectFrame, UIObjectSelectedFill, UIFieldTextHighlightBackground, UIFieldTextLines
			};

		if (mode == INIT_NIGHT_MODE){
    		UINightMode.book = bookColorIndex;
    		UINightMode.chapter = chapterColorIndex;
    		UINightMode.desc = descColorIndex;
    		UINightMode.verse = verseColorIndex;
    		UINightMode.text = textColorIndex;

			for (i = 0; i < MAX_COLORS_TO_CHANGE; i++){
				UIColorGetTableEntryRGB(colorsToChange[i], &UINightMode.color[i]);
			}

			hsExSetCapability();
			SaveLightSate(&UINightMode.keylight, &UINightMode.lightMode);

			mode = UPDATE_NIGHT_MODE;

		}
		if (mode == INIT_NIGHT_MODE || mode == UPDATE_DAY_COLORS){
    		UINightMode.book = bookColorIndex;
    		UINightMode.chapter = chapterColorIndex;
    		UINightMode.desc = descColorIndex;
    		UINightMode.verse = verseColorIndex;
    		UINightMode.text = textColorIndex;

		} else if (mode == RESTORE_DAY_COLORS){
			bookColorIndex = UINightMode.book;
			chapterColorIndex = UINightMode.chapter;
			descColorIndex = UINightMode.desc;
			verseColorIndex = UINightMode.verse;
			textColorIndex = UINightMode.text;
		}

		if (mode == UPDATE_DAY_COLORS || mode == RESTORE_DAY_COLORS){
			// nothing

		} else if ( !nightMode || mode == SET_DAY_COLOR){
			bookColorIndex = UINightMode.book;
			chapterColorIndex = UINightMode.chapter;
			descColorIndex = UINightMode.desc;
			verseColorIndex = UINightMode.verse;
			textColorIndex = UINightMode.text;

			for (i=0; i < MAX_COLORS_TO_CHANGE; i++){
				UIColorSetTableEntry(colorsToChange[i], &UINightMode.color[i]);
			}

			LightModeOn(UINightMode.keylight, UINightMode.lightMode);

		} else if ( nightMode && mode == SET_TITLE_VISIBLE ){
			color.r = color.g = color.b = 255;
			UIColorSetTableEntry(UIFormFill, &color);

		} else if ( mode == UPDATE_NIGHT_MODE ) {

			LightModeOff();

			bookColorIndex = bookNColorIndex;
			chapterColorIndex = chapterNColorIndex;
			descColorIndex = descNColorIndex;
			verseColorIndex = verseNColorIndex;
			textColorIndex = textNColorIndex;

			color.r = color.g = color.b = 0;

			for (i=0; i < MAX_COLORS_TO_CHANGE; i++){
				if (colorsToChange[i] == UIObjectSelectedForeground){
					WinIndexToRGB(verseNColorIndex, &color);

				} else if (colorsToChange[i] == UIDialogFrame){
					WinIndexToRGB (textNColorIndex, &color);
				}

				UIColorSetTableEntry(colorsToChange[i], &color);
			}

    		WinSetBackColor(RGBToIndex(0, 0, 0));
		}
	}
}

// arpruss 05/21/2004: if refresh is set, display is erased and
//  the lower viewer position tweaked
static FRMMAIN_SECTION void redrawViewer(Boolean refresh)
{
    WinHandle drawWin = NULL;
    static Boolean busy = false;

    if (busy) {
        UpdateMain();
        return;
    }

    busy = true;

    RenCheckFontHt();

    currentForm = form;

    if (!GET_FLAG_TITLE_SWITCHES()) {
        drawTitleVerse();
    }

    if (history.totalForward > 0) {
        setControlUsable(getHanderaButton(btnForward), true);
    } else {
        setControlUsable(getHanderaButton(btnForward), false);
    }

    if (history.totalBack > 0) {
        setControlUsable(getHanderaButton(btnBack), true);
    } else {
        setControlUsable(getHanderaButton(btnBack), false);
    }

    if (doubleBuffered) {
        drawWin = WinSetDrawWindow(bufferWin);
    }

    if (dualView) {
        if (refresh)
            RotEraseRectangle(&(fullBound), 0);
        upperViewer.bound = upperBound;
        VwrRedrawViewer(&upperViewer, refresh);

        drawDivider();

        lowerViewer.book = upperViewer.book;
        lowerViewer.chapter = upperViewer.chapter;
        lowerViewer.verse = upperViewer.verse;
		if (lowerViewer.book != lowerViewer.reader.book)
			lowerViewer.version = FixVersionNumber(lowerViewer.version, lowerViewer.book);

        VwrRelRedrawViewer(&lowerViewer, &upperViewer, refresh);
    } else {
        upperViewer.bound = fullBound;
        VwrRedrawViewer(&upperViewer, refresh);
    }

    if (doubleBuffered) {
        RotCopyRectangle(bufferWin, drawWin, &fullBound, fullBound.topLeft.x,
            fullBound.topLeft.y, winPaint);
        WinSetDrawWindow(drawWin);
    }

    busy = false;
}

void redrawMain()
{
    FrmDrawForm(form);
    redrawViewer(true);
}

static FRMMAIN_SECTION void moveViewer(WinDirectionType moveDir, Coord moveValue)
{
    WinHandle drawWin = NULL;

    if (doubleBuffered) {
        drawWin = WinSetDrawWindow(bufferWin);
    }

    lastChapter = upperViewer.chapter;
    lastVerse = upperViewer.verse;

    if (dualView) {
        if (upperView) {
            VwrScrollViewer(&upperViewer, moveDir, moveValue);
            VwrRelScrollViewer(&lowerViewer, &upperViewer);
        } else {
            if (lowerViewer.enabled) {
                VwrScrollViewer(&lowerViewer, moveDir, moveValue);
                VwrRelScrollViewer(&upperViewer, &lowerViewer);
            }
        }
    } else {
        VwrScrollViewer(&upperViewer, moveDir, moveValue);
    }


    if (doubleBuffered) {
        WinCopyRectangle(bufferWin, drawWin, &fullBound, fullBound.topLeft.x,
            fullBound.topLeft.y, winPaint);
        WinSetDrawWindow(drawWin);
    }

    if (lastChapter != upperViewer.chapter || lastVerse != upperViewer.verse) {
        drawTitleVerse();
    }
}

static FRMMAIN_SECTION UInt16 linesToMove(void)
{
    UInt16 totalMove;
    Int16 correctLineSpace;

    correctLineSpace = lineSpace + lineSpaceAdj;

    // arpruss 04/07/04: fix paging in full screen mode
    if (dualView) {
    	totalMove =
    	    (upperView ? upperBound.extent.y : lowerBound.extent.y) /
    	    correctLineSpace;
    	if (GET_FLAG_SPLIT_HORIZONTALLY() && !GET_FLAG_SCROLL_SCREEN())
    	    totalMove--;
    } else {
    	totalMove = fullBound.extent.y / correctLineSpace;

		if (fullBound.extent.y > 160){
			if (GET_FLAG_SCROLL_SCREEN()){
				if (lineSpace != midLineSpace){
    	        	totalMove++;
				}
			} else {
				if (lineSpace == midLineSpace){
    	        	totalMove--;
				}
			}
		} else {
			if (GET_FLAG_SCROLL_SCREEN()){
				if (lineSpace == highLineSpace){
    	        	totalMove++;
				}
			} else {
				if (lineSpace != highLineSpace){
    	        	totalMove--;
				}
			}
		}
    }

	return totalMove;
}

static FRMMAIN_SECTION void moveViewerLines(WinDirectionType moveDir)
{
	UInt16 moveLines;
    UInt16 quarter, half, i;
    Coord correctLineSpace;

	moveLines = linesToMove();

    correctLineSpace = lineSpace + lineSpaceAdj;

    drawTitleVerse();
    //dontDrawTitleVerse = true;

    if (GET_FLAG_SMOOTH_SCROLL()) {
        quarter = correctLineSpace / 4;
        half = correctLineSpace - quarter * 2;

        // For HandEra Fix

        moveViewer(moveDir, quarter * 2);

        /*
         * moveViewer(moveDir, quarter);
         * moveViewer(moveDir, quarter);
         */
        moveViewer(moveDir, half);

        if (moveLines >= 6) {
            moveViewer(moveDir, correctLineSpace);

            for (i = 0; i < (moveLines - 4) / 2; i++) {
                moveViewer(moveDir, correctLineSpace * 2);
            }

            if (moveLines / 2 * 2 != moveLines) {
                moveViewer(moveDir, correctLineSpace);
            }

            moveViewer(moveDir, correctLineSpace);
        } else {
            // For HandEra Fix

            moveViewer(moveDir, correctLineSpace * (moveLines - 2));

            /*
             * for (i=0; i< moveLines - 2; i++){
             * moveViewer(moveDir, correctLineSpace);
             * }
             */
        }

        moveViewer(moveDir, half);

        // For HandEra Fix
        moveViewer(moveDir, quarter * 2);
    } else {
        moveViewer(moveDir, correctLineSpace * moveLines);
    }

    if (GET_FLAG_CTN_REDRAW())
        redrawViewer(false);

    /*
     * moveViewer(moveDir, quarter);
     * moveViewer(moveDir, quarter);
     */

    //dontDrawTitleVerse = false;
    //drawTitleVerse();
    redrawTitle = titleStateSeconds;
}

extern Char copyWord[];
extern Boolean renCopyRef;
extern Boolean renCopy;
extern Boolean renSkip;
extern Boolean renCopyToPPI;
extern Coord renCopyX, renCopyY;
extern RectangleType renCopyInvert;
UInt16 xrefChapter, xrefVerse;
static void frmMain_Viewers_DoubleTap() FRMMAIN_SECTION;

char **PopupListInViewerOptions;

void DrawPopupListInViewer(Int16 itemNum, RectangleType *bounds, Char **str)
{
	Int16 width;
    FontID oldFont;

	str= PopupListInViewerOptions;

	oldFont = FntGetFont();

	FntSetFont(HanderaAdjustFont(symbolFont));
	width = FntCharWidth(symbolSmallDownArrow);
	if (itemNum == 2 ){
		WinDrawChar(symbolSmallUpArrow, bounds->topLeft.x, bounds->topLeft.y);
	} else if (itemNum == 3 ){
		WinDrawChar(symbolSmallDownArrow, bounds->topLeft.x, bounds->topLeft.y);
	}
	FntSetFont(HanderaAdjustFont(stdFont));
	WinDrawChars(str[itemNum], StrLen(str[itemNum]), bounds->topLeft.x + width + 1, bounds->topLeft.y);
    FntSetFont(oldFont);
}

static void frmMain_ShowPopupListInViewer(EventPtr event)
{
	if ((TimGetTicks() - penDownTime) * 100l > (UInt32)SysTicksPerSecond() * DOUBLETAP_TEMPORAL_TOLERANCE + 1 &&
	        (event->screenX - prevX) * (Int32) (event->screenX - prevX) + (event->screenY - prevY) * (Int32) (event->screenY - prevY)
	        < DOUBLETAP_SPATIAL_TOLERANCE * 2 &&
                           GET_FLAG_SHOW_POPUP_LIST_IN_VIEWER()){
		renCopyRef = true;
		frmMain_Viewers_DoubleTap(event);
		if (GET_FLAG_LONG_TAP_POPUP_XREF()) {
    		    renCopyRef = false;
                    if (xrefChapter && xrefVerse) {
                            XRef(xrefChapter, xrefVerse);
                    }
                }
		if (xrefChapter && xrefVerse && renCopyRef)
		{
			Char *str[] = {0, 0, 0, 0};
			UInt16 strID[] = {strBookmark, strCopyVerse, strSearch, strSearch};
			MemHandle hHandle[4];
			Int16 i, sCount = sizeof( str ) / sizeof( str[ 0 ] ) ;
			UInt16 maxlen = 0;
			ListType* list;
			Int16 index = -1;
			UInt16 listIndex;

			FntSetFont(HanderaAdjustFont(symbolFont));
			listIndex = FntCharWidth(symbolSmallDownArrow);
			FntSetFont(HanderaAdjustFont(stdFont));

			for (i = 0; i < sCount; i++){
				hHandle[i] = DmGetResource('tSTR', strID[i]);
				str[i] = MemHandleLock(hHandle[i]);
				index = FntCharsWidth(str[i], StrLen(str[i])) + listIndex;
				maxlen =  index > maxlen? index: maxlen;
			}
			if(LstNewList((void**)&form,1,event->screenX,event->screenY,maxlen + listIndex,50,stdFont,4,2) == 0){
				listIndex = FrmGetObjectIndex(form, (UInt16)1);
				list = (ListType*)FrmGetObjectPtr(form, listIndex );
				LstSetDrawFunction (list, DrawPopupListInViewer);
				PopupListInViewerOptions = str;
				LstSetListChoices(list, NULL, sCount);
				index = LstPopupList(list);
				FrmRemoveObject(&form, listIndex);
			}

			for (i = 0; i < sCount; i++){
				MemHandleUnlock( hHandle[i] );
				DmReleaseResource( hHandle[i] );
			}

			renCopyRef = true;

			switch (index){
				case 0:
					DoSharedAction(SHARED_ACTION_ADD_BOOKMARK);
					break;
				case 1:
					DoSharedAction(SHARED_ACTION_COPY_VERSE_AT);
					break;
				case 2:
					renCopyRef = false;
					DoSharedAction(SHARED_ACTION_PREVIOUS_SEARCH_RESULT);
					break;
				case 3:
					renCopyRef = false;
					DoSharedAction(SHARED_ACTION_NEXT_SEARCH_RESULT);
					break;
				default:
					renCopyRef = false;
					break;
			}
		}
	}
}

static FRMMAIN_SECTION Boolean frmMain_OnPenUp(EventPtr event)
{
    if (!penDowned) {
        return false;
    } else {
        penDowned = false;

        redrawTitle = titleStateSeconds;
		frmMain_ShowPopupListInViewer(event);
        return true;
    }
}

/* look up string with Plucker Plugin Interface */
static void PPI(Char * string, UInt16 length)
{
    LocalID dbID;

	DoAutoScroll(AUTOSCROLL_OFF);
    dbID = DmFindDatabase(0, "PPI");
    if (dbID != 0) {
        UInt32 outputValue;
        UInt16 oldCoordSys;

        /*
         * Make as much memory as possible available to callee
         */
        PurgeHeap();

        oldCoordSys = PalmSetCoordinateSystem(kCoordinatesStandard);

		NightMode(SET_DAY_COLOR);

        SysAppLaunch(0, dbID, 0, sysAppLaunchCmdCustomBase, string,
            &outputValue);

		NightMode(UPDATE_NIGHT_MODE);

        PalmSetCoordinateSystem(oldCoordSys);
    }
}

// 04/02/04: arpruss
static FRMMAIN_SECTION void XRef(UInt16 chapter, UInt16 verse)
{
    if (chapter && verse) {
        ListContainPtr xrefList;

        // arpruss: query: what if the tap was in the lower viewer?
        xrefList = xrefMakeList(upperViewer.book, chapter, verse);
        if (xrefList) {
            Int16 sel;

            setListChoices(lstSnapshot, xrefList);
            setListSelection(lstSnapshot, xrefList, -1);
            sel = LstPopupList(getObjectPtr(lstSnapshot));
            if (sel > -1)
                xrefGoto(sel);
        }
    }
}

static FRMMAIN_SECTION void frmMain_Viewers_DoubleTap(EventPtr event)
{
    renCopy = true;
    renCopyToPPI = !!GET_FLAG_PPI();
    renCopyX = event->screenX;
    renCopyY = event->screenY;
    RotFromScreenXY(&renCopyX, &renCopyY);
    AdjustCoordStandardToNative(&renCopyX);
    AdjustCoordStandardToNative(&renCopyY);
    copyWord[0] = 0;

    xrefChapter = xrefVerse = 0;

    redrawViewer(false);

    renSkip = false;
    renCopy = false;

    if ( !*copyWord && (xrefChapter && xrefVerse && !renCopyRef)) {
        XRef(xrefChapter, xrefVerse);
    } else if (*copyWord && !renCopyRef) {
        UInt16 oldCoordSys;

        oldCoordSys = PalmSetCoordinateSystem(kCoordinatesNative);
        RotInvertRectangle(&renCopyInvert, 0);
        SysTaskDelay(SysTicksPerSecond() / 10);
        RotInvertRectangle(&renCopyInvert, 0);
        PalmSetCoordinateSystem(oldCoordSys);
        if (renCopyToPPI) {
            EventType e;

            MemSet(&e, sizeof(EventType), 0);
            e.eType = usrCallPPIEvent;
            EvtAddEventToQueue(&e);
        } else {
            ClipboardAddItem(clipboardText, copyWord, StrLen(copyWord));
        }
    }
    renCopyToPPI = false;
    renCopy = false;
}

static FRMMAIN_SECTION Boolean frmMain_ggtUpperView_OnPenDown(EventPtr event)
{
    drawTitleVerse();

    if (DetectDoubleTap(event->screenX, event->screenY))
        frmMain_Viewers_DoubleTap(event);

    if (!upperView) {
        upperView = true;
        drawDivider();
    }
    penDowned = true;
    lastX = event->screenX;
    lastY = event->screenY;
    return true;
}

static FRMMAIN_SECTION Boolean frmMain_ggtLowerView_OnPenDown(EventPtr event)
{
    drawTitleVerse();

    if (DetectDoubleTap(event->screenX, event->screenY)) {
        frmMain_Viewers_DoubleTap(event);
    } else {
        if (upperView) {
            upperView = false;
            drawDivider();
        }
        penDowned = true;
        lastX = event->screenX;
        lastY = event->screenY;
    }

    return true;
}

static FRMMAIN_SECTION Boolean frmMain_ggtView_OnPenDown(EventPtr event)
{
    drawTitleVerse();

    if (DetectDoubleTap(event->screenX, event->screenY)) {
        frmMain_Viewers_DoubleTap(event);
    } else {
        penDowned = true;
        lastX = event->screenX;
        lastY = event->screenY;
    }
    return true;
}

static FRMMAIN_SECTION Boolean frmMain_ggtView_OnPenMove(EventPtr event)
{
    if (penDowned) {
        Coord newX;
        Coord newY;
        Coord lX;
        Coord lY;
        Coord moveValue;
        WinDirectionType moveDir;

		newX = event->screenX;
        newY = event->screenY;

        lX = lastX;
        lY = lastY;

        RotFromScreenXY(&newX, &newY);
        RotFromScreenXY(&lX, &lY);

        if (lY < newY) {
            moveDir = winDown;
            moveValue = newY - lY;
        } else {
            moveDir = winUp;
            moveValue = lY - newY;
        }

        if (moveValue > moveTH) {
            moveViewer(moveDir, moveValue);
            lastX = event->screenX;
            lastY = event->screenY;
        }
        //return true;
        return false;
    } else {
        return false;
    }
}


static FRMMAIN_SECTION Boolean frmMain_OnUpdate(EventPtr event)
{
    switch (event->data.frmUpdate.updateCode) {
        case viewUpdateCode:
        case frmRedrawUpdateCode:      // arpruss: must respond to this!
            updateMainOnReentry = false;
//                      drawTitleVerse();
//                      redrawViewer(true);
            frmMain_Redraw(event);
            redrawTitle = titleStateSeconds;
            break;
        default:
            // For HandEra Fix
            FrmDrawForm(form);
            redrawViewer(true);
            //return false;
            break;
    }

    screenHeight = fullBound.extent.y + 1;
    return true;
}

/*
 * Josh Little, 03-28-2004:
 *
 * renamed function to work with Robert O'Connor's shared actions
 *
 * DoSharedAction[IntentedAction]
 *
 */


static FRMMAIN_SECTION void DoNewPosition(void)
{
    upperViewer.offset = 0;

    drawTitleVerse();
    redrawViewer(true);
    redrawTitle = titleStateSeconds;
}


static FRMMAIN_SECTION Boolean DoSharedActionPreviousBook()
{
    if (1 < upperViewer.book) {
        if (upperViewer.verse == 1 && upperViewer.chapter == 1) {
            upperViewer.book =
                InfGetBookOffset(upperViewer.version, upperViewer.book, -1);
        } else {
            upperViewer.verse = 1;
            upperViewer.chapter = 1;
        }
    }

    DoNewPosition();

    return true;
}


static FRMMAIN_SECTION Boolean DoSharedActionNextBook()
{
    UInt16 book;

    book = upperViewer.book;

    upperViewer.book =
        InfGetBookOffset(upperViewer.version, upperViewer.book, 1);

    if (upperViewer.book != book) {
        upperViewer.verse = 1;
        upperViewer.chapter = 1;
    } else {
        upperViewer.chapter =
            InfGetTotalChapter(upperViewer.version, upperViewer.book);
        upperViewer.verse =
            InfGetTotalVerse(upperViewer.version, upperViewer.book,
            upperViewer.chapter);
    }

    DoNewPosition();

    return true;
}


static FRMMAIN_SECTION Boolean DoSharedActionPreviousChapter()
{
    UInt16 book = upperViewer.book;

    if (upperViewer.verse == 1) //Josh Little, 03-28-2004: first call to previous chapter goes to verse 1 of current chapter if not already there
        upperViewer.chapter--;
    if (!upperViewer.chapter) {
        upperViewer.book = InfGetBookOffset(upperViewer.version, book, -1);
        upperViewer.chapter =
            InfGetTotalChapter(upperViewer.version, upperViewer.book);
        if (upperViewer.book == book)
            upperViewer.chapter = 1;
    }

    upperViewer.verse = 1;

    DoNewPosition();

    return true;
}

static FRMMAIN_SECTION Boolean DoSharedActionNextChapter()
{
    UInt16 book = upperViewer.book;
    UInt16 max;

    max = InfGetTotalChapter(upperViewer.version, upperViewer.book);
    upperViewer.chapter++;
    upperViewer.verse = 1;      //Josh Little, 03-28-2004: IMHO, increment should go to verse 1 of next chapter
    if (upperViewer.chapter > max) {
        upperViewer.book = InfGetBookOffset(upperViewer.version, book, 1);
        upperViewer.chapter = 1;
        if (upperViewer.book == book) {
            upperViewer.chapter = max;
            upperViewer.verse =
                InfGetTotalVerse(upperViewer.version, upperViewer.book,
                upperViewer.chapter);
        }
    }
//  if (upperViewer.verse > InfGetTotalVerse(upperViewer.version, upperViewer.book, upperViewer.chapter))    //Josh Little, 03-28-2004: IMHO, increment should go to verse 1 of next chapter
//    upperViewer.verse = 1;


    upperViewer.offset = 0;

    DoNewPosition();

    return true;
}

static FRMMAIN_SECTION Boolean DoSharedActionPreviousVerse()
{                               //Josh Little, 03-28-2004: new, to allow verse increment/decrement
    UInt16 book = upperViewer.book;
    Boolean isStartOfBible = false;

    upperViewer.verse--;

    if (!upperViewer.verse) {
        upperViewer.chapter--;
        if (!upperViewer.chapter) {
            upperViewer.book = InfGetBookOffset(upperViewer.version, book, -1);
            upperViewer.chapter =
                InfGetTotalChapter(upperViewer.version, upperViewer.book);
            if (upperViewer.book == book)
                isStartOfBible = true;
        }
        upperViewer.verse =
            InfGetTotalVerse(upperViewer.version, upperViewer.book,
            upperViewer.chapter);
        if (isStartOfBible) {
            upperViewer.chapter = 1;
            upperViewer.verse = 1;
        }
    }

    DoNewPosition();

    return true;
}

static FRMMAIN_SECTION Boolean DoSharedActionNextVerse()
{                               //Josh Little, 03-28-2004: new, to allow verse increment/decrement
    UInt16 book = upperViewer.book;
    Boolean isEndOfBible = false;
    UInt16 maxChapters;
    UInt16 maxVerses;

    maxChapters = InfGetTotalChapter(upperViewer.version, upperViewer.book);
    maxVerses =
        InfGetTotalVerse(upperViewer.version, upperViewer.book,
        upperViewer.chapter);
    upperViewer.verse++;
    if (upperViewer.verse > maxVerses) {
        upperViewer.chapter++;
        if (upperViewer.chapter > maxChapters) {
            upperViewer.book = InfGetBookOffset(upperViewer.version, book, 1);
            upperViewer.chapter = 1;
            if (upperViewer.book == book)
                isEndOfBible = true;
        }
        upperViewer.verse = 1;
    }

    if (isEndOfBible) {
        upperViewer.chapter = maxChapters;
        upperViewer.verse = maxVerses;
    }

    DoNewPosition();

    return true;
}

// Josh Little, 03-28-2004: new function, to allow verse increment/decrement
/* This routine handles a Graffiti swipe from upper left to lower right (i.e., grfTempShiftExtended). */
/* This Graffiti swipe is used for going to the next verse (under Graffiti 1 only). */
// arpruss 04/05/04: should not be a shared action as it is pointless for a user to
//   to assign it to anything
FRMMAIN_SECTION Boolean HandleSwipeGesture(void)
{
    Boolean empty;
    UInt16 tempShift;
    UInt32 empty2;
    Boolean handled;

    empty = false;
    tempShift = false;
    handled = false;

    //check if OS uses Graffiti 2, which won't allow this function to work
    if ((FtrGet('grft', 1110, &empty2) == errNone)
        || (FtrGet('grf2', 1110, &empty2) == errNone))
        return handled;

    GrfGetState(&empty, &empty, &tempShift, &empty);
    if (tempShift == grfTempShiftExtended) {
        handled = HandleKeyboardAction(FAKE_KEY_GESTURE_DIAGONAL_RIGHT);
        GrfSetState(0, 0, 0);
        handled = true;
    }

    return handled;
}

// Yih-Chun, 4/1/04: allow configuration of verse separator
static FRMMAIN_SECTION Boolean DoSharedActionVerseSeparator()
{
    numInput = 0;
    inputState = INPUT_STATE_SET_VS;
    lastCharTim = TimGetTicks();
    return true;
}

static FRMMAIN_SECTION Boolean CopyVerseReference(UInt16 version, UInt16 book,
                                                UInt16 chapter, UInt16 verse)
{
	Boolean copied = false;
    char *formattedVerse;

	formattedVerse = InfGetSimpleFormattedVerse(version, book, chapter,verse);

    if (formattedVerse) {
        ClipboardAddItem(clipboardText, formattedVerse, StrLen(formattedVerse));
        MemPtrFree(formattedVerse);
		copied = true;
    }
	return copied;
}

// Yih-Chun, 4/1/04: copy the verse reference of current verse
static FRMMAIN_SECTION Boolean DoSharedActionCopyVerseReference()
{
	CopyVerseReference(currentViewer->version, currentViewer->book,
	                           currentViewer->chapter, currentViewer->verse);

    return true;
}

static FRMMAIN_SECTION Boolean DoSharedActionCopyVerseAt()
{
	ReaderType popReader;
	Char *verseBuffer;

	verseBuffer = MemPtrNew(MAX_SPEAKABLE_TEXT + 1);
	if (verseBuffer){

		RdrOpenReader(&popReader);

    	if (RdrSeekVerse(&popReader, currentViewer->version,
				  currentViewer->book, xrefChapter, xrefVerse )){

    		RdrGetCurrentVerseAsString(&popReader, verseBuffer);
			if (!CopyVerseReference(currentViewer->version,
			                   currentViewer->book, xrefChapter, xrefVerse)){
        		ClipboardAppendItem(clipboardText, " ", 1);
			}
    	    ClipboardAppendItem(clipboardText, verseBuffer, StrLen(verseBuffer));
		} else {
			Char *s = "No se pudo copiar!";
    	    ClipboardAddItem(clipboardText, s, StrLen(s));
		}

    	RdrCloseReader(&popReader);
    	MemPtrFree(verseBuffer);
	}
	renCopyRef = false;

	return true;
}

static FRMMAIN_SECTION Boolean frmMain_OnKeyDown(EventPtr event)
{
    UInt16 key;
    UInt16 modifiers;
    UInt16 max;
    UInt32 now = TimGetTicks();
    int pushhistory = 0;
    static UInt32 last_l = 0;

    key = event->data.keyDown.chr;

    modifiers = event->data.keyDown.modifiers;

//    { Char s[55]; StrPrintF( s, " %x %x ", key, event->data.keyDown.modifiers );
//    WinDrawChars( s, StrLen(s), SysRandom(0)%120, SysRandom(0)%120 ); }

	if (modifiers & optionKeyMask && key == vchrHardRockerCenter){ // && (modifiers & shiftKeyMask)
		{
			Char s[ 55 ];
			StrPrintF( s, "%d %d %d %d", modifiers,  optionKeyMask, modifiers & optionKeyMask, key);
			FrmCustomAlert(altDebug, s, "", "");
		}
        return false;
	}

#ifdef SUPPORT_DIA_HANDERA
    /*
     * Remap TRG jogdial to Sony jogdial
     */

    switch (key) {
        case vchrTrgJogUp:
            key = vchrJogUp;
            break;
        case vchrTrgJogDown:
            key = vchrJogDown;
            break;
        case vchrTrgJogPush:
            key = vchrJogPush;
            break;
        case vchrTrgAux:
            key = vchrJogBack;
            break;
    }

    if (GetDIAHardware() == DIA_HARDWARE_HANDERA)
        switch (key) {
            case handeraJogUp:
                key = vchrJogUp;
                break;
            case handeraJogDown:
                key = vchrJogDown;
                break;
            case handeraJogRelease:
                key = vchrJogPush;
                break;
            case handeraJogBack:
                key = vchrJogBack;
                break;
        }
#endif
    /*
     * tapwave keys
     */


    switch (key) {
        case vchrRockerUp:
            return HandleKeyboardAction(FAKE_KEY_NAV_UP);
        case vchrRockerDown:
            return HandleKeyboardAction(FAKE_KEY_NAV_DOWN);
        case vchrRockerLeft:
            return HandleKeyboardAction(FAKE_KEY_NAV_LEFT);
        case vchrRockerRight:
            return HandleKeyboardAction(FAKE_KEY_NAV_RIGHT);
        case vchrRockerCenter:
            return HandleKeyboardAction(FAKE_KEY_NAV_PRESS);
    }

    if (IsFiveWayNavEvent(event)) {
        // arpruss 04/05/04: need the vchrPageUp/Down options for Treo 600
        if (NavDirectionPressed(event, Up) || key == vchrPageUp)
            return HandleKeyboardAction(FAKE_KEY_NAV_UP);

        if (NavDirectionPressed(event, Down) || key == vchrPageDown)
            return HandleKeyboardAction(FAKE_KEY_NAV_DOWN);

        if (NavDirectionPressed(event, Left))
            return HandleKeyboardAction(FAKE_KEY_NAV_LEFT);

        if (NavDirectionPressed(event, Right))
            return HandleKeyboardAction(FAKE_KEY_NAV_RIGHT);

        if (NavSelectPressed(event))
            return HandleKeyboardAction(FAKE_KEY_NAV_PRESS);

        return false;
    }

    if (key == vchrHardRockerCenter) {
        if (!(modifiers & willSendUpKeyMask)) {
            return HandleKeyboardAction(FAKE_KEY_NAV_PRESS);
        }
        else {
            return SysHandleEvent(event);
        }
    }

    if (key == vchrJogPush) {
        return HandleKeyboardAction(vchrJogPush);       // arpruss: 04/05/04
    }
    // arpruss: 04/05/04: make gestures configurable

	// rramirez: 20/11/2008 10:26a.
	// Lest's verify if there is a custom configuration for this 'key'

	if (HandleKeyboardAction(key))
		return true;

    if (key == backspaceChr && (now - last_l) > SysTicksPerSecond()) {
        numInput = 0;
        if (HandleKeyboardAction(FAKE_KEY_GESTURE_LEFT))
            return true;
        else
            return HandleKeyboardAction(backspaceChr);
    }

    if (key == ' ' || key == '-') {     //Josh: make work with Graffiti 2 in number area
        if (HandleKeyboardAction(FAKE_KEY_GESTURE_RIGHT))
            return true;
    }

    if ((key == '/' || key == chrLineFeed)) {
        if (HandleKeyboardAction(FAKE_KEY_GESTURE_DIAGONAL_LEFT))
            return true;
    }

    if (key == '\\') {          //Josh Little, 03-28-2004: new, to allow verse increment/decrement
        if (HandleKeyboardAction(FAKE_KEY_GESTURE_DIAGONAL_RIGHT))
            return true;
    }

    switch (key) {
        case 'l':
        case 'L':
            last_l = now;
            return true;
            break;
/* arpruss 06/18/2005: Should be taken care of in main event loop already. */
#if 0
/*
        case vchrHard1:
        case vchrHard2:
        case vchrHard3:
        case vchrHard4:
            if (HandleKeyboardAction(key))
                return true;
            return SysHandleEvent(event);
            break;
*/
#endif
        default:
            if (HandleKeyboardAction(key))
                return true;
            break;
    }

    if (now < lastCharTim || (now - lastCharTim) > 3 * SysTicksPerSecond()) {
        pushhistory = 1;
        numInput = 0;
        inputState = INPUT_STATE_NULL;
    }

    switch (key) {
        case 'b':
        case 'B':
            numInput = 0;
            inputState = INPUT_STATE_ADJ_TOP;
            if (dualView)
                inputState = INPUT_STATE_ADJ_BOT;
            break;
        case 't':
        case 'T':
        case '\'':
            numInput = 0;
            inputState = INPUT_STATE_ADJ_TOP;
            break;
        case 'h':
        case 'H':
            if (inputState == INPUT_STATE_ADJ_TOP)
                versionLang[upperViewer.version - 1] = RenLangHebrew;
            if (inputState == INPUT_STATE_ADJ_BOT)
                versionLang[lowerViewer.version - 1] = RenLangHebrew;
            redrawViewer(true);
            break;
        case 'g':
        case 'G':
            if (inputState == INPUT_STATE_ADJ_TOP)
                versionLang[upperViewer.version - 1] = RenLangGreek;
            if (inputState == INPUT_STATE_ADJ_BOT)
                versionLang[lowerViewer.version - 1] = RenLangGreek;
            redrawViewer(true);
            break;
        case 'i':
        case 'I':
            if (inputState == INPUT_STATE_ADJ_TOP)
                versionLang[upperViewer.version - 1] = RenLangGkInter;
            if (inputState == INPUT_STATE_ADJ_BOT)
                versionLang[lowerViewer.version - 1] = RenLangGkInter;
            redrawViewer(true);
            break;
        case 'x':
        case 'X':
            if (inputState == INPUT_STATE_ADJ_TOP)
                versionLang[upperViewer.version - 1] = RenLangCustom1;
            if (inputState == INPUT_STATE_ADJ_BOT)
                versionLang[lowerViewer.version - 1] = RenLangCustom1;
            redrawViewer(true);
            break;

        case 'r':
        case 'R':
            // arpruss 04/03/04: use flag macros
            if (GET_FLAG_LARGE_FONT()) {
                DEACTIVATE_FLAG_LARGE_FONT();
            } else if (GET_FLAG_TINY_FONT()) {
                DEACTIVATE_FLAG_TINY_FONT();
                ACTIVATE_FLAG_LARGE_FONT();
            } else {
                ACTIVATE_FLAG_TINY_FONT();
            }
#if 0
            if (inputState == INPUT_STATE_ADJ_TOP)
                versionLang[upperViewer.version - 1] = RenLangThin;
            if (inputState == INPUT_STATE_ADJ_BOT)
                versionLang[lowerViewer.version - 1] = RenLangThin;

#endif
            redrawViewer(true);
            break;
        case 's':
        case 'S':
            if (inputState == INPUT_STATE_ADJ_TOP)
                versionLang[upperViewer.version - 1] = RenLangStandard;
            if (inputState == INPUT_STATE_ADJ_BOT)
                versionLang[lowerViewer.version - 1] = RenLangStandard;
            redrawViewer(true);
            break;
        case ':':
        case '!':
        case ';':
        case '|':
        case '.':
        case '\\':
        case ',':
        case '/':
        case '\n':
            numInput = 0;
            inputState = INPUT_STATE_SET_VS;
            break;
        default:
            if (key < '0' || '9' < key)
                break;          // arpruss 04/07/04: fix special chars triggering num input
            if (inputState != INPUT_STATE_SET_VS)
                inputState = INPUT_STATE_SET_CH;
            numInput = 10 * numInput + key - '0';
            if (inputState == INPUT_STATE_SET_CH)
                max = InfGetTotalChapter(upperViewer.version, upperViewer.book);
            else
                max =
                    InfGetTotalVerse(upperViewer.version, upperViewer.book,
                    upperViewer.chapter);
            while (numInput > max) {
                int tmp = 10;

                while (numInput / tmp > 10) {
                    tmp *= 10;
                }
                numInput = numInput % tmp;
                if (tmp == 10)
                    break;
            }

            if (!numInput || numInput > max)
                break;

            if (pushhistory)
                HtyPushHistory();

            if (inputState == INPUT_STATE_SET_CH) {
                if (numInput == upperViewer.chapter && upperViewer.verse == 1)
                    break;
                upperViewer.chapter = numInput;
                upperViewer.verse = 1;
            } else {
                if (numInput == upperViewer.verse)
                    break;
                upperViewer.verse = numInput;
            }
            upperViewer.offset = 0;
            drawTitleVerse();
            redrawViewer(true);
            redrawTitle = titleStateSeconds;
            break;
    }

    lastCharTim = now;
    return true;

    return false;
}

static FRMMAIN_SECTION Boolean frmMain_OnNil(EventPtr event)
{
    if (checkForSingleTap && singleTapTime <= TimGetTicks()) {
        Coord x;
        Coord y;
        Boolean down;

        EvtGetPen(&x, &y, &down);
        checkForSingleTap = false;
        if (!down)
            HandleKeyboardAction(FAKE_KEY_TAP);
    }

    if (redrawTitle && GET_FLAG_TITLE_SWITCHES()) {
        redrawTitle--;
        if (!redrawTitle) {
            drawTitle(fmnTitle);
            redrawTitle = false;
        }
    }

    if (GET_FLAG_CTN_REDRAW())
        redrawViewer(false);

    if (DoAutoScroll(AUTOSCROLL_IS_ON) && DoAutoScroll(AUTOSCROLL_LAP) <= 0) {
        moveViewer(winUp, 1);
        if (!GET_FLAG_AUTOOFF_IN_AUTOSCROLL())
            EvtResetAutoOffTimer();
        DoAutoScroll(AUTOSCROLL_UPDATE_TICKS);
    }

    return false;
}


static FRMMAIN_SECTION void SafeCloseViewer(Boolean * openP, ViewerType * vP)
{
    if (*openP) {
        VwrCloseViewer(vP);
        *openP = false;
    }
}


static FRMMAIN_SECTION Boolean frmMain_OnClose(EventPtr event)
{
    //debugmsg("frmMain_OnClose");
    SafeCloseViewer(&upperViewerOpen, &upperViewer);
    SafeCloseViewer(&lowerViewerOpen, &lowerViewer);

    if (doubleBuffered) {
        WinDeleteWindow(bufferWin, false);
    }

    return false;
}

static FRMMAIN_SECTION Boolean frmMain_Redraw(EventPtr event)
{
    UInt16 ggtViewIndex;
    UInt16 error;
    UInt16 oldCoordSys;

    oldCoordSys = PalmSetCoordinateSystem(kCoordinatesStandard);

    PositionControlsRight();

    if (doubleBuffered) {
        bufferWin = WinCreateOffscreenWindow(160, 160, screenFormat, &error);
        SysFatalAlert("Why is doubleBuffered set?");
        SysReset();
    }

    currentForm = form = FrmGetActiveForm();
    FrmDrawForm(form);

    //debugmsg("FrmGarbage...");

    fmnTitle = (char *) FrmGetTitle(form);

    ggtViewIndex = FrmGetObjectIndex(form, ggtView);
    FrmGetObjectBounds(form, ggtViewIndex, &fullBound);
    RotateOppositeRectangleInPlace(&fullBound);
    if (myconfig->rotate != ROTATE_ZERO) {
        // tweak for better look on rotation
        fullBound.topLeft.x++;
        fullBound.extent.x -= 2;
    }

    upperBound.topLeft = fullBound.topLeft;
    if (myconfig->dividerRatio == 0
        || DIVIDER_RATIO_MAX <= myconfig->dividerRatio) {
        myconfig->dividerRatio = DIVIDER_RATIO_MAX / 2;
    }
    // arpruss: 06/15/04: make it possible to clear divider
    dividerBound = fullBound;

    // arpruss: 04/04/04
    if (GET_FLAG_SPLIT_HORIZONTALLY()) {
        upperBound.extent.x =
            fullBound.extent.x * (UInt32) myconfig->dividerRatio /
            DIVIDER_RATIO_MAX - 2;
        upperBound.extent.y = fullBound.extent.y;

        dividerBound.topLeft.x = upperBound.topLeft.x + upperBound.extent.x;
        dividerBound.extent.x = 4;

        lowerBound.topLeft.x = fullBound.topLeft.x + upperBound.extent.x + 4;
        lowerBound.topLeft.y = fullBound.topLeft.y;
        lowerBound.extent.x = fullBound.extent.x - upperBound.extent.x - 4;
        lowerBound.extent.y = upperBound.extent.y;

    } else {
        upperBound.extent.x = fullBound.extent.x;
        upperBound.extent.y =
            fullBound.extent.y * (UInt32) myconfig->dividerRatio /
            DIVIDER_RATIO_MAX - 2;

        dividerBound.topLeft.y = upperBound.topLeft.y + upperBound.extent.y;
        dividerBound.extent.y = 4;

        lowerBound.topLeft.x = fullBound.topLeft.x;
        lowerBound.topLeft.y = fullBound.topLeft.y + upperBound.extent.y + 4;
        lowerBound.extent.x = upperBound.extent.x;
        lowerBound.extent.y = fullBound.extent.y - upperBound.extent.y - 4;
    }

    if (dualView) {
        upperViewer.bound = upperBound;
    } else {
        upperViewer.bound = fullBound;
    }
    lowerViewer.bound = lowerBound;

    //debugmsg("VwrOpen...");
    SafeCloseViewer(&upperViewerOpen, &upperViewer);
    SafeCloseViewer(&lowerViewerOpen, &lowerViewer);
    VwrOpenViewer(&upperViewer);
    upperViewerOpen = true;
    VwrOpenViewer(&lowerViewer);
    lowerViewerOpen = true;

    drawTitleVerse();
    redrawTitle = true;

    //debugmsg("VwrRedraw...");

    redrawViewer(true);

    screenHeight = fullBound.extent.y + 1;

    PalmSetCoordinateSystem(oldCoordSys);
    //debugmsg("Returning...");
	hsExtStatusGadget(NULL);
    return true;
}

static FRMMAIN_SECTION Boolean frmMain_OnOpen(EventPtr event)
{
    MemHandle hand;
    char *str;
    UInt16 max;

    str = InfGetSimpleFormattedVerse(upperViewer.version,
            upperViewer.book, upperViewer.chapter, upperViewer.verse);

    if ( str == NULL ) {
        CfgSetDefaultVersion();
    }
    else {
        MemPtrFree( str );
    }

    currentForm = form = FrmGetActiveForm();

    // arpruss 05/22/2004: need to draw form before we position anything on it
    FrmDrawForm(form);
    // arrange icons, sizes, etc.
//    ArrangeMainForm();

    /*
     * set the title width
     */
    /*
     * Is this necesary? Since PositionControlsRight() set the
     * maxTitleWidth and here we are overwritting it
	 *
	 * strTitleWidth is used to have the max Title width in
	 * PositionControlsRight()
     *
     */
    hand = DmGetResource('tSTR', strTitleWidth);
    str = MemHandleLock(hand);
    max = StrAToI(str);
	maxTitleRscWidth = max;
    PositionControlsRight();
    //maxTitleWidth = max < maxTitleWidth ? maxTitleWidth : max;
    MemHandleUnlock(hand);
    DmReleaseResource(hand);
	hsExtStatusGadget(form);
    return frmMain_Redraw(event);
}



static FRMMAIN_SECTION Boolean DoSharedActionGoBack()
{
    // 2004-05-05 rramirez: only redraw when necesary
    if (HtyBackHistory()) {
        // FIXME: Why isn't this shared code with the frmMain_OnUpdate?
        drawTitleVerse();

        redrawViewer(true);

        redrawTitle = titleStateSeconds;
    }
    return true;
}

static FRMMAIN_SECTION Boolean DoSharedActionGoForward()
{
    // 2004-05-05 rramirez: only redraw when necesary
    if (HtyForwardHistory()) {
        // FIXME: Why isn't this shared code with the frmMain_OnUpdate?
        drawTitleVerse();

        redrawViewer(true);

        redrawTitle = titleStateSeconds;
    }
    return true;
}

static FRMMAIN_SECTION Boolean DoSharedActionShowSnapshotNavigatePopup()
{
    Int16 ret;
    ListContainPtr snapshotList;

    currentForm = form;

    snapshotList = SnpGetSnapshotList(SNAPSHOT_TYPE_NAVIGATE);
    //setListSelection(lstSnapshot, NULL, -1);
    setListChoices(lstSnapshot, snapshotList);
    setListSelection(lstSnapshot, NULL, 0);

	LstSetHeight(getObjectPtr(lstSnapshot),snapshotList->totalValue);
    ret = LstPopupList(getObjectPtr(lstSnapshot));
    if (ret > -1) {
        SnpSelectSnapshot(snapshotList->numList[ret], SNAPSHOT_TYPE_NAVIGATE);
    }

    LstSetListChoices(getObjectPtr(lstSnapshot), dummy, 0);
    if (snapshotList)
        ListPtrFree(snapshotList);

    return true;
}


static FRMMAIN_SECTION Boolean DoSharedActionShowSelectBiblePopup()
{
    ListContainPtr versionList = InfGetVersionList();
    ListContainPtr bookList;
    Int16 selver;

    currentForm = form;

    setListChoices(lstMainVer, versionList);
    setListSelection(lstMainVer, versionList, currentViewer->version);
	LstSetHeight(getObjectPtr(lstMainVer), versionList->totalValue);

    selver = LstPopupList(getObjectPtr(lstMainVer));
    if (selver > -1) {
        HtyPushHistory();
        currentViewer->version = getListItem(versionList, selver);
        bookList = InfGetComplexBookList(currentViewer->version);
        if (!forwardLookup(bookList->numList, bookList->totalValue,
                currentViewer->book)) {
            CfgSetChapterVerse(upperViewer.book, upperViewer.chapter,
                upperViewer.verse);
            lowerViewer.book = bookList->numList[0];
            upperViewer.book = bookList->numList[0];
            CfgGetChapterVerse(lowerViewer.book, &lowerViewer.chapter,
                &lowerViewer.verse);
            CfgGetChapterVerse(upperViewer.book, &upperViewer.chapter,
                &upperViewer.verse);

        }
        ListPtrFree(bookList);

        upperViewer.offset = lowerViewer.offset = 0;

        drawTitleVerse();
        redrawViewer(true);
        redrawTitle = titleStateSeconds;
    }

    LstSetListChoices(getObjectPtr(lstMainVer), dummy, 0);
    ListPtrFree(versionList);

    return true;
}


static FRMMAIN_SECTION Boolean DoSharedActionDeleteVersionForm()
{
    FrmPopupForm(frmDeleteVer);
    return true;
}


static FRMMAIN_SECTION Boolean DoSharedActionShowOldGotoForm()
{
    FrmGotoForm(frmGoto);
    return true;
}

static FRMMAIN_SECTION Boolean DoSharedActionShowGotoForm()
{
    if (GET_FLAG_OLD_GOTO()) {
        DoSharedActionShowOldGotoForm();
    } else {
        FrmGotoForm(frmFastGoto);
    }

    return true;
}

static FRMMAIN_SECTION Boolean DoSharedActionShowBookForm()
{
    FrmGotoForm(frmGotoYCH);
    return true;
}


static FRMMAIN_SECTION Boolean DoSharedActionShowBookmarksForm()
{
    FrmPopupForm(frmBookmark);
    return true;
}


static FRMMAIN_SECTION Boolean DoSharedActionAddBookmark()
{
/*
	BmkAddBookmark(upperViewer.book, upperViewer.chapter, upperViewer.verse);
    // Returns showing the bookmarks form.
    return DoSharedActionShowBookmarksForm();
*/
    isNewBookmark = true;
    lastForm = frmMain;
    FrmPopupForm(frmAddBookmark);
    return true;

}


static FRMMAIN_SECTION Boolean DoSharedActionShowPersonalNoteForm()
{
    FrmPopupForm(frmMemoEdit);
    return true;
}


static FRMMAIN_SECTION Boolean DoSharedActionShowFindForm()
{
    gotoSearch();
    return true;
}


static FRMMAIN_SECTION Boolean DoSharedActionSplitUnsplitWindow()
{
    HtyPushHistory();
    dualView = !dualView;

    drawTitleVerse();
    redrawViewer(true);
    redrawTitle = titleStateSeconds;
    return true;
}


static FRMMAIN_SECTION Boolean DoSharedActionSwapSplitWindows()
{
    UInt16 tmp = upperViewer.version;
    ListContainPtr bookList;

    HtyPushHistory();

    upperViewer.version = lowerViewer.version;
    lowerViewer.version = tmp;

    upperViewer.offset = lowerViewer.offset = 0;

    bookList = InfGetComplexBookList(upperViewer.version);
    if (!forwardLookup(bookList->numList, bookList->totalValue,
            upperViewer.book)) {
        CfgSetChapterVerse(upperViewer.book, upperViewer.chapter,
            upperViewer.verse);
        lowerViewer.book = bookList->numList[0];
        upperViewer.book = bookList->numList[0];
        CfgGetChapterVerse(lowerViewer.book, &lowerViewer.chapter,
            &lowerViewer.verse);
        CfgGetChapterVerse(upperViewer.book, &upperViewer.chapter,
            &upperViewer.verse);

    }
    ListPtrFree(bookList);

    drawTitleVerse();
    redrawViewer(true);
    redrawTitle = titleStateSeconds;

    return true;
}


static FRMMAIN_SECTION Boolean DoSharedActionToggleFootnotes()
{
    FLIP_FLAG_HIDE_FOOTNOTES();
    UpdateMain();
    return true;
}


static FRMMAIN_SECTION Boolean DoSharedActionCopyScreen()
{
    CopyViewerToClipboard(&upperViewer, true, false, true);
    if (dualView) {
        ClipboardAppendItem(clipboardText, "\n", 1);
        CopyViewerToClipboard(&lowerViewer, true, true, true);
    }
    return true;
}


static FRMMAIN_SECTION Boolean DoSharedActionCopyVerse()
{
    CopyViewerToClipboard(&upperViewer, false, false, true);
    if (dualView) {
        ClipboardAppendItem(clipboardText, "\n", 1);
        CopyViewerToClipboard(&lowerViewer, false, true, true);
    }
    return true;
}


#ifdef OPT_SPEAK
FRMMAIN_SECTION void AdjustVersePunctuation(Char * s)
{
    Char *out;
    Char *in;

    out = s;
    in = s;

    while (*in) {
        if (*in == ' ' && NULL != StrChr("-.,?!;:)>}]", in[1]))
            in++;
        *out++ = *in++;
    }

    *out = 0;
}



FRMMAIN_SECTION void InitSpeak(void)
{
#ifdef TEST_SPEAK
    speechBuffer = MemPtrNew(MAX_SPEAKABLE_TEXT + 1);
    haveFlite = (speechBuffer != NULL);
#else
    if (errNone == SysLibLoad(FLITE_TYPE, FLITE_CREATOR_ID, &fliteRefNum)) {
        speechBuffer = MemPtrNew(MAX_SPEAKABLE_TEXT + 1);
        RdrOpenReader(&speakReader);
        haveFlite = (speechBuffer != NULL);
    } else {
        haveFlite = false;
    }
#endif
}

static FRMMAIN_SECTION Boolean FliteBusy(void)
{
#ifdef TEST_SPEAK
    return false;
#else
    UInt32 value;

    if (!haveFlite)
        return false;

    return (errNone == FtrGet(FLITE_CREATOR_ID, FTR_FLITE_BUSY, &value));
#endif
}


FRMMAIN_SECTION Boolean TerminateSpeak(void)
{
    if (!haveFlite)
        return true;

    speaking = false;

#ifndef TEST_SPEAK
    if (FliteBusy()) {
        return false;
    }

    SysLibRemove(fliteRefNum);
#endif

    RdrCloseReader(&speakReader);
    MemPtrFree(speechBuffer);

    return true;
}



FRMMAIN_SECTION void Speak(Char * s)
{
    if (!haveFlite || FliteBusy()) {
        speaking = false;
        return;
    }
#ifdef TEST_SPEAK
    FrmCustomAlert(altDebug, s, "", "");
#else
    FtrSet(FLITE_CREATOR_ID, FTR_FLITE_VOLUME, myconfig->speechVolume);
    FliteSpeak(fliteRefNum, s, NULL, "play");
#endif
}



static FRMMAIN_SECTION Boolean DoSharedActionSpeakVerse()
{
    if (!RdrSeekVerse(&speakReader, currentViewer->version,
		      currentViewer->book, currentViewer->chapter,
		      currentViewer->verse))
        return false;

    RdrGetCurrentVerseAsString(&speakReader, speechBuffer);
    AdjustVersePunctuation(speechBuffer);

    Speak(speechBuffer);

    return true;
}



static FRMMAIN_SECTION Boolean DoSharedActionSpeakLabeledVerse()
{
    UInt16 len0;
    char *formattedVerse;

    if (!RdrSeekVerse(&speakReader, currentViewer->version,
		      currentViewer->book, currentViewer->chapter,
		      currentViewer->verse))
        return false;

    formattedVerse = InfGetComplexFormattedVerse(currentViewer->version,
        currentViewer->book, currentViewer->chapter, currentViewer->verse);

    StrCopy(speechBuffer, formattedVerse);

    MemPtrFree(formattedVerse);

    len0 = StrLen(speechBuffer);

    RdrGetCurrentVerseAsString(&speakReader, speechBuffer + len0);
    AdjustVersePunctuation(speechBuffer);

    Speak(speechBuffer);

    return true;
}



static FRMMAIN_SECTION Boolean DoSharedActionSpeakText()
{
    if (speaking) {
        speaking = false;
        FrmPopupForm(frmWaitForEndOfVerse);
        return true;
    } else {
        speaking = true;
        return DoSharedActionSpeakLabeledVerse();
    }
}
#endif


static FRMMAIN_SECTION Boolean DoSharedActionShowPreferencesForm()
{
    FrmPopupForm(frmPref);
    return true;
}


static FRMMAIN_SECTION Boolean DoSharedActionShowSkinsForm()
{
    FrmPopupForm(frmSkinChooser);
    return true;
}


static FRMMAIN_SECTION Boolean DoSharedActionShowAboutBiblesForm()
{
    FrmPopupForm(frmVersionInfo);
    return true;
}

static FRMMAIN_SECTION Boolean DoSharedActionVersionOrder()
{
    FrmPopupForm(frmVersionOrder);
    return true;
}

#if 0                           // not in current version
/* -----------------05/05/2004 01:16p.---------------
 * rramirez:
 * These function were replaced by the corresponding
 * shared action
 * --------------------------------------------------*/
static FRMMAIN_SECTION Boolean frmMain_btnBack_OnSelect(EventPtr event)
{
    if (HtyBackHistory()) {
        drawTitleVerse();

        redrawViewer(true);

        redrawTitle = titleStateSeconds;
    }
    return true;
}

static FRMMAIN_SECTION Boolean frmMain_btnForward_OnSelect(EventPtr event)
{
    return DoSharedAction(SHARED_ACTION_GO_FORWARD);
}
#endif


#if 0                           // not in current version
static FRMMAIN_SECTION Boolean frmMain_btnPref_OnSelect(EventPtr event)
{
    return DoSharedAction(SHARED_ACTION_SHOW_PREFERENCES_FORM);
}
#endif

/* Emit a key */
static FRMMAIN_SECTION void EmitKey(UInt16 key, UInt16 modifiers)
{
    EventType newEvent;

    MemSet(&newEvent, sizeof(newEvent), 0);
    newEvent.eType = keyDownEvent;
    newEvent.data.keyDown.chr = key;
    newEvent.data.keyDown.modifiers = modifiers;
    EvtAddEventToQueue(&newEvent);
}

static FRMMAIN_SECTION void ToggleSonyStatusBar(void)
{
    switch (GetDIAState()) {
        case DIA_STATE_MAX:
        case DIA_STATE_MIN:
            SetDIAState(DIA_STATE_NO_STATUS_BAR);
            Limits()->statusbar = false;
            break;
        case DIA_STATE_NO_STATUS_BAR:
            SetDIAState(DIA_STATE_MIN);
            Limits()->statusbar = true;
            break;
        default:
            break;
    }
}

// Josh Little, 03-28-2004: taken from Robert O'Connor's version
// Do an action that is shared among assigned menus, GUI controls, hardkeys, grafitti, etc.
Boolean DoSharedAction(SharedActionType sharedAction)
{
    Boolean handled = false;
    Boolean autoScrollhandled = false;

    if (!dualView || upperView)
        currentViewer = &upperViewer;
    else
        currentViewer = &lowerViewer;

    inputState = NULL;

    switch (sharedAction) {

            //----------------------------------------------------------------------------
        case SHARED_ACTION_NONE:
            handled = true;
            autoScrollhandled = true;
            break;
            //----------------------------------------------------------------------------
        case SHARED_ACTION_FULL_PAGE_UP:
            if (DoAutoScroll(AUTOSCROLL_IS_ON)) {
                DoAutoScroll(AUTOSCROLL_DEC_SPEED);
            } else {
                moveViewerLines(winDown);
            }
            handled = true;
            autoScrollhandled = true;
            break;
            //----------------------------------------------------------------------------
        case SHARED_ACTION_FULL_PAGE_DOWN:
            if (DoAutoScroll(AUTOSCROLL_IS_ON)) {
                DoAutoScroll(AUTOSCROLL_INC_SPEED);
            } else {
                moveViewerLines(winUp);
            }
            handled = true;
            autoScrollhandled = true;
            break;
            //----------------------------------------------------------------------------
        case SHARED_ACTION_TOGGLE_AUTOSCROLL:
            DoAutoScroll(AUTOSCROLL_TOGGLE);
            autoScrollhandled = true;
            handled = true;
            break;
            //----------------------------------------------------------------------------
        case SHARED_ACTION_PREVIOUS_CHAPTER:
            handled = DoSharedActionPreviousChapter();
            break;
            //----------------------------------------------------------------------------
        case SHARED_ACTION_NEXT_CHAPTER:
            handled = DoSharedActionNextChapter();
            break;
            //----------------------------------------------------------------------------
        case SHARED_ACTION_PREVIOUS_BOOK:
            handled = DoSharedActionPreviousBook();
            break;
            //----------------------------------------------------------------------------
        case SHARED_ACTION_NEXT_BOOK:
            handled = DoSharedActionNextBook();
            break;
            //----------------------------------------------------------------------------
        case SHARED_ACTION_PREVIOUS_VERSE:
            handled = DoSharedActionPreviousVerse();
            break;
            //----------------------------------------------------------------------------
        case SHARED_ACTION_NEXT_VERSE:
            handled = DoSharedActionNextVerse();
            break;
            //----------------------------------------------------------------------------
        case SHARED_ACTION_GO_BACK:
            handled = DoSharedActionGoBack();
            break;
            //----------------------------------------------------------------------------
        case SHARED_ACTION_GO_FORWARD:
            handled = DoSharedActionGoForward();
            break;
            //----------------------------------------------------------------------------
        case SHARED_ACTION_DELETE_VERSION_FORM:
            handled = DoSharedActionDeleteVersionForm();
            break;
            //----------------------------------------------------------------------------
        case SHARED_ACTION_SHOW_BOOK_FORM:
            handled = DoSharedActionShowBookForm();
            break;
            //----------------------------------------------------------------------------
        case SHARED_ACTION_SHOW_GOTO_FORM:
            handled = DoSharedActionShowGotoForm();
            break;
            //----------------------------------------------------------------------------
        case SHARED_ACTION_SHOW_BOOKMARKS_FORM:
            handled = DoSharedActionShowBookmarksForm();
            break;
            //----------------------------------------------------------------------------
        case SHARED_ACTION_ADD_BOOKMARK:
            handled = DoSharedActionAddBookmark();
            break;
            //----------------------------------------------------------------------------
        case SHARED_ACTION_SHOW_PERSONAL_NOTE_FORM:
            handled = DoSharedActionShowPersonalNoteForm();
            break;
            //----------------------------------------------------------------------------
        case SHARED_ACTION_SHOW_FIND_FORM:
            handled = DoSharedActionShowFindForm();
            break;
            //----------------------------------------------------------------------------
        case SHARED_ACTION_TOGGLE_FOOTNOTES:
            handled = DoSharedActionToggleFootnotes();
            break;
            //----------------------------------------------------------------------------
        case SHARED_ACTION_SPLIT_UNSPLIT_WINDOW:
            handled = DoSharedActionSplitUnsplitWindow();
            break;
            //----------------------------------------------------------------------------
        case SHARED_ACTION_SWAP_SPLIT_WINDOWS:
            handled = DoSharedActionSwapSplitWindows();
            break;
            //----------------------------------------------------------------------------
        case SHARED_ACTION_COPY_SCREEN:
            handled = DoSharedActionCopyScreen();
            break;
            //----------------------------------------------------------------------------
        case SHARED_ACTION_COPY_VERSE:
            handled = DoSharedActionCopyVerse();
            break;
        case SHARED_ACTION_COPY_VERSE_AT:
            handled = DoSharedActionCopyVerseAt();
            break;
            //----------------------------------------------------------------------------
        case SHARED_ACTION_SHOW_PREFERENCES_FORM:
            handled = DoSharedActionShowPreferencesForm();
            break;
            //----------------------------------------------------------------------------
        case SHARED_ACTION_SHOW_SNAPSHOT_NAVIGATE_POPUP:
            handled = DoSharedActionShowSnapshotNavigatePopup();
            break;
            //----------------------------------------------------------------------------
        case SHARED_ACTION_SHOW_SELECT_BIBLE_POPUP:
            handled = DoSharedActionShowSelectBiblePopup();
            break;
            //----------------------------------------------------------------------------
        case SHARED_ACTION_SHOW_SKINS_FORM:
            handled = DoSharedActionShowSkinsForm();
            break;
            //----------------------------------------------------------------------------
        case SHARED_ACTION_SHOW_ABOUT_BIBLES_FORM:
            handled = DoSharedActionShowAboutBiblesForm();
            break;
            //----------------------------------------------------------------------------
        case SHARED_ACTION_COMMAND_STROKE:
            EmitKey(vchrCommand, commandKeyMask);
            handled = true;
            break;
            //----------------------------------------------------------------------------
        case SHARED_ACTION_MENU:
            EmitKey(vchrMenu, commandKeyMask);
            handled = true;
            break;
            //----------------------------------------------------------------------------
        case SHARED_ACTION_BRIGHTNESS_ADJUST:
            EmitKey(vchrBrightness, commandKeyMask);
            handled = true;
            break;
            //----------------------------------------------------------------------------
        case SHARED_ACTION_TOGGLE_BACKLIGHT:
            EmitKey(vchrBacklight, commandKeyMask);
            handled = true;
            break;
            //----------------------------------------------------------------------------
        case SHARED_ACTION_CONTRAST_ADJUST:
            EmitKey(vchrContrast, commandKeyMask);
            handled = true;
            break;
            //----------------------------------------------------------------------------
        case SHARED_ACTION_NEXT_SEARCH_RESULT:
            currResult++;
            if (currResult == resultLine || !resultLine) {
                gotoSearch();
            } else {
                gotoResult();
                redrawViewer(true);
            }
            handled = true;
            break;
            //----------------------------------------------------------------------------
        case SHARED_ACTION_PREVIOUS_SEARCH_RESULT:
            if (!currResult){
                gotoSearch();
			} else {
                currResult--;
				gotoResult();
				redrawViewer(true);
			}
            handled = true;
            break;
            //----------------------------------------------------------------------------
        case SHARED_ACTION_SHOW_CONTROLS_FORM:
            FrmPopupForm(frmKeyboard);
            handled = true;
            break;
            //----------------------------------------------------------------------------
            // added arpruss 04/02/04
        case SHARED_ACTION_CROSSREFERENCE:
            XRef(upperViewer.chapter, upperViewer.verse);
            handled = true;
            break;
            //----------------------------------------------------------------------------
            // These two actions added by yihchun 4/1/04
        case SHARED_ACTION_VERSE_SEPARATOR:
            handled = DoSharedActionVerseSeparator();
            break;
            //----------------------------------------------------------------------------
        case SHARED_ACTION_COPY_VERSE_REFERENCE:
            handled = DoSharedActionCopyVerseReference();
            break;
            //----------------------------------------------------------------------------
            // added arpruss 04/03/04
        case SHARED_ACTION_TOGGLE_SONY_STATUS_BAR:
            ToggleSonyStatusBar();
            handled = true;
            break;
            //----------------------------------------------------------------------------
            // added arpruss 04/04/04
        case SHARED_ACTION_ROTATE_CW:
            switch (myconfig->rotate) {
                case ROTATE_ZERO:
                    myconfig->rotate = ROTATE_MINUS90;
                    break;
                case ROTATE_MINUS90:
                    myconfig->rotate = ROTATE_PLUS90;
                    break;
                default:
                    myconfig->rotate = ROTATE_ZERO;
                    break;
            }
            UpdateMain();
            handled = true;
            break;
            //----------------------------------------------------------------------------
            // added arpruss 04/04/04
        case SHARED_ACTION_ROTATE_CCW:
            switch (myconfig->rotate) {
                case ROTATE_ZERO:
                    myconfig->rotate = ROTATE_PLUS90;
                    break;
                case ROTATE_PLUS90:
                    myconfig->rotate = ROTATE_MINUS90;
                    break;
                default:
                    myconfig->rotate = ROTATE_ZERO;
                    break;
            }
            UpdateMain();
            handled = true;
            break;
            //----------------------------------------------------------------------------
            // added arpruss 04/03/04
        case SHARED_ACTION_SWAP_SPLIT_TYPE:
            FLIP_FLAG_SPLIT_HORIZONTALLY();
            UpdateMain();
            handled = true;
            break;
            //----------------------------------------------------------------------------
            // added arpruss 04/05/04
        case SHARED_ACTION_WINDOW_INCREASE:
            ChangeWindowSize(1);
            UpdateMain();
            handled = true;
            break;
            //----------------------------------------------------------------------------
            // added arpruss 04/05/04
        case SHARED_ACTION_WINDOW_DECREASE:
            ChangeWindowSize(-1);
            UpdateMain();
            handled = true;
            break;
            //----------------------------------------------------------------------------
            // added arpruss 04/08/04
        case SHARED_ACTION_CHANGE_ACTIVE:
            upperView = !upperView;
            drawDivider();
            handled = true;
            break;
            //----------------------------------------------------------------------------
#ifdef OPT_SPEAK
        case SHARED_ACTION_SPEAK_LABELED_VERSE:
            DoSharedActionSpeakLabeledVerse();
            handled = true;
            break;
            //----------------------------------------------------------------------------
        case SHARED_ACTION_SPEAK_VERSE:
            DoSharedActionSpeakVerse();
            handled = true;
            break;
            //----------------------------------------------------------------------------
        case SHARED_ACTION_SPEAK_TEXT:
            DoSharedActionSpeakText();
            handled = true;
            break;
#endif

        case SHARED_ACTION_VERSION_ORDER:
            DoSharedActionVersionOrder();
            handled = true;
            break;

            //----------------------------------------------------------------------------
        case SHARED_ACTION_TOGGLE_NIGHTMODE:
			nightMode = !nightMode;
			NightMode(UPDATE_NIGHT_MODE);
            UpdateMain();
            handled = true;
            break;
            //----------------------------------------------------------------------------


            // arpruss: 04/01/04: removed default to ensure compile would warn about missing entries
    }

    if (!autoScrollhandled) {
        DoAutoScroll(AUTOSCROLL_OFF);
    }

    return handled;
}


static FRMMAIN_SECTION void HideIrrelevantMenuEntries(void)
{
#ifdef OPT_SPEAK
    if (!haveFlite) {
        MenuHideItem(mnuSpeak);
    }
#endif
}

static FRMMAIN_SECTION char *getToken(char* buffer, char *p, const char separator)
{
	UInt16 i, len;
	char *p_len;

	p_len = p + StrLen(p);

	for (len = 0,i=0; p < p_len; i++ ){
		if ( separator == *p){
			break;
		}
		buffer[len++] = *p++;
	}
	buffer[len] = '\0';

	while (p < p_len && (separator == *p || *p == ' ')){
		p++;
	}
	return p;
}

static FRMMAIN_SECTION Int16 searchList(ListContainPtr list, const char *name)
{
	UInt16 i;
	Int16 item;
	UInt16 len = StrLen(name);

	for (item = -1, i = 0; i < list->totalValue; i++) {
		if (!StrNCaselessCompare(list->nameList[i], name, len)) {
			item = list->numList[i];
			break;
		}
	}
	return item;
}

static FRMMAIN_SECTION void FromClipboardMoveTo(void)
{
	MemHandle clpHandle;
	UInt16 length;

    clpHandle = ClipboardGetItem(clipboardText, &length);
    if (clpHandle && length){
		void *clpPtr;
		char *txt;
		char *p;

		txt = MemPtrNew(length+2);
		if (txt){

			MemSet(txt, MemPtrSize(txt), 0);

			clpPtr = MemHandleLock(clpHandle);
			MemMove( txt,  clpPtr, length );
			StrCat(txt, "~");

    		MemHandleUnlock(clpHandle);
			p = txt;

			if ( *p++ == '~'){
				ListContainPtr theList;
				char bknm[20];
    			UInt16 version;
    			UInt16 book;
    			UInt16 chapter;
    			UInt16 verse;

				version = upperViewer.version;
				if ( StrChr(p, ',') ){
					p = getToken(bknm, p, ',');

					theList = InfGetVersionList();
					version = searchList(theList, bknm);
					ListPtrFree(theList);
				}
				if (version != -1){

					p = getToken(bknm, p, ' ');
					theList = InfGetSimpleBookList(version);
					book = searchList(theList, bknm);
					ListPtrFree(theList);

					p = getToken(bknm, p, ':');
					chapter = StrAToI(bknm);
					p = getToken(bknm, p, '~');
					verse = StrAToI(bknm);

					txt[0] = ' ';
					ClipboardAddItem(clipboardText, txt, 0);

					if (    upperViewer.verse   != verse   ||
							upperViewer.chapter != chapter ||
							upperViewer.book    != book    ||
							upperViewer.version != version ){
						HtyPushHistory();
						upperViewer.version = version;
						if ( book != -1 ){
							UInt16 max_chapter, max_verse;

							InfGetTotalBook(version);
							max_chapter = InfGetTotalChapter(version, book);
							max_verse = InfGetTotalVerse(version, book, chapter);

							if (!chapter){
								chapter = 1;
								verse = 1;
							}
							if (chapter > max_chapter){
								chapter = max_chapter;
								max_verse = InfGetTotalVerse(version, book, chapter);
							}
							if (!verse){
								verse = 1;
							}
							if (verse > max_verse){
								verse = max_verse;
							}

							upperViewer.book    = book;
							upperViewer.chapter = chapter;
							upperViewer.verse   = verse;
						}
						DoNewPosition();
					}
				}
			}
			MemPtrFree(txt);
		}
	}
}

Boolean frmMain_HandleEvent(EventPtr event)
{
    Boolean handled = false;

    handled = ResizeHandleEvent(event);
    if (handled)
        return handled;

    switch (event->eType) {
        case winEnterEvent:
            if (updateMainOnReentry) {
                UpdateMain();
                updateMainOnReentry = false;
            }
            break;
        case penUpEvent:
            if (checkForSingleTap && singleTapTime - 1 <= TimGetTicks())
                checkForSingleTap = false;
            handled = frmMain_OnPenUp(event);
            break;
        case penDownEvent:{
                Coord x, y;
                Boolean secondTap;

                secondTap = checkForSingleTap;
				penDownTime = TimGetTicks();

                if (checkForSingleTap) {
                    checkForSingleTap = false;
                }

                x = event->screenX;
                y = event->screenY;
                RotFromScreenXY(&x, &y);
                // arpruss: 04/05/04 simplified SPLIT handling
                if (RctPtInRectangle(x, y, &fullBound)) {
                    // arpruss: 08/01/05: uniformized tap handling.
                    if (dualView && RctPtInRectangle(x, y, &dividerBound)) {
                        handled = HandleKeyboardAction(FAKE_KEY_DIVIDER_TAP);
                        break;
                        //taps on split-line cause dualView versions to be swapped by default
                    }
                    if (!secondTap &&
                        SHARED_ACTION_NONE != GetKeyboardAction(FAKE_KEY_TAP,
                            0)) {
                        singleTapTime =
                            TimGetTicks() + (UInt32)DOUBLETAP_TEMPORAL_TOLERANCE * SysTicksPerSecond() / 100l + 1;
                        checkForSingleTap = true;
                        EvtSetNullEventTick(singleTapTime);
                    }
                    if (dualView) {
                        if (RctPtInRectangle(x, y, &upperBound)) {
                            handled = frmMain_ggtUpperView_OnPenDown(event);
                        } else if (RctPtInRectangle(x, y, &lowerBound)) {
                            handled = frmMain_ggtLowerView_OnPenDown(event);
                        }
                    } else {
                        handled = frmMain_ggtView_OnPenDown(event);
                    }
                }
                break;
            }
        case penMoveEvent:{
                Coord x, y;
                UInt32 d2;

                DoAutoScroll(AUTOSCROLL_OFF);

                x = event->screenX;
                y = event->screenY;

                d2 = (Int32) (x - prevX) * (x - prevX) + (Int32) (y -
                    prevY) * (y - prevY);

                if (DOUBLETAP_SPATIAL_TOLERANCE * DOUBLETAP_SPATIAL_TOLERANCE <
                    d2)
                    checkForSingleTap = false;

                RotFromScreenXY(&x, &y);

                if (RctPtInRectangle(x, y, &fullBound)) {
                    handled = frmMain_ggtView_OnPenMove(event);
                }
				penDownTime = TimGetTicks();
                break;
            }
        case ctlSelectEvent:{
                Boolean lastAutoScrollState = DoAutoScroll(AUTOSCROLL_IS_ON);

                switch (event->data.ctlSelect.controlID) {
                    case btnBookmark:
                    case btnBookmarkHandera:
                        handled = HandleKeyboardAction(FAKE_KEY_BTN_BOOKMARK);
                        break;
                    case btnSearch:
                    case btnSearchHandera:
                        handled = HandleKeyboardAction(FAKE_KEY_BTN_SEARCH);
                        break;
#if 0
                    case btnPref:
                        handled = frmMain_btnPref_OnSelect(event);
                        break;
#endif
                    case btnSnapshot:
                    case btnSnapshotHandera:
                        handled = HandleKeyboardAction(FAKE_KEY_BTN_SNAPSHOT);
                        break;
                    case btnForward:
                    case btnForwardHandera:
                        handled = DoSharedAction(SHARED_ACTION_GO_FORWARD);
                        break;
                    case btnBack:
                    case btnBackHandera:
                        handled = DoSharedAction(SHARED_ACTION_GO_BACK);
                        break;
                    case btnGoto:
                    case btnGotoHandera:
                        handled = HandleKeyboardAction(FAKE_KEY_BTN_GOTO);
                        break;
                    case btnToggleDual:
                    case btnToggleDualHandera:
                        handled =
                            HandleKeyboardAction(FAKE_KEY_BTN_TOGGLE_DUAL);
                        break;
                    case btnSetVer:
                    case btnSetVerHandera:
                        handled = HandleKeyboardAction(FAKE_KEY_BTN_SETVER);
                        break;
                    case btnSwapVer:
                    case btnSwapVerHandera:
                        handled = HandleKeyboardAction(FAKE_KEY_BTN_SWAPVER);
                        break;
                }
                if (lastAutoScrollState) {
                    DoAutoScroll(AUTOSCROLL_OFF);
                }
            }
            break;
        case frmUpdateEvent:
            if (disableUpdate) {
                updateMainOnReentry = false;
                handled = true;
            } else {
                handled = frmMain_OnUpdate(event);
            }
            break;
        case keyDownEvent:
            handled = frmMain_OnKeyDown(event);
            break;
        case nilEvent:
            handled = frmMain_OnNil(event);
            break;
        case frmCloseEvent:
            handled = frmMain_OnClose(event);
            break;
        case frmOpenEvent:
			{
                EventType e;

                updateMainOnReentry = false;
                handled = frmMain_OnOpen(event);
				FromClipboardMoveTo();
				MemSet(&e, sizeof(EventType), 0);
                e.eType = usrEnableUpdateEvent;
                EvtAddEventToQueue(&e);
                disableUpdate = true;
            }
            break;
        case usrSharedActionEvent:
            handled = DoSharedAction(event->data.generic.datum[0]);
            break;
        case usrEnableUpdateEvent:
            disableUpdate = false;
            handled = true;
            break;
        case usrCallPPIEvent:
            PPI(copyWord, StrLen(copyWord));
            handled = true;
			penDownTime = TimGetTicks();
            break;
        case menuOpenEvent:
            HideIrrelevantMenuEntries();
            /*
             * handled is false
             */
            break;
        default:
            break;
    }

    return handled;
}

#ifdef SUPPORT_DIA_HANDERA
UInt16 getHanderaButton(UInt16 normalButton) {
    UInt16 i;
    
    if (GetDIAHardware() == DIA_HARDWARE_HANDERA)
        for (i=0; i<NUM_HANDERA_BUTTONS; i++) {
            if (handeraButton[i][0] == normalButton)
                return handeraButton[i][1];
        }
    return normalButton;
}

UInt16 getNormalButton(UInt16 h) {
    UInt16 i;

    if (GetDIAHardware() == DIA_HARDWARE_HANDERA)
        for (i=0; i<NUM_HANDERA_BUTTONS; i++) {
            if (handeraButton[i][1] == h)
                return handeraButton[i][0];
        }
    return h;
}
#endif

// HostTraceInit();
// HostTraceOutputTL(appErrorClass, "%s %s %hd",__FILE__,__FUNCTION__,__LINE__);
