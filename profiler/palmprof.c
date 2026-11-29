/*
This software and its source code is in the Public Domain.
Use at your own risk.

palmprof fixes a problem with some recent PalmOS PDAs that
do not allow you to start typing in some text fields
immediately, but require an extra tap.  To install,
just hotsync palmprof. You can run it to turn on and
off.  Turn off before deleting.
*/

#include <PalmOS.h>
#include <PceNativeCall.h>
#include <VFSMgr.h>
#include "palmprofapp.h"
#include "palmprof_Res.h"

UInt16 launchCode;

typedef struct {
    Boolean unused;
} PreferenceType;


MemHandle panelIDsH = NULL;
SysDBListItemType* panelData;
Char** panelNames = NULL;
UInt16 panelCount = 0;


static void InstallResident( Boolean state );


PreferenceType pref;


UInt16 FindVolume( void )
{
    UInt32        iterator;
    UInt16        vol;

    iterator = vfsIteratorStart;

    while ( iterator != vfsIteratorStop ) {
       if ( errNone == VFSVolumeEnumerate( &vol, &iterator ) ) {
           return vol;
       }
    }

    return 0;
}



UInt32 GetTotal( void )
{
    Err err;
    UInt32 value;

    err = FtrGet( profilerCreator, FTR_PROFILER_TOTAL, &value );
    
    if ( err == errNone )
        return value;
    else
        return 0;
}



UInt32 GetRunning( void )
{
    Err err;
    UInt32 value;

    err = FtrGet( profilerCreator, FTR_PROFILER_RUNNING, &value );

    if ( err == errNone )
        return value;
    else
        return 0;
}



Char* DumpData( void )
{
    UInt16 vol;
    UInt16 i;
    static Char fileName[ 80 ];
    DateTimeType dt;
    UInt16 len;
    UInt32 total;
    FileRef fileRef;
    Char line[ 120 ];
    UInt32 size;
    UInt32 did;
    Err    err;

    vol = FindVolume();

    if ( ! vol )
        return NULL;
        
    TimSecondsToDateTime( TimGetSeconds(), &dt );

    StrCopy( fileName, "/prof-" );
    DateToAscii( dt.month, dt.day, dt.year, dfYMDLongWithDot, fileName + StrLen( fileName ) );
    len = StrLen( fileName );
    fileName[ len ] = '-';
    TimeToAscii( dt.hour, dt.minute, tfDot24h, fileName + len + 1 );
    len = StrLen( fileName );
    fileName[ len++ ] = '.';
    fileName[ len++ ] = ( dt.second / 10 ) + '0';
    fileName[ len++ ] = ( dt.second % 10 ) + '0';
    fileName[ len++ ] = '.';
    fileName[ len++ ] = 't';
    fileName[ len++ ] = 'x';
    fileName[ len++ ] = 't';
    fileName[ len++ ] = 0;

    VFSFileCreate( vol, fileName );

    err = VFSFileOpen( vol, fileName, vfsModeWrite, &fileRef );

    if ( err != errNone ) {
        return NULL;
    }

    total = GetTotal();

    for ( i = 0 ; i < PROFILER_MAX_CHUNKS ; i++ ) {
         Err err;
         UInt32 value;

         err = FtrGet( profilerCreator, FTR_PROFILER_COUNT_START + i, &value );

         if ( err == errNone ) {
             StrPrintF( line, "%u : %lu hits (%lu.%lu%lu%%)\n",
                 i, value, 100 * value / total, ( 1000 * value / total ) % 10,
                 ( 10000 * value / total ) % 10 );
             size = StrLen( line );
             VFSFileWrite( fileRef, size, line, &did );
         }
    }

    StrPrintF( line, "Total hits %lu\n", total );
    size = StrLen( line );
    VFSFileWrite( fileRef, size, line, &did );

    VFSFileClose( fileRef );

    return fileName;
}


UInt16 GetObjectIndex( UInt16 id )
{
    return FrmGetObjectIndex( FrmGetActiveForm(), id );
}


void* GetObjectPtr( UInt16 id )
{
    return FrmGetObjectPtr( FrmGetActiveForm(), GetObjectIndex( id ) );
}



void Show( UInt16 id, Boolean state )
{
    UInt16 index = GetObjectIndex( id );

    if ( state )
        FrmShowObject( FrmGetActiveForm(), index );
    else
        FrmHideObject( FrmGetActiveForm(), index );
    if ( FrmGetObjectType( FrmGetActiveForm(), index ) == frmControlObj )
        CtlSetUsable( GetObjectPtr( id ), state);
}


