This software and its source code is in the Public Domain.
Use at your own risk.

This software works only on a PalmOS 5 device.  (You'll notice that on
68K based devices there is an attempt in the code to do things with 
procedure alarms, but these don't seem to be in a separate thread so
that doesn't work.)

To use, define PROFILER, include palmprof.h in your project,
do PROFILER_START(n); before code chunk n and PROFILER_STOP(n); after it.
In your init code add PROFILER_MAX(n); where n is the biggest chunk index
you will use.  The chunks can be overlapping.

The default sampling resolution is 10 milliseconds
(PROFILER_DEFAULT_RESOLUTION).  But you can change that with
PROFILER_SET_RESOLUTION( n );.

To save profiler date, make sure you have a card (or other VFS device)
and choose "Dump".  This will save to the first VFS device it finds,
in the root directory, in a text file starting with "prof-" and including
the date and time of the dump.

The profiler uses kernel timers.
