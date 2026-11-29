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

#include <PceNativeCall.h>      //Josh Little, 03-28-2004: this is a standard header and should be in angle brackets
#include "endianutils.h"

#define searchModeListSz 4
typedef struct SearchModeConvert_t {
    unsigned long offset;
    unsigned long convert;
    char table[(searchModeListSz - 1) * 256];
} SearchModeConvertType;

void NativeFunction(const void *emulStateP, void *userData68KP, //Josh Little, 03-28-2004: changed return-type to 'void' to eliminate compiler warnings
    Call68KFuncType * call68KFuncP)
{

    SearchModeConvertType *args = (SearchModeConvertType *) userData68KP;
    unsigned char *tab = args->table + ByteSwap32(args->offset);
    unsigned char *curr = ((char *) 0) + ByteSwap32(args->convert);

    while (*curr) {
        *curr = tab[*curr];
        curr++;
    }
}
