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
#include "profiler/palmprof.h"
#include "PalmBible.h"
#include "Palmbible_Res.h"
#include "grayfont.h"
#include "keyboard.h"
#include "keyboardform.h"
#include "grayfontutils.h"
#include "DIA.h"
#include "unzip.h"
#ifdef OPT_SPEAK
#include "flite.h"
#endif

// #define DEBUG_EXIT // Show what the exit code is doing.

static Boolean registeredVolumeUnmounted = false;
static Boolean registeredSleepNotifyEvent = false;
static Boolean registeredKFlite = false;
static UInt16 normalReturnTick;

//Josh Little, 03-28-2004: added for new verse increment/decrement feature
//ensures that frmMain is the active form
extern Boolean IsMainFormWinActive(void) SECT1;

typedef struct {
    UInt16 formID;
    FormEventHandlerPtr handler;
} FormEventHandler;

static FormEventHandler listFormEventHandlers[] = {
    {frmAbout, frmAbout_HandleEvent},
    {frmWaitForEndOfVerse, frmAbout_HandleEvent},
    {frmAddBookmark, frmAddBookmark_HandleEvent},
    {frmAnnoteEdit, frmAnnoteEdit_HandleEvent},
    {frmBookmark, frmBookmark_HandleEvent},
    {frmDeleteVer, frmDeleteVer_HandleEvent},
    {frmFastGoto, frmFastGoto_HandleEvent},
    {frmGoto, frmGoto_HandleEvent},
    {frmGotoYCH, frmGotoYCH_HandleEvent},
    {frmKeyboard, KeyboardFormHandleEvent},
    {frmMain, frmMain_HandleEvent},
    {frmMemoEdit, frmMemoEdit_HandleEvent},
    {frmPref, frmPref_HandleEvent},
    {frmSearch, frmSearch_HandleEvent},
    {frmSearchResult, frmSearchResult_HandleEvent},
    {frmSkinChooser, frmSkinChooser_HandleEvent},
#if 0
    {frmSnapshotName, frmSnapshotName_HandleEvent},
#endif
    {frmVersionInfo, frmVersionInfo_HandleEvent},
    {frmExportToMemo, frmExportToMemo_HandleEvent},
    {frmVersionOrder, frmVersionOrder_HandleEvent},
    {0, NULL}
};

Boolean alertOpen;
Boolean ignoreNextChange = false;

void lowMem(const char *when)
{
    PalmSetCoordinateSystem(kCoordinatesStandard);
    FrmCustomAlert(altNoMemory, when, NULL, NULL);
    SysReset();
}

void FatalError(UInt16 id)
{
    PalmSetCoordinateSystem(kCoordinatesStandard);
    FrmAlert(id);
    SysReset();
}

static Boolean SECT1 SupportNotification(void)
{
    UInt32 value;
    Err err;

    err = FtrGet(sysFtrCreator, sysFtrNumNotifyMgrVersion, &value);
    return err == errNone && 0 < value;
}

static void SECT1 SetNotification(UInt32 e, Boolean status)
{
    UInt16 cardNo;
    LocalID dbID;
    Err err;

    if (!SupportNotification())
        return;
    err = SysCurAppDatabase(&cardNo, &dbID);
    if (err != errNone)
        return;
    if (status)
        SysNotifyRegister(cardNo, dbID, e, NULL, sysNotifyNormalPriority, 0);
    else
        SysNotifyUnregister(cardNo, dbID, e, sysNotifyNormalPriority);
}

UInt32 romVersion;

static SECT1 void drawSplashScreen()
{
    RectangleType rect;
    MemHandle hand;

    alertOpen = true;

    rect.topLeft.x = rect.topLeft.y = 0;
    rect.extent.x = rect.extent.y = 160;
    WinEraseRectangle(&rect, 0);

    hand = DmGetResource('Tbmp', imgPPBL);
    WinDrawBitmap(MemHandleLock(hand), 69, 10);
    MemHandleUnlock(hand);
    DmReleaseResource(hand);

    hand = DmGetResource('tSTR', strStartup);
    if (hand) {
        char *done;
        char *next;
        UInt16 loc = 38;
        UInt16 wd;

        done = MemHandleLock(hand);
        while ((next = StrChr(done, '\n'))) {
            wd = FntCharsWidth(done, next - done);
            if (wd > 160)
                wd = 160;
            WinDrawChars(done, next - done, (160 - wd) / 2, loc);
            loc += 14;
            done = next + 1;
        }
        wd = FntCharsWidth(done, StrLen(done));
        if (wd > 160)
            wd = 160;
        WinDrawChars(done, StrLen(done), (160 - wd) / 2, loc);

        MemHandleUnlock(hand);
        DmReleaseResource(hand);
    }
}

