#define FLITE_CREATOR_ID 'Fest'
#define FLITE_TYPE       sysFileTLibrary
#define FTR_FLITE_BUSY   0
#define FLITE_TRAP       (sysLibTrapCustom + 3)
 UInt32 FliteSpeak(UInt16 refNum, const Char * text, void *voice,
    const Char * command)  SYS_TRAP(FLITE_TRAP);

#define FTR_FLITE_VOLUME     1000
    
#define FLITE_VOLUME_LOW      512
#define FLITE_VOLUME_MEDIUM  1024
#define FLITE_VOLUME_HIGH    4096
#define FLITE_VOLUME_MAX    32768u
    
#define PB_FLITE_DEFAULT_VOLUME 2048
