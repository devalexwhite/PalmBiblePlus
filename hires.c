#include "options.h"

#include <PalmOS.h>
#include "hires.h"
    
#define HIGH_DENSITY_FEATURE_SET_VERSION        4
static Boolean havePalmHiRes;


/* set the coordinate system to be used for palm hires devices */ 
    UInt16 PalmSetCoordinateSystem  (UInt16 coordSys )  {
    UInt16 prevCoordSys;
    if (!havePalmHiRes)
        return NATIVE;
    prevCoordSys = WinSetCoordinateSystem(coordSys);
    return prevCoordSys;
}

UInt16 PalmGetDensity(void) 
{
    UInt32 densityValue;
    Err err;
    err = WinScreenGetAttribute(winScreenDensity, &densityValue);
    if (err == errNone)
        return (UInt16) densityValue;
    
    else
        return kDensityLow;
}


/* Convert a standard image into a higher nativeDensity version of itself,
   if needed */ 
    Boolean ConvertImageToV3 
    (BitmapType ** imagePtr /* Pointer to a pointer to a BitmapType */  
    )  {
    BitmapTypeV3 * imagePtrV3;
    if (!havePalmHiRes)
        return false;
    imagePtrV3 =
        BmpCreateBitmapV3(*imagePtr, PalmGetDensity(), BmpGetBits(*imagePtr),
        NULL);
    if (imagePtrV3 == NULL)
        return false;
    *imagePtr = (BitmapType *) imagePtrV3;
    return true;
}


/* General WinDrawBitmap() routine.  Works for OS5, etc. */ 
void GeneralWinDrawBitmap  ( BitmapType * bitmap,  Coord x,  Coord y )  {
    Boolean converted;
    converted = ConvertImageToV3(&bitmap);
    WinDrawBitmap(bitmap, x, y);
    if (converted)
        BmpDelete(bitmap);
}


/* Get the nativeDensity. */ 
void HiResAdjustCurrentToNative  ( Coord * x )  {
    if (!havePalmHiRes || WinGetCoordinateSystem() != STANDARD)
        return;
    AdjustCoordStandardToNative(x);
}


/* Adjust native coordinates to standard if needed.  This may be an
   overestimate. */ 
void HiResAdjustNativeToCurrent  ( Coord * x )  {
    UInt32 nativeDensity;
    Err err;
    if (!havePalmHiRes || WinGetCoordinateSystem() != STANDARD)
        return;
    err = WinScreenGetAttribute(winScreenDensity, &nativeDensity);
    switch (nativeDensity) {
        case kDensityOneAndAHalf:
            *x = ((*x) * 2 + 2) / 3;
            break;
        case kDensityDouble:
            *x = ((*x) + 1) / 2;
            break;
        case kDensityTriple:
            *x = ((*x) + 2) / 3;
            break;
        case kDensityQuadruple:
            *x = ((*x) + 3) / 4;
            break;
        default:
            break;
    }
    return;
}


/* Convert a coord from kCoordinatesStandard to kCoordinatesNative */ 
void AdjustCoordStandardToNative  ( Coord * coord )  {
    UInt32 nativeDensity;
    Err err;
    if (!havePalmHiRes)
        return;
    err = WinScreenGetAttribute(winScreenDensity, &nativeDensity);
    switch (nativeDensity) {
        case kDensityOneAndAHalf:
            *coord += *coord / 2;
            break;
        case kDensityDouble:
            *coord *= 2;
            break;
        case kDensityTriple:
            *coord *= 3;
            break;
        case kDensityQuadruple:
            *coord *= 4;
            break;
        default:
            break;
    }
}
void InitHires(void) 
{
    UInt32 version;
    Err err;
    err = FtrGet(sysFtrCreator, sysFtrNumWinVersion, &version);
    havePalmHiRes = (HIGH_DENSITY_FEATURE_SET_VERSION <= version);
} 
