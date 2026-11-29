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

#ifndef _PALMBIBLEPLUS_HEBREW_H_
#define _PALMBIBLEPLUS_HEBREW_H_

#define HEBREW_COMBINING_MIN 0xB7
#define HEBREW_COMBINING_MAX 0xC2

#define HEBREW_COMBINING( c ) ( HEBREW_COMBINING_MIN <= ( UInt8 )( c ) && ( UInt8 )( c ) <= HEBREW_COMBINING_MAX )

#define HEBREW_ALPHABETIC( c ) ( 0xB7 <= ( UInt8 )( c ) && ( UInt8 )( c ) <= 0xFE )

#define IS_HEBREW( c ) ( 0xB2 <= ( UInt8 )( c ) )
#define IS_NON_HEBREW( c ) ( ( UInt8 )( c ) < 0xB2 && ( c ) != ' ' )

#define HEBREW_PATAH  0xBE
#define HEBREW_ALEF   0xE0
#define HEBREW_AYIN   0xF2
#define HEBREW_HE     0xE4
#define HEBREW_KHET   0xE7
#define HEBREW_MAQAF  0xB4
#define HEBREW_KAMATZ 191
#define HEBREW_SHVA   183
#define HEBREW_KAF_FINAL_KAMATZ 0xB2
#define HEBREW_KAF_FINAL_SHVA   0xB3
#define HEBREW_KAF_FINAL 0xEA
#define HEBREW_END_OF_VERSE 0xB6

#define HEBREW_DAGESH_OFFSET ( 0xC3 - 0xE0 )

extern Boolean hebrewMode;

// Public Functions

Coord HebrewWidth(Char * s, UInt16 length, Boolean preRev) HEBREW_SECTION;

void HebrewDrawInit(void) HEBREW_SECTION;

void HebrewDrawBWChars(const Char * string, UInt16 length, Coord x, Coord y)
    HEBREW_SECTION;

UInt16 HebrewDrawGetChar(const Char * string, UInt16 offset, UInt16 length,
    Coord * kern, Coord * advance, WChar * ch) HEBREW_SECTION;

#endif
