/* $Id: recordReader.c,v 1.14 2007/01/26 16:21:29 arpruss Exp $ */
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
#include "profiler/palmprof.h"

//static FullReaderPtr frdRecordReader;

void FrdOpenReader(FullReaderPtr recordReader, UInt16 version, UInt16 minRecord,
    UInt16 maxRecord)
{
    UInt16 totalRecord;
    UInt32 record0size;
    void *record0;

    recordReader->maxRecord = maxRecord;
    recordReader->minRecord = minRecord;

    totalRecord = recordReader->maxRecord - recordReader->minRecord + 1;

    recordReader->version = version;

    record0 = DmxLockVersionRecord(version, minRecord);

    record0size = MemPtrSize(record0);

    if (record0size < 4096)
        recordReader->recordSize = 4096;
    else
        recordReader->recordSize = record0size;

    DmxUnlockVersionRecord(version, minRecord);
}

void FrdCloseReader(FullReaderPtr recordReader)
{
}

void FrdReadBegin(FullReaderPtr recordReader, UInt32 start)
{
    PROFILER_START( 17 );
    recordReader->recordIndex = start / recordReader->recordSize;
    recordReader->charIndex = start % recordReader->recordSize;
    recordReader->recordPtr = DmxLockVersionRecord(recordReader->version,
        recordReader->minRecord + recordReader->recordIndex);
    PROFILER_STOP( 17 );
}

void FrdReadSeek(FullReaderPtr recordReader, UInt32 start)
{
    UInt16 newRecordIndex;
    
    newRecordIndex = start / recordReader->recordSize;
    
    if ( newRecordIndex != start ) {
        FrdReadEnd( recordReader );
        FrdReadBegin( recordReader, start );
    }
    else {
        recordReader->charIndex = start % recordReader->recordSize;
    }
}

void FrdReadEnd(FullReaderPtr recordReader)
{
    PROFILER_START( 18 );
    DmxUnlockVersionRecord(recordReader->version,
        recordReader->minRecord + recordReader->recordIndex);
    PROFILER_STOP( 18 );
}


/* arpruss: 07/21/2005: The following code is now a separate
   function as it is executed relatively rarely. */
void FrdNextRecord(FullReaderPtr recordReader)
{
    DmxUnlockVersionRecord(recordReader->version,
        recordReader->minRecord + recordReader->recordIndex);
    recordReader->recordIndex++;
    recordReader->charIndex = 0;
    recordReader->recordPtr = DmxLockVersionRecord(recordReader->version,
        recordReader->minRecord + recordReader->recordIndex);
}


UInt8 FrdReadChar(FullReaderPtr recordReader)
{
    //UInt16 recordIndex, charIndex;
    UInt8 resultChar;

    // code copied to InnerLoopCallback()
    if (recordReader->charIndex >= recordReader->recordSize) {
        FrdNextRecord(recordReader);
    }

    resultChar = recordReader->recordPtr[recordReader->charIndex];
    recordReader->charIndex++;

    return resultChar;
}


/* A handy routine */
UInt16 FrdReadUInt16(FullReaderPtr recordReader)
{
    UInt8 firstByte;

    if (recordReader->charIndex + 2 <= recordReader->recordSize) {
        /*
         * This is the typical case, so we optimize by making it separate. 
         */
        UInt16 value;

        value =
            (UInt8) (recordReader->recordPtr[recordReader->charIndex]) * 256 +
            (UInt8) (recordReader->recordPtr[recordReader->charIndex + 1]);

        recordReader->charIndex += 2;

        return value;
    }

    if (recordReader->charIndex >= recordReader->recordSize) {
        FrdNextRecord(recordReader);
    }

    firstByte = (UInt8) (recordReader->recordPtr[recordReader->charIndex++]);

    if (recordReader->charIndex >= recordReader->recordSize) {
        FrdNextRecord(recordReader);
    }

    return (UInt8) (recordReader->recordPtr[recordReader->charIndex++]) +
        256 * firstByte;
}


// Read a bunch of characters and then null-terminate the string
void FrdReadChars(FullReaderPtr recordReader, Char * s, UInt16 count)
{
    if (recordReader->charIndex + count < recordReader->recordSize) {
        /*
         * arpruss: 07/21/2005: This is the typical case, so we optimize it.
         */
        MemMove(s, recordReader->recordPtr + recordReader->charIndex, count);
        recordReader->charIndex += count;
        s[count] = 0;
        return;
    }

    /*
     * This could be optimized, but it doesn't matter as this code
     * is executed relatively early.
     */
    while (count--) {
        // code copied to InnerLoopCallback()
        if (recordReader->charIndex >= recordReader->recordSize) {
            FrdNextRecord(recordReader);
        }

        *s++ = recordReader->recordPtr[recordReader->charIndex++];
    }
    *s = 0;
}


// Read a bunch of characters and then null-terminate the string
void FrdReadBytesToStorage(FullReaderPtr recordReader, UInt8* out, UInt32 offset, 
         UInt16 count)
{
    while ( 0 < count ) {
        UInt16 toRead;

        if ( recordReader->charIndex >= recordReader->recordSize )
            FrdNextRecord( recordReader );

        toRead = recordReader->recordSize - recordReader->charIndex;

        if ( count < toRead )
            toRead = count;

        DmWrite( out, offset,
            recordReader->recordPtr + recordReader->charIndex,
            toRead );

        recordReader->charIndex += toRead;
        count -= toRead;
        offset += toRead;
    }
}
