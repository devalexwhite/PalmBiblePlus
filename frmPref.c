/*
 *   $Id: frmPref.c,v 1.75 2009/01/12 01:56:56 rramirez Exp $
 *
 *   Bible Reader for Palm
 *   Copyright (C) 2001  Ho Chuen Poon
 *   Modifications (C) 2003 Yih-Chun Hu
 *
 *   This program is free software; you can redistribute it and/or
 *   modify it under the terms of the GNU General Public License
 *   as published by the Free Software Foundation; either version 2
 *   of the License, or (at your option) any later version.
 *
 *   This program is distributed in the hope that it will be useful,
 *   but WITHOUT ANY WARRANTY; without even the implied warranty of
 *   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *   GNU General Public License for more details.
 *
 *   You should have received a copy of the GNU General Public License
 *   along with this program; if not, write to the Free Software
 *   Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA  02111-1307, USA.
 *
 *   You may contact Ho Chuen Poon at poetry@hongkong.com
 *
 *   These work have been taken from the initial work of Rober O'Connor
 *
 */

#include <PalmOS.h>
#include "PalmBible.h"
#include "Palmbible_Res.h"

#include "resize.h"
#include "frmPref.h"
#include "prefsfonts.h"
#include "prefslayout.h"
#include "prefsnavigation.h"
#include "prefsdisplay.h"
#include "prefsperformance.h"
#include "prefsinterface.h"
#include "prefsbookmarkscolors.h"

/*
 *      Internal Constants
 */
#define START_SECTION    0
// How many 'sections' of the Preferences
#define NUM_OF_SECTIONS  7

#define ERASE_RECTANGLE_TOPLEFT_Y 20
#define ERASE_RECTANGLE_EXTENT_Y 122

/*
 *      Internal Types
 */
typedef struct {
    Boolean(*PreferenceEvent) (ActionType action);
    Boolean(*PalmEvent) (EventType * event);
    UInt16 helpID;
} HandlerType;

/*
 *      Local functions
 */
static void PrefsFormInit(void) FRMPREF_SECTION;
static void PrefsClearSection(UInt16 section) FRMPREF_SECTION;
static void PrefsSaveSections(void) FRMPREF_SECTION;
static void PrefsReleaseSections(void) FRMPREF_SECTION;
static void PrefsSetSection(Int16 setSection) FRMPREF_SECTION;

/*
 *      Private variables
 */
