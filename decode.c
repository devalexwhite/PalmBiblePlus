 /*
  * $Id: decode.c,v 1.145 2008/12/11 03:18:11 rramirez Exp $
  */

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
#include <TxtGlue.h>
#include "PalmBible.h"
#include <PceNativeCall.h>
#include "endianutils.h"
#include "grayfont.h"
#include "grayfontutils.h"
#include "PalmBible_Res.h"
#ifdef OPT_BOOLEAN
#include "BooleanSearch.h"
#endif
#include "DIA.h"
#include "profiler/palmprof.h"

#define STRICT_CHECKS
#define USE_ARM_SEARCH

#define KEEP_FREE_STORAGE   200000ul

#define LEFT_SINGLE_QUOTE   0x91
#define RIGHT_SINGLE_QUOTE  0x92
#define LEFT_DOUBLE_QUOTE   0x93
#define RIGHT_DOUBLE_QUOTE  0x94

//#define CompBufferLen       32 // moved to fastsearch.h
//#define CharBufferLen       128 // moved to fastsearch.h
#define LineBufferLen       512
#define VerseBufferLen      2048        // 1024
UInt16 screenWidth = 161;

Int16 searchLanguage;

WordCacheInfo wordCacheInfo = { 0 };

static Int16 language;

Boolean transliterateSearch;

static WordInfoPtr decWordInfo;

static FullReaderPtr decWordReader;
static FullReaderPtr decVerseReader;

static DecoderPtr decDecoder;

static UInt32 decVerseStart;
static UInt16 decShift;
static UInt32 decValueBuffer[3];

static UInt16 decScreenPos, decLinePos, decCharPos;
static UInt16 decLineStart;
static Boolean decTyped, decBlankAfter;
static WChar decPrevCharKeepWithNext;

static char *decCharBuffer;
static char *decLineBuffer;
static char *decVerseBuffer[VerseBufferLen];

static UInt16 decCompressedBuffer[CompBufferLen];

static UInt32 decWordIndex;
static UInt16 decWordNum, decWordLen;
static UInt16 decRepeat, decCompressedIndex;
static UInt16 decByteShifted;

static Boolean decCompressed;
static Boolean decVBoldEnable;

static char decSepChar;
static char decLastType;
static FormatState formatState;

static void GetDataFromWordCache( UInt32 offset, UInt8* out, UInt16 count ) SECT1;
void EndOfRecordCallback();
void UnknownWordCallback( void );
static void UnknownWordCallbackWithWordCache( void ) SECT1;
void FillWordCache( DecoderPtr decoder ) SECT1;

#if 0
static Int16 decOrphanPos;
static Int16 decOrphanLine;
#endif
#ifdef STRICT_CHECKS
static void myFatal(const char *msg)
{
#if 0
    debugmsg(msg);
    SysTaskDelay(10 * SysTicksPerSecond());
    *(int *) 0 = 0;
#endif
    SysFatalAlert(msg);
    SysReset();
}
#endif
void ResetFormatState(FormatState * state, Boolean actuallyDo)
{
    state->color = textColorIndex;
    if (!os35 || !actuallyDo)
        return;
    WinSetTextColor(textColorIndex);
}

void ToggleFormatColor
    (FormatState * state, IndexedColorType c, Boolean actuallyDo) {
    if (!os35)
        return;
    if (state->color == c)
        c = textColorIndex;
    state->color = c;
    if (actuallyDo) {
        WinSetTextColor(c);
    }
}



void ClearWordCache( void )
{
    if ( 0 < wordCacheInfo.size ) {
        UInt16 i;

        for ( i = 0 ; i < wordCacheInfo.numChunks ; i++ )
             FtrPtrFree( appCreator, FTR_WORD_CACHE_START + i );

        MemZero( &wordCacheInfo, sizeof( WordCacheInfo ) );
    }
}



void FillWordCache( DecoderPtr decoder )
{
    UInt32 size;
    UInt16 numChunks;
    UInt16 i;

    if ( wordCacheInfo.size != 0 && GetFeatureFreeSpace() < KEEP_FREE_STORAGE )
        ClearWordCache();

    if ( wordCacheInfo.size != 0 && wordCacheInfo.version == decoder->version )
        return;

    ClearWordCache();

    size = decoder->cachedTotalByteAcc[ decoder->wordInfo->totalIndexes ];

    if ( size == 0 )
        return;

    if ( GetFeatureFreeSpace() < size + KEEP_FREE_STORAGE )
        return;

    numChunks = ( size + WORD_CACHE_CHUNK_SIZE - 1 ) /
                    WORD_CACHE_CHUNK_SIZE;

    for ( i = 0 ; i < numChunks ; i++ ) {
         Err err;
         UInt32 chunkSize;

         if ( i + 1 < numChunks )
             chunkSize = WORD_CACHE_CHUNK_SIZE;
         else
             chunkSize = size - ( UInt32 )WORD_CACHE_CHUNK_SIZE * i;

         err = FtrPtrNew( appCreator, FTR_WORD_CACHE_START + i, chunkSize,
                   &( wordCacheInfo.chunks[ i ] ) );

         if ( err != errNone ) {
             while ( 0 < i ) {
                 FtrPtrFree( appCreator, FTR_WORD_CACHE_START + i - 1 );
                 i--;
             }
             MemZero( &wordCacheInfo, sizeof( WordCacheInfo ) );
             return;
         }
    }

    for ( i = 0 ; i < numChunks ; i++ ) {
         UInt32 chunkSize;

         if ( i + 1 < numChunks )
             chunkSize = WORD_CACHE_CHUNK_SIZE;
         else
             chunkSize = size - ( UInt32 )WORD_CACHE_CHUNK_SIZE * i;

        FrdReadBegin(decWordReader, ( UInt32 )WORD_CACHE_CHUNK_SIZE * i);
        FrdReadBytesToStorage(decWordReader, wordCacheInfo.chunks[ i ],
             0, chunkSize );
        FrdReadEnd(decWordReader);
    }

    wordCacheInfo.size    = size;
    wordCacheInfo.version = decoder->version;
    wordCacheInfo.numChunks = numChunks;
}



/* There is no end checking, for speed. */
static void GetDataFromWordCache( UInt32 offset, UInt8* out, UInt16 count )
{
    UInt16 chunk;
    UInt16 chunkPosition;

    chunkPosition = offset % WORD_CACHE_CHUNK_SIZE;

    if ( chunkPosition + count <= WORD_CACHE_CHUNK_SIZE ) {
        MemMove( out, wordCacheInfo.chunks[ offset / WORD_CACHE_CHUNK_SIZE ] +
                          chunkPosition, count );
        return;
    }

    chunk = offset / WORD_CACHE_CHUNK_SIZE;

    while ( 0 < count ) {
        UInt16 toCopy;

        toCopy = WORD_CACHE_CHUNK_SIZE - chunkPosition;

        if ( count < toCopy )
            toCopy = count;

        MemMove( out, wordCacheInfo.chunks[ chunk ] + chunkPosition, toCopy );
        out += toCopy;
        chunk++;
        chunkPosition = 0;
        count        -= toCopy;
    }
}



UInt16 FormatToString(Char * string, FormatState * state)
{
    UInt16 offset;
	IndexedColorType color = textColorIndex;

    offset = 0;

    if (color != state->color) {
        Char colorName = 0;

        if (cmdColorsIndex[COMMAND_INDEX_R] == state->color)
            colorName = COMMAND_CHAR_R;
        else if (cmdColorsIndex[COMMAND_INDEX_G] == state->color)
            colorName = COMMAND_CHAR_G;
        else if (cmdColorsIndex[COMMAND_INDEX_B] == state->color)
            colorName = COMMAND_CHAR_B;
        if (colorName != 0) {
            string[offset++] = COMMAND_CHAR;
            string[offset++] = colorName;
            string[offset++] = COMMAND_CHAR;
        }
    }

    return offset;
}

