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

#ifndef _PALMBIBLEPLUS_DECODE_H_        //Josh Little, 03-28-2004: taken from Robert O'Connor's version
#define _PALMBIBLEPLUS_DECODE_H_        //Josh Little, 03-28-2004: taken from Robert O'Connor's version

// Constants

extern UInt16 screenWidth;

#define bookTextType 0xFFFF
#define chapTextType 0xFFFE
#define descTextType 0xFFFD
#define versTextType 0xFFFC

//#define MAX_INDEXES  100  // moved to fastsearch.h

// Structure Definition

typedef struct WordIndexType {
    UInt16 wordLength;
    UInt16 totalWord;
    Boolean compressed;
    Boolean nothing;
} WordIndexType;
typedef WordIndexType *WordIndexPtr;

typedef struct WordInfoType {
    UInt16 totalIndexes;
    WordIndexType wordIndex[1];
} WordInfoType;
typedef WordInfoType *WordInfoPtr;

typedef struct DecoderType {
    UInt16 version;
    UInt16 recordIndex;
    UInt16 totalRecord;

    WordInfoPtr wordInfo;
    FullReaderType wordReader;

    UInt16 cachedRelNumSum[MAX_INDEXES + 1];
    UInt32 cachedTotalByteAcc[MAX_INDEXES + 1];

    char sepChar;
    Boolean byteShifted;
} DecoderType;
typedef DecoderType *DecoderPtr;

// Public Functions

void SECT2 DecOpenDecoder(DecoderPtr decoder, UInt16 version);
void SECT2 DecCloseDecoder(DecoderPtr decoder);
void SECT2 DecDecodeVerse(DecoderPtr decoder, VersePtr verse,
    FullReaderPtr recordReader, UInt32 verseStart,
    UInt16 verseLength, Coord width);
void SECT2 DecDecodeVerseAsString(DecoderPtr decoder, char *verse,
    FullReaderPtr recordReader, UInt32 verseStart, UInt16 verseLength);
void SECT2 ClearWordCache( void );

void SECT2 InitSearch();
Int16 SECT2 MatchVerse(Char * verseText, Char * searchText);
void SECT2 CloseSearch();
UInt16 SECT2 transliterate(char *buffer);
Boolean SECT2 CheckVerse(DecoderPtr decoder, FullReaderPtr recordReader,
    UInt32 verseStart, UInt16 verseLength);
void ResetFormatState(FormatState * state, Boolean actuallyDo);
void ToggleFormatColor(FormatState * state, IndexedColorType c,
    Boolean actuallyDo);
UInt16 FormatToString(Char * string, FormatState * state);
UInt16 StringToFormat(Char * string, UInt16 length, FormatState * state,
    Boolean actuallyDo);
SECT2 void DecPurgeHeap(void);



#endif                          //Josh Little, 03-28-2004: taken from Robert O'Connor's version
