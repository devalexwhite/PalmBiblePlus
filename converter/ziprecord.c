#include <stdio.h>
#include <malloc.h>
#ifndef __GNUCC__
#define ZLIB_WINAPI
#endif
#include "zlib.h"

#define MIN_COMPRESSION 4 /* percent */

#define ZIP_MAX_SIZE 65000

#define ZIP_MAGIC1 0x6EA8C263
#define ZIP_MAGIC2 0x217BAB04

typedef struct {
    unsigned int magic1;
    unsigned int magic2;
    unsigned int uncompressedSize;
    unsigned int compressedSize;
} ZippedHeader;

void Fatal( char* s )
{
    fprintf( stderr, "Fatal error: %s\n", s );
    exit( 4 );
}

int main( int argc, char** argv )
{
    char inBuf[ ZIP_MAX_SIZE ];
    FILE* in;
    FILE* out;
    char* outBuf;
    int inSize;
    int outSize;
    z_stream zs;

    in = fopen( argv[ 1 ], "rb" );
    if ( in == NULL )
        Fatal( "Cannot open input file." );
    out = fopen( argv[ 2 ], "wb" );
    if ( out == NULL )
        Fatal( "Cannot open output file." );

    inSize = fread( inBuf , 1, ZIP_MAX_SIZE, in );

    if ( inSize < 0 ) {
        Fatal( "Cannot read input file." );
    }

    outBuf = malloc( inSize * 3 / 2 );

    if ( outBuf == NULL )
        Fatal( "Out of memory." );

    memset( &zs, 0, sizeof( zs ) );

    zs.next_in = inBuf;
    zs.avail_in = inSize;
    zs.next_out = outBuf;
    zs.avail_out = inSize * 3 / 2;

    if ( Z_OK != deflateInit( &zs, 9 ) ) {
        free( outBuf );
        Fatal( "Error initializing zlib." );
    }

    if ( Z_STREAM_END != deflate( &zs, Z_FINISH ) ) {
        free( outBuf );
        Fatal( "Error compressing." );
    }

    outSize = ( char* )zs.next_out - outBuf;

    if ( inSize - ( inSize * MIN_COMPRESSION / 100 ) < outSize + sizeof( ZippedHeader ) ) {
        fwrite( inBuf, 1, inSize, out );
    }
    else {
        ZippedHeader h;

        h.magic1 = htonl( ZIP_MAGIC1 );
        h.magic2 = htonl( ZIP_MAGIC2 );
        h.uncompressedSize   = htonl( inSize );
        h.compressedSize     = htonl( outSize );
        fwrite( &h, sizeof( h ), 1, out );
        fwrite( outBuf, 1, outSize, out );
    }

    free( outBuf );
    fclose( in );
    fclose( out );
}