UInt16 StringToFormat
    (Char * string, UInt16 length, FormatState * state, Boolean actuallyDo) {
    UInt16 offset;

    offset = 0;
    while (offset < length && string[offset] == COMMAND_CHAR) {
        if (length <= offset + 2)
            return length;
        offset++;
        if (state != NULL) {
            switch (string[offset]) {
                case COMMAND_CHAR_R:
                    ToggleFormatColor(
						state, cmdColorsIndex[COMMAND_INDEX_R], actuallyDo);
                    break;

                case COMMAND_CHAR_G:
                    ToggleFormatColor(
						state, cmdColorsIndex[COMMAND_INDEX_G], actuallyDo);
                    break;

                case COMMAND_CHAR_B:
                    ToggleFormatColor(
						state, cmdColorsIndex[COMMAND_INDEX_B], actuallyDo);
                    break;
            }
        }

        offset++;
        while (offset < length && string[offset] != COMMAND_CHAR)
            offset++;
        if (offset < length)
            offset++;
    }

    return offset;
}

static SECT1 Coord MyFntAverageCharWidth(void)
{
    if (GrayFntIsCurrentGray())
        return FntCharsWidth(",aAiIwWxXzZ ", 12) / 12;
    else
        return FntAverageCharWidth();
}

static SECT1 UInt16 getNumWidth(UInt16 value)
{
    UInt16 averageFontWidth;
    UInt16 numWidth;
    UInt16 spcCharWidth;
    char *numBuffer;

    RenSetTextFont(decVBoldEnable);
    averageFontWidth = MyFntAverageCharWidth();

    numBuffer = MemPtrNew(8);
    if (!numBuffer)
        lowMem("num width buffer");

    if ((GET_FLAG_EQUIWD_VSNUM()) && value < 10)
        StrIToA(numBuffer, 10 + value);
    else
        StrIToA(numBuffer, value);

    StrCat(numBuffer, " ");

    RenSetVerseFont();
    numWidth = FntCharsWidth(numBuffer, StrLen(numBuffer));
    RenSetTextFont(decVBoldEnable);

    MemPtrFree(numBuffer);

    if (!GET_FLAG_MINIMIZE_SPACE_AFTER_NUMBERS()) {
        spcCharWidth = FntCharWidth(' ');

        if (vBold) {
            averageFontWidth += spcCharWidth;
        }

        if (wordSpace > 0) {
            averageFontWidth += spcCharWidth;
        }

        if (wordSpace > 1) {
            averageFontWidth += spcCharWidth;
        }

        if (!(numWidth % averageFontWidth))
            numWidth--;

        numWidth = (numWidth / averageFontWidth + 1) * averageFontWidth;
    }

    return numWidth;
}

//static SECT2 void ()
static inline void getWordIndexLen()
{
    UInt16 i, relNum;

    relNum = decWordNum - 1;

    for (i = 0; i < decWordInfo->totalIndexes; i++) {
        if (relNum < decDecoder->cachedRelNumSum[i + 1]) {
            decWordLen = decWordInfo->wordIndex[i].wordLength;
            decWordIndex =
                decDecoder->cachedTotalByteAcc[i] + (relNum -
                decDecoder->cachedRelNumSum[i]) * decWordLen;
            decCompressed = decWordInfo->wordIndex[i].compressed;
            return;
        }
    }

    decWordLen = decWordIndex = 0;
    decCompressed = decWordInfo->wordIndex[i - 1].compressed;
}

static SECT1 void beginVerse()
{
    UInt32 compStart;
    const UInt16 shiftLookup[] = { 0, 3, 2, 1 };

    if (decByteShifted) {
        compStart = decVerseStart * 7 / 4;
        decShift = shiftLookup[decVerseStart * 7 % 4];
    } else {
        compStart = decVerseStart * 2;
        decShift = 0;
    }

    FrdReadBegin(decVerseReader, compStart);

    if (decByteShifted) {
        switch (decShift) {
            case 1:
                decValueBuffer[1] = FrdReadChar(decVerseReader);
                break;

            case 2:
                decValueBuffer[2] = FrdReadChar(decVerseReader);
                break;

            case 3:
                decValueBuffer[2] = FrdReadChar(decVerseReader);
                break;

            default:
        }
    }
}

static SECT1 UInt16 ReadVerse()
{
    const UInt16 shiftLookup[] = { 10, 4, 6, 8 };
    UInt32 value;

    if (decByteShifted) {
        switch (decShift) {
            case 0:
                decValueBuffer[0] = FrdReadChar(decVerseReader);
                decValueBuffer[1] = FrdReadChar(decVerseReader);
                decValueBuffer[2] = 0;
                break;

            case 1:
                decValueBuffer[0] = decValueBuffer[1];
                decValueBuffer[1] = FrdReadChar(decVerseReader);
                decValueBuffer[2] = FrdReadChar(decVerseReader);
                break;

            case 2:
                decValueBuffer[0] = decValueBuffer[2];
                decValueBuffer[1] = FrdReadChar(decVerseReader);
                decValueBuffer[2] = FrdReadChar(decVerseReader);
                break;

            case 3:
                decValueBuffer[0] = decValueBuffer[2];
                decValueBuffer[1] = FrdReadChar(decVerseReader);
                decValueBuffer[2] = 0;
                break;

            default:
        }

        value = decValueBuffer[0] <<
            16 | decValueBuffer[1] << 8 | decValueBuffer[2];
        value = value >> shiftLookup[decShift];
        value = value & 0x3FFF;
        decShift++;

        if (decShift == 4) {
            decShift = 0;
        }

        if (value > 0x3FF0) {
            value |= 0xC000;
        }

        decWordNum = value;
    } else {
        decWordNum = FrdReadUInt16(decVerseReader);
    }

    return 0;                   // unused
}

static SECT2 void endVerse()
{
    FrdReadEnd(decVerseReader);
}

static SECT1 void beginWord()
{
    decCharBuffer = MemPtrNew(CharBufferLen);
    if (!decCharBuffer)
        lowMem("word buffer");
}

// This function null-terminates
static SECT2 void readWord( void )
{
    FrdReadBegin(decWordReader, decWordIndex);
#ifdef STRICT_CHECKS
    if (decWordLen > (CharBufferLen - 3))
        decWordLen = CharBufferLen - 3;
#endif
    FrdReadChars(decWordReader, decCharBuffer, decWordLen);
    FrdReadEnd(decWordReader);
}

static SECT2 void endWord()
{
    MemPtrFree(decCharBuffer);
}

//static inline void checkCompressedWordNum()
static SECT1 void checkCompressedWordNum()
{
    UInt16 i;

    PROFILER_START( 19 );

    if (decWordNum < 0xFFF0) {
        PROFILER_START( 14 );
        getWordIndexLen();
        PROFILER_STOP( 14 );

        if (decCompressed) {
            PROFILER_START( 15 );
            decRepeat = decWordLen / 2;
            FrdReadBegin(decWordReader, decWordIndex);
            if (decRepeat >= CompBufferLen)
                decRepeat = CompBufferLen - 1;
            PROFILER_STOP( 15 );
            PROFILER_START( 16 );
            for (i = 0; i < decRepeat; i++) {
                decCompressedBuffer[i] = FrdReadUInt16(decWordReader);
            }
            PROFILER_STOP( 16 );

            FrdReadEnd(decWordReader);
        } else {
            decRepeat = 1;
            decCompressedBuffer[0] = decWordNum;
        }
    } else {
        decRepeat = 1;
        decCompressedBuffer[0] = decWordNum;
    }

    decCompressedIndex = 0;

    PROFILER_STOP( 19 );
}

// If you make any changes to this,

// it's also manually inlined in InnerLoopCallback -yihchun 4/2/04
static SECT2 void readCompressed()
{
#ifdef STRICT_CHECKS
    if (decCompressedIndex >= CompBufferLen)
        return;
#endif
    decWordNum = decCompressedBuffer[decCompressedIndex];
    if (decByteShifted && decWordNum > 0x3FF0) {
        decWordNum |= 0xC000;
    }

    decCompressedIndex++;
}

