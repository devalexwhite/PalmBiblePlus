/* $Id: database.c,v 1.50 2007/02/13 18:43:14 rramirez Exp $ */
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
#include <VFSMgr.h>
#include "DIA.h"
#include "PalmBible.h"
#include "Palmbible_Res.h"
#include "unzip.h"
#include "zfile.h"

#ifndef memHeapFlagReadOnly
#define memHeapFlagReadOnly 0x0001u
#endif

#define KEEP_FREE                  ( 128000lu )
/* The following limit applies only when free storage is < KEEP_FREE */
#define MAX_CACHED_VERSION_RECORDS 12

#define MAX_LOCKS 15

#define USE_TIME_MASK 0xFFFFFFFul

typedef struct {
    MemHandle handle;
    UInt32 useTime:28;
    UInt32 lockCount:3;
    UInt32 cached:1;
} RecordDataType;

static UInt32 creator = 'PPBL'; // format-compatible

static LockRecordPtr recordStack;

static UInt16 totalVersions;

static Int32 numCachedVersionRecords;

// yihchun: not all versions are direct anymore.
Int16 *versionLang;
UInt16 *versionChecksums;

// arpruss: 04/01/04: change static arrays to dynamically allocated arrays to reduce
// amount of memory used for static data.
#define CREATE_DMX_ARRAY( array ) ( ( array ) = SafeMemPtrNew( sizeof( * ( array ) ) * limits.dmxVersionLimit ) )
#define DESTROY_DMX_ARRAY( array ) ( SafeMemPtrFree( ( array ) ), ( array ) = NULL )
static UInt32 *versionVFSr;
static FileRef *versionFile;    // 0 if on card

static LocalID *versionID;
static DmOpenRef *versionDB;
/* Stores card number for databases in RAM and volref for databases in VFS */
static UInt16 *versionCard;
/* Only for versions in VFS */
static Char** versionPath;
static RecordDataType **versionRecords;
static RecordDataType *versionRecord0;
Char xrefVFSPath[256] = "";
UInt16 xrefVolRefNum;

static UInt32 currentUseTime = 0;


static Boolean dmxOpen = false;
static Boolean verOpen = false;
#if 0
// arpruss: Handle notifications in main.c: 10/14/05.
static Boolean notificationOn;
#endif


DMX_SECTION static UInt16 NumVersionRecords(UInt16 version)
{
    UInt16 i;

    i = version - 1;

    return versionVFSr[i] ? versionVFSr[i] : DmNumRecords(versionDB[i]);
}


DMX_SECTION static UInt16 NumRecordsInMemory(UInt16 i)
{
    if (versionRecords[i] == NULL)
        return 0;

    if (versionRecords[i] == versionRecord0 + i)
        return 1;

    return NumVersionRecords(i + 1);
}


DMX_SECTION Boolean HaveRecordsAllocated(UInt16 i)
{
    return versionRecords[i] != NULL && versionRecords[i] != versionRecord0 + i;
}



DMX_SECTION static UInt32 GetFreeStorageSpace(void)
{
    UInt16 numHeaps;
    UInt16 i;

    numHeaps = MemNumHeaps(0);

    for (i = 0; i < numHeaps; i++) {
        UInt16 id;

        id = MemHeapID(0, i);

#if 0
        if (MemHeapDynamic(id)) {
            UInt32 freeBytes;
            UInt32 maxBytes;

            freeBytes = 0;

            MemHeapFreeBytes(id, &freeBytes, &maxBytes);

            {
                Char s[55];

                StrPrintF(s, "%ld %ld %ld ", freeBytes, currentUseTime,
                    numCachedVersionRecords);
                WinPushDrawState();
                WinResetClip();
                WinDrawChars(s, StrLen(s), 0, 0);
                WinPopDrawState();
            }
        }
#endif

        if (!MemHeapDynamic(id) && !(memHeapFlagReadOnly & MemHeapFlags(id))) {
            UInt32 freeBytes;
            UInt32 maxBytes;

            freeBytes = 0;

            MemHeapFreeBytes(id, &freeBytes, &maxBytes);


            return freeBytes;
        }
    }

    return 0;
}


DMX_SECTION static void initCreatorID()
{
    return;
}