static FormType *prefsForm;     // This form. Required, to show/hide things
static UInt16 openedPrefs;
static UInt16 handlerMap[NUM_OF_SECTIONS];
static Int16 totalSections;
static MemHandle sectionHandle;
static Char sectionList[255];
static UInt16 mainObjectList[][MAX_OBJECTS] = {
    // Fonts section
    {
            strA,
            strB,
            strC,
            chkBoldBook,
            ggtBook,
            ggtBookN,
            strD,
            chkBoldDesc,
            ggtDesc,
            ggtDescN,
            strE,
            chkBoldChapter,
            ggtChapter,
            ggtChapterN,
            strF,
            chkBoldVerse,
            ggtVerse,
            ggtVerseN,
            strG,
            chkBoldText,
            ggtText,
            ggtTextN,
            strH,
            ggtColor10,
            ggtColor11,
            ggtColor12,
            strI,
            ggtSplitLine,
            strQ,
            ggtSplitLineSelected,
            chkVBold,
            strN,
            pbtFontTiny,
            pbtFontNormal,
            pbtFontLarge,
        EOL},
    // Layout section
    {
            strJ,
            strK,
            pbtLineLow,
            pbtLineMid,
            pbtLineHigh,
            strL,
            pbtWordLow,
            pbtWordMid,
            pbtWordHigh,
            chkMinimizeAfterNum,
            chkEquiwdVsNum,
            chkJustify,
            strM,
            chkNoBlankNormal,
            chkNoBlankDual,
            strO,
            pbtNoFootnotes,
            pbtAltFootnotes,
            pbtStdFootnotes,
        EOL},
    // Navigation section
    {
            strP,
            pbtSortBooksAlphabetical,
            pbtSortBooksCanonical,
            chkGotoAfterJump,
            chkOldGoto,
//        chkHardKeys,  //arpruss: removed as control config handles it
            chkSaveHistory,
            chkEnableXrefs,
//      chkVerseIncrement,  //arpruss: removed as control config handles it
//        chkTapAutoScroll, //arpruss: removed as control config handles it
        EOL},
    // Display section
    {
            chkSwitchTitle,
            chkBusyTitle,
            chkHiresTitle,
            chkSmoothScroll,
            chkEntireScreen,
            chkSmartQuote,
            chkForceMaxDepth,
#ifdef OPT_ROTATE
            lblRotate,
//      lstRotateType,                  // rramirez: this is not necesary.
            trgRotateType,
#endif
            lblRatio,
            trgRatio,
            chkSplitHorizontally,
        EOL},
    // Performance section
    {
            chkFastSearch,
            chkCtnRedraw,
            chkNoFontHack,
            trgDmxVersionLimit,
            lblDmxVersionLimit,
            lblAutoOff,
            trgAutoOffType,
            chkAutoOffInAutoScroll,
            chkAlwaysSearchLauncherDir,
        EOL},
    // Inteface section
    {
            chkLookupInPPI,
            chkXlitPPI,
            chkShowChapterVerseInSearch,
            chkShowPopupOptionInViewer,
            chkPopupXref,
#ifdef OPT_SPEAK
//            lstVolume,
            trgVolume,
            lblVolume,
#endif
        EOL},
    // Categories colors section
    {
            ggtColor00,
            ggtColor01,
            ggtColor02,
            ggtColor03,
            ggtColor04,
            ggtColor05,
            ggtColor06,
            ggtColor07,
            ggtColor08,
            ggtColor09,
            ggtColor0a,
            ggtColor0b,
            ggtColor0c,
            ggtColor0d,
//      ggtColor0e,
            ggtColor0f,
        EOL}
};

static HandlerType handlerList[NUM_OF_SECTIONS] = {
    {PrefsFontsPreferenceEvent, PrefsFontsPalmEvent, strPrefsFontsHelp},
    {PrefsLayoutPreferenceEvent, PrefsLayoutPalmEvent, strPrefsLayoutHelp},
    {PrefsNavigationPreferenceEvent, PrefsNavigationPalmEvent,
            strPrefsNavigationHelp},
    {PrefsDisplayPreferenceEvent, PrefsDisplayPalmEvent, strPrefsDisplayHelp},
    {PrefsPerformancePreferenceEvent, PrefsPerformancePalmEvent,
            strPrefsPerformanceHelp},
    {PrefsInterfacePreferenceEvent, PrefsInterfacePalmEvent,
            strPrefsInterfaceHelp},
    {PrefsBookmarksColorsPreferenceEvent, PrefsBookmarksColorsPalmEvent,
            strPrefsBookmarksColorsHelp},
};

FRMPREF_SECTION void frmPref_EraseBox(void)
{
    RectangleType r;

    currentForm = FrmGetActiveForm();
    // Get the f.extent.x by looking at the form.
    FrmGetFormBounds(currentForm, &r);
    // Fill the rest by hand
    r.topLeft.y = ERASE_RECTANGLE_TOPLEFT_Y;
    r.extent.y = ERASE_RECTANGLE_EXTENT_Y;
    WinEraseRectangle(&r, 0);
}

