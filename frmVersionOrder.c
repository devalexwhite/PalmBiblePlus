/*
 * $Id: frmVersionOrder.c,v 1.1 2007/03/02 12:54:16 rramirez Exp $
 */

#include <PalmOS.h>
#include <VFSMgr.h>
#include "PalmBible.h"
#include "Palmbible_Res.h"
#include "resize.h"

typedef struct VersionType {
    Char name[16];
    Char info[128];
    Char sepChar;
	UInt16 Lang;
	UInt16 VFSr;
	UInt16 Card;
    Char Path[256];
	LocalID dbID;
	UInt16 Records;
} VersionType, *VersionPtr;

#define maxNameLength          64

static DmOpenRef versionDB;
static UInt32 creator = 'PPBL'; // format-compatible
static UInt16 TopVisibleRecord = 0;

static UInt16 NumberOfRows(TablePtr table)
{
	UInt16 rows;
	UInt16 rowsInTable;
	UInt16 tableHeight;
	FontID currFont;
	RectangleType	r;

	rowsInTable = TblGetNumberOfRows(table);

	TblGetBounds(table, &r);
	tableHeight = r.extent.y;

	currFont = FntSetFont(stdFont);
	rows = tableHeight / FntLineHeight();
	FntSetFont(currFont);

	return rows <= rowsInTable? rows: rowsInTable;
}

static void UpdateScrollers(void)
{
	UInt16 pos;
	Int16 rows;
	UInt16 maxValue;
	UInt16 records;

	rows = NumberOfRows(getObjectPtr(tblBook));
	records = DmNumRecords(versionDB);
	if (records > rows){
		pos = DmPositionInCategory(versionDB, TopVisibleRecord, dmAllCategories);
		maxValue = records - rows;
	} else {
		pos = 0;
		maxValue = 0;
	}

	SclSetScrollBar(getObjectPtr(sclText), pos, 0, maxValue, rows);
}

static MEMOEDIT_SECTION void VersionsDrawRecord (void * table, Int16 row,
                          Int16 column, RectanglePtr bounds)
{
	UInt16 recordNum;
	MemHandle versionH;
	Int16 x, y;
	VersionInfoPtr  versionP;
	UInt16 attr;

	recordNum = TblGetRowID (table, row);

	DmRecordInfo (versionDB, recordNum, &attr, NULL, NULL);

	x = bounds->topLeft.x + 1;
	y = bounds->topLeft.y;

	FntSetFont (stdFont);

	versionH = DmQueryRecord(versionDB, recordNum);
	versionP = MemHandleLock(versionH);
	WinDrawChars (versionP->versionName, StrLen(versionP->versionName), x, y);
	MemHandleUnlock(versionH);
}

static MEMOEDIT_SECTION void SearchDBInCard(const char *path)
{
    UInt16 totalRecord;
    UInt32 fType, fCreator;
    UInt32 volIterator = vfsIteratorStart;
    UInt32 dirIterator;
    UInt16 volRefNum;
    Char fileName[256];
    Char fullName[256];
    Err err;
	VersionType version;
	FileRef fileRef;
	UInt16 totalVersions;
	MemHandle h;
	VersionInfoPtr  p;

    if (FtrGet(sysFileCVFSMgr, vfsFtrIDVersion, &dirIterator))
        return;

	totalVersions = 0;

    while (volIterator != vfsIteratorStop) {
        FileInfoType info;
        FileRef dirRef;

        err = VFSVolumeEnumerate(&volRefNum, &volIterator);
        if (err != errNone)
            goto fail;

        err = VFSFileOpen(volRefNum, path, vfsModeRead, &dirRef);

        if (err != errNone)
            continue;

        info.nameP = fileName;
        info.nameBufLen = 256;
        dirIterator = vfsIteratorStart;

        while (dirIterator != vfsIteratorStop) {

            err = VFSDirEntryEnumerate(dirRef, &dirIterator, &info);
            if (err != errNone || totalVersions >= limits.dmxVersionLimit)
                continue;

            version.Lang = RenLangStandard;
            if (fileName[0] == 'q' || fileName[0] == 'Q')
                version.Lang = RenLangHebrew;
            if (fileName[0] == 'z' || fileName[0] == 'Z')
                version.Lang = RenLangGreek;
            if (fileName[0] == 'x' || fileName[0] == 'X')
                version.Lang = RenLangGkInter;
            if (fileName[0] == '1')
                version.Lang = RenLangCustom1;

            StrPrintF(fullName, "%s/%s", path, fileName);

			err = VFSFileOpen(volRefNum, fullName, vfsModeRead,  &fileRef );
            if (err != errNone)
                continue;

			err = VFSFileDBInfo(fileRef, NULL, NULL, NULL, NULL, NULL, NULL,
			        NULL, NULL, NULL, &fType, &fCreator, &totalRecord);

            if (errNone == err && (fType == 'bibl' && fCreator == creator)){
				err = VFSFileDBGetRecord(fileRef, 0, &h, NULL, NULL);
				if (err == errNone) {
					p = (VersionInfoPtr)MemHandleLock(h);
					StrCopy(version.name, p->versionName);
					StrCopy(version.info, p->versionInfo);
					MemHandleUnlock(h);
				}
			}
            VFSFileClose(fileRef);

            version.VFSr = totalRecord;
            version.Card = volRefNum;
            StrCopy( version.Path, fullName );
			DmxAddRecord(versionDB, dmMaxRecordIndex, &version, sizeof(version));

            totalVersions++;
        }

        VFSFileClose(dirRef);
    }

  fail:
    return;
}

