/*
This software and its source code is in the Public Domain.
Use at your own risk.

FixField fixes a problem with some recent PalmOS PDAs that
do not allow you to start typing in some text fields
immediately, but require an extra tap.  To install,
just hotsync FixField. You can run it to turn on and
off.  Turn off before deleting.
*/

#ifdef ARM
#include <Standalone.h>
#define AlmSetAlarm AlmSetAlarm68K
#endif
#include <PalmOS.h>

#include "palmprofapp.h"
#include "resident.h"

#ifdef ARM
#undef AlmSetAlarm
  STANDALONE_CODE_RESOURCE_ID( armResident );
# include "stubs.h"
# define ARG68K( x )
# define ARG68K1( x )
# define ARM16( x )  ( UInt16 )( x )
# undef RESIDENT
# define RESIDENT
extern Err KALTimerSet(UInt32 timerID, UInt32 milliseconds);
#else
# define ARG68K( x ) x,
# define ARG68K1( x ) x
# define ARM16( x )  ( ( ( UInt16 )( x ) << 8 ) | ( ( UInt16 )( x ) >> 8 ) )
#endif

RESIDENT void AlarmHandler( void* data )
{
    UInt32 i;
    UInt32 maxChunk;
    UInt32 value;
    Boolean someChunkIsActive;

    if ( errNone != FtrGet( profilerCreator, FTR_PROFILER_RUNNING, &value ) )
        value = 0;

    value++;

    FtrSet( profilerCreator, FTR_PROFILER_RUNNING, value );

    someChunkIsActive = false;

    if ( errNone == FtrGet( profilerCreator, FTR_PROFILER_MAX_CHUNK, &maxChunk ) ) {
        for ( i = 0 ; i <= maxChunk ; i++ ) {
             Err    err;

             if ( errNone == FtrGet( profilerCreator, i, &value ) ) {
                 someChunkIsActive = true;
                 err = FtrGet( profilerCreator, FTR_PROFILER_COUNT_START + i, &value );
                 if ( err == errNone ) {
                     value++;
                 }
                 else {
                     value = 1;
                 }
                 FtrSet( profilerCreator, FTR_PROFILER_COUNT_START + i, value );
             }
        }
    }

    if ( someChunkIsActive ) {
       Err err;

       err = FtrGet( profilerCreator, FTR_PROFILER_TOTAL, &value );
       if ( err == errNone ) {
           value++;
       }
       else {
           value = 1;
       }
       FtrSet( profilerCreator, FTR_PROFILER_TOTAL, value );
    }

#ifdef ARM
    if ( errNone == FtrGet( profilerCreator, FTR_PROFILER_TIMER_ID, &value ) ) {
        Err err;
        UInt32 resolution;

        err = FtrGet( profilerCreator, FTR_PROFILER_RESOLUTION, &resolution );
        if ( err != errNone || resolution == 0 )
            resolution = PROFILER_DEFAULT_RESOLUTION;
        KALTimerSet( value, resolution );
    }
#else
    AlmSetProcAlarm( AlarmHandler, 0, TimGetSeconds() + 1 );
#endif
}


#ifdef ARM
STUB_FtrGet
STUB_FtrSet
STUB_AlmSetAlarm
STUB_TimGetSeconds
STUB_SysRandom
STUB_WinDrawPixel
STUB_KALTimerSet
#endif