static SECT1 void ClearSplashScreen(void)
{
    RectangleType rect;

    WinGetDisplayExtent(&rect.extent.x, &rect.extent.y);
    rect.topLeft.x = 0;
    rect.topLeft.y = 0;
    WinEraseRectangle(&rect, 0);
}

static SECT1 int StartApplication(void)
{
    //UInt32 expires = TimGetTicks();
    restart = false;

    PROFILER_MAX( 100 );

    LoadLimits();

    FtrGet(sysFtrCreator, sysFtrNumROMVersion, &romVersion);

    MemSet(&upperViewer, sizeof(upperViewer), 0);
    MemSet(&lowerViewer, sizeof(upperViewer), 0);

    GrayFntStart();

    drawSplashScreen();
    debugmsg("Finding Bibles");

    DmxOpenDatabase();
    if (DmxGetTotalVersions() > 0) {
        InitHires();

        debugmsg("Opening Config");
        if (CfgOpenConfig())
            drawSplashScreen();

        debugmsg("Opening Snapshots");
        SnpOpenSnapshots();

        debugmsg("Opening Fonts");
        RenOpenRender();

        debugmsg("Opening DIA Support");
        InitializeResizeSupport(resizeFormIndex);
        LoadResizePrefs(BibleAppID, resizePrefsID);

        if (!Limits()->statusbar) {
            SetDIAState(DIA_STATE_NO_STATUS_BAR);
        }

        debugmsg("Opening Version Info");
        InfOpenInfo();

        debugmsg("Opening Bookmarks");
        BmkOpenBookmark();

        debugmsg("Opening History");
        HtyOpenHistory();

        debugmsg("Opening Crossrefs");
        xrefOpen();

//              debugmsg("Opening Search");
//              SrcOpenSearch();

        debugmsg("Opening Keyboard Map");
        HandleJogAssistMask(true);
        OpenKeyboardMap();

#ifdef OPT_SPEAK
        debugmsg("Speech");
        InitSpeak();
#endif

        debugmsg("Setting Notification");

#ifdef OPT_SPEAK
        if (haveFlite) {
            SetNotification(FLITE_CREATOR_ID, true);
            registeredKFlite = true;
        }
#endif

        SetNotification(sysNotifyVolumeUnmountedEvent, true);
        registeredVolumeUnmounted = true;

        SetNotification(sysNotifySleepNotifyEvent, true);
        registeredSleepNotifyEvent = true;

        debugmsg("Opening Form");

#if 0
        if (GET_FLAG_LONG_SPLASH()) {
            expires = TimGetTicks() - expires;
            if (expires < 2 * SysTicksPerSecond())
                SysTaskDelay(2 * SysTicksPerSecond() - expires);
        }
#endif

        ClearSplashScreen();
		NightMode(INIT_NIGHT_MODE);
        SetAutoOff();
        FrmGotoForm(frmMain);
        changedBook = false;
        alertOpen = false;
        searching = false;
        prefsNeedRestart = false;
        normalReturnTick = SysTicksPerSecond();
        return 0;
    } else {
        DmxCloseDatabase();
        FrmAlert(altNoVersion);
        return 1;
    }
}

static SECT1 Boolean ApplicationHandleEvent(EventPtr event)
{
    UInt16 formID;
    FormPtr form;
    Boolean handled = false;
    FormEventHandler *formEvent;

    switch (event->eType) {
        case menuEvent:
            handled = ApplicationHandleMenu(event->data.menu.itemID);
            break;
        case frmLoadEvent:
            formID = event->data.frmLoad.formID;
            form = FrmInitForm(formID);
            FrmSetActiveForm(form);

            for (formEvent = listFormEventHandlers; formEvent->formID;
                formEvent++) {
                if (formEvent->formID == formID) {
                    SetResizePolicy(formID);
                    FrmSetEventHandler(form, formEvent->handler);
                }
            }
            handled = true;
            break;
        default:
            break;
    }

    return handled;
}

static SECT1 Int32 TimeToWait(void)
{
    Int32 ticks;

    if (searching || DoAutoScroll(AUTOSCROLL_IS_ON)) {
        ticks = searchReturnTick;
    } else {
        ticks = normalReturnTick;
    }

    return ticks;
}

