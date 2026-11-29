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

#ifndef _PALMBIBLEPLUS_BOOKMARK_H_      //Josh Little, 03-28-2004: taken from Robert O'Connor's version
#define _PALMBIBLEPLUS_BOOKMARK_H_      //Josh Little, 03-28-2004: taken from Robert O'Connor's version

typedef struct BookmarkType {
    UInt16 book;
    UInt16 chapter;
    UInt16 verse;
    char comment[0];
} BookmarkType;
typedef BookmarkType *BookmarkPtr;

void BmkOpenBookmark() SECT1;
void BmkCloseBookmark() SECT1;
ListContainPtr BmkGetBookmarkList() SECT1;

// Returns: the index of the most recently added record
UInt16 BmkAddBookmark(UInt16 book, UInt16 chapter, UInt16 verse) SECT1;
void BmkDelBookmark(UInt16 bookmark) SECT1;
BookmarkType BmkGetBookmark(UInt16 bookmark) SECT1;
void BmkInitHighlighting(ViewerPtr vwrViewer, VersePtr vrs) SECT1;
Boolean BmkHighlightVerse(ViewerPtr vwrViewer, VersePtr vrs,
    IndexedColorType * color) SECT1;

Boolean mnuCopyAnnote_OnSelect(UInt16 menuID);
Boolean mnuPasteAnnote_OnSelect(UInt16 menuID);
void BmkExportBookmarks();
void BmkEditAnnotation(UInt16 bookmark);
Boolean BmkHandlePaste(UInt16 bookmark);
Boolean BmkHandleCopy(UInt16 bookmark);
Boolean BmkHandleKey(UInt16 bookmark, EventPtr evt);
void BmkGetAnnotation(char *txt);
void BmkSetAnnotation(const char *txt);
Int16 BmkSeek(UInt16 book, UInt16 chapter, UInt16 verse) SECT1;

#endif

