/* $Id: unzip.h,v 1.6 2005/08/12 22:16:43 arpruss Exp $ */  
/*****************************************************************************

    unzip
    Copyright (C) 2005 Alexander R Pruss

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
    
#ifndef _UNZIP_H
#include "sects.h"
    
#define UNZIP_STORAGE  true
#define UNZIP_HEAP     false
    UNZIP_SECTION MemHandle UnZip(void *p, Boolean useStorage);
UNZIP_SECTION void CleanupZip(void);
UNZIP_SECTION DmOpenRef GetUnZipTempRef(void);
UNZIP_SECTION const Char *GetUnZipTempName();


#endif  /*  */