static SECT1 void EventLoop(void)
{
    UInt16 error;
    EventType event;

    do {
        EvtGetEvent(&event, TimeToWait());

        if (SHARED_ACTION_NONE != GetKeyboardAction((myconfig->rotate ==
                    ROTATE_PLUS90) ? FAKE_KEY_GESTURE_DIAGONAL_RIGHT :
                FAKE_KEY_GESTURE_DIAGONAL_LEFT, 0)) {
            if ((event.eType == penUpEvent) && IsMainFormWinActive()
                && SysHandleEvent(&event)) {
                if (HandleSwipeGesture())
                    continue;
                else
                    continue;
            }
        }

        /*
         * arpruss: 06/18/2005: modified not to call SysHandleEvent()
         * twice
         */
        if (event.eType != keyDownEvent ||
            (!IsMainFormWinActive() &&
                event.data.keyDown.chr != vchrHard1 &&
                event.data.keyDown.chr != vchrHard2 &&
                event.data.keyDown.chr != vchrHard3 &&
                event.data.keyDown.chr != vchrHard4) ||
            (event.data.keyDown.modifiers & poweredOnKeyMask) != 0 ||
            (GetKeyboardAction(event.data.keyDown.chr,
                    0) == SHARED_ACTION_NONE)) {
            if (SysHandleEvent(&event)) {
                continue;
            }
        }

        if (MenuHandleEvent(0, &event, &error)) {
            DoAutoScroll(AUTOSCROLL_OFF);
            continue;
        }
        if (ApplicationHandleEvent(&event))
            continue;
        if ((event.eType == winEnterEvent || event.eType == frmOpenEvent) &&
            FrmGetActiveFormID() <= MAX_APP_FORM_ID) {
            currentForm = FrmGetActiveForm();
        }
        if (FrmDispatchEvent(&event)) {
            continue;
        }
    } while (!restart && event.eType != appStopEvent);
}

#ifdef DEBUG_EXIT
#define D( s ) debugmsg( s )
#else
#define D( s )
#endif

static SECT1 void StopApplication(void)
{
    D("Clearing word cache");
    ClearWordCache();
    D("Closing autoOff");
    UnSetAutoOff();
#ifdef OPT_SPEAK
    D("Closing speech");
    while (!TerminateSpeak()) {
        FrmAlert(altWaitForEndOfVerse);
    }
    if (registeredKFlite) {
        SetNotification(FLITE_CREATOR_ID, false);
        registeredKFlite = false;
    }
#endif
    D("Closing forms");
    FrmCloseAllForms();
    D("Closing history");
    HtyCloseHistory();
//      SrcCloseSearch();
    HandleJogAssistMask(false);
    D("Closing keyboard map");
    CleanupKeyboardForm();
    CloseKeyboardMap();
    D("Closing cross-references");
    xrefClose();
    D("Closing bookmarks");
    BmkCloseBookmark();
    D("Closing version info");
    InfCloseInfo();
    D("Closing resize");
    SaveResizePrefs(BibleAppID, resizePrefsID, resizePrefsVersion);
//      CfgCloseConfig();
    TerminateResizeSupport();
    D("Closing rendering");
    RenCloseRender();
    D("Closing snapshots");
    SnpCloseSnapshots();
    D("Closing config");
    CfgCloseConfig();
    D("Closing database");
    DmxCloseDatabase();
    D("Closing notifications");
    if (registeredVolumeUnmounted) {
        SetNotification(sysNotifyVolumeUnmountedEvent, false);
        registeredVolumeUnmounted = false;
    }

    if (registeredSleepNotifyEvent) {
        SetNotification(sysNotifySleepNotifyEvent, false);
        registeredSleepNotifyEvent = false;
    }

    D("Closing smooth fonts");
    GrayFntStop();
    D("Closing limits");
    SaveLimits();
    D("Closing simple name cache");
    CleanSimpleNameCache();
    D("Closing zlib");
    CleanupZip();
}


#ifdef OPT_SHARED_ACTION_QUEUE
void EnqueueSharedAction(SharedActionType action)
{
    EventType e;

    e.eType = usrSharedActionEvent;
    e.data.generic.datum[0] = action;

    EvtAddEventToQueue(&e);
}
#endif