void addBlankLine();

static SECT2 void setTyped()
{
    if (decTyped && decCharPos > 0) {
        if (decBlankAfter &&
            decLastType != decLineBuffer[0] &&
            ((dualView && !noBlankDual) || (!dualView && !noBlankNormal)
            )
            ) {
            decBlankAfter = false;

#ifdef STRICT_CHECKS
            if (decLinePos >= VerseBufferLen)
                myFatal("decLinePos exceeded VerseBufferLen");
#endif
            decVerseBuffer[decLinePos] = MemPtrNew(2);
            if (!decVerseBuffer[decLinePos])
                lowMem("verse line (blank)");
            decVerseBuffer[decLinePos][0] = 'n';
            decVerseBuffer[decLinePos][1] = 0;
            decLinePos++;
            decTyped = true;
        }

        decLastType = decLineBuffer[0];

#ifdef STRICT_CHECKS
        if (decCharPos >= LineBufferLen)
            myFatal("decCharPos exceeded LineBufferLen");
#endif
#ifdef STRICT_CHECKS
        if (decLinePos >= VerseBufferLen)
            myFatal("decLinePos exceeded VerseBufferLen");
#endif
        decLineBuffer[decCharPos] = 0;
        decVerseBuffer[decLinePos] = MemPtrNew(decCharPos + 1);
        if (!decVerseBuffer[decLinePos])
            lowMem("verse line (full)");
        StrCopy(decVerseBuffer[decLinePos], decLineBuffer);
        decLinePos++;

        decCharPos = 0;
        decScreenPos = 0;
    }
}

void addBlankLine()
{
    if (!decTyped) {
        if ((dualView && !noBlankDual) || (!dualView && !noBlankNormal)) {
            if (decCharPos > 1) {
                setTyped();
            }

            decLineBuffer[0] = 'n';
            decLineBuffer[1] = 0;
            decCharPos = 1;
            decLineStart = 1;

            decTyped = true;
            setTyped();
            decTyped = false;
        }
    }
}

void addSpace(void)
{
    if (decSepChar != 0) {
        decCharBuffer[decWordLen] = decSepChar;
        decWordLen++;
    } else if (vBold) {
        decCharBuffer[decWordLen] = ' ';
        decWordLen++;
    }

    if (wordSpace > 0) {
        decCharBuffer[decWordLen] = ' ';
        decWordLen++;
    }

    if (wordSpace > 1) {
        decCharBuffer[decWordLen] = ' ';
        decWordLen++;
    }
}

void DecOpenDecoder(DecoderPtr decoder, UInt16 version)
{
    //BookInfoPtr bookInfo;
    UInt16 i;

    decoder->recordIndex = InfGetWordRecordIndex(version);
    decoder->totalRecord = InfGetWordTotalRecord(version);
    decoder->sepChar = InfGetSepChar(version);
    decoder->byteShifted = InfGetByteShifted(version);
    decoder->version = version;

    FrdOpenReader
        (&decoder->wordReader,
        decoder->version,
        decoder->recordIndex + 1, decoder->recordIndex + decoder->totalRecord);

    decoder->wordInfo = DmxLockVersionRecord
        (decoder->version, decoder->recordIndex);

    if (decoder->wordInfo->totalIndexes > MAX_INDEXES)
        lowMem("too many indexes");

    decoder->cachedRelNumSum[0] = 0;
    decoder->cachedTotalByteAcc[0] = 0;

    for (i = 0; i < decoder->wordInfo->totalIndexes; i++) {
        UInt16 totalWord, wordLength;

        totalWord = decoder->wordInfo->wordIndex[i].totalWord;
        wordLength = decoder->wordInfo->wordIndex[i].wordLength;

        decoder->cachedTotalByteAcc[i + 1] = decoder->cachedTotalByteAcc[i] +
            totalWord * wordLength;
        decoder->cachedRelNumSum[i + 1] =
            decoder->cachedRelNumSum[i] + totalWord;
    }

    //decVerseBuffer = MemPtrNew(VerseBufferLen * sizeof(char *));
}

void DecCloseDecoder(DecoderPtr decoder)
{
    DmxUnlockVersionRecord(decoder->version, decoder->recordIndex);
    FrdCloseReader(&decoder->wordReader);

    //MemPtrFree(decVerseBuffer);
}

Boolean CheckVerse
    (DecoderPtr decoder,
    FullReaderPtr recordReader, UInt32 verseStart, UInt16 verseLength);

void DecDecodeVerseAsString
    (DecoderPtr decoder,
    char *verse,
    FullReaderPtr recordReader, UInt32 verseStart, UInt16 verseLength) {
    UInt16 i, j;

    /*
     * UInt16 charsWidth;
     * char* verseWord;
     * char typeChar;
     */
    Boolean addWord;
    Boolean inIgnoredFootnote;

    PROFILER_START( 6 );

    if (!CheckVerse(decoder, recordReader, verseStart, verseLength)) {
        *verse = '\0';
        PROFILER_STOP( 6 );
        return;
    }

    if (decoder->version == 0xffff) {
        *verse = '\0';
        PROFILER_STOP( 6 );
        return;
    }

    addWord = true;

    decSepChar = decoder->sepChar;
    decByteShifted = decoder->byteShifted;

    decDecoder = decoder;
    decWordInfo = decoder->wordInfo;
    decWordReader = &decoder->wordReader;
    decVerseReader = recordReader;

    decVerseStart = verseStart;

    decLinePos = 1;
    decCharPos = 1;
    *verse = ' ';
    inIgnoredFootnote = false;

    beginWord();
    beginVerse();

    decLineBuffer = verse;

    for (i = 0; i < verseLength; i++) {
        ReadVerse();
        checkCompressedWordNum();

        for (j = 0; j < decRepeat; j++) {
            readCompressed();
            switch (decWordNum) {
                case bookTextType:
                    addWord = false;
                    break;

                case chapTextType:
                    addWord = false;
                    break;

                case descTextType:
                    addWord = false;
                    break;

                case versTextType:
                    addWord = true;
                    break;

                default:
                    if (addWord) {
                        getWordIndexLen();

                        readWord();

                        if (decCharBuffer[0] == '{' &&
                            GET_FLAG_HIDE_FOOTNOTES()) {
                            inIgnoredFootnote = true;
//                        SysFatalAlert( "abc" );
                        } else if (inIgnoredFootnote && decCharBuffer[0] == '}') {
                            inIgnoredFootnote = false;
                        } else if (!inIgnoredFootnote &&
                            decCharPos + decWordLen < searchBufferSize - 1 &&
                            decCharBuffer[0] != COMMAND_CHAR) {

                            if (decSepChar != 0) {
                                decCharBuffer[decWordLen] = decSepChar;
                                decWordLen++;
                                decCharBuffer[decWordLen] = 0;
                            }

                            StrCopy(&verse[decCharPos], decCharBuffer);
                            decCharPos += decWordLen;
                        }
                    }
            }
        }
    }

    verse[decCharPos] = 0;

    endVerse();
    endWord();

    PROFILER_STOP( 6 );
}

static void DoNotJustify(void)
{
    if ('a' <= decLineBuffer[0] && decLineBuffer[0] <= 'z') {
        decLineBuffer[0] += 'A' - 'a';
    }
}