static MEMOEDIT_SECTION void SearchDBInRAM()
{

    DmSearchStateType state;
    UInt16 cardNo;
    LocalID dbID = 0;
    Err err;
    char name[33];
	DmOpenRef db;
    MemHandle h;
	VersionInfoPtr  p;
	VersionType version;

	err =
    	DmGetNextDatabaseByTypeCreator(true, &state, dmxVersionType,
		 'PPBL', false, &cardNo, &dbID) ;

	while (err == errNone){

		DmDatabaseInfo(0, dbID, name, NULL, NULL, NULL, NULL,
		  NULL, NULL, NULL, NULL, NULL, NULL);

    	db = DmOpenDatabase(cardNo, dbID, dmModeReadOnly);
		if ( DmQueryRecord (db, 0) != 0){
			h = DmQueryRecord (db, 0);
			p = (VersionInfoPtr)MemHandleLock(h);
			StrCopy(version.name, p->versionName);
			StrCopy(version.info, p->versionInfo);

			DmxAddRecord(versionDB, dmMaxRecordIndex, &version, sizeof(version));
			MemHandleUnlock(h);
		}
		DmCloseDatabase(db);
		err =
    	    DmGetNextDatabaseByTypeCreator(false, &state, dmxVersionType, 'PPBL',
    	false, &cardNo, &dbID);
	}
}

static MEMOEDIT_SECTION void InitTable(void)
{
	TablePtr table;
	UInt16 row;
	UInt16 recordNum;
	UInt16 lineHeight;
	UInt16 dataHeight;
	UInt16 tableHeight;
	UInt16 numRows;
	UInt32 uniqueID;
	FontID currFont;
	MemHandle recordH;
	RectangleType	r;

	table = getObjectPtr(tblBook);

	TblGetBounds(table, &r);
	tableHeight = r.extent.y;

	currFont = FntSetFont(stdFont);
	lineHeight = FntLineHeight();
	FntSetFont(currFont);

	dataHeight = 0;
	recordNum = 0;

	numRows = TblGetNumberOfRows(table);
	for (row = 0; row < numRows; row++)
	{
		// Get the next record in the currunt category.
		recordH = DmQueryNextInCategory(versionDB, &recordNum, dmAllCategories);

		if (recordH && (tableHeight >= dataHeight + lineHeight))
		{
			TblSetRowID(table, row, recordNum);
			TblSetItemStyle(table, row, 0, customTableItem);
			TblSetItemFont(table, row, 0, stdFont);

			TblSetRowHeight(table, row, lineHeight);

			DmRecordInfo(versionDB, recordNum, NULL, &uniqueID, NULL);
			if ((TblGetRowData(table, row) != uniqueID) ||
				( ! TblRowUsable(table, row)))
			{
				TblSetRowUsable(table, row, true);

				// Store the unique id of the record in the row.
				TblSetRowData(table, row, uniqueID);

				// Mark the row invalid so that it will draw when we call the
				// draw routine.
				TblMarkRowInvalid (table, row);
			}

			if (row+1 < numRows){
				recordNum++;
			}

			dataHeight += lineHeight;
		}
		else {
			TblSetRowHeight (table, row, lineHeight);
			TblSetRowUsable (table, row, false);
		}
	}
	UpdateScrollers();

	//VersionsLoadTable (currentForm);

	TblSetCustomDrawProcedure(table, 0, VersionsDrawRecord);
	TblSetColumnUsable (table, 0, true);
}


static MEMOEDIT_SECTION void VersionOrderFormInit(void)
{

    DmCreateDatabase(0, "PBLPVersions", 'PBLP', 'vers', false);
    versionDB = DmOpenDatabaseByTypeCreator('vers', 'PBLP', dmModeReadWrite);

    if (DmNumRecords(versionDB) == 0) {
		SearchDBInRAM();
		SearchDBInCard("/Palm/Programs/Bible+");
    	SearchDBInCard("/Palm/Programs/PPBL");
		SearchDBInCard("/Palm/Launcher");
	}
	InitTable();
    FrmDrawForm(currentForm);
}

static MEMOEDIT_SECTION void CloseForm(void)
{
    DmCloseDatabase(versionDB);
    FrmReturnToForm(lastForm);
}

static MEMOEDIT_SECTION void VersionOrderFormClose(void)
{
	CloseForm();
}

static MEMOEDIT_SECTION Boolean frmVersionOrder_cmdOK()
{
	CloseForm();
    return true;
}

static MEMOEDIT_SECTION Boolean frmVersionOrder_cmdCancel() {
	CloseForm();
    return true;
}

Boolean frmVersionOrder_HandleEvent(EventType* event )
{
    Boolean handled;

    handled = ResizeHandleEvent(event);
    if (handled)
        return handled;

    switch (event->eType) {
        case ctlSelectEvent:
            switch (event->data.ctlEnter.controlID) {
                case cmdOK:
                    handled = frmVersionOrder_cmdOK();
                    break;
                case cmdCancel:
                    handled = frmVersionOrder_cmdCancel();
                    break;
                default:
                    break;
            }
            break;
        case frmOpenEvent:
            VersionOrderFormInit();
            handled = true;
            break;
        case frmCloseEvent:
            VersionOrderFormClose();
            handled = true;
            break;
        default:
            handled = false;
    }

    return handled;
}

