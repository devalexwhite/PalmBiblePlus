/*
 * $Id: frmExportToMemo.c,v 1.3 2006/10/05 19:05:59 rramirez Exp $
 */

#include <PalmOS.h>
#include "PalmBible.h"
#include "Palmbible_Res.h"
#include "resize.h"

static DmOpenRef memoDB;
static MemHandle textToExport = NULL;
static UInt16 CurrentCategory ;

void setTextToExport(MemHandle localText)
{
	textToExport = localText;
}

static MEMOEDIT_SECTION void CategorySetTrigger()
{
    static Char categoryName[dmCategoryLength];
    ControlType *ctl;

    CategoryGetName(memoDB, CurrentCategory, categoryName);
    ctl =
	      FrmGetObjectPtr(currentForm,
		    FrmGetObjectIndex(currentForm, trgSelector));
    CategorySetTriggerLabel(ctl, categoryName);
}

static MEMOEDIT_SECTION void ExportToMemoFormInit(void)
{
    static Char CategoryName[dmCategoryLength];

    memoDB = DmOpenDatabaseByTypeCreator('DATA', 'memo', dmModeReadWrite);

    currentForm = FrmGetFormPtr(frmExportToMemo);
	CurrentCategory = Limits()->dmCategory;

	CategoryGetName (memoDB, CurrentCategory, CategoryName);
	if (*CategoryName == 0){
		CurrentCategory = dmUnfiledCategory;
	}

	CategorySetTrigger();
    FrmDrawForm(currentForm);
}

static MEMOEDIT_SECTION void CloseForm(void)
{
	Limits()->dmCategory = CurrentCategory;
    DmCloseDatabase(memoDB);
    FrmReturnToForm(lastForm);
}

static MEMOEDIT_SECTION void ExportToMemoFormClose(void)
{
	CloseForm();
}

static MEMOEDIT_SECTION Boolean frmExportToMemo_cmdtrgSelector()
{
	char CategoryName[dmCategoryLength];

	CategoryGetName(memoDB, CurrentCategory, CategoryName);
	CategorySelect (memoDB, currentForm, trgSelector,
					lstExportToMemoCategory, false, &CurrentCategory,
					CategoryName, 1, categoryDefaultEditCategoryString);
	CategorySetTrigger();

    return true;
}

static MEMOEDIT_SECTION Boolean frmExportToMemo_cmdOK()
{
    void *dbPtr;
    MemHandle dbHandle;
    UInt16 index = dmMaxRecordIndex;
    char *txt = MemHandleLock(textToExport);
	UInt16	attr = dmUnfiledCategory;

    dbHandle = DmNewRecord(memoDB, &index, StrLen(txt) + 1);
    dbPtr = MemHandleLock(dbHandle);

    DmWrite(dbPtr, 0, txt, StrLen(txt) + 1);

    MemHandleUnlock(textToExport);
    MemHandleUnlock(dbHandle);

	DmRecordInfo (memoDB, index, &attr, NULL, NULL);
	attr &= ~dmRecAttrCategoryMask;
	if (CurrentCategory != dmAllCategories)
		attr |= CurrentCategory;

	if (getControlValue(chkPrivate))
	{
		attr |= dmRecAttrSecret;
	}

	DmSetRecordInfo (memoDB, index, &attr, NULL);

	DmReleaseRecord (memoDB, index, true);

	CloseForm();
    return true;
}

static MEMOEDIT_SECTION Boolean frmExportToMemo_cmdCancel() {
    DmCloseDatabase(memoDB);
    FrmReturnToForm(lastForm);
    return true;
}

Boolean frmExportToMemo_HandleEvent(EventType* event )
{
    Boolean handled;

    handled = ResizeHandleEvent(event);
    if (handled)
        return handled;

    switch (event->eType) {
        case ctlSelectEvent:
            switch (event->data.ctlEnter.controlID) {
                case cmdOK:
                    handled = frmExportToMemo_cmdOK();
                    break;
                case cmdCancel:
                    handled = frmExportToMemo_cmdCancel();
                    break;
                case trgSelector:
                    handled = frmExportToMemo_cmdtrgSelector();
                    break;
                default:
                    break;
            }
            break;
        case frmOpenEvent:
            ExportToMemoFormInit();
            handled = true;
            break;
        case frmCloseEvent:
            ExportToMemoFormClose();
            handled = false;
            break;
        default:
            handled = false;
    }

    return handled;
}

