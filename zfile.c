/* $Id: zfile.c,v 1.18 2005/12/12 17:40:42 yihchun Exp $ */  
/*****************************************************************************

    zfile
    Copyright (C) 2005 Alexander R Pruss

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

*****************************************************************************/ 
    
#include "zfile.h"
#include "unzip.h"

void ZFileRefMake(ZFileRef * refP, DmOpenRef dmRef, FileRef vfsRef) 
{
    if (dmRef == NULL) {
        refP->vfs = true;
        refP->ref.vfs = vfsRef;
    }
    
    else {
        refP->vfs = false;
        refP->ref.dm = dmRef;
    }
}

Err ZOpen(ZFileRef * refP, UInt16 card, LocalID id, UInt16 volRefNum,
    const Char * path, Boolean write) 
{
    if (write) {
        
            /*
             * Not yet supported 
             */ 
            return -1;
    }
    
    if (id == NULL) {
        Err err;
	UInt32 tmp;
	err = FtrGet(sysFileCVFSMgr, vfsFtrIDVersion, &tmp);
	if (err)
	    return -1;
        err = VFSFileOpen(volRefNum, path, vfsModeRead, &(refP->ref.vfs));
        if (err == errNone)
            refP->vfs = true;
        return err;
    }
    
    else {
        refP->ref.dm = DmOpenDatabase(card, id, dmModeReadOnly);
        refP->vfs = false;
        if (refP->ref.dm != NULL)
            return errNone;
        
        else
            return -1;
    }
}
void ZClose(ZFileRef * refP) 
{
    if (refP == NULL)
        return;
    if (refP->vfs) {
        VFSFileClose(refP->ref.vfs);
    }
    
    else {
        DmCloseDatabase(refP->ref.dm);
    }
}

Err ZInfo(ZFileRef * refP, Char * dbName, UInt16 * attr,
    UInt16 * numRecords, UInt32 * type, UInt32 * creator) 
{
    if (refP->vfs) {
        return VFSFileDBInfo(refP->ref.vfs, dbName, attr, NULL, NULL, NULL,
            NULL, NULL, NULL, NULL, type, creator, numRecords);
    }
    
    else {
        if (numRecords != NULL) {
            *numRecords = DmNumRecords(refP->ref.dm);
        }
        if (dbName != NULL || attr != NULL || type != NULL
            || creator != NULL) {
            Err err;
            LocalID id;
            UInt16 card;
            err =
                DmOpenDatabaseInfo(refP->ref.dm, &id, NULL, NULL, &card, NULL);
            if (err != errNone)
                return err;
            err =
                DmDatabaseInfo(card, id, dbName, attr, NULL, NULL, NULL, NULL,
                NULL, NULL, NULL, type, creator);
            if (err != errNone)
                return err;
        }
        return errNone;
    }
}


#ifdef ZFILE_SUPPORT_RECORD
    MemHandle ZGetRecord(ZFileRef * refP, Int16 num) 
{
    MemHandle h0;
    MemHandle h1;
    if (refP->vfs) {
        Err err;
        err = VFSFileDBGetRecord(refP->ref.vfs, num, &h0, NULL, NULL);
        if (err != errNone)
            return NULL;
    }
    
    else {
        h0 = DmGetRecord(refP->ref.dm, num);
    }
    if (h0 == NULL)
        return NULL;
    h1 = UnZip(MemHandleLock(h0), UNZIP_STORAGE);
    MemHandleUnlock(h0);
    if (h1 == NULL)
        return h0;
    if (refP->vfs) {
        MemHandleFree(h0);
    }
    
    else {
        DmReleaseRecord(refP->ref.dm, num, false);
    }
    return h1;
}


#endif  /*  */
    
