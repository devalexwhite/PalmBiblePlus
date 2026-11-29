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

#ifndef _PALMBIBLEPLUS_RENDER_H_        //Josh Little, 03-28-2004: taken from Robert O'Connor's version
#define _PALMBIBLEPLUS_RENDER_H_        //Josh Little, 03-28-2004: taken from Robert O'Connor's version

// Constants

#include "languages.h"
//#define RenLangThin     4

// Public Functions

extern int renLanguage;

#ifdef _FONTBUCKET_H_
FmFontID getGreekFont();
FmFontID getHebrewFont();
void setGreekFont(FmFontID fid);
void setHebrewFont(FmFontID fid);
#endif

void RenCheckFontHt();
void RenOpenRender() SECT1;
void RenCloseRender();
void RenDrawLine(char *textLine, UInt16 verse, UInt16 chap,
    Coord startX, Coord y, Coord width, Boolean vBoldEnable,
    Boolean rightAligned, Boolean hilite, IndexedColorType color);

void RenSetBookFont(Boolean vBoldEnable);
void RenSetChapFont(Boolean vBoldEnable);
void RenSetDescFont(Boolean vBoldEnable);
void RenSetVerseFont();
void RenSetTextFont(Boolean vBoldEnable);
Coord SafeCharsWidth(Char * s, UInt16 length, Boolean preRev);

#endif                          //Josh Little, 03-28-2004: taken from Robert O'Connor's version