UInt32 PilotMain(UInt16 cmd, void *cmdPBP, UInt16 launchFlags)
{
    UInt32 error;

    if (cmd == sysAppLaunchCmdNormalLaunch) {
        error = StartApplication();
        if (error) {
            return error;
        }

        EventLoop();

        StopApplication();

        if (restart) {
            Err err;
            UInt16 card;
            LocalID id;

            err = SysCurAppDatabase(&card, &id);

            if (err == errNone)
                SysUIAppSwitch(card, id, sysAppLaunchCmdNormalLaunch, NULL);
        }

    } else if (cmd == sysAppLaunchCmdNotify) {
        EventType newEvent;
        SysNotifyParamType *np = (SysNotifyParamType *) cmdPBP;

        //debugmsg("Notification Received");

        if (!HandleResizeNotification(np->notifyType))
            switch (np->notifyType) {
                case sysNotifyVolumeUnmountedEvent:
                    SetNotification(sysNotifyVolumeUnmountedEvent, false);
                    registeredVolumeUnmounted = false;

                    //*((Boolean *)np->userDataP) = 0;
                    MemSet(&newEvent, sizeof(newEvent), 0);
                    newEvent.eType = keyDownEvent;
                    newEvent.data.keyDown.chr = launchChr;
                    newEvent.data.keyDown.modifiers = commandKeyMask;
                    EvtAddEventToQueue(&newEvent);
                    break;
                case sysNotifySleepNotifyEvent:
                    DoAutoScroll(AUTOSCROLL_OFF);
                    break;
#ifdef OPT_SPEAK
                case FLITE_CREATOR_ID:{
                        if (speaking) {
                            EnqueueSharedAction(SHARED_ACTION_NEXT_VERSE);
                            EnqueueSharedAction(SHARED_ACTION_SPEAK_VERSE);
                        }
                        if (FrmGetActiveFormID() == frmWaitForEndOfVerse) {
                            CtlHitControl(getObjectPtr(cmdOK));
                        }
                        break;
                    }
#endif
            }
    }
    return 0;
}

/****************************************************************************
	Private Functions
****************************************************************************/

UInt16 forwardLookup(UInt16 * numLookupList, UInt16 totalValue, UInt16 value)
{
    UInt16 i;

    if (numLookupList == NULL) {
        return value;
    } else {
        UInt16 minDistance;
        UInt16 bestI;

        minDistance = 0xFFFF;
        bestI = 0;

        for ( i = 0 ; i < totalValue ; i++ ) {
             UInt16 distance;

             if ( value < numLookupList[ i ] ) {
                 distance = numLookupList[ i ] - value;
             }
             else {
                 distance = value - numLookupList[ i ];
             }
             if ( distance < minDistance ) {
                 minDistance = distance;
                 bestI       = i;
             }
        }

        return bestI;
    }
}

UInt16 reverseLookup(UInt16 * numLookupList, UInt16 totalValue, UInt16 value)
{
    if (numLookupList == NULL) {
        return value;
    } else {
        if (value < totalValue) {
            return numLookupList[value];
        } else {
            return 1;
        }
    }
}

static SECT1 void swapListElement(ListContainPtr list, UInt16 i)
{
    char *tempName;
    UInt16 tempNum;

    tempName = list->nameList[i];
    list->nameList[i] = list->nameList[i + 1];
    list->nameList[i + 1] = tempName;

    tempNum = list->numList[i];
    list->numList[i] = list->numList[i + 1];
    list->numList[i + 1] = tempNum;
}

/****************************************************************************
	Public Functions
****************************************************************************/

void gotoSearch()
{
    if (resultLine && inSearch && searchVersion == currentViewer->version) {
        startSearch = false;
        FrmGotoForm(frmSearchResult);
    } else {
        FrmGotoForm(frmSearch);
    }
}

UInt16 getObjectIndex(UInt16 objID)
{
    return FrmGetObjectIndex(currentForm, objID);
}

void *getObjectPtr(UInt16 objID)
{
    UInt16 objIndex;
    FormPtr objPtr;

    objIndex = getObjectIndex(objID);
    objPtr = FrmGetObjectPtr(currentForm, objIndex);
    return objPtr;
}

// arpruss: 04/03/04: changed Boolean value to UInt16 value to prevent
// bugs resulting from the fact that setControlValue( objID, 16384 ), say,
// would have done the same thing as setControlValue( objID, 0 ).
void setControlValue(UInt16 objID, UInt16 value)
{
    UInt16 objIndex;

    objIndex = getObjectIndex(objID);

    if (objIndex != frmInvalidObjectId)
        FrmSetControlValue(currentForm, objIndex, value ? 1 : 0);
}

Boolean getControlValue(UInt16 objID)
{
    UInt16 objIndex;

    objIndex = getObjectIndex(objID);
    return (FrmGetControlValue(currentForm, objIndex) > 0);
}

