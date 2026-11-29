/*****************************************************************************

    Bible Reader for Palm
    Copyright (C) 2001  Ho Chuen Poon
    Modifications (C) 2003 Yih-Chun Hu

    This program is free software; you can redistribute it and/or
    modify it under the terms of the GNU General Public License
    as published by the Free Software Foundation; either version 2
    of the License, or (at your option) any later version.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with this program; if not, write to the Free Software
    Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA  02111-1307, USA.

    You may contact Ho Chuen Poon at poetry@hongkong.com

*****************************************************************************/

#include <PalmOS.h>
#ifdef SUPPORT_SONY
#include <SonyCLIE.h>
#endif
#include "PalmBible.h"
#include "DIA.h"
#include "util.h"
#ifdef SUPPORT_DIA_HANDERA
#include <TrgChars.h>
#endif
#include "sonyjog.h"
#include "PalmChars.h"

#define handeraJogUp               vchrPrevField
#define handeraJogDown             vchrNextField
#define handeraJogRelease          chrCarriageReturn
#define handeraJogBack             chrEscape

#ifndef memHeapFlagReadOnly
#define memHeapFlagReadOnly 0x0001u
#endif

/* Return a pointer to an object in a form */
void *GetObjectPtr(const Int16 objectID /* ID of an object in the form */
    ) {
    FormType *frm;

    frm = FrmGetActiveForm();
    return FrmGetObjectPtr(frm, FrmGetObjectIndex(frm, objectID));
}


void *SafeMemPtrNew(UInt32 size)
{
    void *p;

    p = MemPtrNew(size);
    if (p == NULL) {
        lowMem("SafeMemPtrNew()");
    }
    return p;
}

void SafeMemPtrFree(void *p)
{
    if (p != NULL)
        MemPtrFree(p);
}



static Boolean HaveNVFS( void )
{
    Err err;
    UInt32 value;

    err = FtrGet( sysFtrCreator, sysFtrNumDmAutoBackup, &value );

    return ( err == errNone && value != 0 );
}



/* How much space do we have left for feature memory? */
UInt32 GetFeatureFreeSpace( void )
{
    UInt16 numHeaps;
    UInt16 i;

    numHeaps = MemNumHeaps(0);

    for (i = 0; i < numHeaps; i++) {
        UInt16 id;

        id = MemHeapID(0, i);

        if (!MemHeapDynamic(id) && !(memHeapFlagReadOnly & MemHeapFlags(id))) {
            UInt32 freeBytes;
            UInt32 maxBytes;
            UInt32 chunk;

            freeBytes = 0;

            if ( HaveNVFS() )
                MemHeapFreeBytes( id|0x8000, &freeBytes, &chunk );
            else
                MemHeapFreeBytes(id, &freeBytes, &maxBytes);

            return freeBytes;
        }
    }

    return 0;
}

Boolean HaveWhiteBackground(void)
{
    static Boolean init = false;
    static Boolean value;

    if (!init) {
        RGBColorType backColor;

        init = true;
        WinIndexToRGB(UIColorGetTableEntryIndex(UIFormFill), &backColor);
        value = (backColor.r == 255 && backColor.g == 255 &&
            backColor.b == 255);
    }
    return value;
}


IndexedColorType SafeWinSetForeColor(IndexedColorType c)
{
    if (romVersion >= 0x03503000) {
        return WinSetForeColor(c);
    } else {
        return 1;
    }
}

void SetForeColorRGB(UInt8 r, UInt8 g, UInt8 b)
{
    RGBColorType color;

    color.r = r;
    color.g = g;
    color.b = b;

    if (!os35)
        return;

    if (romVersion >= 0x04003000)
        WinSetForeColorRGB(&color, NULL);
    else
        WinSetForeColor(WinRGBToIndex(&color));
}




void SetBackColorRGB(UInt8 r, UInt8 g, UInt8 b)
{
    RGBColorType color;

    color.r = r;
    color.g = g;
    color.b = b;

    if (!os35)
        return;

    if (romVersion >= 0x04003000)
        WinSetBackColorRGB(&color, NULL);
    else
        WinSetBackColor(WinRGBToIndex(&color));
}



void PurgeHeap(void)
{
    DecPurgeHeap();
    DmxPurgeHeap();
}



Boolean IsPalmTX( void )
{
    Err err;
    UInt32 value;

    err = FtrGet( sysFtrCreator, sysFtrNumOEMCompanyID, &value );

    if ( err != errNone || value != 'Palm' ) {
        return false;
    }

    err = FtrGet( sysFtrCreator, sysFtrNumOEMDeviceID, &value );

    return err == errNone && value == 'D050';
}



#ifdef SUPPORT_SONY
/* Because JogAssist is inconvenient at best, we need to check
   if its enabled, back up the current mask and set our own to
   block any JogAssist-ing while PB+ is running. */
