/* Id: render.c,v 1.69 2004/05/30 23:32:11 arpruss Exp $ */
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
#include <BmpGlue.h>
#include <TxtGlue.h>
#include "PalmBible.h"
#include "Palmbible_Res.h"
#include "grayfont.h"
#include "grayfontutils.h"
#include "DIA.h"
#include "rotate.h"
//#include <SonyCLIE.h>

//#define LINESPACE (lineSpace-11+FntCharHeight())
//#define LINESPACE (lineSpace)
#define LINESPACE (lineSpace+lineSpaceAdj)

#define MIN_JUSTIFY_WIDTH 100

#define MAX_WORD_LENGTH 60

#define MAX_LINE_WORDS 80

int lineSpaceAdj = 0;
int renLanguage;
static MemHandle hndGkInter = NULL;
static MemHandle hndThin = NULL;
static MemHandle hndGreek = NULL;
static MemHandle hndHebrew = NULL;
static MemHandle hndNormal = NULL;
static MemHandle hndBold = NULL;
static MemHandle hndCustom1 = NULL;
static FontID fontGkInter;
static FontID fontThin;
static FontID fontGreek;
static FontID fontHebrew;
static FontID fontCustom1;
FontID fontNormal;
static FontID fontBold;
static RectangleType renBoldBound;
static Coord nativeLineSpace;
static struct {
    UInt16 offset;
    UInt16 byteLength;
    UInt16 pixelWidth;
} words[MAX_LINE_WORDS];

Char renSepChar;
Char copyWord[MAX_WORD_LENGTH + 1];
Boolean renCopy = false;
Boolean renCopyRef = false;
Boolean renCopyToPPI = false;
Boolean renSkip = false;
Coord renCopyX, renCopyY;
RectangleType renCopyInvert;
extern UInt16 xrefChapter, xrefVerse;
FormatState formatState;

DmOpenRef skinDB[maxSkins];
int skinDBct = 0;

#if 0
UInt16 HRref;
static Boolean useHR;
#endif

typedef struct {
    BitmapType *bitmap;
    MemHandle handle;
    Coord width;
} IconNoteType;

static IconNoteType bmpNote;


void RenCheckFontHt()
{
    renLanguage = versionLang[upperViewer.version - 1];

    FntSetFont(fontNormal);

    if (GET_FLAG_LARGE_FONT())
        FntSetFont(largeFont);
    if (GET_FLAG_TINY_FONT())
        FntSetFont(fontThin);

    if (renLanguage == RenLangGreek)
        FntSetFont(fontGreek);
    if (renLanguage == RenLangHebrew)
        FntSetFont(fontHebrew);
    if (renLanguage == RenLangGkInter)
        FntSetFont(fontGkInter);
    if (renLanguage == RenLangCustom1)
        FntSetFont(fontCustom1);

    lineSpaceAdj = FntCharHeight() - 11;

    if (dualView) {
        renLanguage = versionLang[lowerViewer.version - 1];

        FntSetFont(fontNormal);

        if (GET_FLAG_LARGE_FONT())
            FntSetFont(largeFont);
        if (GET_FLAG_TINY_FONT())
            FntSetFont(fontThin);

        if (renLanguage == RenLangGreek)
            FntSetFont(fontGreek);
        if (renLanguage == RenLangHebrew)
            FntSetFont(fontHebrew);
        if (renLanguage == RenLangGkInter)
            FntSetFont(fontGkInter);
        if (renLanguage == RenLangCustom1)
            FntSetFont(fontCustom1);

        if (lineSpaceAdj < (FntCharHeight() - 11))
            lineSpaceAdj = FntCharHeight() - 11;
    }
}

