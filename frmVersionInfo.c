/* $Id: frmVersionInfo.c,v 1.54 2009/01/01 00:02:16 rramirez Exp $ */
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
#include "PalmChars.h"
#include "DIA.h"

#define vchrJogUp				(0x1700)
#define vchrJogDown				(0x1701)
#define vchrThumbWheelBack		         0x0131
#define vchrFunction                             vchrThumbWheelBack

static MemHandle versionInfoHandle;

static SECT2 Boolean frmVersionInfo_sclVersionInfo_OnChange(EventPtr event)
{
    Int16 scrollValue;

    scrollValue = event->data.sclRepeat.newValue - event->data.sclRepeat.value;

    if (scrollValue < 0) {
        scrollField(fldVersionInfo, -scrollValue, winUp);
    } else {
        scrollField(fldVersionInfo, scrollValue, winDown);
    }

    return false;
}

static SECT2 Boolean frmVersionInfo_cmdClose_OnSelect(EventPtr event)
{
    FrmReturnToForm(frmMain);

    return true;
}

Boolean frmVersionInfo_OnOpen(EventPtr event)
{
    UInt16 index, totalVersion, i, j;
    char *versionInfoPtr;
    char *versionName;
    char *versionInfo;

    ListContainPtr verList;

    currentForm = FrmGetActiveForm();
    FrmDrawForm(currentForm);

    versionInfoHandle = MemHandleNew(130 * (DmxGetTotalVersions() + 1));
    if (!versionInfoHandle)
        lowMem("version info contents");

    versionInfoPtr = MemHandleLock(versionInfoHandle);

    index = 0;
    totalVersion = DmxGetTotalVersions();

    verList = InfGetVersionList();

    for (j = 0; j < totalVersion; j++) {
        i = verList->numList[j] - 1;

        versionName = InfGetVersionName(i + 1);
        versionInfo = InfGetVersionInfo(i + 1);

        if (StrLen(versionName) > 0 && StrLen(versionInfo) > 0) {
            StrCopy(&versionInfoPtr[index], versionName);
            index += StrLen(versionName);
            versionInfoPtr[index] = '\n';
            index++;
            versionInfoPtr[index] = 0;

            StrCopy(&versionInfoPtr[index], versionInfo);
            index += StrLen(versionInfo);
            versionInfoPtr[index] = '\n';
            index++;

            versionInfoPtr[index] = '\n';
            index++;

            versionInfoPtr[index] = 0;
        }

        MemPtrFree(versionName);
        MemPtrFree(versionInfo);
    }

    ListPtrFree(verList);

    if (index > 0) {
        index -= 2;
        versionInfoPtr[index] = 0;
    }

    MemHandleUnlock(versionInfoHandle);

    setField(fldVersionInfo, versionInfoHandle);
    setFieldScrollValue(fldVersionInfo, sclVersionInfo);

    setControlUsable(sclVersionInfo, true);
	FrmSetFocus(currentForm, getObjectIndex(fldVersionInfo));

    return false;
}

Boolean frmVersionInfo_OnClose(EventPtr event)
{
    return false;
}

Boolean frmVersionInfo_About_OnKeyDown(EventPtr event, UInt16 fldID, UInt16 sclID)
{
    Boolean handled = false;
	WinDirectionType direction = winLeft;

    if (NavDirectionPressed(event, Up)
	    || event->data.keyDown.chr == vchrJogUp
		|| event->data.keyDown.chr == vchrRockerUp) {

			direction = winUp;

    }
    if (NavDirectionPressed(event, Down)
        || event->data.keyDown.chr == vchrJogDown
		|| event->data.keyDown.chr == vchrRockerDown) {

			direction = winDown;
	}
	if (direction != winLeft){
		scrollField(fldID, 10, direction);
        setFieldScrollValue(fldID, sclID);
		handled = true;
	}

    return handled;
}