DMX_SECTION static void cardInitVersionDB(const char *path)
{
    UInt16 totalRecord;
    UInt32 fType, fCreator;
    UInt32 volIterator = vfsIteratorStart;
    UInt32 dirIterator;
    UInt16 volRefNum;
    Char fileName[256];
    Char fullName[256];
    Err err;

    if (FtrGet(sysFileCVFSMgr, vfsFtrIDVersion, &dirIterator))
        return;

    while (volIterator != vfsIteratorStop) {
        FileInfoType info;
        FileRef dirRef;

        err = VFSVolumeEnumerate(&volRefNum, &volIterator);
        if (err != errNone)
            goto fail;

        // open the directory first, to get the directory reference
        // volRefNum must have already been defined
        err = VFSFileOpen(volRefNum, path, vfsModeRead, &dirRef);

        if (err != errNone)
            continue;

        info.nameP = fileName;  // point to local buffer
        info.nameBufLen = 256;
        dirIterator = vfsIteratorStart;

        while (dirIterator != vfsIteratorStop) {
            // Get the next file
            err = VFSDirEntryEnumerate(dirRef, &dirIterator, &info);
            if (err != errNone || totalVersions >= limits.dmxVersionLimit)
                continue;

            versionLang[totalVersions] = RenLangStandard;
            if (fileName[0] == 'q' || fileName[0] == 'Q')
                versionLang[totalVersions] = RenLangHebrew;
            if (fileName[0] == 'z' || fileName[0] == 'Z')
                versionLang[totalVersions] = RenLangGreek;
            if (fileName[0] == 'x' || fileName[0] == 'X')
                versionLang[totalVersions] = RenLangGkInter;
            if (fileName[0] == '1')
                versionLang[totalVersions] = RenLangCustom1;

            StrPrintF(fullName, "%s/%s", path, fileName);
            if (VFSFileOpen(volRefNum, fullName, vfsModeRead,
                    versionFile + totalVersions))
                continue;

            if (errNone == VFSFileDBInfo(versionFile[totalVersions], NULL, NULL, NULL,
                    NULL, NULL, NULL, NULL, NULL, NULL,
                    &fType, &fCreator, &totalRecord)) {
                if (fType != dmxVersionType || fCreator != creator ||
                    !totalRecord) {
                    if(!xrefVFSPath[0] && fCreator == 'PBLP' && fType == 'xref') {
                        StrCopy(xrefVFSPath, fullName);
                        xrefVolRefNum = volRefNum;
                    }
                    VFSFileClose(versionFile[totalVersions]);
                    continue;
                }
            }
            else {
                VFSFileClose(versionFile[totalVersions]);
                continue;
            }

            versionVFSr[totalVersions] = totalRecord;
            versionCard[totalVersions] = volRefNum;
            versionPath[totalVersions] = SafeMemPtrNew( 1 + StrLen( fullName ) );
            StrCopy( versionPath[totalVersions], fullName );

            MemSet(versionRecord0 + totalVersions, sizeof(RecordDataType), 0);
            versionRecords[totalVersions] = versionRecord0 + totalVersions;
            //debugmsg("Got one from VFS");
            totalVersions++;
        }

        VFSFileClose(dirRef);
    }

  fail:
    return;
}

DMX_SECTION static void initVersionDB()
{
    DmSearchStateType state;
    UInt16 cardNo, totalRecord;
#if 0
    UInt32 notever;
#endif
    LocalID dbID = 0;
    Err err;
    char name[33];

    verOpen = true;

    err =
        DmGetNextDatabaseByTypeCreator(true, &state, dmxVersionType, creator,
        false, &cardNo, &dbID);
    for (totalVersions = 0;
        totalVersions < limits.dmxVersionLimit && !err && dbID;
        totalVersions++) {
        versionVFSr[totalVersions] = 0;
        versionID[totalVersions] = dbID;

        versionLang[totalVersions] = RenLangStandard;
        DmDatabaseInfo(0, dbID, name, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
            NULL, NULL, NULL);
        if (name[0] == 'q' || name[0] == 'Q')
            versionLang[totalVersions] = RenLangHebrew;
        if (name[0] == 'z' || name[0] == 'Z')
            versionLang[totalVersions] = RenLangGreek;
        if (name[0] == 'x' || name[0] == 'X')
            versionLang[totalVersions] = RenLangGkInter;
        if (name[0] == '1')
            versionLang[totalVersions] = RenLangCustom1;

        versionDB[totalVersions] = DmOpenDatabase(cardNo, dbID, dmModeReadOnly);
        versionCard[totalVersions] = cardNo;

        totalRecord = DmNumRecords(versionDB[totalVersions]);
        versionRecords[totalVersions] = versionRecord0 + totalVersions;
        MemSet(versionRecord0 + totalVersions, sizeof(RecordDataType), 0);

        err =
            DmGetNextDatabaseByTypeCreator(false, &state, dmxVersionType,
            creator, false, &cardNo, &dbID);
    }

#if 0
    notificationOn = 0;
#endif

    cardInitVersionDB("/Palm/Programs/Bible+");
    cardInitVersionDB("/Palm/Programs/PPBL");

    if (!totalVersions || !versionVFSr[totalVersions - 1] ||
        Limits()->searchLauncher) {
        cardInitVersionDB("/Palm/Launcher");
    }

#if 0
    if (totalVersions && versionVFSr[totalVersions - 1]
        && !FtrGet(sysFtrCreator, sysFtrNumNotifyMgrVersion, &notever)
        && notever) {
        UInt16 cn;
        LocalID db;

        //debugmsg("Notification Requested");

        SysCurAppDatabase(&cn, &db);
        SysNotifyRegister(cn, db, sysNotifyVolumeUnmountedEvent, NULL,
            sysNotifyNormalPriority, &notificationOn);
        notificationOn = 1;
    }
#endif
}


