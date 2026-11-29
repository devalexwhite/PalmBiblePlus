/* $Id: zfile.h,v 1.6 2005/08/16 12:35:40 arpruss Exp $ */  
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
    
#ifndef _ZFILE_H
    
#include <PalmOS.h>
#include <VFSMgr.h>
    
#define ZFILE_SUPPORT_RECORD
// #define ZFILE_SUPPORT_RESOURCE
    
#include "sects.h"
    
#ifndef ZFILE_SECT
# define ZFILE_SECT
#endif  /*  */
    
#define READ_ONLY   false
    typedef union {
    FileRef vfs;
    DmOpenRef dm;
} GenericFileRef;
typedef struct {
    GenericFileRef ref;
    Boolean vfs;
} ZFileRef;
Err ZOpen(ZFileRef * refP, UInt16 card, LocalID id, UInt16 volRefNum,
    const Char * path, Boolean write)  ZFILE_SECT;
ZFILE_SECT void ZFileRefMake(ZFileRef * refP, DmOpenRef ref, FileRef fRef);
void ZClose(ZFileRef * refP) ZFILE_SECT;

ZFILE_SECT Err ZInfo(ZFileRef * refP, Char * dbName, UInt16 * attr,
    UInt16 * numRecords, UInt32 * type, UInt32 * creator);

#ifdef ZFILE_SUPPORT_RESOURCE
    ZFILE_SECT MemHandle ZGetResource(ZFileRef * refP, UInt32 type, UInt16 num);

#endif  /*  */
    
#ifdef ZFILE_SUPPORT_RECORD
    ZFILE_SECT MemHandle ZGetRecord(ZFileRef * refP, Int16 num);

#endif  /*  */
ZFILE_SECT void ZRelease(ZFileRef * refP, MemHandle h, Boolean resource);


#define ZReleaseResource( r, h ) ZRelease( ( r ), ( h ), true )
#define ZReleaseRecord( r, h ) ZRelease( ( r ), ( h ), false )
    
#endif  /*  */
    