void setPopUp(UInt16 popID, UInt16 listID)
{
    ListPtr list;
    ControlPtr popUp;

    //char* oldText;
    char *selectionText;

    //char* selectionTextTrimmed;
    UInt16 selection;

    list = getObjectPtr(listID);
    selection = LstGetSelection(list);
    selectionText = LstGetSelectionText(list, selection);

    popUp = getObjectPtr(popID);
    CtlSetLabel(popUp, selectionText);
}

void setScroll(UInt16 sclID, UInt16 * value, UInt16 total)
{
    ScrollBarPtr scroll;
    UInt16 min, max;

    scroll = getObjectPtr(sclID);

#if 0
    {
        char buf[256];

        StrPrintF(buf, "Scroll %d %d", *value, total);
        debugmsg(buf);
    }
#endif
    SclSetScrollBar(scroll, *value, 1, total, 1);
    SclGetScrollBar(scroll, value, &min, &total, &max);
}

void setFieldSelection(UInt16 fldID, UInt16 start, UInt16 length)
{
    FieldPtr field;

    field = getObjectPtr(fldID);

    if (start + length > FldGetTextLength(field))
        length = FldGetTextLength(field) - start;

    if (length < 0)
        length = 0;

    FldSetSelection(field, start, length);
}

void setFieldScrollValue(UInt16 fldID, UInt16 sclID)
{
    FieldPtr field;
    ScrollBarPtr scroll;
    UInt16 maxValue, scrollPos, textHeight, fieldHeight;

    field = getObjectPtr(fldID);
    scroll = getObjectPtr(sclID);

    FldGetScrollValues(field, &scrollPos, &textHeight, &fieldHeight);

    if (textHeight > fieldHeight)
        maxValue = textHeight - fieldHeight;
    else if (scrollPos)
        maxValue = scrollPos;
    else
        maxValue = 0;

    SclSetScrollBar(scroll, scrollPos, 0, maxValue, fieldHeight - 1);
}

void scrollField(UInt16 objID, UInt16 lines, WinDirectionType direction)
{
    FieldPtr field;

    field = getObjectPtr(objID);
    FldScrollField(field, lines, direction);
}

void releaseFieldFocus(UInt16 objID)
{
    FieldPtr field;

    field = getObjectPtr(objID);
    FldReleaseFocus(field);
}

void setControlUsable(UInt16 objID, Boolean usable)
{
    //FormPtr controlPtr;
    UInt16 objIndex;

    objIndex = getObjectIndex(objID);

    if (usable) {
        FrmShowObject(currentForm, objIndex);
    } else {
        FrmHideObject(currentForm, objIndex);
    }
}

void setListChoices(UInt16 objID, ListContainPtr list)
{
    ListPtr listPtr;

    listPtr = getObjectPtr(objID);
    LstSetListChoices(listPtr, list->nameList, list->totalValue);
    LstDrawList(listPtr);
}

Int16 getListItem(ListContainPtr list, Int16 selection)
{
    if (list != NULL) {
        return reverseLookup(list->numList, list->totalValue, selection);
    } else {
        return selection;
    }
}

Int16 getListIndex(ListContainPtr list, Int16 selectValue)
{
    if (list != NULL) {
        return forwardLookup(list->numList, list->totalValue, selectValue);
    } else {
        return selectValue;
    }
}

void setListSelection(UInt16 objID, ListContainPtr list, Int16 selectValue)
{
    ListPtr listPtr;
    UInt16 listSelectValue;

    listPtr = getObjectPtr(objID);
    if (list != NULL) {
        listSelectValue =
            forwardLookup(list->numList, list->totalValue, selectValue);
    } else {
        listSelectValue = selectValue;
    }

    LstSetSelection(listPtr, listSelectValue);
    if (listSelectValue != -1) {
        LstMakeItemVisible(listPtr, listSelectValue);
    }
}

char *getListSelectionText(UInt16 listID, ListContainPtr list)
{
    ListPtr listPtr;
    UInt16 selection;
    char *selectionText;

    listPtr = getObjectPtr(listID);
    selection = LstGetSelection(listPtr);

    if (list != NULL) {
        selectionText = list->nameList[selection];
    } else {
        selectionText = LstGetSelectionText(listPtr, selection);
    }

    return selectionText;
}