DMX_SECTION static void DmxForceUnlockVersionRecord(UInt16 version,
    UInt16 record)
{
    UInt16 v;
    RecordDataType *r;

    v = version - 1;

    if (versionRecords[v] == NULL)
        return;

    r = &(versionRecords[v][record]);

    if (r->handle == NULL)
        return;

    if (r->lockCount) {
        MemHandleUnlock(r->handle);
        r->lockCount = 0;
    }

    if (!versionVFSr[v] && r->handle == DmQueryRecord(versionDB[v], record)) {
        DmReleaseRecord(versionDB[v], record, false);
    } else {
        ZFileRef z;

        ZFileRefMake(&z, versionVFSr[v] ? NULL : versionDB[v],
            versionVFSr[v] ? versionFile[v] : NULL);

        ZReleaseRecord(&z, r->handle);
    }

    if (r->cached)
        numCachedVersionRecords--;

    r->handle = NULL;
    r->cached = false;
}


DMX_SECTION static void unlockVersionRecords(UInt16 i)
{
    UInt16 totalRecord, j;

    if (versionRecords[i] == NULL)
        return;

    totalRecord = NumRecordsInMemory(i);

    for (j = 0; j < totalRecord; j++) {
        DmxForceUnlockVersionRecord(i + 1, j);
    }
}

/* Purge unneeded stuff from heap. */
DMX_SECTION void DmxPurgeHeap(void)
{
    UInt16 i;

    for (i = 0; i < totalVersions; i++) {
        if (HaveRecordsAllocated(i)) {
            UInt16 n;
            UInt16 j;

            n = NumRecordsInMemory(i);

            for (j = 1; j < n; j++)
                if (versionRecords[i][j].handle != NULL)
                    break;

            if (j == n) {
                versionRecord0[i] = versionRecords[i][0];
                MemPtrFree(versionRecords[i]);
                versionRecords[i] = versionRecord0 + i;
            }

        }
    }
}

DMX_SECTION static void closeVersionDB()
{
    UInt16 i;

    if (!verOpen)
        return;

    //debugmsg("Closing databases...");
    //SysTaskDelay(SysTicksPerSecond()*3);

    for (i = 0; i < totalVersions; i++) {
        unlockVersionRecords(i);

        if (HaveRecordsAllocated(i)) {
            MemPtrFree(versionRecords[i]);
        }
        versionRecords[i] = NULL;

        if (!versionVFSr[i])
            DmCloseDatabase(versionDB[i]);
        else
            VFSFileClose(versionFile[i]);
    }

#if 0
    if (notificationOn) {
        UInt16 cn;
        LocalID db;

        SysCurAppDatabase(&cn, &db);
        SysNotifyUnregister(cn, db, sysNotifyVolumeUnmountedEvent, NULL);
    }
#endif

    verOpen = false;
}