Boolean frmVersionInfo_HandleEvent(EventPtr event)
{
    Boolean handled = false;

    handled = ResizeHandleEvent(event);
    if (handled)
        return handled;

    switch (event->eType) {
        case frmOpenEvent:
            handled = frmVersionInfo_OnOpen(event);
            break;
        case sclRepeatEvent:
            switch (event->data.ctlSelect.controlID) {
                case sclVersionInfo:
                    handled = frmVersionInfo_sclVersionInfo_OnChange(event);
                    break;
            }
            break;
        case ctlSelectEvent:
            switch (event->data.ctlSelect.controlID) {
                case cmdClose:
                    handled = frmVersionInfo_cmdClose_OnSelect(event);
                    break;
            }
            break;
        case frmCloseEvent:
            handled = frmVersionInfo_OnClose(event);
            break;

        case keyDownEvent:
			if (FrmGetFocus(currentForm) != noFocus &&
			    FrmGetObjectId(currentForm, FrmGetFocus(currentForm)) == fldVersionInfo){
				handled = frmVersionInfo_About_OnKeyDown(event, fldVersionInfo, sclVersionInfo);
			}
            break;
        default:
            break;
    }

    return handled;
}

////////////////////////////// Memo Edit

static MemHandle localText = NULL;
void setTextToExport(MemHandle localText);

void ExportText()
{
	setTextToExport(localText);

    lastForm = frmMemoEdit;
    FrmPopupForm(frmExportToMemo);
}

static MEMOEDIT_SECTION Boolean frmMemoEdit_sclText_OnChange(EventPtr event)
{
    Int16 scrollValue;

    scrollValue = event->data.sclRepeat.newValue - event->data.sclRepeat.value;

    if (scrollValue < 0) {
        scrollField(fldText, -scrollValue, winUp);
    } else {
        scrollField(fldText, scrollValue, winDown);
    }

    return false;
}

static MEMOEDIT_SECTION Boolean frmMemoEdit_AppendVerse(void)
{
    FieldType *field = getObjectPtr(fldText);
    UInt16 end = FldGetTextLength(field);
    char *reference = InfGetComplexFormattedVerse(currentViewer->version,
        currentViewer->book, currentViewer->chapter, currentViewer->verse);
    char entry[128];
    UInt16 entryLength;
    UInt16 scrollPos, textHeight, fieldHeight;

    if (reference == NULL)
        return true;

    entryLength = StrPrintF(entry, "\n\n- %s -\n\n", reference);
    MemPtrFree(reference);

    if (end + entryLength > FldGetMaxChars(field)) {
        SndPlaySystemSound(sndError);
        return true;
    }

    FrmSetFocus(currentForm, getObjectIndex(fldText));
    FldSetSelection(field, 0, 0);
    FldSetInsertionPoint(field, end);
    FldInsert(field, entry, entryLength);
    FldGetScrollValues(field, &scrollPos, &textHeight, &fieldHeight);
    if (textHeight > scrollPos + fieldHeight)
        FldScrollField(field, textHeight - scrollPos - fieldHeight, winDown);
    setFieldScrollValue(fldText, sclText);

    return true;
}

static MEMOEDIT_SECTION void ReturnMemoText()
{
    char *txt = MemHandleLock(localText);

    myconfig->noteLoc = FldGetInsPtPosition(getObjectPtr(fldText));

    MemMove(memoText, txt, MAX_MEMO_SIZE + 1);
    MemHandleUnlock(localText);
    setField(fldText, NULL);
    MemHandleFree(localText);
    CfgSaveConfig();
}

static MEMOEDIT_SECTION Boolean frmMemoEdit_cmdClose_OnSelect(EventPtr event)
{
    ReturnMemoText();
    FrmReturnToForm(frmMain);

    return true;
}

static MEMOEDIT_SECTION Boolean
frmMemoEdit_btnMemoEditFormHelp_OnSelect(EventPtr event)
{
    FrmHelp(strMemoEditFormHelp);
    return true;
}