void DecDecodeVerse
    (DecoderPtr decoder,
    VersePtr verse,
    FullReaderPtr recordReader,
    UInt32 verseStart, UInt16 verseLength, Coord width) {
    UInt16 blankSpaceWidth;
    UInt16 charsWidth, i, j;
    Coord nativeScreenWidth;

#ifdef STRICT_CHECKS
    UInt16 len;
#endif
    static Char rightPunct[30];

    Boolean smartQuotes;

    Boolean canBackspace;
    Boolean breakHyphen = false;
    Boolean verseNumPrinted = false;
    char typeChar;
    int isComment = 0;
    UInt16 oldCoordSys;

    oldCoordSys = PalmSetCoordinateSystem(kCoordinatesNative);

    nativeScreenWidth = width;
    AdjustCoordStandardToNative(&nativeScreenWidth);

    blankSpaceWidth = FntCharWidth(' ');

    language = versionLang[recordReader->version - 1];

    smartQuotes = language != RenLangGreek && GET_FLAG_SMART_QUOTE_SPACING();

    StrCopy(rightPunct, "-.,?!;:)>}]");
    if (smartQuotes) {
        StrCat(rightPunct, "\x92\x94");
    }

    if (language == RenLangHebrew) {
        UInt16 len;

        len = StrLen(rightPunct);
        rightPunct[len++] = HEBREW_MAQAF;
        rightPunct[len++] = HEBREW_END_OF_VERSE;
        rightPunct[len] = 0;
    }

    decSepChar = decoder->sepChar;
    decByteShifted = decoder->byteShifted;

    decVBoldEnable = (decSepChar == 0);

    decDecoder = decoder;
    decWordInfo = decoder->wordInfo;
    decWordReader = &decoder->wordReader;
    decVerseReader = recordReader;

    decVerseStart = verseStart;

    decScreenPos = 0;
    decCharPos = 0;
    decLinePos = 0;
    decTyped = false;
    decBlankAfter = false;
    decPrevCharKeepWithNext = 0;

    decLastType = 0;

#if 0
    decOrphanLine = -1;
#endif
    beginWord();
    beginVerse();
    ResetFormatState(&formatState, false);

    RenSetTextFont(decVBoldEnable);

    decLineBuffer = MemPtrNew(LineBufferLen);
    if (!decLineBuffer)
        lowMem("line buffer");

    for (i = 0; i < verseLength; i++) {
        ReadVerse();
        checkCompressedWordNum();

#if 0
        {
            char str[80];

            StrPrintF(str, "[%d/%d/%d]", decWordNum, i, verseLength);
            ClipboardAppendItem(clipboardText, str, StrLen(str));
        }
#endif
        for (j = 0; j < decRepeat; j++) {
            readCompressed();

            switch (decWordNum) {
                case bookTextType:
                    setTyped();
                    decLineBuffer[0] = 'b';
                    decLineBuffer[1] = 0;
                    decCharPos = 1;
                    decLineStart = 1;
                    decBlankAfter = true;
                    decLastType = 'b';
                    decTyped = true;
                    RenSetBookFont(decVBoldEnable);
                    break;

                case chapTextType:
                    setTyped();
                    addBlankLine();

                    decLineBuffer[0] = 'c';
                    decLineBuffer[1] = 0;
                    decLineStart = 1;
                    decCharPos = 1;
                    decTyped = true;
                    RenSetChapFont(decVBoldEnable);
                    break;

                case descTextType:
                    setTyped();
                    addBlankLine();

                    decLineBuffer[decCharPos] = 'd';
                    decLineBuffer[1] = 0;
                    decCharPos = 1;
                    decTyped = true;
                    RenSetDescFont(decVBoldEnable);
                    break;

                case versTextType:
                    if (verseNumPrinted) {
                        if (decCharPos == 1 &&
                            (decLineBuffer[0] == 'c' || decLineBuffer[0] == 'd')
                            ) {
                            setTyped();
                            decLinePos--;
                        } else {
                            setTyped();
                        }

                        decLineBuffer[decCharPos] = 'x';
                        decLineBuffer[1] = 0;
                        decCharPos = 1;
                    } else {
                        setTyped();
                    }

                    decTyped = true;
                    RenSetTextFont(decVBoldEnable);
                    break;

                default:
                    if (decCharPos == 0) {
                        decLineBuffer[0] = 's';

                        charsWidth = getNumWidth(verse->verse);

                        decLineBuffer[1] = charsWidth;
                        decLineBuffer[2] = 0;
                        decLineStart = 2;
                        decScreenPos = charsWidth;
                        decCharPos = 2;
                        decTyped = true;
                        verseNumPrinted = true;
                    }

                    blankSpaceWidth = FntCharWidth(' ');

                    getWordIndexLen();
                    readWord();

                    if (decCharBuffer[0] == COMMAND_CHAR &&
                        !(isComment && GET_FLAG_HIDE_FOOTNOTES())
                        ) {
                        if (!StrCompare(decCharBuffer + 1, "n\x0E")) {
                            typeChar = decLineBuffer[0];
                            decCharPos += FormatToString
                                (decLineBuffer + decCharPos, &formatState);
                            decLineBuffer[decCharPos] = 0;
                            DoNotJustify();
                            if (typeChar == 's') {
                                setTyped();
                                decLineBuffer[0] = 'n';
                            } else {
                                setTyped();
                                decLineBuffer[0] = typeChar;
                            }

                            decLineStart = 1;
                            decLineBuffer[1] = 0;
                            decCharPos = 1;
                            decScreenPos = 0;
                            decCharPos += FormatToString
                                (decLineBuffer + decCharPos, &formatState);
                            break;
                        } else {
                            StringToFormat
                                (decCharBuffer,
                                decWordLen, &formatState, false);
                            if (0 < decCharPos &&
                                decLineBuffer[decCharPos - 1] == ' ') {
                                decCharPos--;
                                MemMove
                                    (decLineBuffer + decCharPos,
                                    decCharBuffer, decWordLen);
                                decCharPos += decWordLen;
                                decLineBuffer[decCharPos++] = ' ';
                            } else {
                                MemMove
                                    (decLineBuffer + decCharPos,
                                    decCharBuffer, decWordLen);
                                decCharPos += decWordLen;
                                decLineBuffer[decCharPos] = 0;
                            }
                            break;
                        }
                    }
                    // Footnote code
                    if (GET_FLAG_HIDE_FOOTNOTES()) {
                        if (decCharBuffer[0] == '}') {
                            isComment = 0;

                            if ( GET_FLAG_NO_FOOTNOTES() )
                                break;

							/*
							 * rramirez: 29/09/2008 07:32a.
							 *
							 * The problem: error decoding the text when a Bible text has a footnote
							 * starting a verse and the footnotes are hidden
							 */
                            if (decCharPos > 3 &&
                                decLineBuffer[decCharPos - 1] == ' '){
                                decCharPos--;
                            } else if (decLineBuffer[0] == 'n' && decLineBuffer[1] == 0x0e && decLineBuffer[3] == 0x0e){

							} else if (decLineBuffer[0] == 's' && decLineBuffer[2] == 0x0e && decLineBuffer[4] == 0x0e){

							} else if (decLineBuffer[0] == 's' && (decLineBuffer[1] == 0x10 || decLineBuffer[1] == 0x1c)){

							} else {
                                SysFatalAlert(decLineBuffer);
							}

                            if (!GET_FLAG_NO_FOOTNOTES()) {
                                if (GET_FLAG_ALT_FOOTNOTES())
                                    decCharBuffer[0] =
                                        (language == RenLangGreek) ? 0x01 : '*';
                                else
                                    decCharBuffer[0] =
                                        (language == RenLangGreek ||
                                        language ==
                                        RenLangHebrew) ? 0x02 : 0xb0;
                            }
                        }

                        if (decCharBuffer[0] == '{') {
                            isComment = 1;
                        }

                        if (isComment)
                            break;
                    }

                    canBackspace =
                        (1 < decCharPos &&
                        (UInt8) (decLineBuffer[decCharPos - 1]) !=
                        COMMAND_CHAR);

                    if (decPrevCharKeepWithNext != 0) {
                        decWordLen++;
#ifdef STRICT_CHECKS
                        if (decWordLen > (CharBufferLen - 3))
                            decWordLen = CharBufferLen - 3;
#endif
                        MemMove(decCharBuffer + 1, decCharBuffer, decWordLen);
                        decCharBuffer[0] = decPrevCharKeepWithNext;
                        decPrevCharKeepWithNext = 0;
                    }

                    if (decWordLen == 1 && decCharPos <= 2 && decSepChar != 0) {
                        switch ((UInt8) (decCharBuffer[0])) {
                            case LEFT_SINGLE_QUOTE:
                            case LEFT_DOUBLE_QUOTE:
                                if (!smartQuotes) {
                                    addSpace();
                                    break;
                                }

                                /*
                                 * else fall through to ( handler
                                 */
                            case '<':
                            case '(':
                            case '[':
                            case '{':
                                decPrevCharKeepWithNext =
                                    (UInt8) decCharBuffer[0];
                                decBlankAfter = false;

                            default:
                                addSpace();
                                break;
                        }
                    } else if (decWordLen == 1 && decCharPos > 2
                        && decSepChar != 0) {
                        switch ((UInt8) (decCharBuffer[0])) {
                                // Punctuation List
                            case RIGHT_SINGLE_QUOTE:
                            case RIGHT_DOUBLE_QUOTE:
                                if (!smartQuotes) {
                                    addSpace();
                                    break;
                                }

                                /*
                                 * else fall through to ) handler
                                 */
                            case ')':
                            case ']':
                            case '>':
                            case '}':
                            case '.':
                            case ',':
                            case '?':
                            case '!':
                            case ';':
                            case ':':
                                if (canBackspace) {
                                    decCharPos--;
                                    decScreenPos -= blankSpaceWidth;
                                    if (breakHyphen &&
                                        decLineBuffer[decCharPos] == '-')
                                        decCharPos++;
                                }

                                addSpace();
                                break;

                            case HEBREW_END_OF_VERSE:
                                if (language != RenLangHebrew || !canBackspace) {
                                    addSpace();
                                    break;
                                }

                                decCharPos--;
                                decScreenPos -= blankSpaceWidth;
                                addSpace();
                                break;

                            case HEBREW_MAQAF:
                                if (language != RenLangHebrew || !canBackspace) {
                                    addSpace();
                                    break;
                                }

                                decCharPos--;
                                decScreenPos -= blankSpaceWidth;
                                break;

                            case LEFT_SINGLE_QUOTE:
                            case LEFT_DOUBLE_QUOTE:
                                if (!smartQuotes) {
                                    addSpace();
                                    break;
                                }

                                /*
                                 * else fall through to ( handler
                                 */
                            case '{':
                            case '(':
                            case '[':
                            case '<':
                                decPrevCharKeepWithNext =
                                    (UInt8) decCharBuffer[0];
                                decBlankAfter = false;
                                break;

                            case '-':
                                if (canBackspace) {
                                    decCharPos--;
                                    decScreenPos -= blankSpaceWidth;
                                    if (breakHyphen &&
                                        decLineBuffer[decCharPos] == '-')
                                        decCharPos++;
                                    breakHyphen = true;
                                }
                                break;

                            default:
                                addSpace();
                                break;
                        }
                    } else {
                        addSpace();
                    }

                    if (0 != decPrevCharKeepWithNext) {
                        charsWidth = 0;
                        decCharBuffer[0] = 0;
                        decWordLen = 0;
                    } else {
                        decCharBuffer[decWordLen] = 0;
                        charsWidth = SafeCharsWidth
                            (decCharBuffer, decWordLen, false);
                    }

                    decScreenPos += charsWidth;


#if 0
                    if (verse->verse == 25) {
                        char str[80];

                        decCharBuffer[decWordLen] = '\0';
                        StrPrintF
                            (str,
                            "(%s|%d|%d)",
                            decCharBuffer, decWordLen, decWordNum);

                        //charsWidth, decScreenPos);
                        ClipboardAppendItem(clipboardText, str, StrLen(str));
                    }
#endif
//if ( decLineBuffer[ decCharPos - 1 ] == 0 ) SysFatalAlert( decLineBuffer );
                    if (decScreenPos > nativeScreenWidth -
                        1 + blankSpaceWidth * wordSpace) {
                        decCharPos += FormatToString
                            (decLineBuffer + decCharPos, &formatState);
                        decLineBuffer[decCharPos] = 0;
                        typeChar = decLineBuffer[0];
                        if (typeChar == 's') {
                            setTyped();
                            decLineBuffer[0] = 'n';
                        } else {
                            setTyped();
                            decLineBuffer[0] = typeChar;
                        }

                        decLineBuffer[1] = 0;
                        decCharPos = 1;
                        decScreenPos = charsWidth;
                        decCharPos += FormatToString
                            (decLineBuffer + decCharPos, &formatState);
                        decLineBuffer[decCharPos] = 0;
                    }
#ifdef STRICT_CHECKS
                    len = CharBufferLen - 1;
                    if (len >= LineBufferLen - decCharPos)
                        len = LineBufferLen - decCharPos - 1;
                    StrNCopy(&decLineBuffer[decCharPos], decCharBuffer, len);
                    decLineBuffer[decCharPos + len] = '\0';

                    if (len < decWordLen)
                        decWordLen = len;
#else
                    StrCopy(&decLineBuffer[decCharPos], decCharBuffer);
#endif
                    decCharPos += decWordLen;
            }

            // Punctuation List
            if (decCharPos > 1 &&
                decCharPos < 5 &&
                decLinePos && StrChr(rightPunct, (UInt8) decLineBuffer[1])
                ) {
                UInt16 decOrphanLine, decOrphanPos;
                char c;

                decOrphanLine = decLinePos - 1;
                decOrphanPos = StrLen(decVerseBuffer[decOrphanLine]);
                do {
                    c = decVerseBuffer[decOrphanLine][--decOrphanPos];
                    if (c == ' ' ||
                        c == decSepChar ||
                        ((breakHyphen || decLineBuffer[1] == '-') && c == '-')
                        )
                        break;
                } while (decOrphanPos > 4);
                decOrphanPos++;

                len = StrLen(&decVerseBuffer[decOrphanLine][decOrphanPos]);
                decLineBuffer[len + 1] = decLineBuffer[1];
                decLineBuffer[len + 2] = decSepChar;
                if (wordSpace > 0)
                    decLineBuffer[len + 3] = ' ';
                if (wordSpace > 1)
                    decLineBuffer[len + 4] = ' ';
                decLineBuffer[len + 5] = 0;

                MemMove
                    (&decLineBuffer[1],
                    &decVerseBuffer[decOrphanLine][decOrphanPos], len);
                decScreenPos += SafeCharsWidth
                    (decLineBuffer, len + 1 + wordSpace, false);
                decCharPos += len;
                decVerseBuffer[decOrphanLine][decOrphanPos] = 0;
            }
        }
    }

    if (decLinePos == 0 && decCharPos <= 1) {
        verse->lines = 0;
    } else {
        if (decCharPos > 1) {
            DoNotJustify();
            decTyped = true;
            setTyped();
        }

        verse->textLines = MemPtrNew(sizeof(char *) * decLinePos);
        if (!verse->textLines)
            lowMem("verse output textLines buffer");

        for (i = 0; i < decLinePos; i++) {
            verse->textLines[i] = decVerseBuffer[i];
        }

        verse->lines = decLinePos;
    }

    MemPtrFree(decLineBuffer);
    endVerse();
    endWord();
    decPrevCharKeepWithNext = 0;
    PalmSetCoordinateSystem(oldCoordSys);
}

