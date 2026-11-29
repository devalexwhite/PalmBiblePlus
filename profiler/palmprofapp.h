/*
This software and its source code is in the Public Domain.
Use at your own risk.

FixField fixes a problem with some recent PalmOS PDAs that
do not allow you to start typing in some text fields
immediately, but require an extra tap.  To install,
just hotsync FixField. You can run it to turn on and
off.  Turn off before deleting.
*/


#ifndef _PALMPROFAPP_H
#define _PALMPROFAPP_H

#include "palmprof_Res.h"
#include "sects.h"
#include "resident.h"

#include "palmprof.h"

#define Get( f ) ( ( errNone == FtrGet( appCreator, ( f ), &( tempValue ) ) ) ? tempValue : 0 )
#define Set( f, v ) FtrSet( appCreator, ( f ), ( UInt32 )( v ) )

#define MemZero( p, s ) MemSet( ( p ), ( s ), 0 )

#endif
