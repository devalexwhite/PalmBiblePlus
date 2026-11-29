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

#ifndef _PALMBIBLEPLUS_UTIL_H_
#define _PALMBIBLEPLUS_UTIL_H_

#include "sects.h"

// Public Functions

UInt32 GetFeatureFreeSpace( void ) SECT3;

void SafeMemPtrFree(void *p) SECT3;

void *SafeMemPtrNew(UInt32 size) SECT3;

/* Return a pointer to an object in a form */
extern void *GetObjectPtr(const Int16 objectID) SECT3;

extern Boolean HaveWhiteBackground(void) SECT3;

extern IndexedColorType SafeWinSetForeColor(IndexedColorType c) SECT3;

extern IndexedColorType SafeColor(IndexedColorType c) SECT3;
extern void SetForeColorRGB(UInt8 r, UInt8 g, UInt8 b) SECT3;
extern void SetBackColorRGB(UInt8 r, UInt8 g, UInt8 b) SECT3;
extern IndexedColorType RGBToIndex(UInt8 r, UInt8 g, UInt8 b) SECT3;
extern void PurgeHeap(void) SECT3;

#ifdef SUPPORT_SONY
extern void HandleJogAssistMask(Boolean mask) SECT3;
#else
#define  HandleJogAssistMask( m )
#endif

UInt16 ArrowKeyTranslate(EventPtr event) SECT3;

#endif
