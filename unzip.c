/* $Id: unzip.c,v 1.17 2005/09/03 14:30:21 arpruss Exp $ */
/*****************************************************************************

    unzip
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

#include <PalmOS.h>
#include "PalmBible.h"
#include "Palmbible_Res.h"
#include "unzip.h"
#include "syszlib.h"

#define ZIP_MAX_SIZE    65000
#define ZIP_BUFFER_SIZE  1024

#define ZIP_MAGIC1 0x6EA8C263
#define ZIP_MAGIC2 0x217BAB04

typedef struct {
    UInt32 magic1;
    UInt32 magic2;
    UInt32 uncompressedSize;
    UInt32 compressedSize;
} ZippedHeader;

static Boolean init = false;
static DmOpenRef tempRef = NULL;

static const Char unZipTempName[] = "ZLIB-temp-data-$$$";


const Char *GetUnZipTempName()
{
    return unZipTempName;
}


UNZIP_SECTION static void ClearTemp(void)
{
    LocalID id;

    id = DmFindDatabase(0, unZipTempName);

    if (id != NULL)
        DmDeleteDatabase(0, id);
}




void CleanupZip(void)
{
    if (init) {
        ZLTeardown;
        init = false;
        if (tempRef != NULL) {
            DmCloseDatabase(tempRef);
            tempRef = NULL;
            ClearTemp();
        }
    }
}



void SetupZip(void)
{
    if (!init) {
        if (errNone == ZLSetup) {
            init = true;
        } else {
            FatalError(altNoZLib);
        }
    }
}



UNZIP_SECTION static void CreateTemp(void)
{
    LocalID id;
    UInt16 attr;

    if (tempRef != NULL)
        return;

    ClearTemp();

    if (errNone != DmCreateDatabase(0, unZipTempName, appCreator, 'temp', false)
        || NULL == (id = DmFindDatabase(0, unZipTempName))) {
        FatalError(altNoMemZLib);
        return;
    }

    attr = dmHdrAttrRecyclable;

    if (errNone != DmSetDatabaseInfo(0, id, NULL, &attr, NULL, NULL,
            NULL, NULL, NULL, NULL, NULL, NULL, NULL) ||
        NULL == (tempRef = DmOpenDBNoOverlay(0, id, dmModeReadWrite))
        ) {
        DmDeleteDatabase(0, id);
        FatalError(altNoMemZLib);
    }
}


/* currently, useStorage is ignored, but eventually it should
   be used to save heap space */
MemHandle UnZip(void *data, Boolean useStorage)
{
    UInt32 inSize;
    UInt32 outSize;
    MemHandle outHandle;
    z_stream zs;
    Int16 err;
    void *outP;

    inSize = MemPtrSize(data);

    if (inSize < sizeof(ZippedHeader) ||
        ((ZippedHeader *) data)->magic1 != ZIP_MAGIC1 ||
        ((ZippedHeader *) data)->magic2 != ZIP_MAGIC2)
        return NULL;

    outSize = ((ZippedHeader *) data)->uncompressedSize;

    if (ZIP_MAX_SIZE < outSize)
        return NULL;

    SetupZip();

    MemSet(&zs, sizeof(zs), 0);

    zs.next_in = (UInt8 *) data + sizeof(ZippedHeader);
    zs.avail_in = inSize - sizeof(ZippedHeader);

    err = inflateInit(&zs);
    if (errNone != err) {
        FatalError(altErrZLib);
    }

    outHandle = MemHandleNew(outSize);

    if (outHandle == NULL) {
        inflateEnd(&zs);
        FatalError(altNoMemZLib);
    }

    outP = MemHandleLock(outHandle);

    zs.next_out = outP;
    zs.avail_out = outSize;

    err = inflate(&zs, Z_FINISH);
    if (err != Z_STREAM_END) {
        FatalError(altErrZLib);
    }

    inflateEnd(&zs);

    if (useStorage) {
        MemHandle storageH;
        UInt16 index;
        void *p;

        CreateTemp();

        index = 0xFFFF;

        storageH = DmNewRecord(tempRef, &index, outSize);

        if (storageH == NULL)
            FatalError(altNoMemZLib);

        p = MemHandleLock(storageH);

        DmWrite(p, 0, outP, outSize);

        MemHandleUnlock(storageH);
//        DmReleaseRecord( tempRef, index, false );

        MemHandleUnlock(outHandle);
        MemHandleFree(outHandle);

        return storageH;
    }

    MemHandleUnlock(outHandle);

    return outHandle;
}


DmOpenRef GetUnZipTempRef(void)
{
    return tempRef;
}
