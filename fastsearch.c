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

#include <Standalone.h>
#include <PalmOS.h>
#include <PceNativeCall.h>      //Josh Little, 03-28-2004: this is a standard header and should be in angle brackets
#include "endianutils.h"
#include "languages.h"
#include "profiler/palmprof.h"

#define PTR_TO_UINT(x)    (((char *)(x)) - ((char *)0))
#define UINT_TO_PTR(x)    ((void *)(((char *)0) + (x)))

#include "fastsearch.h"

#define CACHE_PTR( x ) \
    ( wordMatchCaches[ ( UInt16 )( x ) >> 15 ] + ( ( x ) & 0x7FFF ) )

typedef struct FullReaderType_t {
    UInt16 version;
    UInt16 recordSize;

    UInt16 minRecord;
    UInt16 maxRecord;

    UInt16 recordIndex;
    UInt16 charIndex;

    UInt8 *recordPtr;
} FullReaderType;
typedef FullReaderType *FullReaderPtr;

//#define DEBUGNUM(x) { args->callbackType = ByteSwap16(CALLBACK_DEBUG); args->callbackWord = ByteSwap16(x); call68KFuncP(emulStateP, ByteSwap32(args->callbackFunction), args, 0); }

#define DEBUGNUM(x) 1;

//#define READCHAR(x) { DEBUGNUM(20); if (ByteSwap16(recordReader->charIndex) >= recordSize) { DEBUGNUM(21); args->callbackType = ByteSwap16(CALLBACK_END_OF_RECORD); DEBUGNUM(22); call68KFuncP(emulStateP, ByteSwap32(args->callbackFunction), args, 0); DEBUGNUM(23); recordPtr = UINT_TO_PTR(ByteSwap32(args->recordPtr)); DEBUGNUM(24); } DEBUGNUM(25); x = recordPtr[ByteSwap16(recordReader->charIndex)]; DEBUGNUM(26); recordReader->charIndex = ByteSwap16(ByteSwap16(recordReader->charIndex)+1); DEBUGNUM(27);}


#define READCHAR(x) { \
    if ( charIndex >= recordSize) { \
        recordReader->charIndex = ByteSwap16((UInt16)charIndex); \
        call68KFuncP(emulStateP, args->EndOfRecordCallbackARM, args, 0); \
        charIndex = ByteSwap16(recordReader->charIndex); \
        recordPtr = UINT_TO_PTR(ByteSwap32(args->recordPtr)); \
    } \
    x = recordPtr[charIndex]; \
    charIndex++; \
}

static void CheckUnknownWordWithWordCache( FastSearchDataType* d,
       UInt8** wordMatchCaches, UInt32 decWordNum );

unsigned long NativeFunction(const void *emulStateP, void *userData68KP,
    Call68KFuncType * call68KFuncP)
{
    FastSearchDataType *args = (FastSearchDataType *) userData68KP;
    Int32 i;
    UInt32 tmp;
    UInt32 verseLength;
    UInt32 value;
    FullReaderPtr recordReader = UINT_TO_PTR(ByteSwap32(args->verseReader));
    UInt8 *recordPtr = UINT_TO_PTR(ByteSwap32(args->recordPtr));
    UInt32 charIndex = ByteSwap16(recordReader->charIndex);
    UInt8 *wordMatchCaches[2];
    UInt32 recordSize;
    UInt32 minWord;
    UInt32 mask;

    PROFILER_START( 1 );

    recordSize = ByteSwap16(recordReader->recordSize);

    wordMatchCaches[0] = args->wordMatchCachesARM[0];
    wordMatchCaches[1] = args->wordMatchCachesARM[1];

    minWord = ByteSwap16(args->minWord);

    verseLength = ByteSwap16(args->verseLength);
    
    mask = args->currentMatchMask;

    for (i = verseLength; i; i--) {
        UInt32 cacheValue;

        READCHAR(tmp);
        READCHAR(value);
        value |= tmp << 8;

        if (value > 0xFFF0) {
            mask = 0xFF;
            goto done;
        }

        if (value < minWord) {
            continue;
        }

        cacheValue = *CACHE_PTR(value);

        if (!cacheValue) {
            if ( args->wordCacheInfoARM.size != 0 ) {
                CheckUnknownWordWithWordCache( args, wordMatchCaches, value );
            }
            else
            {
                args->callbackWord = ByteSwap16(value);
                call68KFuncP(emulStateP, args->UnknownWordCallbackARM, args, 0);
            }
            cacheValue = *CACHE_PTR(value);
        }
        mask |= cacheValue;
    }

  done:
    args->currentMatchMask  = (UInt8)mask;
    recordReader->charIndex = ByteSwap16((UInt16)charIndex);
    PROFILER_STOP( 1 );
    return 0;
}
#if 1