/* Initialize the preference form */
static void PrefsFormInit(void)
{
    ListType *list;
    ControlType *ctl;
    Char **sections;
    UInt16 i;
    Char *temp;

    // Set the pointer correctly to the form
    prefsForm = FrmGetFormPtr(frmPref);

    currentForm = prefsForm;

    if (prefsSection < 0 || prefsSection > NUM_OF_SECTIONS) {
        prefsSection = START_SECTION;
    }

    MemSet(&sectionList, sizeof(sectionList), 0);
    totalSections = 0;
    temp = sectionList;
    for (i = 0; i < NUM_OF_SECTIONS; i++) {
        if (handlerList[i].PreferenceEvent(AVAILABLE)) {
            if (handlerList[i].PreferenceEvent(SHOWFIRST))
                prefsSection = totalSections;
            SysCopyStringResource(temp, strPrefsFonts + i);
            temp += StrLen(temp) + 1;
            handlerMap[totalSections++] = i;
        }
    }

    list = GetObjectPtr(lstPrefSectionSelector);
    ctl = GetObjectPtr(trgPrefSectionSelector);

    sectionHandle = SysFormPointerArrayToStrings(sectionList, totalSections);
    sections = MemHandleLock(sectionHandle);

    LstSetListChoices(list, sections, totalSections);
    LstSetHeight(list, totalSections);
    LstSetSelection(list, prefsSection);
    CtlSetLabel(ctl, LstGetSelectionText(list, prefsSection));

    PrefsShowSection(mainObjectList, prefsSection);

    FrmDrawForm(prefsForm);

    openedPrefs = 0;
    PrefsOpenSection(prefsSection);
}

/* Open a specific section onto the form */
void PrefsOpenSection(UInt16 section) {
    UInt16 mappedSection;

    mappedSection = handlerMap[section];

    /*
     * LOADing a section should only be ran the first time a preference
     * * section is opened. We should only need to initialize the controls
     * * and the parameters only once ...
     */
    if (!(openedPrefs & 1 << section)) {
        openedPrefs |= 1 << section;
        handlerList[mappedSection].PreferenceEvent(LOAD);
    }

    /*
     * ... but run DISPLAY every time
     */
    handlerList[mappedSection].PreferenceEvent(DISPLAY);
}

/* Run the CLEAR action on this section */
static void PrefsClearSection(UInt16 section) {
    UInt16 mappedSection;

    mappedSection = handlerMap[section];
    handlerList[mappedSection].PreferenceEvent(CLEAR);
}

/* Run the SAVE action, but only on the sections that have been viewed */
static void PrefsSaveSections(void)
{
    UInt16 i;
    UInt16 mappedSection;

    /*
     * Doing this prevents accidently saving parameters that were never
     * * properly initialized to begin with
     */
    for (i = 0; i < NUM_OF_SECTIONS; i++) {
        mappedSection = handlerMap[i];
        if (openedPrefs & 1 << i)
            handlerList[mappedSection].PreferenceEvent(SAVE);
    }
    PrefsReleaseSections();
}

static void PrefsReleaseSections(void)
{
    UInt16 i;

    if (sectionHandle != NULL) {
        MemHandleUnlock(sectionHandle);
        MemHandleFree(sectionHandle);
        sectionHandle = NULL;
    }

    for (i = 0; i < NUM_OF_SECTIONS; i++)
        handlerList[handlerMap[i]].PreferenceEvent(RELEASE);
}

static Boolean frmPref_cmdOK_OnSelect(EventPtr event) {
    PrefsSaveSections();

    if (prefsNeedRestart) {
        NeedRestart();
    } else {
        UpdateMainOnReentry();
        FrmReturnToForm(frmMain);
    }

    return true;
}

static FRMPREF_SECTION Boolean frmPref_cmdCancel_OnSelect(EventPtr event) {
    PrefsReleaseSections();

    FrmReturnToForm(frmMain);
    return true;
}

static FRMPREF_SECTION Boolean frmPref_btnPrefFormHelp_OnSelect(EventPtr event) {
    UInt16 mappedSection;

    mappedSection = handlerMap[(UInt16) prefsSection];
    FrmHelp(handlerList[mappedSection].helpID);
    return true;
}

/* Hide specific objects from the display based upon provided list */
void PrefsHideSection(UInt16 list[][MAX_OBJECTS], UInt16 section) {
    UInt16 i;
    UInt16 mappedSection;

    mappedSection = handlerMap[section];
    for (i = 0; list[mappedSection][i] != EOL; i++)
        FrmHideObject(prefsForm, FrmGetObjectIndex(prefsForm,
                list[mappedSection][i]));
}