static void SECT1 setRenFont(IndexedColorType colorIndex, Boolean bold,
    Boolean vBoldEnable)
{
    if (os35) {
        WinSetTextColor(colorIndex);
    }

    if (vBoldEnable && useVBold) {
        vBold = bold;
        FntSetFont(fontNormal);
        if (GET_FLAG_LARGE_FONT())
            FntSetFont(largeFont);
        if (GET_FLAG_TINY_FONT())
            FntSetFont(fontThin);
    } else {
        vBold = false;

        FntSetFont(bold ? fontBold : fontNormal);

        if (GET_FLAG_LARGE_FONT())
            FntSetFont(bold ? largeBoldFont : largeFont);
        if (GET_FLAG_TINY_FONT())
            FntSetFont(fontThin);
    }

    if (renLanguage == RenLangGreek)
        FntSetFont(fontGreek);
    if (renLanguage == RenLangHebrew)
        FntSetFont(fontHebrew);
    if (renLanguage == RenLangGkInter)
        FntSetFont(fontGkInter);
    if (renLanguage == RenLangCustom1)
        FntSetFont(fontCustom1);
}

void RenSetBookFont(Boolean vBoldEnable)
{
    setRenFont(bookColorIndex, boldBook, vBoldEnable);
}

void RenSetChapFont(Boolean vBoldEnable)
{
    setRenFont(chapterColorIndex, boldChapter, vBoldEnable);
}

void RenSetDescFont(Boolean vBoldEnable)
{
    setRenFont(descColorIndex, boldDesc, vBoldEnable);
}

void RenSetVerseFont()
{
    setRenFont(verseColorIndex, boldVerse, false);
}

void RenSetTextFont(Boolean vBoldEnable)
{
	//NightMode(UPDATE_NIGHT_MODE);

    setRenFont(textColorIndex, boldText, vBoldEnable);
}