static MEMOEDIT_SECTION Boolean frmMemoEdit_OnOpen(EventPtr event)
{
    char *txt;

    // must be static -- arpruss 04/05/04
    static Char formTitle[MAX_TITLE_LENGTH];

    currentForm = FrmGetActiveForm();
    FrmDrawForm(currentForm);

    localText = MemHandleNew(MAX_MEMO_SIZE + 1);
    if (!localText)
        lowMem("memo contents");

    txt = MemHandleLock(localText);
    MemMove(txt, memoText, MAX_MEMO_SIZE + 1);
    MemHandleUnlock(localText);

    setField(fldText, localText);

    if (StrLen(txt)) {
        FldSetInsPtPosition(getObjectPtr(fldText), myconfig->noteLoc);
    }

    setFieldScrollValue(fldText, sclText);
    setControlUsable(sclText, true);

    //FldGrabFocus(getObjectPtr(fldText));
    FrmSetFocus(currentForm, getObjectIndex(fldText));

    StrPrintF(formTitle, "      %s", FrmGetTitle(currentForm));
    FrmSetTitleNightMode(currentForm, formTitle, true);

    return true;
}

static MEMOEDIT_SECTION Boolean frmMemoEdit_OnClose(EventPtr event)
{
    ReturnMemoText();
    return true;
}

Boolean MemoKeyboardAction(WChar key);

Boolean frmMemoEdit_HandleEvent(EventPtr event)
{
    Boolean handled = false;

    handled = ResizeHandleEvent(event);

    if (handled)
        return handled;

    switch (event->eType) {
        case frmOpenEvent:
            handled = frmMemoEdit_OnOpen(event);
            break;

        case fldChangedEvent:
            currentForm = FrmGetActiveForm();
            setFieldScrollValue(fldText, sclText);
            handled = true;
            break;

        case sclRepeatEvent:
            switch (event->data.ctlSelect.controlID) {
                case sclText:
                    handled = frmMemoEdit_sclText_OnChange(event);
                    break;
            }
            break;
        case ctlSelectEvent:
            switch (event->data.ctlSelect.controlID) {
                case cmdClose:
                    handled = frmMemoEdit_cmdClose_OnSelect(event);
                    break;
                case cmdOK:
                    ExportText();
                    break;
                case cmdAppendVerse:
                    handled = frmMemoEdit_AppendVerse();
                    break;
                case btnMemoEditFormHelp:
                    handled = frmMemoEdit_btnMemoEditFormHelp_OnSelect(event);
                    break;
            }
            break;
        case frmCloseEvent:
            /* handled = */ frmMemoEdit_OnClose(event);
            break;
        case keyDownEvent:
			switch (event->data.keyDown.chr) {
                case vchrFunction:
                case vchrHard4:
					frmMemoEdit_cmdClose_OnSelect(event);
                    return true;
                case vchrJogUp:
                case vchrPageUp:
                    scrollField(fldText, 10, winUp);
                    setFieldScrollValue(fldText, sclText);
                    return true;
                case vchrJogDown:
                case vchrPageDown:
                    scrollField(fldText, 10, winDown);
                    setFieldScrollValue(fldText, sclText);
                    return true;
                default:
					if (TxtCharIsHardKey(event->data.keyDown.modifiers, event->data.keyDown.chr) &&
					        MemoKeyboardAction(event->data.keyDown.chr)){
						frmMemoEdit_cmdClose_OnSelect(event);
						return true;
					}
                    break;
            }
            break;
        default:
            break;
    }

    return handled;
}

////////////////////////////// Annote Edit

static MEMOEDIT_SECTION Boolean frmAnnoteEdit_sclText_OnChange(EventPtr event)
{
    Int16 scrollValue;

    scrollValue = event->data.sclRepeat.newValue - event->data.sclRepeat.value;

    if (scrollValue < 0) {
        scrollField(fldText, -scrollValue, winUp);
    } else {
        scrollField(fldText, scrollValue, winDown);
    }

    return false;
}

static MEMOEDIT_SECTION void ReturnAnnote()
{
    char *txt = MemHandleLock(localText);

    BmkSetAnnotation(txt);
    MemHandleUnlock(localText);
    setField(fldText, NULL);
    MemHandleFree(localText);

    //FrmUpdateForm(frmAddBookmark, viewUpdateCode); //Needed?
}


//! Refreshes the parent form of this form.
/*!
    This form can be called by multiple forms, such as the frmMain and
    frmBookmark .
    \return True if handled.
*/
static MEMOEDIT_SECTION Boolean frmAnnoteEdit_RefreshParentForm()
{
    if (lastForm == frmBookmark) {
        FrmUpdateForm(frmBookmark, bookmarkListAndCategoryUpdateCode);
    } else {
        UpdateMainOnReentry();
    }
    return true;
}

