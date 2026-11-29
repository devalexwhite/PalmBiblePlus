/*****************************************************************************
    Bible Reader for Palm
    Boolean Search Code Copyright (c) 2005 Alexander R. Pruss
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
#ifndef _BOOLEANSEARCH_H
#define _BOOLEANSEARCH_H
#define KEYWORDS_CASELESS
#ifdef DESKTOP_TEST
#define BOOLEANSEARCH_SECTION
typedef unsigned char UInt8;
typedef unsigned char Boolean;
typedef unsigned short UInt16;
typedef short Int16;
typedef char Char;
#else                           /*  */
# include "sects.h"
#endif                          /*  */
typedef struct {
    UInt16 count;
    Char *strings[0];
} PNCoreType;
typedef struct {
    Char *operator;
    UInt16 flags;
    UInt16 arg1Length;
} InstructionType;

#define FLAG_START_WILD 0x100
#define FLAG_END_WILD   0x200
typedef struct {
    UInt16 programSize;
    InstructionType *program;
} PNType;
BOOLEANSEARCH_SECTION PNType *CompileString(Char * s, Boolean alwaysWild);
BOOLEANSEARCH_SECTION void DestroyPN(PNType * r);
BOOLEANSEARCH_SECTION PNCoreType *GetPNCore(PNType * p, UInt16 pos,
    Boolean spaceDelimText);
BOOLEANSEARCH_SECTION void DestroyPNCore(PNCoreType * c);
BOOLEANSEARCH_SECTION Boolean ApplyPN(Char * string, PNType * p, UInt16 pos);
#endif                          /*  */