void RenOpenRender()
{
    FontType *font;
    Err err;
    UInt32 winVersion;

    fontNormal = stdFont;
    fontBold = boldFont;

    fontGreek = fontHebrew = fontGkInter = fontThin = stdFont;
    fontCustom1 = stdFont;

    {
        UInt16 skinCard;
        LocalID skinID;
        DmSearchStateType state;

        if (GetNextSkin(true, &state, &skinCard, &skinID)
            == errNone) {
            if (IsSkinEnabled(skinCard, skinID)) {
                skinDB[skinDBct++] =
                    DmOpenDatabase(skinCard, skinID, dmModeReadOnly);
            }
            while (skinDBct < maxSkins
                && GetNextSkin(false, &state, &skinCard, &skinID) == errNone) {
                if (IsSkinEnabled(skinCard, skinID)) {
                    skinDB[skinDBct++] =
                        DmOpenDatabase(skinCard, skinID, dmModeReadOnly);
                }
            }
        }
    }

    err = FtrGet(sysFtrCreator, sysFtrNumWinVersion, &winVersion);

    if (!err && (winVersion >= 4)) {
        /*
         * Try Plucker-packaged Palm hi-res fonts
         */
        hndNormal = DmGetResource('nfnt', 0x620);
        hndBold = DmGetResource('nfnt', 0x621);
        hndThin = DmGetResource('nfnt', 0x624);
        hndGreek = DmGetResource('nfnt', 0x6F0);
        hndHebrew = DmGetResource('nfnt', 0x6F1);
        hndGkInter = DmGetResource('nfnt', 0x6F2);
        hndCustom1 = DmGetResource('nfnt', 0x6F3);
        /*
         * Now try PB+ fonts
         */
        if (!hndGreek)
            hndGreek = DmGetResource('nfnt', 0);
        if (!hndHebrew)
            hndHebrew = DmGetResource('nfnt', 1);
        if (!hndNormal)
            hndNormal = DmGetResource('nfnt', 2);
        if (!hndBold)
            hndBold = DmGetResource('nfnt', 3);
        if (!hndGkInter)
            hndGkInter = DmGetResource('nfnt', 4);
        if (!hndThin)
            hndThin = DmGetResource('nfnt', 5);
        if (!hndCustom1)
            hndCustom1 = DmGetResource('nfnt', 101);
    }

    /*
     * Try Plucker lo-res fonts
     */
    if (!hndNormal)
        hndNormal = DmGetResource('NFNT', 0x220);
    if (!hndBold)
        hndBold = DmGetResource('NFNT', 0x221);
    if (!hndThin)
        hndThin = DmGetResource('NFNT', 0x224);

    if (!hndGreek)
        hndGreek = DmGetResource('NFNT', fntGreek);
    if (!hndHebrew)
        hndHebrew = DmGetResource('NFNT', fntHebrew);
    if (!hndNormal)
        hndNormal = DmGetResource('NFNT', fntNormal);
    if (!hndBold)
        hndBold = DmGetResource('NFNT', fntBold);
    if (!hndGkInter)
        hndGkInter = DmGetResource('NFNT', fntGkInter);
    if (!hndThin)
        hndThin = DmGetResource('NFNT', fntThin);
    if (!hndCustom1)
        hndCustom1 = DmGetResource('NFNT', 101);

    if (hndGreek != NULL) {
        font = (FontType *) MemHandleLock(hndGreek);
        if (FntDefineFont(131, font)) {
            debugmsg("FntDefineFnt failed for Greek");
        } else {
            fontGreek = 131;
        }
    } else {
        debugmsg("Greek Resource not found");
    }

    if (hndHebrew != NULL) {
        font = (FontType *) MemHandleLock(hndHebrew);
        if (FntDefineFont(132, font)) {
            debugmsg("FntDefineFnt failed for Hebrew");
        } else {
            fontHebrew = 132;
        }
    } else {
        debugmsg("Hebrew Resource not found");
    }

    if (hndNormal != NULL) {
        font = (FontType *) MemHandleLock(hndNormal);
        if (FntDefineFont(133, font)) {
            debugmsg("FntDefineFnt failed for Normal");
        } else {
            fontNormal = 133;
        }
    } else {
        debugmsg("Normal Resource not found");
    }

    if (hndBold != NULL) {
        font = (FontType *) MemHandleLock(hndBold);
        if (FntDefineFont(134, font)) {
            debugmsg("FntDefineFnt failed for Bold");
        } else {
            fontBold = 134;
        }
    } else {
        debugmsg("Bold Resource not found");
    }

    if (hndGkInter != NULL) {
        font = (FontType *) MemHandleLock(hndGkInter);
        if (FntDefineFont(135, font)) {
            debugmsg("FntDefineFnt failed for GkInter");
        } else {
            fontGkInter = 135;
        }
    } else {
        debugmsg("Greek Interlinear Resource not found");
    }

    if (hndThin != NULL) {
        font = (FontType *) MemHandleLock(hndThin);
        if (FntDefineFont(136, font)) {
            debugmsg("FntDefineFnt failed for Thin");
        } else {
            fontThin = 136;
        }
    } else {
        debugmsg("Thin Resource not found");
    }

    if (hndCustom1 != NULL) {
        font = (FontType *) MemHandleLock(hndCustom1);
        if (FntDefineFont(137, font)) {
            debugmsg("FntDefineFnt failed for Custom1");
        } else {
            fontCustom1 = 137;
        }
    } else {
        debugmsg("Custom1 Resource not found");
    }

    // somehow, this doesn't quite work...
    //lastLang = -1;
    //FntSetFont(fontNormal);
    //lineSpaceAdj = FntCharHeight() - 11;

    if (1) {                    //fontHebrew != stdFont || fontGreek != stdFont) {
        //SonySysFtrSysInfoP sonySysFtrSysInfoP;
        //UInt16 HRref;
        Err error = 0;
        DmSearchStateType state;
        UInt16 hackCard;
        LocalID hackID;

        // See if the user uses FontHack123...
        error =
            DmGetNextDatabaseByTypeCreator(true, &state, 'HACK', 'sfh2', false,
            &hackCard, &hackID);

#if 1
        if (!error && romVersion < 0x05000000 && !GET_FLAG_NO_FONTHACK()) {
#else
        // ...and has a Sony...
        if (!error)
            error =
                FtrGet(sonySysFtrCreator, sonySysFtrNumSysInfoP,
                (UInt32 *) & sonySysFtrSysInfoP);

        // ...and the DIA.has the HiRes library and is OS under 5
        if (!error &&
            (sonySysFtrSysInfoP->libr & sonySysFtrSysInfoLibrHR) &&
            !(error = SysLibFind(sonySysLibNameHR, &HRref))
            && romVersion < 0x05000000 && !GET_FLAG_LARGE_FONT()) {
#endif
#if 0
            UInt32 width, height, depth;

            useHR = true;
            width = hrWidth;
            height = hrHeight;
            depth = 8;
            HROpen(HRref);
            HRWinScreenMode(HRref, winScreenModeSet, &width, &height, &depth,
                NULL);
#endif
            fontHebrew = largeFont;
            fontGreek = largeBoldFont;
            fontGkInter = symbolFont;
            fontThin = symbol11Font;
        }
    }
    // For Note icon
    bmpNote.handle = DmGetResource('Tbmp', imgNote);
    bmpNote.bitmap = MemHandleLock(bmpNote.handle);
    BmpGlueGetDimensions(bmpNote.bitmap, &bmpNote.width, NULL, NULL);
    AdjustCoordStandardToNative(&bmpNote.width);
    DmReleaseResource(bmpNote.handle);
}

void RenCloseRender()
{
    if (hndGreek) {
        MemHandleUnlock(hndGreek);
        DmReleaseResource(hndGreek);
    }

    if (hndHebrew) {
        MemHandleUnlock(hndHebrew);
        DmReleaseResource(hndHebrew);
    }

    if (hndNormal) {
        MemHandleUnlock(hndNormal);
        DmReleaseResource(hndNormal);
    }

    if (hndBold) {
        MemHandleUnlock(hndBold);
        DmReleaseResource(hndBold);
    }

    if (hndGkInter) {
        MemHandleUnlock(hndGkInter);
        DmReleaseResource(hndGkInter);
    }

    if (hndThin) {
        MemHandleUnlock(hndThin);
        DmReleaseResource(hndThin);
    }

    while (skinDBct--)
        DmCloseDatabase(skinDB[skinDBct]);

#if 0
    if (useHR) {
        HRWinScreenMode(HRref, winScreenModeSet, NULL, NULL, NULL, NULL);
        HRClose(HRref);
    }
#endif
    // Note icon
    MemHandleUnlock(bmpNote.handle);

}

static Boolean CharIsPunctOrSpace(WChar ch)
{
    Char *table;

    if (renLanguage == RenLangGreek && renCopyToPPI && GET_FLAG_XLIT_PPI()) {
        table = searchModeConvert->table + 256;
        ch = table[ch];
    } else if (renLanguage == RenLangHebrew && renCopyToPPI
        && GET_FLAG_XLIT_PPI()) {
        table = searchModeConvert->table + 2 * 256;
        ch = table[ch];
        if (ch == 0)
            return false;
    }

    if (ch == ' ')
        return true;

    if (!renSepChar)
        return false;

    if (renLanguage == RenLangGreek && !GET_FLAG_XLIT_PPI()) {
        return NULL != StrChr(" \1\2\3\"'()*,-/:;<>?[\\]^_{|}~\255", ch);
    } else if (renLanguage == RenLangHebrew && !GET_FLAG_XLIT_PPI()) {
        if (224 <= ch && ch < 251)
            return false;
    }
    return TxtGlueCharIsPunct(ch) || ch == '{' || ch == '}' || ch == '['
        || ch == ']';
}

static UInt16 MyTxtGlueGetNextChar(Char * src, UInt16 offset, WChar * ch)
{
    if (renLanguage == RenLangGreek || renLanguage == RenLangHebrew) {
        *ch = (UInt8) (src[offset]);
        return 1;
    } else
        return TxtGlueGetNextChar(src, offset, ch);
}

/* The preRev parameter controls whether this is Hebrew text that is
   pre-reversed.  The parameter means nothing for non-Hebrew text */
static Coord DoSafeCharsWidth(Char * s, UInt16 length, Boolean preRev)
{
    Coord width;

    if (renLanguage == RenLangHebrew) {
        return HebrewWidth(s, length, preRev);
    }
    if (!multibyteChars || renLanguage == RenLangStandard
        || GrayFntIsCurrentGray()) {
        GrayFntForce8Bits(true);
        width = FntCharsWidth(s, length);
        GrayFntForce8Bits(false);
    } else {
        width = 0;
        while (0 < length--) {
            width += FntCharWidth((UInt8) (s[length]));
        }
    }
    return width;
}

Coord SafeCharsWidth(Char * s, UInt16 length, Boolean preRev)
{
    Coord width = 0;
    Char *p;

    while (0 < length && NULL != (p = StrChr(s, COMMAND_CHAR))
        && p < s + length) {
        UInt16 delta;

        if (s < p) {
            width += DoSafeCharsWidth(s, p - s, preRev);
            length -= (p - s);
            s = p;
        }
        delta = StringToFormat(s, length, NULL, false);
        length -= delta;
        s += delta;

    }
    if (0 < length) {
        width += DoSafeCharsWidth(s, length, preRev);
    }

    return width;
}

static void DoSafeDrawChars(Char * s, UInt16 length, Coord x, Coord y)
{
    if (!multibyteChars || renLanguage == RenLangStandard
        || GrayFntIsCurrentGray()) {
        GrayFntForce8Bits(true);
        RotDrawChars(s, length, x, y);
        GrayFntForce8Bits(false);
    } else {
        Coord curX;
        UInt16 i;

        curX = x;
        for (i = 0; i < length; i++) {
            if (i & 1) {
                RotDrawChar((UInt8) s[i], curX, y);
            }
            curX += FntCharWidth(s[i]);
        }
        curX = x;
        for (i = 0; i < length; i++) {
            if (!(i & 1)) {
                RotDrawChar((UInt8) s[i], curX, y);
            }
            curX += FntCharWidth(s[i]);
        }
    }
}



void SafeDrawChars(Char * s, UInt16 length, Coord x, Coord y)
{
    Char *p;

    while (0 < length && NULL != (p = StrChr(s, COMMAND_CHAR))
        && p < s + length) {
        UInt16 delta;

        if (s < p) {
            DoSafeDrawChars(s, p - s, x, y);
            x += DoSafeCharsWidth(s, p - s, true);
            length -= (p - s);
            s = p;
        }
        delta = StringToFormat(s, length, &formatState, true);
        length -= delta;
        s += delta;
    }
    if (0 < length) {
        DoSafeDrawChars(s, length, x, y);
    }
}



static void HaveCopyWord(Char * text, UInt16 textLength, Coord x0, Coord textY,
    Boolean forceUnibyte)
{
    UInt16 offset;
    UInt16 byteWidth;
    UInt16 length;
    Coord pixelWidth;
    Coord lastByteOffset;
    Coord lastX;
    Coord x;
    Boolean xlit;
    UInt16 hebrewCount = 0;
    UInt16 nonHebrewCount = 0;

    offset = 0;
    lastByteOffset = -1;
    lastX = -1;
    x = x0;

    xlit = (GET_FLAG_XLIT_PPI() && renCopyToPPI);

    while (offset < textLength) {
        WChar ch;

        byteWidth = MyTxtGlueGetNextChar(text, offset, &ch);
        if (ch == COMMAND_CHAR) {
            offset +=
                StringToFormat(text + offset, textLength - offset, NULL, false);
            continue;
        }
        pixelWidth = TxtGlueCharWidth(ch);

        if ((x <= renCopyX && renCopyX < x + pixelWidth)
            || !CharIsPunctOrSpace(ch)) {
            if (lastByteOffset == -1) {
                lastByteOffset = offset;
                lastX = x;
            } else if (MAX_WORD_LENGTH < offset + byteWidth - lastByteOffset) {
                break;
            }
        } else {
            if (x < renCopyX) {
                lastByteOffset = -1;
            } else {
                break;
            }
        }
        offset += byteWidth;
        x = x0 + SafeCharsWidth(text, offset, true);
    }
    if (lastByteOffset == -1) {
        *copyWord = 0;
        return;
    }

    length = offset - lastByteOffset;

    if (xlit) {
        Char *table = NULL;

        if (renLanguage == RenLangGreek)
            table = searchModeConvert->table + 256;
        else if (renLanguage == RenLangHebrew)
            table = searchModeConvert->table + 512;

        if (table != NULL) {
            UInt16 i;
            UInt16 j;

            for (i = lastByteOffset, j = 0; i < offset; i++) {
                UInt8 c;

                c = text[i];
                hebrewCount += IS_HEBREW(c);
                nonHebrewCount += IS_NON_HEBREW(c);
                c = copyWord[j] = table[c];
                if (c != 0)
                    j++;
            }
            length = j;
        } else {
            MemMove(copyWord, text + lastByteOffset, length);
        }
    } else {
        MemMove(copyWord, text + lastByteOffset, length);
    }

    if (renLanguage == RenLangHebrew) {
        UInt16 i;

        if (!xlit) {
            for (i = 0; i < length; i++) {
                hebrewCount += IS_HEBREW(copyWord[i]);
                nonHebrewCount += IS_NON_HEBREW(copyWord[i]);
            }
        }

        if (nonHebrewCount <= hebrewCount) {
            UInt16 j;

            /*
             * reverse back
             */
            for (i = 0, j = length - 1; i < j; i++, j--) {
                Char c;

                c = copyWord[i];
                copyWord[i] = copyWord[j];
                copyWord[j] = c;
            }
        }
    }

    copyWord[length] = 0;

    renCopyInvert.topLeft.x = lastX;
    renCopyInvert.topLeft.y = textY;
    renCopyInvert.extent.y = FntCharHeight();
    renCopyInvert.extent.x = x - lastX;
}


/* currently if rtl is set, forceUnibyte must also be set */
static void DrawVerseText(Char * s, UInt16 length, Coord x, Coord y,
    Coord maxWidth, Boolean forceUnibyte, Boolean rtl, Boolean justify,
    Boolean hilite)
{
    Char *reversed = NULL;

    if (renSkip || length == 0)
        return;

    if (rtl) {
        Char *t;
        UInt16 i;

        reversed = SafeMemPtrNew(length);
        t = reversed + length - 1;
        i = length;
        while (i--) {
            *t-- = *s++;
        }
        s = reversed;
        while (*s == ' ' && 0 < length) {
            s++;
            length--;
        }
        if (renLanguage == RenLangHebrew) {
            hebrewMode = true;
        }
    }

    if (length == 0)
        goto CLEANUP;

    if (justify) {
        UInt16 nonEmptyWordCount;
        UInt16 wordCount;
        UInt16 spaceLength;
        UInt16 remainder;
        UInt16 i;
        Coord pixelWidth;
        UInt16 offset;

        pixelWidth = 0;

        wordCount = 0;

        nonEmptyWordCount = 0;

        offset = 0;
        while (offset < length) {
            WChar ch;
            Coord curPixelWidth;

            if (MAX_LINE_WORDS < wordCount) {
                goto NO_JUSTIFY;
            }
            words[wordCount].offset = offset;
            do {
                offset += MyTxtGlueGetNextChar(s, offset, &ch);
            } while (offset < length && ch != ' ');
            words[wordCount].byteLength = offset - words[wordCount].offset;
            curPixelWidth =
                SafeCharsWidth(s + words[wordCount].offset,
                words[wordCount].byteLength, true);
            words[wordCount].pixelWidth = curPixelWidth;
            pixelWidth += curPixelWidth;
            while (offset < length) {
                UInt16 width;

                width = MyTxtGlueGetNextChar(s, offset, &ch);
                if (ch != ' ')
                    break;
                else
                    offset += width;
            }
            if (0 < curPixelWidth) {
                nonEmptyWordCount++;
            }
            wordCount++;
        }
        if (wordCount == 0) {
            goto CLEANUP;
        }
        if (wordCount == 1) {
            goto NO_JUSTIFY;
        }

        if (rtl) {
            x -= maxWidth;
        }

        if (os35 && hilite && !renCopy) {
            RectangleType r;

            r.topLeft.x = x;
            r.topLeft.y = y;
            r.extent.x = maxWidth;
            r.extent.y = FntCharHeight();
            RotEraseRectangle(&r, 0);
        }

        spaceLength = (maxWidth - pixelWidth) / (nonEmptyWordCount - 1);
        remainder = (maxWidth - pixelWidth) % (nonEmptyWordCount - 1);

        for (i = 0; i < wordCount; i++) {
            UInt16 wordLength;
            Coord wordpixelWidth;
            Char *wordPtr;

            if (words[i].pixelWidth == 0)
                continue;

            wordPtr = s + words[i].offset;
            wordLength = words[i].byteLength;
            wordpixelWidth = words[i].pixelWidth;
            if (!renCopy) {
                SafeDrawChars(wordPtr, wordLength, x, y);
            } else {
                if (y <= renCopyY && renCopyY < y + nativeLineSpace
                    && x <= renCopyX && renCopyX < x + words[i].pixelWidth) {
                    HaveCopyWord(wordPtr, wordLength, x, y, forceUnibyte);
                    renCopy = false;
                    renSkip = true;
                    goto CLEANUP;
                }
            }
            x += wordpixelWidth;
            x += spaceLength;
            if (0 < remainder) {
                x++;
                remainder--;
            }
        }
    } else {
      NO_JUSTIFY:

        if (rtl || renCopy) {
            Coord width;

            width = SafeCharsWidth(s, length, true);
            if (rtl) {
                x -= width;
            }
            if (os35 && hilite && rtl && !renCopy) {
                RectangleType r;

                r.topLeft.x = x;
                r.topLeft.y = y;
                r.extent.x = width;
                r.extent.y = FntCharHeight();
                WinEraseRectangle(&r, 0);
            }
            if (renCopy) {
                if (y <= renCopyY && renCopyY < y + nativeLineSpace
                    && x <= renCopyX && renCopyX < x + width) {
                    HaveCopyWord(s, length, x, y, forceUnibyte);
                    renCopy = false;
                    renSkip = true;
                    return;
                }
            }
        }
        SafeDrawChars(s, length, x, y);
    }
  CLEANUP:
    SafeMemPtrFree(reversed);
}



void RenDrawLine(char *textLine, UInt16 verse, UInt16 chapter,
    Coord startX, Coord y, Coord width, Boolean vBoldEnable,
    Boolean rightAligned, Boolean hilite, IndexedColorType color)
{
    char flag;
    char *verseText;
    UInt16 indentWidth;
    WinHandle boldWin;
    UInt16 error;
    int i;
    UInt16 oldCoordSys;
    Coord nativeScreenWidth;
    Coord leftMargin;
    Boolean justify;

    if (renSkip)
        return;

    ResetFormatState(&formatState, true);

    justify = GET_FLAG_JUSTIFY() && width >= MIN_JUSTIFY_WIDTH;

    oldCoordSys = PalmSetCoordinateSystem(kCoordinatesNative);

    nativeScreenWidth = width;
    AdjustCoordStandardToNative(&nativeScreenWidth);

    nativeLineSpace = LINESPACE;
    AdjustCoordStandardToNative(&nativeLineSpace);

    AdjustCoordStandardToNative(&startX);
    AdjustCoordStandardToNative(&y);

    leftMargin = startX;
    if (startX <= 4) {
        /*
         * adjust for rotation tweak
         */
        leftMargin = 0;
    }

    if (os35 && hilite) {
        GrayFntSetBackgroundErase(true);
        WinSetBackColor(color);
    }

    i = indentWidth = 0;

    flag = textLine[0];
    textLine++;

    switch (flag) {
        case 'b':
        case 'B':
            RenSetBookFont(vBoldEnable);
            break;
        case 'c':
        case 'C':
            RenSetChapFont(vBoldEnable);
            break;
        case 'd':
        case 'D':
            RenSetDescFont(vBoldEnable);
            break;
        case 's':
        case 'S':{
                Coord x;
                Coord width;

                indentWidth = textLine[0];
                //          AdjustCoordStandardToNative( &indentWidth );

                textLine++;

                RenSetVerseFont();
                verseText = MemPtrNew(8);
                if (!verseText)
                    lowMem("render: verse text");

                StrIToA(verseText, verse);

                width = FntCharsWidth(verseText, StrLen(verseText));

                if (rightAligned) {
                    x = startX + nativeScreenWidth - width;
                } else {
                    x = startX;
                }
                RotDrawChars(verseText, StrLen(verseText), x, y);
                MemPtrFree(verseText);
                if (hilite && 0) {
                    // Draw the note icon

                    WinDrawBitmap(bmpNote.bitmap, x + width + 1, y);
                    indentWidth += bmpNote.width;
                }

                RenSetTextFont(vBoldEnable);
                break;
            }
        default:
            RenSetTextFont(vBoldEnable);

            break;
    }

    if (rightAligned)
        startX += nativeScreenWidth - indentWidth;
    else
        startX += indentWidth;
    if (renCopy && y <= renCopyY && renCopyY < y + nativeLineSpace &&
        ((!rightAligned && leftMargin <= renCopyX && renCopyX < startX)
            || (rightAligned && startX < renCopyX && renCopyX <= width))) {
        xrefVerse = verse;
        xrefChapter = chapter;
        renSkip = true;

		if (renCopyRef) renCopyRef = false;

//        { Char s[55]; StrPrintF( s, " %d %d ", verse, chapter ); SysFatalAlert( s ); }
    } else if (renCopyRef && y <= renCopyY && renCopyY < y + nativeLineSpace) {
        xrefVerse = verse;
        xrefChapter = chapter;
        renSkip = true;

		// if (renCopyRef) renCopyRef = false;

    } else {
        DrawVerseText(textLine, StrLen(textLine), startX, y,
            nativeScreenWidth - indentWidth,
            renLanguage == RenLangGreek
            || renLanguage == RenLangHebrew, rightAligned, justify
            && (flag == 's' || flag == 'n'), hilite);
    }

    if (vBold) {
        boldWin =
            RotCreateOffscreenWindow(nativeScreenWidth, nativeLineSpace,
            screenFormat, &error);

        renBoldBound.topLeft.y = y;
        renBoldBound.extent.y = nativeLineSpace;

        if (rightAligned) {
            renBoldBound.topLeft.x = 0;
            renBoldBound.extent.x = startX + nativeScreenWidth - indentWidth;
            RotCopyRectangle(NULL, boldWin, &renBoldBound, 1, 0, winPaint);
            RotCopyRectangle(NULL, boldWin, &renBoldBound, 0, 0, winOverlay);
        } else {
            renBoldBound.topLeft.x = indentWidth;
            renBoldBound.extent.x = startX + nativeScreenWidth - indentWidth;
            RotCopyRectangle(NULL, boldWin, &renBoldBound, 0, 0, winPaint);
            RotCopyRectangle(NULL, boldWin, &renBoldBound, 1, 0, winOverlay);
        }

        renBoldBound.topLeft.x = 0;
        renBoldBound.topLeft.y = 0;

        if (rightAligned) {
            RotCopyRectangle(boldWin, NULL, &renBoldBound, startX, y, winPaint);
        } else {
            RotCopyRectangle(boldWin, NULL, &renBoldBound, startX + indentWidth,
                y, winPaint);
        }

        WinDeleteWindow(boldWin, false);
    }

    if (os35 && hilite) {
        WinSetBackColor(UIColorGetTableEntryIndex(UIFormFill));
        GrayFntSetBackgroundErase(false);
    }
    hebrewMode = false;
    PalmSetCoordinateSystem(oldCoordSys);
}