static inline void memcpy( UInt8* p, UInt8* q, UInt32 size )
{
    while ( size-- )
        *p++ = *q++;
}


static inline Boolean strsame( Char* p, Char* q )
{
    while ( *p ) {
        if ( *p != *q )
            return false;
        p++;
        q++;
    }
    return *q == 0;
}


static inline Boolean strnsame( Char* p, Char* q, UInt32 n )
{
    while ( n-- ) {
        if ( *p != *q )
            return false;
        if ( *p == 0 )
            return true;
        p++;
        q++;
    }

    return true;
}



#if 0
static UInt32 strlen( Char* p )
{
    UInt32 n;

    n = 0;

    while ( *p++ )
        n++;

    return n;
}
#endif



static inline Boolean havesubstring( Char* p, UInt32 pLen, Char* q, UInt32 qLen )
{
    UInt32 i;
    Char   first;

    if ( qLen == 0 )
        return true;

    first = *q;

    for ( i = 0 ; i + qLen <= pLen ; i++ )
         if ( p[ i ] == first && strnsame( q + 1, p + i + 1, qLen - 1 ) )
             return true;

    return false;
}


static void GetDataFromWordCache( FastSearchDataType* d, UInt32 offset, UInt8* out, UInt32 count )
{
    UInt32 chunk;
    UInt32 chunkPosition;

    chunkPosition = offset % WORD_CACHE_CHUNK_SIZE;

    if ( chunkPosition + count <= WORD_CACHE_CHUNK_SIZE ) {
        memcpy( out, d->wordCacheInfoARM.chunks[ offset / WORD_CACHE_CHUNK_SIZE ] +
                          chunkPosition, count );
        return;
    }

    chunk = offset / WORD_CACHE_CHUNK_SIZE;

    while ( 0 < count ) {
        UInt32 toCopy;

        toCopy = WORD_CACHE_CHUNK_SIZE - chunkPosition;

        if ( count < toCopy )
            toCopy = count;

        memcpy( out, d->wordCacheInfoARM.chunks[ offset / WORD_CACHE_CHUNK_SIZE ]
                          + chunkPosition, toCopy );
        out += toCopy;
        chunk++;
        chunkPosition = 0;
        count        -= toCopy;
    }
}