#ifdef ZFILE_SUPPORT_RESOURCE
    MemHandle ZGetResource(ZFileRef * refP, UInt32 type, UInt16 num) 
{
    MemHandle h0;
    MemHandle h1;
    if (refP->vfs) {
        Err err;
        err = VFSFileDBGetResource(refP->ref.vfs, type, num, &h0);
        if (err != errNone)
            return NULL;
    }
    
    else {
        UInt16 index;
        
//        SysFatalAlert("zgetting");
            index = DmFindResource(refP->ref.dm, type, num, NULL);
        if (index == 0xFFFF)
            return NULL;
        
//        SysFatalAlert("found");
            h0 = DmGetResourceIndex(refP->ref.dm, index);
    }
    if (h0 == NULL)
        return NULL;
    h1 = UnZip(MemHandleLock(h0), UNZIP_STORAGE);
    MemHandleUnlock(h0);
    if (h1 == NULL)
        return h0;
    if (refP->vfs) {
        MemHandleFree(h0);
    }
    return h1;
}


#endif  /*  */
static UInt16 FindRecordByHandle(DmOpenRef ref, MemHandle h) 
{
    if (ref != NULL) {
        UInt16 i;
        UInt16 n;
        n = DmNumRecords(ref);
        for (i = 0; i < n; i++) {
            if (h == DmQueryRecord(ref, i))
                return i;
        }
    }
    return 0xFFFF;
}
static UInt16 SearchRecord(DmOpenRef searchFirst, DmOpenRef searchSecond, 
    MemHandle h, DmOpenRef * foundRef) 
{
    UInt16 index;
    index = FindRecordByHandle(searchFirst, h);
    if (index != 0xFFFF) {
        *foundRef = searchFirst;
        return index;
    }
    index = FindRecordByHandle(searchSecond, h);
    if (index != 0xFFFF) {
        *foundRef = searchSecond;
        return index;
    }
    index = DmSearchRecord(h, foundRef);
    return index;
}
void ZRelease(ZFileRef * refP, MemHandle h, Boolean resource) 
{
    if (h == NULL || refP == NULL)
        return;
    if (MemHandleDataStorage(h)) {
        UInt16 index;
        DmOpenRef ref;
        
#ifdef ZFILE_SUPPORT_RESOURCE
            if (resource) {
            UInt16 i;
            UInt16 n;
            UInt16 card;
            LocalID id;
            card = MemHandleCardNo(h);
            id = MemHandleToLocalID(h);
            if (!refP->vfs) {
                
                    /*
                     * Check whether this is just a resource in a
                     * standard RAM database. 
                     */ 
                    n = DmNumResources(refP->ref.dm);
                for (i = 0; i < n; i++) {
                    MemHandle h2;
                    h2 = DmGetResourceIndex(refP->ref.dm, i);
                    if (h2 == NULL)
                        continue;
                    if (MemHandleToLocalID(h2) == id
                        && MemHandleCardNo(h) == card) {
                        break;
                    }
                }
                if (i < n)
                    return;
            }
        }
        
#endif  /* ZFILE_SUPPORT_RESOURCE */
            if ((index =
                SearchRecord(NULL, GetUnZipTempRef(), h, &ref)) == 0xFFFF) {
            MemHandleFree(h);
        }
        
        else {
            DmReleaseRecord(ref, index, false);
            if (ref != refP->ref.dm) {
                Err err;
                LocalID id;
                UInt16 card;
                Char name[dmDBNameLength];
                err = DmOpenDatabaseInfo(ref, &id, NULL, NULL, &card, NULL);
                if (err != errNone)
                    return;
                err =
                    DmDatabaseInfo(card, id, name, NULL, NULL, NULL, NULL,
                    NULL, NULL, NULL, NULL, NULL, NULL);
                if (err == errNone && !StrCompare(name, GetUnZipTempName())) {
                    
                        /*
                         * This is an unzipped copy in a temporary database. 
                         */ 
                        DmRemoveRecord(ref, index);
                }
            }
        }
    }
    
    else {
        MemHandleFree(h);
    }
}