/* Show specific objects from the display based upon provided list */
void PrefsShowSection(UInt16 list[][MAX_OBJECTS], UInt16 section) {
    UInt16 i;
    UInt16 mappedSection;

    mappedSection = handlerMap[section];
    for (i = 0; list[mappedSection][i] != EOL; i++) {
        switch (list[mappedSection][i]) {
#ifdef OPT_SPEAK
            case trgVolume:
            case lblVolume:
                if ( ! haveFlite )
                    break;
#endif
            default:
                FrmShowObject(prefsForm, FrmGetObjectIndex(prefsForm,
                        list[mappedSection][i]));

        }
    }
}

/* Set the display to match the list/popup selection */
void SetListToSelection(UInt16 listID, UInt16 popupID, UInt16 selection) {
    ListType *list;
    ControlType *ctl;

    list = GetObjectPtr(listID);
    ctl = GetObjectPtr(popupID);
    LstSetSelection(list, selection);
    CtlSetLabel(ctl, LstGetSelectionText(list, selection));
}

/* Open the popup for the SharedActionType lists, and return the users' new value */
SharedActionType SetActionForSelectedButton
    (UInt16 listObjectID, UInt16 controlID) {
    ListType *list;
    ControlType *ctl;
    UInt16 selection;

    list = GetObjectPtr(listObjectID);
    selection = LstPopupList(list);
    if (selection != noListSelection) {
        Char *label;

        ctl = GetObjectPtr(controlID);
        label = LstGetSelectionText(list, selection);
        CtlSetLabel(ctl, label);
        LstSetSelection(list, selection);
        return selection;
    }
    return LstGetSelection(list);
}

/* Ensure everything looks as it should */
void AffirmControlImage
    (UInt16 selected, UInt16 firstCtlObjectID, UInt16 firstImageObjectID) {
    UInt16 ctlObjectID;
    UInt16 imageObjectID;

    ctlObjectID = selected + firstCtlObjectID;
    imageObjectID = selected + firstImageObjectID;

    /*
     * When dealing with images being displayed overtop of pushbuttons,
     * * sometimes the pushbutton itself will be drawn overtop the image.
     * * Usually this doesn't bother us except when the pushbutton is
     * * already set as selected.
     * *
     * * The end result is a pushbutton that is already inverted, with an
     * * un-inverted image overtop. Then when the user clicks another
     * * pushbutton, you inadvertenly end up with two inverted image. The
     * * following code fixes the ordering of things.
     */

    CtlSetValue(GetObjectPtr(ctlObjectID), false);
    FrmShowObject(prefsForm, FrmGetObjectIndex(prefsForm, imageObjectID));
    CtlSetValue(GetObjectPtr(ctlObjectID), true);
}

/* Return the value for prefsSection */
UInt16 GetCurrentSection(void)
{
    return prefsSection;
}

/* Set a new valie for prefsSection */
void SetCurrentSection(UInt16 thisSection) {
    prefsSection = thisSection;
}

/* Goto the previous section in the preferences */
void PrefsPreviousSection(void)
{
    PrefsSetSection(prefsSection - 1);
}

/* Goto the next section in the preferences */
void PrefsNextSection(void)
{
    PrefsSetSection(prefsSection + 1);
}

/* Goto the specified preference section */
static void PrefsSetSection(Int16 setSection) {
    ListType *list;
    ControlType *ctl;

    if (totalSections - 1 < setSection)
        setSection = 0;
    else if (setSection < 0)
        setSection = totalSections - 1;

    /*
     * Clear off the currently open section
     */
    PrefsClearSection(prefsSection);
    PrefsHideSection(mainObjectList, prefsSection);

    /*
     * Open the newly requested section
     */
    PrefsShowSection(mainObjectList, setSection);
    PrefsOpenSection(setSection);

    list = GetObjectPtr(lstPrefSectionSelector);
    ctl = GetObjectPtr(trgPrefSectionSelector);
    LstSetSelection(list, setSection);
    CtlSetLabel(ctl, LstGetSelectionText(list, setSection));

    prefsSection = setSection;
}

