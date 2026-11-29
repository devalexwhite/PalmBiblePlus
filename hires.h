#ifndef _HIRES_H
#define _HIRES_H

#include "sects.h"
extern UInt16 PalmSetCoordinateSystem(UInt16 coordSys) HIRES_SECTION;
extern Boolean ConvertImageToV3(BitmapType ** imagePtr) HIRES_SECTION;
extern void GeneralWinDrawBitmap(BitmapType * bitmap, Coord x,
    Coord y) HIRES_SECTION;
extern UInt16 PalmGetDensity(void) HIRES_SECTION;
extern void HiResAdjustNativeToCurrent(Coord * x) HIRES_SECTION;
extern void HiResAdjustCurrentToNative(Coord * x) HIRES_SECTION;
extern void AdjustCoordStandardToNative(Coord * coord) HIRES_SECTION;
void InitHires(void) HIRES_SECTION;


#ifndef NATIVE
#define NATIVE   kCoordinatesNative
#define STANDARD kCoordinatesStandard
#endif  /*  */
    
#endif  /*  */
