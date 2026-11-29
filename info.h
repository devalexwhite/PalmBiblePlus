/*****************************************************************************

    Bible Reader for Palm
    Copyright (C) 2001  Ho Chuen Poon
    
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

#ifndef _PALMBIBLEPLUS_INFO_H_  //Josh Little, 03-28-2004: taken from Robert O'Connor's version
#define _PALMBIBLEPLUS_INFO_H_  //Josh Little, 03-28-2004: taken from Robert O'Connor's version

// Constants

#define infVerInfoRecord 0

#define infCopyProtected	0x01
#define infByteNotShifted	0x02
#define infRightAligned		0x04

#define SIMPLE_NAME_LENGTH      8

// Structure Definition

typedef struct BookInfoType {
    UInt16 bookNum;
    UInt16 bookIndex;
    UInt16 totalBookRec;
    char simpleName[SIMPLE_NAME_LENGTH];
    char complexName[32];
} BookInfoType;
typedef BookInfoType *BookInfoPtr;

typedef struct VersionInfoType {
    char versionName[16];
    char versionInfo[128];
    char sepChar;
    UInt8 versionAttrib;
    UInt16 wordIndex;
    UInt16 totalWordRec;
    UInt16 totalBooks;
    BookInfoType bookInfo[1];   // bookInfo array
} VersionInfoType;
typedef VersionInfoType *VersionInfoPtr;

typedef struct ListContainType {
    char **nameList;
    UInt16 *numList;
    UInt16 totalValue;
} ListContainType;
typedef ListContainType *ListContainPtr;

struct VerseType;
typedef struct VerseType *VersePtr;
typedef struct VerseType {
    UInt16 lines;
    char **textLines;

    UInt16 chapter;
    UInt16 verse;

    VersePtr prev;
    VersePtr next;
} VerseType;

#ifdef __PALMBIBLEPLUS__

// Public Functions

void InfOpenInfo();
void InfCloseInfo();

char InfGetSepChar(UInt16 verion);

INFO_SECTION Boolean InfGetCopyProtected(UInt16 version);
INFO_SECTION Boolean InfGetByteShifted(UInt16 version);
INFO_SECTION Boolean InfGetRightAligned(UInt16 version);

INFO_SECTION char *InfGetVersionName(UInt16 version);
INFO_SECTION char *InfGetVersionInfo(UInt16 version);

INFO_SECTION ListContainPtr InfGetVersionList();

INFO_SECTION char *InfGetSimpleBookName(UInt16 version, UInt16 book);
INFO_SECTION ListContainPtr InfGetSimpleBookList(UInt16 version);

INFO_SECTION char *InfGetComplexBookName(UInt16 version, UInt16 book);
INFO_SECTION ListContainPtr InfGetComplexBookList(UInt16 version);

INFO_SECTION UInt16 InfGetWordRecordIndex(UInt16 version);
INFO_SECTION UInt16 InfGetWordTotalRecord(UInt16 version);

INFO_SECTION UInt16 InfGetBookRecordIndex(UInt16 version, UInt16 book);
INFO_SECTION UInt16 InfGetBookTotalRecord(UInt16 version, UInt16 book);

INFO_SECTION UInt16 InfGetTotalVersion();
INFO_SECTION UInt16 InfGetTotalBook(UInt16 version);
INFO_SECTION UInt16 InfGetTotalChapter(UInt16 version, UInt16 book);
INFO_SECTION UInt16 InfGetTotalVerse(UInt16 version, UInt16 book,
    UInt16 chapter);
INFO_SECTION UInt16 InfGetBookOffset(UInt16 version, UInt16 book, Int16 delta);

INFO_SECTION char *InfGetSimpleFormattedVerse(UInt16 version, UInt16 book,
    UInt16 chapter, UInt16 verse);
INFO_SECTION char *InfGetComplexFormattedVerse(UInt16 version, UInt16 book,
    UInt16 chapter, UInt16 verse);

INFO_SECTION void CleanSimpleNameCache(void);

INFO_SECTION UInt16 FixVersionNumber(UInt16 version, UInt16 book);
#endif

#endif                          //Josh Little, 03-28-2004: taken from Robert O'Connor's version
