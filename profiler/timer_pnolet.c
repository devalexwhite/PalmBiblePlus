/*
This software and its source code is in the Public Domain.
Use at your own risk.
*/

#ifndef PNOLET
#define PNOLET
#endif
#include <Standalone.h>
#include <PalmOS.h>
#include <PceNativeCall.h>
#include "resident.h"
#include "palmprofapp.h"
#include "palmprof_Res.h"
#include "stubs.h"

#define MAX_HANDLER_SIZE 65535

STANDALONE_CODE_RESOURCE_ID( armSetTimer );

extern Err KALTimerSet(UInt32 timerID, UInt32 milliseconds);
void HALInvalidateICache( void* address, UInt32 size );
typedef void (*KALTimerProcPtr)(void *userDataP);
extern Err KALTimerCreate(UInt32 *timerIDP, UInt32 tag,
		KALTimerProcPtr timerCallback, void *timerParamP);
extern Err KALTimerDelete(UInt32 timerID);
extern Err KALTimerSet(UInt32 timerID, UInt32 milliseconds);
static void Flush( void* p, UInt32 size );

UInt32 SetAlarm
    (
    const void*      emulStateP,
    void*            userData68KP,
    Call68KFuncType* call68KFuncP
    )
{
    AlarmArguments* args;
    UInt32          value;

    args = userData68KP;

    if ( args->time == 0 ) {
        if ( errNone == FtrGet( profilerCreator, FTR_PROFILER_TIMER_ID, &value ) ) {
            KALTimerDelete( value );
        }
        return errNone;
    }

    Flush( (void*)SWAP32( args->function ), 65534 );
    if ( errNone == KALTimerCreate( &value, SWAP32( args->ref ),
                        (void*)SWAP32( args->function ), NULL ) ) {
        FtrSet( profilerCreator, FTR_PROFILER_TIMER_ID, value );
        KALTimerSet( value, PROFILER_DEFAULT_RESOLUTION );
        return errNone;
    }

    return 1;
}



static void Flush( void* p, UInt32 size )
{
    UInt32 deviceID;
    UInt32 companyID;
    Err    err;

    err = FtrGet( sysFtrCreator, sysFtrNumOEMDeviceID, &deviceID );

    if ( err == errNone )
        err = FtrGet( sysFtrCreator, sysFtrNumOEMCompanyID, &companyID );

    if ( err == errNone && companyID == 'palm' && deviceID == 'Frg1' /* Tungsten T */ ) {
        asm( "mov    r0,#0" );
        asm( "mcr    p15,0,r0,c7,c10,4" );
        asm( "mcr    p15,0,r0,c7,c7,0" );
    }
    else {
        HALInvalidateICache( p, size );
    }
}


STUB_HALInvalidateICache
STUB_KALTimerSet
STUB_KALTimerDelete
STUB_KALTimerCreate
STUB_FtrSet
STUB_FtrGet