/////////////////////////////////////////////////////////////////////
//
//  TRANSLITERATION CODE (68K)

//
/////////////////////////////////////////////////////////////////////
UInt16 transliterate(char *buffer)
{
    unsigned char *in = buffer;
    char *tab;

    if (searchLanguage == RenLangHebrew) {
        unsigned char *out = buffer;

        tab = &searchModeConvert->table[2 * 256];

        while (*in) {
            *out = tab[*in];
            if (*out) {
                out++;
            }

            in++;
        }

        *out = 0;
        return out - (unsigned char *) buffer;
    }

    if (searchLanguage == RenLangGreek) {
        tab = &searchModeConvert->table[1 * 256];
    } else {
        tab = &searchModeConvert->table[0 * 256];
    }

    while (*in) {
        *in = tab[*in];
        in++;
    }

    *in = 0;
    return in - (unsigned char *) buffer;
}

/////////////////////////////////////////////////////////////////////
//
//  FAST SEARCH CODE
//
/////////////////////////////////////////////////////////////////////
// All fast search data structures need to be passed through this function.

// I use UInt32s in place of pointers; perhaps this is an unfounded paranoia
#define PTR_TO_UINT( x )        ( ( (char *) ( x ) ) - ( (char *) 0 ) )
#define UINT_TO_PTR( x )        ( (void *) ( ( (char *) 0 ) + ( x ) ) )

