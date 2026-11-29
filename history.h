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

#ifndef _PALMBIBLEPLUS_HISTORY_H_       //Josh Little, 03-28-2004: taken from Robert O'Connor's version
#define _PALMBIBLEPLUS_HISTORY_H_       //Josh Little, 03-28-2004: taken from Robert O'Connor's version

#define	backHistory 24          // no of back history

typedef struct HistoryEntryType {
    UInt16 version;
    UInt16 book;
    UInt16 chapter;
    UInt16 verse;
    UInt16 offset;
    UInt16 version2;
    Boolean dualView;
} HistoryEntryType;
typedef HistoryEntryType *HistoryEntryPtr;

typedef struct HistoryType {
    UInt16 totalBack;
    UInt16 totalForward;
    UInt16 currentHistory;
} HistoryType;

// Public Functions

void HtyOpenHistory() SECT1;
void HtyCloseHistory() SECT1;
void HtyPushHistory() SECT1;
Boolean HtyForwardHistory(void) SECT1;
Boolean HtyBackHistory(void) SECT1;

#endif                          // Public Functions Josh Little, 03-28-2004: taken from Robert O 'Connor' s version
