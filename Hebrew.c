/* $Id: Hebrew.c,v 1.5 2005/08/16 12:35:39 arpruss Exp $ */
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
#include "grayfont.h"

#define INVALID_WIDTH -1000     /* must be negative */
#define INVALID_OFFSET 65535u

Boolean hebrewMode;
static Coord currentWidth;
static UInt16 noncombiningOffset = -1;
static UInt8 baseChar;

/* This code assumes that shva and kamatz are narrower than kaf-final */
Coord HebrewWidth(Char * s, UInt16 length, Boolean preRev)
{
    Coord width = 0;
    Int16 i;
    Int16 delta;
    Coord curPosWidth = INVALID_WIDTH;

    if (preRev) {
        i = 0;
        delta = 1;
    } else {
        i = length - 1;
        delta = -1;
    }
    for (; 0 <= i && i < length; i += delta) {
        Coord curWidth;
        UInt8 c = s[i];

        curWidth = FntCharWidth(c);
        if (curPosWidth < curWidth) {
            curPosWidth = curWidth;
        }
        if (!HEBREW_COMBINING(c)) {
            width += curPosWidth;
            curPosWidth = INVALID_WIDTH;
        }
    }

    return width;
}



void HebrewDrawInit(void)
{
    noncombiningOffset = INVALID_OFFSET;
}



UInt16 HebrewDrawGetChar(const Char * string, UInt16 offset, UInt16 length,
    Coord * kern, Coord * advance, WChar * ch)
{
    Coord width;
    Coord width2;
    UInt8 c;

    c = string[offset];

    width = FntCharWidth(c);

    if (INVALID_OFFSET == noncombiningOffset) {
        if (!HEBREW_COMBINING(c)) {
            *kern = 0;
            *advance = width;
            *ch = c;
            return 1;
        }

        currentWidth = width;
        baseChar = string[offset + 1];
        width2 = FntCharWidth(baseChar);

        if (HEBREW_KAF_FINAL == baseChar) {
            if (c == HEBREW_KAMATZ || c == HEBREW_SHVA) {
                *kern = 0;
                *ch =
                    (c ==
                    HEBREW_KAMATZ) ? HEBREW_KAF_FINAL_KAMATZ :
                    HEBREW_KAF_FINAL_SHVA;
                *advance = FntCharWidth(*ch);
                return 2;
            }
        }

        if (currentWidth < width2)
            currentWidth = width2;

        noncombiningOffset = offset + 1;
    }


    if (c == HEBREW_PATAH &&
        (offset == 0 || !HEBREW_ALPHABETIC(string[offset - 1]))) {
        switch (baseChar) {
            case HEBREW_HE:
            case HEBREW_KHET:
            case HEBREW_AYIN:
            case HEBREW_HE + HEBREW_DAGESH_OFFSET:
                *kern = (currentWidth - width);
                break;
            default:
                *kern = (currentWidth - width) / 2;
        }
    } else {
        *kern = (currentWidth - width) / 2;
    }

    if (noncombiningOffset == offset) {
        noncombiningOffset = INVALID_OFFSET;
        *advance = currentWidth;
    } else {
        *advance = 0;
    }
    *ch = c;
    return 1;
}



void HebrewDrawBWChars(const Char * string, UInt16 length, Coord x, Coord y)
{
    UInt16 offset;
    WinDrawOperation oldMode;

    if (!os35) {
        WinDrawChars(string, length, x, y);
        return;
    }

    HebrewDrawInit();

    oldMode = WinSetDrawMode(winOverlay);

    for (offset = 0; offset < length;) {
        Coord kern;
        Coord advance;
        WChar ch;

        offset +=
            HebrewDrawGetChar(string, offset, length, &kern, &advance, &ch);

        WinPaintChar(ch, x + kern, y);

        x += advance;
    }

    WinSetDrawMode(oldMode);
}
