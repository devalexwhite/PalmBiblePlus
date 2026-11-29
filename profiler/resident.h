/*
This software and its source code is in the Public Domain.
Use at your own risk.
*/


#ifndef _RESIDENT_H
#define _RESIDENT_H

typedef struct {
    Boolean unused;
} ResidentData;

typedef struct {
    UInt32 function;
    UInt32 ref;
    UInt32 time;
} AlarmArguments;

#define SWAP16(x) ( ( (UInt16)(x) << 8 ) | ( (UInt16)(x) >> 8 ) )
#define SWAP32( x ) ( ( ( x ) >> 24 ) | ( ( ( x ) & 0x00FF0000l ) >> 8 ) | ( ( ( x ) & 0x0000FF00l ) << 8 ) |  ( ( x ) << 24 ) )

#endif