void DmxOpenDatabase()
{
    recordStack = NULL;

    CREATE_DMX_ARRAY(versionVFSr);
    CREATE_DMX_ARRAY(versionFile);
    CREATE_DMX_ARRAY(versionID);
    CREATE_DMX_ARRAY(versionDB);
    CREATE_DMX_ARRAY(versionCard);
    CREATE_DMX_ARRAY(versionRecords);
    CREATE_DMX_ARRAY(versionLang);
    CREATE_DMX_ARRAY(versionChecksums);
    CREATE_DMX_ARRAY(versionRecord0);
    CREATE_DMX_ARRAY(versionPath);

    numCachedVersionRecords = 0;

    initCreatorID();
    initVersionDB();

    dmxOpen = true;
}

void DmxCloseDatabase()
{
    if (dmxOpen) {
        UInt16 i;

        for ( i = 0 ; i < totalVersions ; i++ ) {
             if (versionVFSr[i])
                 SafeMemPtrFree(versionPath[i]);
        }

        closeVersionDB();
        DESTROY_DMX_ARRAY(versionVFSr);
        DESTROY_DMX_ARRAY(versionFile);
        DESTROY_DMX_ARRAY(versionID);
        DESTROY_DMX_ARRAY(versionDB);
        DESTROY_DMX_ARRAY(versionCard);
        DESTROY_DMX_ARRAY(versionRecords);
        DESTROY_DMX_ARRAY(versionLang);
        DESTROY_DMX_ARRAY(versionChecksums);
        DESTROY_DMX_ARRAY(versionRecord0);
        DESTROY_DMX_ARRAY(versionPath);
        dmxOpen = false;
    }

    numCachedVersionRecords = 0;
}

DmOpenRef DmxOpenConfig(char *name)
{
    DmOpenRef dbRef;
    LocalID dbID;
    UInt16 attrib;

    DmCreateDatabase(0, name, 'PBLP', dmxConfigType, false);
    dbID = DmFindDatabase(0, name);

    DmDatabaseInfo(0, dbID, NULL, &attrib, NULL, NULL, NULL, NULL, NULL, NULL,
        NULL, NULL, NULL);
    attrib |= dmHdrAttrBackup;
    DmSetDatabaseInfo(0, dbID, NULL, &attrib, NULL, NULL, NULL, NULL, NULL,
        NULL, NULL, NULL, NULL);

    dbRef = DmOpenDatabase(0, dbID, dmModeReadWrite);

    return dbRef;
}

void DmxDeleteVersion(UInt16 version)
{
    closeVersionDB();
    version--;
    if (!versionVFSr[version]) {
        DmDeleteDatabase(versionCard[version], versionID[version]);
    }
    else {
        Err err;
        err = VFSFileDelete(versionCard[version], versionPath[version]);
    }
}

void DmxUncacheVersion(UInt16 version)
{
    //unlockVersionRecords(version - 1);
}


DMX_SECTION static void UnlockOldest(void)
{
    UInt16 i;
    UInt32 oldestUseTime;
    Int16 oldest_i = -1;
    UInt16 oldest_j = 0;
    RecordDataType *r;

    oldestUseTime = currentUseTime;

    for (i = 0; i < totalVersions; i++) {
        UInt16 j;
        UInt16 n;

        r = versionRecords[i];

        if (r == NULL)
            continue;

        n = NumRecordsInMemory(i);

        for (j = 0; j < n; j++) {
            if (NULL != r[j].handle && r[j].cached && 0 == r[j].lockCount) {
                if (((currentUseTime - oldestUseTime) & USE_TIME_MASK) <=
                    ((currentUseTime - r[j].useTime) & USE_TIME_MASK)) {
                    oldestUseTime = r[j].useTime;
                    oldest_i = i;
                    oldest_j = j;
                }
            }
        }
    }
    if (oldest_i != -1) {
        DmxForceUnlockVersionRecord(oldest_i + 1, oldest_j);
    }
}


