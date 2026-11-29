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
#ifndef _PALMBIBLEPLUS_SECTS_H_
#define _PALMBIBLEPLUS_SECTS_H_

#define SECT1 __attribute__((section("SECT1")))
#define SECT2 __attribute__((section("SECT2")))
#define SECT3 __attribute__((section("SECT3")))
#define SECT4 __attribute__((section("SECT4")))

#define FRMMAIN_SECTION         SECT2
#define MENU_SECTION            SECT3
#define FRMADDBOOKMARK_SECTION  SECT3
#define FRMBOOKMARK_SECTION     SECT3
#define KEYBOARD_SECTION        SECT3
#define KEYBOARDFORM_SECTION    SECT3
#define ROTATE_SECTION          SECT3
#define ROTATEFORM_SECTION      SECT3
#define HEBREW_SECTION          SECT4
#define DIA_SECTION             SECT4
#define RESIZE_SECTION          SECT4
#define MEMOEDIT_SECTION        SECT3
#define UNZIP_SECTION           SECT3
#define ZFILE_SECTION           SECT3
#define INFO_SECTION            SECT4
#define DMX_SECTION             SECT4
#define HIRES_SECTION           SECT4
#define CPUSPEED_SECTION        SECT4
#define BOOLEANSEARCH_SECTION   SECT4
#define SEARCH_SECTION          SECT4

#endif
