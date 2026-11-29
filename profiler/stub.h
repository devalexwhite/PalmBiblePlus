/*
This software and its source code is in the Public Domain.
Use at your own risk.

FixField fixes a problem with some recent PalmOS PDAs that
do not allow you to start typing in some text fields 
immediately, but require an extra tap.  To install, 
just hotsync FixField. You can run it to turn on and 
off.  Turn off before deleting.
*/

#define STUB( a, b, c ) \
        asm(".global " #a); \
        asm(#a ":"); \
        asm("ldr r12, [r9,#-" #b "]"); \
        asm("ldr pc, [r12,#" #c "]");