/* Event handler for the preference form */
Boolean frmPref_HandleEvent(EventType * event   /* pointer to an EventType structure */
    ) {
    Boolean handled;
    UInt16 mappedSection;

    handled = ResizeHandleEvent(event);
    if (handled)
        return handled;

    switch (event->eType) {
        case ctlSelectEvent:
            switch (event->data.ctlEnter.controlID) {
                case cmdOK:
                    handled = frmPref_cmdOK_OnSelect(event);
                    break;
                case cmdCancel:
                    handled = frmPref_cmdCancel_OnSelect(event);
                    break;
                case btnPrefFormHelp:
                    handled = frmPref_btnPrefFormHelp_OnSelect(event);
                    break;
                default:
                    break;
            }
            break;
        case popSelectEvent:
            {
                Int16 selection;

                selection = event->data.popSelect.selection;
                if (selection != noListSelection) {
                    ControlType *ctl;
                    ListType *list;
                    Char *label;
                    UInt16 controlID;

                    list = event->data.popSelect.listP;
                    controlID = event->data.popSelect.controlID;
                    ctl = GetObjectPtr(controlID);
                    label = LstGetSelectionText(list, selection);

                    CtlSetLabel(ctl, label);
                    LstSetSelection(list, selection);

                    switch (controlID) {
                        case trgPrefSectionSelector:
                            PrefsSetSection(selection);
                            handled = true;
                            break;
#ifdef OPT_SPEAK
                        case trgVolume:
                            PrefsInterfacePreferenceEvent(SPEAK_VOLUME);
#endif
                        default:
                            break;
                    }
                }
                break;
            }
        case frmOpenEvent:
            PrefsFormInit();

            handled = true;
            break;
        case frmCloseEvent:
            PrefsReleaseSections();
            handled = false;
            break;
        default:
            handled = false;
    }

    if (handled == false) {
        /*
         * TODO: Relink in when jogdialpref is available
         * * handled = JogdialPrefHandler( event );
         */

        /*
         * If the event still hasn't been handled, dispatch it
         * * to the individual sections' event handlers
         */

        mappedSection = handlerMap[(UInt16) prefsSection];

        handled = handlerList[mappedSection].PalmEvent(event);
    }
    return handled;
}

/* The last two functions are here so that we can build the preferences
 * safely regardless of the fact that we have any required third-party
 * SDKs. One such example that uses this is the jogdial section.
 *
 * Since we may or may not be building prefsjogdial.c, prefsjogdial.h still
 * needs to identify if HAVE_JOGDIAL is enabled or not. If it is then
 * everything is fine, but if not we redefine the 'event functions' to point
 * to the 'NULL event functions' as detailed below. Doing so simply returns
 * the equivilant of 'handled = false' and everything continues happily.
 *
 * Mostly this is useful during the line:
 *
 * 	  if ( handlerList[ i ].PreferenceEvent( AVAILABLE ) ) { ... }
 *
 * Since that we don't have the SDK, the PrefsNULLPreferenceEvent takes over
 * and simply returns false. It is then kept out of the list and everything
 * continues along happily.
 *
 * Another way of doing the same thing may be to simply comment out the
 * references to the jogdial functions in mainObjectList and handlerList. This
 * may not be such a bad idea because the jogdial is at the bottom of each
 * list; but if it were somewhere in the middle and/or we were commenting
 * more than one section out because of a lack of SDKs, bad things may happen
 * because of the mis-alignment.
 *
 * Doing it this way is a better long-term solution, and is easy to extend to
 * other future sections. See prefsjogdial.h for on how its actually done.
 */

/* Failover function to handle missing sections */
Boolean PrefsNULLPreferenceEvent(ActionType action) {
    return false;
}

/* Failover function to handle missing sections */
Boolean PrefsNULLPalmEvent(EventType * event) {
    return false;
}