void *DmxLockVersionRecord(UInt16 version, UInt16 record)
{
    RecordDataType *r;

//SysFatalAlert("lock");
//GetFreeStorageSpace();

    r = versionRecords[version - 1];

    if (r == NULL || (0 < record && r == versionRecord0 + version - 1)) {
        UInt16 n;
        RecordDataType *oldR;

        oldR = r;

        n = NumVersionRecords(version);

        if (n == 0) {
            debugmsg("Empty version!");
            restart = true;
            return NULL;
        }

        r = MemPtrNew(sizeof(RecordDataType) * n);

        if (r == NULL)
            lowMem("versionRecords");

        MemSet(r, sizeof(RecordDataType) * n, 0);

        versionRecords[version - 1] = r;

        if (oldR != NULL)
            *r = *oldR;
    }

    r += record;

    if (totalVersions <= version - 1) {
        char str[80];

        StrPrintF(str, "Illegal version %d (%d)", version, totalVersions);
        debugmsg(str);
        restart = true;
        return NULL;
    }

    if (r->handle == NULL) {
        MemHandle h;
        void *in;
        MemHandle h2;

//{ Char s[55]; StrPrintF( s, " <%d> ", record ); SysFatalAlert( s ); }

        if (!versionVFSr[version - 1]) {
            h = DmGetRecord(versionDB[version - 1], record);
        } else {
            if (VFSFileDBGetRecord(versionFile[version - 1], record, &h, NULL,
                    NULL)) {
                if (!h)
                    lowMem("getting VFS record");
            }
        }

        in = MemHandleLock(h);
        h2 = UnZip(in, UNZIP_STORAGE);
        if (h2 == NULL) {
            r->cached = !!versionVFSr[version - 1];
        } else {
            MemHandleUnlock(h);
            if (!versionVFSr[version - 1]) {
                DmReleaseRecord(versionDB[version - 1], record, false);
            } else {
                MemHandleFree(h);
            }
            h = h2;
            MemHandleLock(h);
            r->cached = true;
        }

        r->handle = h;
        r->lockCount = 1;

        if (h != NULL && r->cached) {
            numCachedVersionRecords++;

            while (MAX_CACHED_VERSION_RECORDS <= numCachedVersionRecords &&
                GetFreeStorageSpace() < KEEP_FREE) {
                UnlockOldest();
            }
        }
    } else {
        if (0 == r->lockCount) {
            MemHandleLock(r->handle);
        }
        r->lockCount++;
        if (MAX_LOCKS <= r->lockCount) {
            lowMem("Overlocked version record");
        }

    }

    if (NULL != r->handle) {
/*
            LocalID   id;
            UInt16    card;

            card = MemHandleCardNo( r->handle );
            id   = MemHandleToLocalID( r->handle );

            return MemLocalIDToPtr( id, card );
*/
        void *p;
        p = MemHandleLock(r->handle);
        MemHandleUnlock(r->handle);
        return p;
    } else
        return NULL;
}

void DmxUnlockVersionRecord(UInt16 version, UInt16 record)
{
    RecordDataType *r;

    if ( ! verOpen )
        return;

    r = versionRecords[version - 1];

    if (r == NULL)
        lowMem("Unlocking non-loaded version");

    r += record;

    if (r->lockCount == 0)
        lowMem("Underlocked version record");
    r->lockCount--;
    if (r->lockCount == 0 && r->handle != NULL) {
        MemHandleUnlock(r->handle);
        if (r->cached) {
            r->useTime = currentUseTime;
            currentUseTime = USE_TIME_MASK & (currentUseTime + 1);
        }
    }

}

void DmxAddRecord(DmOpenRef dbRef, UInt16 recIndex, void *rec, UInt16 size)
{
    MemHandle dbHandle;

    //UInt16 dbIndex;
    void *dbPtr;

    dbHandle = DmNewRecord(dbRef, &recIndex, size);
    dbPtr = MemHandleLock(dbHandle);

    DmWrite(dbPtr, 0, rec, size);

    MemHandleUnlock(dbHandle);
    DmReleaseRecord(dbRef, recIndex, true);
}

void *DmxLockRecord(DmOpenRef dbRef, UInt16 recIndex)
{
    LockRecordPtr lockRecord;

    lockRecord = MemPtrNew(sizeof(LockRecordType));
    if (!lockRecord)
        lowMem("dmxLock stack");

    lockRecord->dmxLockRef = dbRef;
    lockRecord->dmxLockIndex = recIndex;
    lockRecord->dmxLockHandle = DmGetRecord(dbRef, recIndex);

    lockRecord->prev = recordStack;

    recordStack = lockRecord;

    return MemHandleLock(lockRecord->dmxLockHandle);
}

void DmxUnlockRecord()
{
    LockRecordPtr lockRecord;

    MemHandleUnlock(recordStack->dmxLockHandle);
    DmReleaseRecord(recordStack->dmxLockRef, recordStack->dmxLockIndex, false);

    lockRecord = recordStack->prev;
    MemPtrFree(recordStack);
    recordStack = lockRecord;
}

UInt16 DmxGetTotalVersions()
{
    return totalVersions;
}