#define CACHE_PTR( fsData, x ) \
        ( fsData->wordMatchCaches[( UInt16 ) ( x ) >> 15] + ( ( x ) & 0x7FFF ) )
static FastSearchDataType *fsData = NULL;
static Boolean fsValid = false;
static char *searchWords[7];
static UInt16 searchWordLengths[7];
static UInt16 shortestWordLength;       // used for optimizing fast search
static char searchWordCt;
static char searchString[maxSearchLen + 1];

#ifdef OPT_BOOLEAN
static PNType *compiledSearch = NULL;
static PNCoreType *core = NULL;
#endif

// void InitSearch(const char *term)
// Take a search string and initialize all relevant data structures. Call when pressing
// search from frmSearch, or when reading config file.  This MUST be called if using

static void PurgeFastSearch(void)
{
    if (fsData) {
        SafeMemPtrFree(fsData->wordMatchCaches[0]);
        SafeMemPtrFree(fsData->wordMatchCaches[1]);
        ClearWordCache(); /* Do we really want to do this? */
        if ( fsData->armLoop != NULL ) {
            MemHandleUnlock( fsData->armLoopH );
            DmReleaseResource( fsData->armLoopH );
        }
        MemPtrFree(fsData);
        fsData  = NULL;
        fsValid = false;
    }
}



// fast search or if using multiple term search.
void InitSearch()
{
    DecoderType decoder;
    char *walk;
    char *search = MemHandleLock(searchTextHandle);
    Boolean skipWord = false;
    Boolean doFS;
    int i;

    CloseSearch();
    PurgeHeap();
	currResult = 0;

    DecOpenDecoder(&decoder, searchVersion);

    searchLanguage = versionLang[searchVersion - 1];

    transliterateSearch = searchMode || (searchLanguage == RenLangHebrew)
        || (searchLanguage == RenLangGreek);

    MemMove(searchString, search, maxSearchLen);
    searchString[maxSearchLen] = '\0';

#ifdef OPT_BOOLEAN
    if (searchType == SEARCH_BOOLEAN) {
        compiledSearch = CompileString(searchString, !decoder.sepChar);

        if (decoder.sepChar)
            core = GetPNCore(compiledSearch, 0, true);
    }
#endif

    doFS = decoder.sepChar && GET_FLAG_FAST_SEARCH()
#ifdef OPT_BOOLEAN
        && (searchType != SEARCH_BOOLEAN || (core != NULL && 0 < core->count))
#endif
        ;
    fsValid = false;

    if (!decoder.sepChar)
        goto done;

    if (doFS) {
        fsData = MemPtrNew(sizeof(FastSearchDataType));
        MemZero( fsData, sizeof( FastSearchDataType ) );
        if (fsData) {
            MemSet(fsData, sizeof(FastSearchDataType), 0);
            fsData->wordMatchCaches[0] = MemPtrNew(0x8000 * sizeof(Char));
            fsData->wordMatchCaches[1] = MemPtrNew(0x8000 * sizeof(Char));
        }

        if (!fsData ||
            !(fsData->wordMatchCaches[0]) || !(fsData->wordMatchCaches[1])
            ) {
            DEACTIVATE_FLAG_FAST_SEARCH();
            doFS = false;
            PurgeFastSearch();

            //          lowMem("fast search data (lg)");
        } else {
            MemSet(fsData->wordMatchCaches[0], 0x8000 * sizeof(Char), 0);
            MemSet(fsData->wordMatchCaches[1], 0x8000 * sizeof(Char), 0);
        }
    }
#ifdef OPT_BOOLEAN
    if (searchType != SEARCH_BOOLEAN)
#endif
    {
        searchWordCt = 0;
        searchWords[(unsigned int) searchWordCt] = searchString;

        for (walk = searchString; *walk; walk++) {

            // Punctuation List (plus a space)
            if (StrChr("-.,?!;:", (UInt8) * walk))
                skipWord = true;

            if (*walk == decoder.sepChar) {
                *walk = '\0';
                if (!skipWord) {
                    searchWordCt++;
                    if (searchWordCt == 7) {
                        skipWord = true;
                        break;
                    }
                }

                searchWords[(unsigned int) searchWordCt] = walk + 1;
                skipWord = false;
            }
        }

        if (!skipWord && searchWords[(unsigned int) searchWordCt] != walk)
            searchWordCt++;
    }
#ifdef OPT_BOOLEAN
    else if (doFS) {
        UInt16 i;

        searchWordCt = core->count;

        if (7 < searchWordCt)
            searchWordCt = 7;

        for (i = 0; i < searchWordCt; i++) {
            searchWords[i] = core->strings[i];
        }
    }
    else {
        searchWordCt = 0;
    }
#endif

    shortestWordLength = maxSearchLen + 1;

    for (i = 0; i < searchWordCt; i++) {
        searchWordLengths[i] = StrLen(searchWords[i]);
        if (searchWordLengths[i] < shortestWordLength)
            shortestWordLength = searchWordLengths[i];
    }

    if (doFS) {
        decWordInfo = decoder.wordInfo;

        fsData->minWord = 0xFFFF;

        for (i = 0; i < decWordInfo->totalIndexes; i++) {
            if (decWordInfo->wordIndex[i].compressed ||
                shortestWordLength <= decWordInfo->wordIndex[i].wordLength) {
                fsData->minWord = decDecoder->cachedRelNumSum[i];       /* + 1?? */
                break;
            }
        }

        fsData->wordMatchMask = 0;
        for (i = searchWordCt; i < 7; i++)
            fsData->wordMatchMask |= 1 << (i + 1);

        fsData->byteShifted = decoder.byteShifted;

        fsValid = true;

        if (searchWordCt == 1 && !searchString[0])
            fsValid = false;

        if (fsValid) {
            FillWordCache(&decoder);

            if (!fsData->byteShifted && isARM &&
                  (fsData->armLoopH = DmGetResource('armc', 1) ) ) {
                fsData->armLoop = MemHandleLock( fsData->armLoopH );
                fsData->searchType = searchType;
                fsData->searchWordCt = searchWordCt;
                fsData->transliterateSearch = transliterateSearch;
                fsData->searchMode = ( UInt8 )searchMode;
                fsData->searchLanguage = ( UInt8 )searchLanguage;
                fsData->EndOfRecordCallbackARM = ByteSwap32( EndOfRecordCallback );
                fsData->wordMatchCachesARM[ 0 ] = PtrSwap32( fsData->wordMatchCaches[ 0 ] );
                fsData->wordMatchCachesARM[ 1 ] = PtrSwap32( fsData->wordMatchCaches[ 1 ] );
                fsData->wordCacheInfoARM.size =
                    ByteSwap32( wordCacheInfo.size );

                if ( 0 != wordCacheInfo.size ) {
                    /* This is stuff for ARM-based wordCache search */
                    fsData->totalIndexesARM = ByteSwap16( decWordInfo->totalIndexes );
                    for (i = 0; i <= decWordInfo->totalIndexes; i++) {
                         fsData->cachedRelNumSumARM[ i ] =
                             ByteSwap16( decDecoder->cachedRelNumSum[ i ] );
                         fsData->cachedTotalByteAccARM[ i ] =
                             ByteSwap32( decDecoder->cachedTotalByteAcc[ i ] );
                         if ( i < decWordInfo->totalIndexes ) {
                             fsData->wordLengthARM[ i ] =
                                 ByteSwap16( decWordInfo->wordIndex[i].wordLength );
                             fsData->wordCompressed[ i ] =
                                 decWordInfo->wordIndex[i].compressed;
                         }
                    }
                    fsData->decCompressedBufferARM =
                        PtrSwap32( decCompressedBuffer );
                    fsData->transliterateTableARM =
                        PtrSwap32( searchModeConvert->table );
                    fsData->UnknownWordCallbackARM =
                        ByteSwap32( UnknownWordCallbackWithWordCache );
                    fsData->wordCacheInfoARM.version =
                        ByteSwap16( wordCacheInfo.version );
                    fsData->wordCacheInfoARM.numChunks =
                        ByteSwap16( wordCacheInfo.numChunks );
                    for ( i = 0 ; i < wordCacheInfo.numChunks ; i++ )
                         fsData->wordCacheInfoARM.chunks[ i ] =
                             PtrSwap32( wordCacheInfo.chunks[ i ] );

                    for ( i = 0 ; i < searchWordCt ; i++ ) {
                         fsData->searchWordLengthsARM[ i ] =
                             ByteSwap16( searchWordLengths[ i ] );
                         fsData->searchWordsARM[ i ] =
                             PtrSwap32( searchWords[ i ] );
                    }
                }
                else {
                    fsData->UnknownWordCallbackARM =
                        ByteSwap32( UnknownWordCallbackWithWordCache );
                }
            }
            else {
                fsData->armLoop = NULL;
            }

        }
    }

  done:
    MemHandleUnlock(searchTextHandle);
    DecCloseDecoder(&decoder);
}

