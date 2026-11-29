/* $Id: fixrec0.c,v 1.4 2005/08/16 12:35:39 arpruss Exp $ */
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

#include <stdio.h>
#include <stdlib.h>

typedef unsigned short UInt16;
typedef unsigned char UInt8;

#include "info.h"

#define MAX_SIZE 2*1024*1024

int main(int argc, char **argv)
{
    VersionInfoPtr ver;
    FILE *fp;
    int i;

    fp = fopen("000.0.0.pdr", "r");
    ver = malloc(MAX_SIZE);
    fread(ver, MAX_SIZE, 1, fp);
    fclose(fp);

    for (i = 0; i < htons(ver->totalBooks); i++) {
        printf("%d %s? ", i, ver->bookInfo[i].simpleName);
        fgets(ver->bookInfo[i].simpleName, 8, stdin);
        ver->bookInfo[i].simpleName[strlen(ver->bookInfo[i].simpleName) - 1] =
            '\0';
    }

    fp = fopen("000.0.0.pdr", "w");
    fwrite(ver, sizeof(VersionInfoType) +
        (htons(ver->totalBooks) - 1) * sizeof(BookInfoType), 1, fp);
    fclose(fp);
}