static MEMOEDIT_SECTION Boolean frmAnnoteEdit_cmdOK_OnSelect(EventPtr event)
{
    ReturnAnnote();

    frmAnnoteEdit_RefreshParentForm();
    FrmReturnToForm(lastForm);

    return true;
}

static MEMOEDIT_SECTION Boolean frmAnnoteEdit_cmdCancel_OnSelect(EventPtr event)
{
    setField(fldText, NULL);
    MemHandleFree(localText);

    frmAnnoteEdit_RefreshParentForm();
    FrmReturnToForm(lastForm);

    return true;
}





static MEMOEDIT_SECTION Boolean
frmAnnoteEdit_btnAnnoteEditFormHelp_OnSelect(EventPtr event)
{
    FrmHelp(strAnnoteEditFormHelp);
    return true;
}

static MEMOEDIT_SECTION Boolean frmAnnoteEdit_OnOpen(EventPtr event)
{
    char *txt;

    // must be static -- arpruss 04/05/04
    static Char formTitle[MAX_TITLE_LENGTH];

    currentForm = FrmGetActiveForm();
    FrmDrawForm(currentForm);

    localText = MemHandleNew(MAX_MEMO_SIZE + 1);
    if (!localText)
        lowMem("memo contents");

    txt = MemHandleLock(localText);
    BmkGetAnnotation(txt);

    FldSetInsPtPosition(getObjectPtr(fldText), StrLen(txt));
    setField(fldText, localText);

    setFieldScrollValue(fldText, sclText);
    setControlUsable(sclText, true);
    MemHandleUnlock(localText);

    //FldGrabFocus(getObjectPtr(fldText));
    FrmSetFocus(currentForm, getObjectIndex(fldText));

    // Move title to right to make room for help icon
    StrPrintF(formTitle, "      %s", FrmGetTitle(currentForm));
    FrmSetTitleNightMode(currentForm, formTitle, true);

    return false;
}

static MEMOEDIT_SECTION Boolean frmAnnoteEdit_OnClose(EventPtr event)
{
    ReturnAnnote();
    return true;
}

Boolean frmAnnoteEdit_HandleEvent(EventPtr event)
{
    Boolean handled = false;

    handled = ResizeHandleEvent(event);
    if (handled)
        return handled;

    switch (event->eType) {
        case frmOpenEvent:
            handled = frmAnnoteEdit_OnOpen(event);
            break;

        case fldChangedEvent:
            currentForm = FrmGetActiveForm();
            setFieldScrollValue(fldText, sclText);
            handled = true;
            break;

        case sclRepeatEvent:
            switch (event->data.ctlSelect.controlID) {
                case sclText:
                    handled = frmAnnoteEdit_sclText_OnChange(event);
                    break;
            }
            break;
        case ctlSelectEvent:
            switch (event->data.ctlSelect.controlID) {
                case cmdOK:
                    handled = frmAnnoteEdit_cmdOK_OnSelect(event);
                    break;
                case cmdCancel:
                    handled = frmAnnoteEdit_cmdCancel_OnSelect(event);
                    break;
                case btnAnnoteEditFormHelp:
                    handled =
                        frmAnnoteEdit_btnAnnoteEditFormHelp_OnSelect(event);
                    break;
            }
            break;
        case frmCloseEvent:
            handled = frmAnnoteEdit_OnClose(event);
            break;

        case keyDownEvent:
            switch (event->data.keyDown.chr) {
                case vchrJogUp:
                case vchrPageUp:
				case vchrRockerUp:
                    scrollField(fldText, 10, winUp);
                    setFieldScrollValue(fldText, sclText);
                    return true;
                case vchrJogDown:
                case vchrPageDown:
				case vchrRockerDown:
                    scrollField(fldText, 10, winDown);
                    setFieldScrollValue(fldText, sclText);
                    return true;
                default:
                    break;
            }
            break;
        default:
            break;
    }

    return handled;
}
