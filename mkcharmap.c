/* $Id: mkcharmap.c,v 1.14 2005/08/16 12:35:39 arpruss Exp $ */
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
#include <ctype.h>

char *table[256] = {
    "\x00", "*", "*", ":", "c", "d", "f", "g",
    "j", "\x09", "\x0A", "l", "p", "\x0D", "\x0E", "\x0F",
    "q", "r", "s", "\x13", "\x14", "\x15", "\x16", "\x17",
    "\x18", "\x19", "\x1A", "u", "v", "w", "x", "y",
    " ", "s", "\"", "#", "$", "s", "a", "\'",
    "(", ")", "*", "+", ",", "-", ".", "/",
    "0", "1", "2", "3", "4", "5", "6", "7",
    "8", "9", ":", ";", "<", "r", ">", "?",
    "u", "a", "b", "q", "d", "e", "f", "g",
    "h", "i", "x", "k", "l", "m", "n", "o",
    "p", "\\", "r", "s", "t", "u", "w", "w",
    "c", "y", "z", "[", "\\", "]", "^", "_",
    "`", "a", "b", "q", "d", "e", "f", "g",
    "h", "i", "x", "k", "l", "m", "n", "o",
    "p", "\\", "r", "s", "t", "u", "w", "s",
    "c", "y", "z", "{", "|", "}", "~", "\x7F",
    " ", " ", " ", " ", " ", " ", " ", " ",
    " ", " ", " ", "a", "a", "a", "a", "a",
    "a", "a", "a", "a", "a", "a", "a", "a",
    "a", "a", "a", "a", "a", "a", "a", "a",
    "\xA0", "e", "e", "u", "e", "e", "e", "e",
    "e", "e", "a", "\xAB", "\xAC", "\xAD", "h", "h",
    "h", "h", "h", "h", "h", "h", "h", "h",
    "h", "h", "h", "h", "h", "h", "h", "h",
    "h", "h", "h", "h", "w", "w", "w", "w",
    "w", "w", "w", "w", "w", "w", "w", "w",
    "w", "w", "w", "w", "w", "w", "w", "w",
    "w", "w", "w", "i", "i", "i", "i", "i",
    "i", "i", "i", "i", "i", "i", "u", "u",
    "u", "u", "u", "u", "u", "u", "u", "u",
    "u", "o", "o", "i", "o", "o", "o", "o",
    "o", "o", "h", "s", "\xFC", "i", "i", "\xFF"
};

char *hebrew_table[256] = { "\x00", "\x01", "\x02", "\x03", "\x04", "\x05",
    "\x06", "\x07", "\x08", "\x09", "\x0A", "\x0B", "\x0C", "\x0D", "\x0E",
    "\x0F", "\x10", "\x11", "\x12", "\x13", "\x14", "\x15", "\x16", "\x17",
    "\x18", "\x19", "\x1A", "\x1B", "\x1C", "\x1D", "\x1E", "\x1F", " ",
    "!", "\"", "#", "$", "%", "&", "\'", "(", ")", "*", "+", ",", "-", ".",
    "/", "0", "1", "2", "3", "4", "5", "6", "7", "8", "9", ":", ";", "<",
    "=", ">", "?", "@", "A", "B", "C", "D", "E", "F", "G", "H", "I", "J",
    "K", "L", "M", "N", "O", "P", "Q", "R", "S", "T", "U", "V", "W", "X",
    "Y", "Z", "[", "\\", "]", "^", "_", "`", "a", "b", "c", "d", "e", "f",
    "g", "h", "i", "j", "k", "l", "m", "n", "o", "p", "q", "r", "s", "t",
    "u", "v", "w", "x", "y", "z", "{", "|", "}", "~", "y", "\x80", "\x81",
    "\x82", "\x83", "\x84", "\x85", "\x86", "\x87", "\x88", "\x89", "\x8A",
    "\x8B", "\x8C", "\x8D", "\x8E", "\x8F", "\x90", "\x91", "\x92", "\x93",
    "\x94", "\x95", "\x96", "\x97", "\x98", "\x99", "\x9A", "\x9B", "\x9C",
    "\x9D", "\x9E", "\x9F", "\xA0", "\xA1", "\xA2", "\xA3", "\xA4", "\xA5",
    "\xA6", "\xA7", "\xA8", "\xA9", "\xAA", "\xAB", "\xAC", "\xAD", "\xAE",
    "\xAF", "\xB0", "\xB1", "k", "k", "-", "|", ":", "",
    "", "", "", "", "", "", "", "", "",
    "", "", "a", "b", "g", "d", "h", "w", "z",
    "x", "j", "y", "k", "k", "l", "m", "m", "n",
    "n", "o", "e", "p", "p", "u", "u", "q", "r",
    "s", "t", "s", "s", "a", "b", "g", "d", "h", "w", "z", "x",
    "j", "y", "k", "k", "l", "m", "m", "n", "n", "o", "e", "p", "p", "u",
    "u", "q", "r", "s", "t", "s", "s", "", "", "\xFF"
};

int main(int argc, char **argv)
{
    int j;
    char i;

    printf("#include <TxtGlue.h>\n#ifdef ARMLET\n#include <PceNativeCall.h>\n"
        "unsigned long NativeFunction(const void *emulStateP, "
        "void *userData68KP,\n"
        "			     Call68KFuncType *call68KFuncP)\n"
        "{\n\n\tchar *args = (char *)userData68KP;\n#else\n"
        "void initChars(char *args) {\n#endif\n\tint i;\n"
        "\tfor (i=0; i<0xff; i++) {\n"
        "\t\tunsigned char c = (unsigned char)i;\n"
        "\t\tif ((c >= 'A' && c <= 'Z') || (c >= 0xC0 && c <= 0xDE && c != 0xD7))\n"
        "\t\t\tc += 32;\n"
        "\t\telse if (c == 0x8A || c == 0x8C || c == 0x8E)\n"
        "\t\t\tc += 16;\n"
        "\t\telse if (c == 0x9F)\n"
        "\t\t\tc = 0xFF;\n"
        "\t\targs[i] = args[256+i] = args[512+i] = (char)c;\n"
        "\t}\n");


    for (j = 0; j <= 0xff; j++) {
        i = (char) j;
        if (i != table[j][0] && tolower(table[j][0]) != tolower(i))
            printf("\targs[0x1%02x] = '%s%c';\n", j,
                (table[j][0] == '\\' || table[j][0] == '\'') ? "\\" : "",
                isalpha(table[j][0]) ? tolower(table[j][0]) : table[j][0]);
    }


    for (j = 0; j <= 0xff; j++) {
        i = (char) j;
        if (i != hebrew_table[j][0]
            && tolower(hebrew_table[j][0]) != tolower(i))
            printf("\targs[0x2%02x] = '%s%c';\n", j, (hebrew_table[j][0] == '\\'
                    || hebrew_table[j][0] == '\'') ? "\\" : "",
                isalpha(hebrew_table[j][0]) ? tolower(hebrew_table[j][0]) :
                hebrew_table[j][0]);
    }

    printf("}\n");
    exit(0);
}