/* Does the verse match the search string? */

/* If in MULTIPLE_TERM search, use the saved search terms */

/* Returns offset of string in phrase mode, or of first search
   term in multiple term mode, -1 if not found. */
Int16 MatchVerse(Char * verseText, Char * searchText)
{
    Char *p0 = NULL;            /* NULL to stop compiler warning */
    UInt16 i;

//WinDrawChars(verseText,StrLen(verseText),0,0); SysTaskDelay(50);
//    if ( ! StrNCompare( verseText, "To them God", 48-37 ) &&
//        StrCompare( searchText, "hope of glory" ) )

    switch (searchType) {
        case SEARCH_PHRASE:
            p0 = StrStr(verseText, searchText);
            return (NULL == p0) ? -1 : (p0 - verseText);

#ifdef OPT_BOOLEAN
        case SEARCH_BOOLEAN:
            return ApplyPN(verseText, compiledSearch, 0) ? 0 : -1;
#endif

        case SEARCH_MULTIPLE_TERM:
            for (i = 0; i < searchWordCt; i++) {
                Char *p;

                p = StrStr(verseText, searchWords[i]);

                if (NULL == p) {
                    return -1;
                }

                if (i == 0)
                    p0 = p;
            }

            return p0 - verseText;
    }

    return -1;
}


void DecPurgeHeap(void)
{
    PurgeFastSearch();
}


// Free all memory used by Search
void CloseSearch()
{
    PurgeFastSearch();
#ifdef OPT_BOOLEAN
    DestroyPN(compiledSearch);
    DestroyPNCore(core);
    compiledSearch = NULL;
    core = NULL;
#endif
}

// void InnerLoopCallback()

// Handle the callback requested by fsData
// Note that most of the search time is spent in this routine.
void UnknownWordCallback( void )
{
    int i, j;
    unsigned char retval;
    UInt8 *callbackCachePosition;

    PROFILER_START( 3 );

    PROFILER_START( 12 );
    decWordNum = fsData->callbackWord;
    callbackCachePosition = CACHE_PTR(fsData, decWordNum);

    checkCompressedWordNum();  // this accounts for 44% of search time -- arpruss
    PROFILER_STOP( 12 );

    PROFILER_START( 13 );      // the rest of this accounts for 35% of search time

    for (j = 0; j < decRepeat; j++) {
        UInt8 *cachePosition;

        PROFILER_START( 9 );
        if (decByteShifted)
            readCompressed();
        else
            decWordNum = decCompressedBuffer[j];
        PROFILER_STOP( 9 );

        if (decWordNum > 0xFFF0)
            continue;

        cachePosition = CACHE_PTR(fsData, decWordNum);

        if (*cachePosition) {
            goto nextword;
        }

        PROFILER_START( 10 );
        getWordIndexLen();

        readWord();

        if (transliterateSearch)
            decWordLen = transliterate(decCharBuffer);
        PROFILER_STOP( 10 );

        PROFILER_START( 11 );
        if (searchWordCt == 1) {
            if (StrStr(decCharBuffer, searchWords[0]))
                *cachePosition = 3;
            else
                *cachePosition = 1;

            PROFILER_STOP( 11 );
            goto nextword;
        }
        PROFILER_STOP( 11 );

        retval = 1;

        PROFILER_START( 4 );
        switch (searchType) {
            case SEARCH_PHRASE:
                if (decWordLen >= searchWordLengths[0] &&
                    (!StrCompare
                        (&decCharBuffer[decWordLen -
                                searchWordLengths[0]], searchWords[0]
                        )
                    )
                    )
                    //|| !StrLen(searchWords[0])))
                    retval |= 2;

                for (i = 1; i < searchWordCt - 1; i++)
                    if (decWordLen == searchWordLengths[i] &&
                        !StrCompare(decCharBuffer, searchWords[i])
                        )
                        retval |= 1 << (i + 1);

                if (!StrNCompare
                    (decCharBuffer, searchWords[i], searchWordLengths[i]
                    )
                    )
                    retval |= 1 << (i + 1);
                break;

            case SEARCH_BOOLEAN:
            case SEARCH_MULTIPLE_TERM:
                for (i = 0; i < searchWordCt; i++) {
                    if (searchWordLengths[i] <= decWordLen &&
                        NULL != StrStr(decCharBuffer, searchWords[i])
                        )
                        retval |= 1 << (i + 1);
                }
                break;
        }

        PROFILER_STOP( 4 );

        *cachePosition = retval;

      nextword:
        *callbackCachePosition |= *cachePosition;
    }

    PROFILER_STOP( 13 );

    PROFILER_STOP( 3 );
}