/* Code taken from plucker */
void HandleJogAssistMask(Boolean block) {
    static UInt16 pbMask[2] = { sonyJogAstMaskNone,
        sonyJogAstMaskNone
    };
    static UInt16 *backupMask = NULL;
    static UInt16 backupCardNo = 0;
    static LocalID backupLocalID = 0;

    UInt16 **maskPtr;
    UInt16 *cardNoPtr;
    LocalID *localIDPtr;
    SonySysFtrSysInfoP sonySysInfo;

    /*
     * Check to see if we're actually on a sony device with JogAssist enabled
     */
    FtrGet(sonySysFtrCreator, sonySysFtrNumSysInfoP, (UInt32 *) & sonySysInfo);

    if (!(sonySysInfo && sonySysInfo->extn & sonySysFtrSysInfoExtnJogAst))
        return;

    /*
     * Grab the pointer to modify the JogAssist mask
     */
    FtrGet(sonySysFtrCreator, sonySysFtrNumJogAstMaskP, (UInt32 *) & maskPtr);

    if (!maskPtr)
        return;

    /*
     * Grab what the JogAssist Mask thinks the current
     * cardNo and localID are set to.
     */
    FtrGet(sonySysFtrCreator,
        sonySysFtrNumJogAstMOCardNoP, (UInt32 *) & cardNoPtr);
    FtrGet(sonySysFtrCreator,
        sonySysFtrNumJogAstMODbIDP, (UInt32 *) & localIDPtr);

    if (block) {
        /*
         * Allocate our mask in memory and set it to block everything.
         * This really is a conservative way of doing things, later on
         * once/if a decision is made to allow specific portions of
         * JogAssist through to pb, this is where it would be
         * changed. Perhaps this can be user-definable, but I think
         * that that would be too confusing to the average user, imo.
         */
        pbMask[0] = sonyJogAstMaskType2;
        pbMask[1] = sonyJogAstMaskUp | sonyJogAstMaskDown |
            sonyJogAstMaskPushedUp | sonyJogAstMaskPushedDown |
            sonyJogAstMaskPush | sonyJogAstMaskRelease |
            sonyJogAstMaskPushRepeat | sonyJogAstMaskBack;

        /*
         * backup the current mask
         */
        backupMask = *maskPtr;

        /*
         * set pb's mask
         */
        *maskPtr = pbMask;

        if (cardNoPtr != NULL && localIDPtr != NULL) {
            /*
             * backup the current cardNo and localID
             */
            backupCardNo = *cardNoPtr;
            backupLocalID = *localIDPtr;

            /*
             * set to pb's cardNo and localID
             */
            SysCurAppDatabase(cardNoPtr, localIDPtr);
        }
    } else if (pbMask[0] != sonyJogAstMaskNone) {
        /*
         * restore the backed-up mask
         */
        *maskPtr = backupMask;

        /*
         * clear our mask from memory
         */
        pbMask[0] = sonyJogAstMaskNone;
        pbMask[1] = sonyJogAstMaskNone;

        if (cardNoPtr != NULL && localIDPtr != NULL) {
            /*
             * restore the backed-up cardNo and localID
             */
            *cardNoPtr = backupCardNo;
            *localIDPtr = backupLocalID;
        }
    }
}
#endif



IndexedColorType RGBToIndex(UInt8 r, UInt8 g, UInt8 b)
{
    RGBColorType c;

    if (!os35) {
        return 0;
    }
    c.r = r;
    c.g = g;
    c.b = b;
    return WinRGBToIndex(&c);
}



/* Translate rockers, Five Way Nav events, jogdials to arrow keys and ENTER */
/* Returns 0 if unable to translate */
UInt16 ArrowKeyTranslate(EventPtr event)
{
#ifdef SUPPORT_DIA_HANDERA
    if (GetDIAHardware() == DIA_HARDWARE_HANDERA)
        switch (event->data.keyDown.chr) {
            case handeraJogUp:
                return chrLeftArrow;
            case handeraJogDown:
                return chrRightArrow;
                break;
            case handeraJogRelease:
                return chrLineFeed;
            case handeraJogBack:
                return vchrJogBack;
        }
#endif
    switch (event->data.keyDown.chr) {
        case vchrRockerUp:
        case chrPageUp:
            return chrUpArrow;
        case vchrRockerDown:
        case vchrPageDown:
            return chrDownArrow;
#ifdef SUPPORT_DIA_HANDERA
        case vchrTrgJogUp:
#endif
        case vchrRockerLeft:
            return chrLeftArrow;
#ifdef SUPPORT_DIA_HANDERA
        case vchrTrgJogDown:
#endif
        case vchrRockerRight:
            return chrRightArrow;
        case vchrRockerCenter:
        case vchrJogPush:
#ifdef SUPPORT_DIA_HANDERA
        case vchrTrgJogPush:
#endif
            return chrLineFeed;
        case chrBackspace:
#ifdef SUPPORT_DIA_HANDERA
        case vchrTrgAux:
#endif
            return vchrJogBack;
        case '\n':
            return chrLineFeed;
    }

    if (IsFiveWayNavEvent(event)) {
        if (NavDirectionPressed(event, Up))
            return chrUpArrow;

        if (NavDirectionPressed(event, Down))
            return chrDownArrow;

        if (NavDirectionPressed(event, Left))
            return chrLeftArrow;

        if (NavDirectionPressed(event, Right))
            return chrRightArrow;

        if (NavSelectPressed(event))
            return chrLineFeed;
    }

    return event->data.keyDown.chr;
}