void LoadPrefs0( PreferenceType* p )
{
    UInt16 size;

    MemSet( p, sizeof( *p ), 0 );

    size = 0;

    if ( noPreferenceFound ==
             PrefGetAppPreferences( appCreator, PREF_ID_MAIN, NULL, &size, true ) ) {
        return;
    }

    if ( sizeof( *p ) < size ) {
        size = sizeof( *p );
    }

    PrefGetAppPreferences( appCreator, PREF_ID_MAIN, p, &size, true );
}



void SavePrefs0( PreferenceType* p )
{
    PrefSetAppPreferences( appCreator, PREF_ID_MAIN, 0, p,
        sizeof( PreferenceType ), true );
}



Boolean IsActive( void )
{
    UInt32 tempValue;
    return 0 != Get( FTR_RESIDENT_CODE );
}



static void UpdateTotal( void )
{
    static Char totalText[ 40 ];
    static UInt32 oldTotal = 0xFFFFFFFFu;
    static UInt32 oldRunning = 0xFFFFFFFFu;
    UInt32 total;
    UInt32 running;

    running = GetRunning();
    total = GetTotal();

    if ( total == oldTotal && running == oldRunning )
        return;

    StrPrintF( totalText, "%lu /%lu", total, running );

    FldSetTextPtr( GetObjectPtr( fldTotal ), totalText );

    FldDrawField( GetObjectPtr( fldTotal ) );
    
    Show( btnDump, total != 0 );
    Show( btnClear, total != 0 );
}



static Boolean Handler_frmMain( EventType* event )
{
    Boolean handled;
    handled = false;

    switch (event->eType) {
        case winEnterEvent:
            handled = false;
            break;

        case frmOpenEvent: {
            MemHandle handle;
            MemHandle infoHandle;

            CtlSetValue( GetObjectPtr( btnOn ), IsActive() );
            CtlSetValue( GetObjectPtr( btnOff ), ! IsActive() );

            infoHandle = DmGetResource( 'tSTR', strInfo );

            handle     = MemHandleNew( MemHandleSize( infoHandle ) );

            if ( handle != NULL ) {
                Char* p;
                Char* q;

                p = MemHandleLock( infoHandle );
                q = MemHandleLock( handle );

                MemMove( q, p, MemHandleSize( infoHandle ) );
                MemHandleUnlock( handle );
                MemHandleUnlock( infoHandle );
                DmReleaseResource( infoHandle );

                FldSetTextHandle( GetObjectPtr( fldInfo ), handle );
            }

            FrmDrawForm( FrmGetActiveForm() );

            UpdateTotal();

            handled = true;
            break;
        }

        case ctlSelectEvent: {
            Boolean value;

            value = !! CtlGetValue( GetObjectPtr( event->data.ctlEnter.controlID ) );

            switch( event->data.ctlEnter.controlID ) {
                case btnClear: {
                    UInt16 i;
                    UInt32 maxChunk;

                    if ( errNone != FtrGet( profilerCreator, FTR_PROFILER_MAX_CHUNK, &maxChunk ) ) {
                        handled = true;
                        break;
                    }

                    for ( i = 0 ; i < PROFILER_MAX_CHUNKS ; i++ ) {
                         FtrUnregister( profilerCreator, i );
                         FtrUnregister( profilerCreator, FTR_PROFILER_COUNT_START + i );
                    }

                    FtrUnregister( profilerCreator, FTR_PROFILER_TOTAL );
                    FtrUnregister( profilerCreator, FTR_PROFILER_MAX_CHUNK );
                    FtrUnregister( profilerCreator, FTR_PROFILER_RESOLUTION );
                    FtrUnregister( profilerCreator, FTR_PROFILER_RUNNING );
                    
                    handled = true;
                    break;
                }
                case btnOn:
                    if ( ! IsActive() ) {
                        InstallResident( true );
                    }
                    break;
                case btnOff:
                    if ( IsActive() ) {
                        InstallResident( false );
                    }
                    break;
                case btnDump: {
                    Err err;

                    if ( GetTotal() == 0 ) {
                        FrmAlert( altNoData );
                    }
                    else {
                        Char* name;

                        name = DumpData();
                        if ( name == NULL ) {
                            FrmAlert( altErrWrite );
                        }
                        else {
                            FrmCustomAlert( altSaved, name, "", "" );
                        }
                    }

                    break;
                }
                case btnRefresh:
                    break;
            }
            UpdateTotal();
            break;
        }
        default:
            break;
    }


    return handled;
}