// Handle the callback requested by fsData
// Note that most of the search time will be spent in this routine.
static void UnknownWordCallbackWithWordCache( void )
{
    int i, j;
    unsigned char retval;
    UInt8 *callbackCachePosition;

    PROFILER_START( 3 );

    PROFILER_START( 12 );
    decWordNum = fsData->callbackWord;
    callbackCachePosition = CACHE_PTR(fsData, decWordNum);

    if (decWordNum < 0xFFF0) {
        getWordIndexLen();

        if (decCompressed) {
            decRepeat = decWordLen / 2;
            if (decRepeat >= CompBufferLen)
                decRepeat = CompBufferLen - 1;
            GetDataFromWordCache( decWordIndex, (void*)decCompressedBuffer,
                decRepeat * 2 );
        } else {
            decRepeat = 1;
            decCompressedBuffer[0] = decWordNum;
        }
    } else {
        decRepeat = 1;
        decCompressedBuffer[0] = decWordNum;
    }
    decCompressedIndex = 0;

    PROFILER_STOP( 12 );

    PROFILER_START( 13 );      // the rest of this accounts for 35% of search time

    for (j = 0; j < decRepeat; j++) {
        UInt8 *cachePosition;

        PROFILER_START( 9 );
        if (decByteShifted) {
            decWordNum = decCompressedBuffer[decCompressedIndex];
            if (decByteShifted && decWordNum > 0x3FF0) {
                decWordNum |= 0xC000;
            }

            decCompressedIndex++;
        }
        else
            decWordNum = decCompressedBuffer[j];
        PROFILER_STOP( 9 );

        if (decWordNum > 0xFFF0)
            continue;

        cachePosition = CACHE_PTR(fsData, decWordNum);

        if (*cachePosition) {
            goto nextword;
        }

        PROFILER_START( 10 );
        getWordIndexLen();

        GetDataFromWordCache(decWordIndex, decCharBuffer, decWordLen);
        decCharBuffer[decWordLen] = 0;

        if (transliterateSearch)
            decWordLen = transliterate(decCharBuffer);
        PROFILER_STOP( 10 );

        PROFILER_START( 11 );
        if (searchWordCt == 1) {
            if (StrStr(decCharBuffer, searchWords[0]))
                *cachePosition = 3;
            else
                *cachePosition = 1;

            PROFILER_STOP( 11 );
            goto nextword;
        }
        PROFILER_STOP( 11 );

        retval = 1;

        PROFILER_START( 4 );
        switch (searchType) {
            case SEARCH_PHRASE:
                if (decWordLen >= searchWordLengths[0] &&
                    (!StrCompare
                        (&decCharBuffer[decWordLen -
                                searchWordLengths[0]], searchWords[0]
                        )
                    )
                    )
                    //|| !StrLen(searchWords[0])))
                    retval |= 2;

                for (i = 1; i < searchWordCt - 1; i++)
                    if (decWordLen == searchWordLengths[i] &&
                        !StrCompare(decCharBuffer, searchWords[i])
                        )
                        retval |= 1 << (i + 1);

                if (!StrNCompare
                    (decCharBuffer, searchWords[i], searchWordLengths[i]
                    )
                    )
                    retval |= 1 << (i + 1);
                break;

            case SEARCH_BOOLEAN:
            case SEARCH_MULTIPLE_TERM:
                for (i = 0; i < searchWordCt; i++) {
                    if (searchWordLengths[i] <= decWordLen &&
                        NULL != StrStr(decCharBuffer, searchWords[i])
                        )
                        retval |= 1 << (i + 1);
                }
                break;
        }

        PROFILER_STOP( 4 );

        *cachePosition = retval;

      nextword:
        *callbackCachePosition |= *cachePosition;
    }

    PROFILER_STOP( 13 );

    PROFILER_STOP( 3 );
}


void EndOfRecordCallback()
{
    FullReaderPtr recordReader = UINT_TO_PTR(fsData->verseReader);
    if (recordReader->charIndex >= recordReader->recordSize) {

        /*
         * arpruss 07/21/2005: This is relatively rare, so
         * we can afford a function call to save code space.
         */
        FrdNextRecord(recordReader);
        fsData->recordPtr = PTR_TO_UINT(recordReader->recordPtr);
    } else {
        char str[80];

        StrPrintF
            (str,
            "Bizarre refill callback! %d", recordReader->charIndex);
        debugmsg(str);
    }
}

// The ARM optimizable Inner Loop of CheckVerse()
#define READCHAR( x ) { \
        if ( recordReader->charIndex >= recordReader->recordSize ) { \
            EndOfRecordCallback(); \
        } \
        x = recordReader->recordPtr[recordReader->charIndex++]; \
    }

static void SECT1 InnerLoop(FastSearchDataType * args)
{
    Boolean addWord;
    int i;
    UInt16 tmp;
    UInt32 value;
    FullReaderPtr recordReader = UINT_TO_PTR(args->verseReader);
    void (*UnknownWord)( void );

    if ( 0 != wordCacheInfo.size &&
         wordCacheInfo.version == decDecoder->version ) {
        UnknownWord = UnknownWordCallbackWithWordCache;
    }
    else {
        UnknownWord = UnknownWordCallback;
    }

    addWord = true;

    for (i = 0; i < args->verseLength; i++) {
        UInt8 cacheValue;

        if (args->byteShifted) {
            switch (args->shift) {
                case 0:
                    READCHAR(args->valueBuffer[0]);
                    READCHAR(args->valueBuffer[1]);
                    args->valueBuffer[2] = 0;
                    value = (UInt32) args->valueBuffer[0] << 6 |
                        (UInt32) args->valueBuffer[1] >> 2;
                    args->shift = (0 + 1) & 3;
                    break;

                case 1:
                    args->valueBuffer[0] = args->valueBuffer[1];
                    READCHAR(args->valueBuffer[1]);
                    READCHAR(args->valueBuffer[2]);
                    value = (UInt32) args->valueBuffer[0] <<
                        12 |
                        (UInt32) args->valueBuffer[1] <<
                        4 | args->valueBuffer[2] >> 4;
                    args->shift = (1 + 1) & 3;
                    break;

                case 2:
                    args->valueBuffer[0] = args->valueBuffer[2];
                    READCHAR(args->valueBuffer[1]);
                    READCHAR(args->valueBuffer[2]);
                    value = (UInt32) args->valueBuffer[0] <<
                        10 |
                        (UInt32) args->valueBuffer[1] <<
                        2 | args->valueBuffer[2] >> 6;
                    args->shift = (2 + 1) & 3;
                    break;

                case 3:
                    args->valueBuffer[0] = args->valueBuffer[2];
                    READCHAR(args->valueBuffer[1]);
                    args->valueBuffer[2] = 0;
                    value = (UInt32) args->valueBuffer[0] << 8 |
                        (UInt32) args->valueBuffer[1];
                    args->shift = (args->shift + 1) & 3;
                    break;
                default:
                    value = 0;
            }
            value = value & 0x3FFF;
            if (value > 0x3FF0)
                value |= 0xC000;
        } else {
            READCHAR(tmp);
            READCHAR(value);
            value |= tmp << 8;
        }

        if (value > 0xFFF0) {
            args->currentMatchMask = 0xFF;
            return;
        }

        if (value < args->minWord)
            continue;

        cacheValue = *CACHE_PTR(args, value);
        if (!cacheValue) {
            args->callbackWord = value;
            UnknownWord();
            cacheValue = *CACHE_PTR(args, value);
        }

        args->currentMatchMask |= cacheValue;

        if (args->currentMatchMask == 0xff) {

            //args->stopped = i;
            return;
        }
    }
}

// Boolean CheckVerse(DecoderPtr decoder, FullReaderPtr recordReader,
//                    UInt32 verseStart, UInt16 verseLength)

// Check to see if this verse should be searched using StrStr.
Boolean CheckVerse
    (DecoderPtr decoder,
    FullReaderPtr recordReader, UInt32 verseStart, UInt16 verseLength) {

    if (!fsValid)
        return true;

    PROFILER_START( 0 );

    // InnerLoopCallback() needs these
    decDecoder = decoder;
    decWordInfo = decoder->wordInfo;
    decWordReader = &decoder->wordReader;
    beginWord();

    // Set up the record reader properly
    decVerseReader = recordReader;
    decVerseStart = verseStart;
    decByteShifted = decoder->byteShifted;
    beginVerse();

    // Set up fsData data structure
    fsData->shift = decShift;
    fsData->verseReader = PTR_TO_UINT(decVerseReader);
    fsData->verseLength = verseLength;
    fsData->currentMatchMask = fsData->wordMatchMask;
    MemMove(fsData->valueBuffer, decValueBuffer, 3);

#ifdef USE_ARM_SEARCH
    /*
     * arpruss: May 8, 2004: for byte shifted texts, use 68K search
     */
    PROFILER_START( 7 );
    if (fsData->armLoop != NULL) {
        fsData->recordPtr = PTR_TO_UINT(recordReader->recordPtr);
        PROFILER_START( 8 );
        PceNativeCall(fsData->armLoop, fsData);
        PROFILER_STOP( 8 );
    } else
#endif
    {
        InnerLoop(fsData);
    }
    PROFILER_STOP( 7 );
    endVerse();
    endWord();

    PROFILER_STOP( 0 );

    return fsData->currentMatchMask == 0xff;
}