Int16 getListSelection(UInt16 objID, ListContainPtr list)
{
    ListPtr listPtr;
    UInt16 selection;

    listPtr = getObjectPtr(objID);
    selection = LstGetSelection(listPtr);

    if (list != NULL) {
        return reverseLookup(list->numList, list->totalValue, selection);
    } else {
        return selection;
    }
}

void setField(UInt16 objID, MemHandle fieldText)
{
    FieldPtr fieldPtr;

    fieldPtr = getObjectPtr(objID);

    FldSetTextHandle(fieldPtr, fieldText);
    FldDrawField(fieldPtr);
}

void setFieldValue(UInt16 objID, MemHandle fieldText, UInt16 value)
{
    char *textValue;

    if (fieldText != NULL) {
        textValue = MemHandleLock(fieldText);
        StrPrintF(textValue, "%d", value);
        MemHandleUnlock(fieldText);
    }

    setField(objID, fieldText);
}

UInt16 getFieldValue(UInt16 objID, MemHandle fieldText)
{
    char *textValue;
    UInt16 numValue;

    textValue = MemHandleLock(fieldText);
    numValue = StrAToI(textValue);

    MemHandleUnlock(fieldText);

    return numValue;
}

void sortListPtr(ListContainPtr list, Boolean name, Boolean acc)
{
    UInt16 i, j;
    UInt16 totalValue;
    Int16 accValue;

    totalValue = list->totalValue;
    accValue = acc ? 1 : -1;

    if (totalValue > 1) {
        for (i = 0; i < totalValue; i++) {
            for (j = 0; j < (totalValue - 1); j++) {
                if (name) {
                    if (StrCompare(list->nameList[j],
                            list->nameList[j + 1]) * accValue > 0) {
                        swapListElement(list, j);
                    }
                } else {
                    if (list->numList[j] >
                        list->numList[j + 1] ? -1 : 1 * accValue > 0) {
                        swapListElement(list, j);
                    }
                }
            }
        }
    }
}

void ListPtrFree(ListContainPtr list)
{
    UInt16 i;

    if (list->totalValue > 0) {
        for (i = 0; i < list->totalValue; i++) {
            MemPtrFree(list->nameList[i]);
        }

        MemPtrFree(list->numList);
        MemPtrFree(list->nameList);
    }
    MemPtrFree(list);
}

ListContainPtr ListPtrNew(UInt16 totalValue)
{
    ListContainPtr list;

    list = MemPtrNew(sizeof(ListContainType));

    if (!list)
        lowMem("list (container)");

    if (totalValue > 0) {
        list->nameList = MemPtrNew(sizeof(char *) * totalValue);
        list->numList = MemPtrNew(sizeof(UInt16) * totalValue);

        if (!list->nameList || !list->numList)
            lowMem("list (name/num list)");

    }
    list->totalValue = totalValue;

    return list;
}

void VersePtrFree(VersePtr verse)
{

    if (verse->lines > 0) {
        UInt16 i;

        for (i = 0; i < verse->lines; i++) {
            MemPtrFree(verse->textLines[i]);
        }
        MemPtrFree(verse->textLines);
    }

    MemPtrFree(verse);
}

VersePtr VersePtrNew()
{
    VersePtr ret = MemPtrNew(sizeof(VerseType));

    if (!ret)
        lowMem("verse ptr");

    return ret;
}

void writeString(UInt16 messageID, char **handle)
{
    char *messagePtr;
    MemHandle messageHandle;

    messageHandle = DmGetResource('tSTR', messageID);
    messagePtr = MemHandleLock(messageHandle);

    *handle = MemPtrNew(MemHandleSize(messageHandle) + 1);
    if (!*handle)
        lowMem("render: writeString");

    MemMove(*handle, messagePtr, MemHandleSize(messageHandle));
    (*handle)[MemHandleSize(messageHandle)] = '\0';

    MemHandleUnlock(messageHandle);
    DmReleaseResource(messageHandle);
}

//Josh Little, 03-28-2004: added for new verse increment/decrement feature
//ensures that frmMain is the active form
Boolean IsMainFormWinActive(void)
{
    FormType *mainForm;
    WinHandle mainWindow;
    WinHandle activeWindow;

    mainForm = FrmGetFormPtr(frmMain);
    if (mainForm == NULL)
        return false;
    mainWindow = FrmGetWindowHandle(mainForm);
    activeWindow = WinGetActiveWindow();
    if (mainWindow == activeWindow)
        return true;
    else
        return false;
}


void NeedRestart( void )
{
//    alertOpen = true;
//    FrmAlert(altExit);
//    alertOpen = false;
    restart = true;
}