static inline UInt16 transliterate(FastSearchDataType* d, char *buffer)
{
    unsigned char *in = buffer;
    char *tab;

    if (d->searchLanguage == RenLangHebrew) {
        unsigned char *out = buffer;

        tab = &d->transliterateTableARM[2 * 256];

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

    if (d->searchLanguage == RenLangGreek) {
        tab = &d->transliterateTableARM[1 * 256];
    } else {
        tab = &d->transliterateTableARM[0 * 256];
    }

    while (*in) {
        *in = tab[*in];
        in++;
    }

    *in = 0;
    return in - (unsigned char *) buffer;
}

static inline void getWordIndexLen( FastSearchDataType* d,
    UInt32 decWordNum, UInt32* decWordLenP, UInt32* decWordIndexP,
    Boolean* decCompressedP )
{
    UInt32 i;
    UInt32 relNum;
    UInt32 totalIndexes;

    relNum = decWordNum - 1;

    totalIndexes = d->totalIndexesARM;

    for (i = 0; i < totalIndexes ; i++) {
        if (relNum < d->cachedRelNumSumARM[i + 1]) {
            *decWordLenP = d->wordLengthARM[i];
            *decWordIndexP =
                d->cachedTotalByteAccARM[i] + (relNum -
                d->cachedRelNumSumARM[i]) * (*decWordLenP);
            *decCompressedP = d->wordCompressed[i];
            return;
        }
    }

    *decWordLenP    = *decWordIndexP = 0;
    *decCompressedP = d->wordCompressed[i - 1];
}

// Handle the callback requested by fsData
// Note that most of the search time will be spent in this routine.
static void CheckUnknownWordWithWordCache( FastSearchDataType* d,
       UInt8** wordMatchCaches, UInt32 decWordNum )
{
    Int32 i, j;
    UInt32 retval;
    UInt8 *callbackCachePosition;
    UInt32 decWordLen;
    Char*  decCharBuffer;
    UInt16* decCompressedBuffer;
    Boolean decCompressed;
    UInt32  decRepeat;
    UInt32  decWordIndex;
    UInt32  decCompressedIndex;

    decCharBuffer = d->decCharBuffer;
    decCompressedBuffer = d->decCompressedBufferARM;
    decCompressed = false;

    PROFILER_START( 3 );//43%

    PROFILER_START( 12 );//5%
    callbackCachePosition = CACHE_PTR(decWordNum);

    if (decWordNum < 0xFFF0) {
        getWordIndexLen( d, decWordNum, &decWordLen, &decWordIndex, &decCompressed );

        if (decCompressed) {
            decRepeat = decWordLen / 2;
            if (decRepeat >= CompBufferLen)
                decRepeat = CompBufferLen - 1;
            GetDataFromWordCache( d, decWordIndex, (void*)decCompressedBuffer,
                decRepeat * 2 );
            for ( i = 0 ; i < decRepeat ; i++ )
                 decCompressedBuffer[ i ] = ByteSwap16( decCompressedBuffer[ i ] );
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

    PROFILER_START( 13 );//21%

    for (j = 0; j < decRepeat; j++) {
        UInt8 *cachePosition;

        decWordNum = decCompressedBuffer[j];

        if (decWordNum > 0xFFF0)
            continue;

        cachePosition = CACHE_PTR(decWordNum);

        if (*cachePosition) {
            goto nextword;
        }

        PROFILER_START( 10 );//3%
        if ( decCompressed ) {
            Boolean ignore;
            getWordIndexLen( d, decWordNum, &decWordLen, &decWordIndex,
                &ignore );
        }

        GetDataFromWordCache(d, decWordIndex, decCharBuffer, decWordLen);
        decCharBuffer[decWordLen] = 0;

        if (d->transliterateSearch)
            decWordLen = transliterate(d, decCharBuffer);
        PROFILER_STOP( 10 );

        PROFILER_START( 11 );//3%
        if (d->searchWordCt == 1) {
            if (havesubstring(decCharBuffer, decWordLen, d->searchWordsARM[0],
                    d->searchWordLengthsARM[0]))
                *cachePosition = 3;
            else
                *cachePosition = 1;

            PROFILER_STOP( 11 );
            goto nextword;
        }
        PROFILER_STOP( 11 );

        retval = 1;

        PROFILER_START( 4 );
        switch (d->searchType) {
            case SEARCH_PHRASE:
                if (decWordLen >= d->searchWordLengthsARM[0] &&
                    (!strsame
                        (&decCharBuffer[decWordLen -
                                d->searchWordLengthsARM[0]], d->searchWordsARM[0]
                        )
                    )
                    )
                    //|| !StrLen(d->searchWordsARM[0])))
                    retval |= 2;

                for (i = 1; i < d->searchWordCt - 1; i++)
                    if (decWordLen == d->searchWordLengthsARM[i] &&
                        strsame(decCharBuffer, d->searchWordsARM[i])
                        )
                        retval |= 1 << (i + 1);

                if (strnsame
                    (decCharBuffer, d->searchWordsARM[i], d->searchWordLengthsARM[i]
                    )
                    )
                    retval |= 1 << (i + 1);
                break;

            case SEARCH_BOOLEAN:
            case SEARCH_MULTIPLE_TERM:
                for (i = 0; i < d->searchWordCt; i++) {
                    if (d->searchWordLengthsARM[i] <= decWordLen &&
                        havesubstring(decCharBuffer, decWordLen, 
                            d->searchWordsARM[i], d->searchWordLengthsARM[i])
                        )
                        retval |= 1 << (i + 1);
                }
                break;
        }

        PROFILER_STOP( 4 );

        *cachePosition = ( UInt8 )retval;

      nextword:
        *callbackCachePosition |= *cachePosition;
    }

    PROFILER_STOP( 13 );

    PROFILER_STOP( 3 );
}

#endif

#ifdef PROFILER
#include "profiler/stubs.h"
STUB_FtrSet
STUB_FtrUnregister
#endif
