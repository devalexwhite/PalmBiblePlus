#ifndef _FASTSEARCH_H
#define _FASTSEARCH_H

#define CompBufferLen       32   /* must be even */
#define CharBufferLen       128

#define MAX_INDEXES  100

#define WORD_CACHE_MAX_CHUNKS     15
#define WORD_CACHE_CHUNK_SIZE   64000u /* must be at least about 1K and divisible by 2 */

#define searchModeListSz 4
typedef struct SearchModeConvert_t {
    UInt32 offset;
    UInt32 convert;
    Char table[(searchModeListSz - 1) * 256];
} SearchModeConvertType;


typedef enum {
    SEARCH_PHRASE = 0,
    SEARCH_MULTIPLE_TERM = 1,
    SEARCH_BOOLEAN = 2
} SearchType;

typedef struct {
    UInt32  size;
    void*   chunks[ WORD_CACHE_MAX_CHUNKS ];
    UInt16  version;
    UInt16  numChunks;
} WordCacheInfo;  /* size of this must be divisible by 4 */


// data marked ARM uses ARM byte order
// please ensure proper packing!
typedef struct FastSearchDataType_t {
    void*  armLoop;
    MemHandle armLoopH;
    UInt32 UnknownWordCallbackARM;
    UInt32 EndOfRecordCallbackARM;
    UInt32 verseReader;         // FullRecordPtr (decVerseReader)
    UInt32 recordPtr;

    WordCacheInfo wordCacheInfoARM;

    UInt8 *wordMatchCachesARM[ 2 ];
    UInt8 *wordMatchCaches[ 2 ];
    Char* searchWordsARM[ 7 ];
    Char* transliterateTableARM;

    UInt16* decCompressedBufferARM;

    UInt32 cachedTotalByteAccARM[MAX_INDEXES + 1];

    UInt16 wordLengthARM[MAX_INDEXES];
    UInt16 searchWordLengthsARM[ 7 ];
    UInt16 minWord;
    UInt16 cachedRelNumSumARM[MAX_INDEXES + 1];
    UInt16 totalIndexesARM;

    UInt16 stopped;
    UInt16 callbackWord;        // decWordNum
    UInt16 verseLength;         // verseLength param to CheckVerse
    UInt16 shift;
    Boolean wordCompressed[MAX_INDEXES];
    Boolean byteShifted;
    Boolean notAligned;
    UInt8   searchType;
    UInt8   searchWordCt;
    UInt8   searchMode;
    Boolean transliterateSearch;
    UInt8   searchLanguage;

    UInt8 wordMatchMask;        // bitmask. 1 in any unused word.
    UInt8 currentMatchMask;     // current bitmask
    UInt8 valueBuffer[3];       // decValueBuffer
    Char decCharBuffer[CharBufferLen];
} FastSearchDataType;

#endif