static void EventLoop( void )
{
    EventType event;
    Boolean   handled;

    do {
       	EvtGetEvent( &event, evtWaitForever );

       	handled = SysHandleEvent( &event );

       	if ( ! handled ) {
            switch ( event.eType ) {
                case frmLoadEvent: {
                    UInt16    formID;
                    FormType* form;

                    formID = event.data.frmLoad.formID;
                    form = FrmInitForm( formID );

                    FrmSetActiveForm( form );

                    switch ( formID ) {
                        case frmMain:
                            FrmSetEventHandler( form, Handler_frmMain );
                            break;
                    }
                    handled = true;
                }
                default:
                    handled = FrmDispatchEvent( &event );
            }
       	}
    } while ( event.eType != appStopEvent );

    FrmCloseAllForms();
}



static Boolean ApplicationStart( void )
{
    LoadPrefs0( &pref );

    FrmGotoForm( frmMain );

    return true;
}



static void ApplicationStop( void )
{
}



static Boolean FindMe( UInt16* card, LocalID* id )
{
    DmSearchStateType state;

    return errNone == DmGetNextDatabaseByTypeCreator( true, &state,
               appType, appCreator,
               true, card, id );
}



static void CopyFromHandle( void* dest, MemHandle srcH, UInt32 size )
{
    void* src;

    if ( size == 0 )
        return;

    src = MemHandleLock( srcH );

    MemMove( dest, src, size );

    MemHandleUnlock( srcH );
}



static Err ArmSetAlarm( void* p, UInt32 ref, UInt32 time )
{
     void* function;
     Err   value;
     MemHandle armH;
     AlarmArguments* args;

     armH = DmGetResource( 'armc', armSetTimer );

     if ( armH == NULL )
         return 1;

     args = MemPtrNew( sizeof( AlarmArguments ) );

     if ( args == NULL ) {
         value = 1;
     }
     else {
         args->function = ( UInt32 )p;
         args->ref      = ref;
         args->time     = time;

         function = MemHandleLock( armH );

         value = PceNativeCall( function, args );

         MemHandleUnlock( armH );
         
         MemPtrFree( args );
     }
     DmReleaseResource( armH );

     return value;
}



static void InstallResident( Boolean state )
{
    void* residentCode;
    LocalID id;
    UInt16  card;
    UInt32  tempValue;
    UInt32  processor;
    Boolean arm;

    if ( ! FindMe( &card, &id ) )
        return;

    arm = ( errNone == FtrGet( sysFileCSystem, sysFtrNumProcessorID, &processor ) &&
                   sysFtrNumProcessorIsARM( processor ) );
    residentCode = ( void* )Get( FTR_RESIDENT_CODE );

    if ( residentCode == NULL && ! state )
        return;

    if ( state ) {
        MemHandle codeH;
        void* shadowedSegment;
        ResidentData*  data;
        UInt32 size;

        if ( residentCode != NULL )
            InstallResident( false );

        data  = MemPtrNew( sizeof( ResidentData ) );
        if ( data == NULL )
            return;

        MemPtrSetOwner( data, 0 );
        MemZero( data, sizeof( ResidentData ) );

        if ( arm )
            codeH = DmGetResource( 'armc', armResident );
        else
            codeH = DmGetResource( 'code', SECTION_ID_RESIDENT );

        if ( codeH == NULL ) {
            MemPtrFree( data );
            return;
        }

        size            = MemHandleSize( codeH );
        shadowedSegment = MemPtrNew( size );

        if ( shadowedSegment == NULL ) /* Better error handling? */ {
            MemPtrFree( data );
            return;
        }

        Set( FTR_RESIDENT_DATA, ( UInt32 )data );

        MemPtrSetOwner( shadowedSegment, 0 );
        CopyFromHandle( shadowedSegment, codeH, size );

        Set( FTR_RESIDENT_CODE, shadowedSegment );

        if ( arm ) {
            ArmSetAlarm( shadowedSegment, 0, TimGetSeconds() + 1 );
        }
        else {
            AlmSetProcAlarm( ( void* )shadowedSegment, 0, TimGetSeconds() + 1 );
        }
    }
    else {
        if ( arm )
            ArmSetAlarm( residentCode, 0, 0 );
        else
            AlmSetProcAlarm( residentCode, 0, 0 );

        MemPtrFree( residentCode );
        Set( FTR_RESIDENT_CODE, 0 );
        MemPtrFree( ( void* )Get( FTR_RESIDENT_DATA ) );
        Set( FTR_RESIDENT_DATA, 0 );
    }
}



UInt32 PilotMain( UInt16 command, void* cmdPBP, UInt16 flags )
{
    switch ( command ) {
        case sysAppLaunchCmdNormalLaunch:
        {
            Err err;

            launchCode = command;

            ErrTry {
                err = errNone;
                if ( ApplicationStart() )
                    EventLoop();
                ApplicationStop();
            }
            ErrCatch( err ) {
                ApplicationStop();
                if ( err != errNone )
                    return err;
                break;
            } ErrEndCatch

            break;
        }

        default:
            break;
    }
    return 0;
}

