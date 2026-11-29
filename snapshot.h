/*****************************************************************************

    Bible+
    Copyright (C) 2003 Yih-Chun Hu
    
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

#ifndef _PALMBIBLEPLUS_SNAPSHOT_H_      //Josh Little, 03-28-2004: taken from Robert O'Connor's version
#define _PALMBIBLEPLUS_SNAPSHOT_H_      //Josh Little, 03-28-2004: taken from Robert O'Connor's version

#define maxNameLength          64

typedef struct Snapshot_t {
    UInt16 type;
    char name[maxNameLength];
    char extra[0];
} SnapshotType;

typedef struct NavSnapshot_t {
    UInt16 type;
    char name[maxNameLength];

    UInt16 version;
    UInt16 book;
    UInt16 chapter;
    UInt16 verse;
    UInt16 offset;
    UInt16 version2;
    Boolean dualView;
} NavSnapshotType;

typedef struct SearchSnapshot_t {
    UInt16 type;
    char name[maxNameLength];

    BookmarkType searchFrom;
    BookmarkType searchTo;

    UInt16 searchMode;

    char searchFor[maxSearchLen];
} SearchSnapshotType;

void SnpOpenSnapshots();
void SnpCloseSnapshots();

#endif                          //Josh Little, 03-28-2004: taken from Robert O'Connor's version
