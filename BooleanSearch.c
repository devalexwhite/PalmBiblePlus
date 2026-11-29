/*****************************************************************************

    Bible Reader for Palm
    Boolean Search Code Copyright (c) 2005 Alexander R. Pruss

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

*****************************************************************************/

#include "options.h"

#if defined( OPT_BOOLEAN ) || defined( DESKTOP_TEST )

#ifdef DESKTOP_TEST

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MemPtrFree free
#define MemPtrNew malloc
#define MemMove memmove
#define StrCopy strcpy
#define StrLen strlen
#define StrNCopy strncpy
#define StrNCompare strncmp
#define StrCompare strcmp
#define StrStr strstr
#define StrNCaselessCompare strncasecmp
#define StrCaselessCompare  strncasecmp
#define StrChr strchr

#define true  1
#define false 0

#else

#include <PalmOS.h>

#endif

#include "BooleanSearch.h"

#ifdef KEYWORDS_CASELESS
# define NCompareKeywords StrNCaselessCompare
# define CompareKeywords  StrCaselessCompare
#else
# define NCompareKeywords StrNCompare
# define CompareKeywords  StrCompare
#endif

#define MAX_PRECEDENCE    32766
#define NO_PRECEDENCE     ( MAX_PRECEDENCE + 1 )
/* In stack checking, ensure we have this much free space. */
#define STACK_SPARE_BYTES   400

typedef struct {
    UInt8 arity;
    Int16 precedence;
    UInt16 flags;
    Char *operator;
} OperatorType;

typedef struct {
    Char *text;
    Boolean spaceDelimited;
    OperatorType o;
} TokenType;

#define IMPLICIT_0ARY_TOKEN   0
#define IMPLICIT_BINARY_TOKEN 1
#define NO_ARITY			 255

static TokenType tokens[] = {
    {NULL, true, {0, NO_PRECEDENCE, 0, "/__"}},
    {"and", true, {2, 7, 0, "&"}},
    {"-", false, {1, 10, 0, "-"}},
    {"~", false, {1, 10, 0, "-"}},
    {"not", true, {1, 10, 0, "-"}},
    {"&", false, {2, 7, 0, "&"}},
    {"or", true, {2, 5, 0, "|"}},
    {"|", false, {2, 5, 0, "|"}},
    {"/", false, {2, 5, 0, "|"}},
    {"..", false, {2, 9, 0, "."}},
    {"...", false, {2, 9, 0, "."}},
    {"(", false, {NO_ARITY, NO_PRECEDENCE, 0, "("}},
    {")", false, {NO_ARITY, NO_PRECEDENCE, 0, ")"}},
};

#define NUM_TOKENS ( sizeof tokens / sizeof *tokens )

#define MAX_COMPLEXITY 64

static OperatorType inProgram[MAX_COMPLEXITY];
static UInt16 inSize;

#ifdef DESKTOP_TEST

# define StackOK() true

#else

static Boolean StackOK( void )
{
    MemPtr start;
    MemPtr end;

    SysGetStackInfo( &start, &end );

    /* ( UInt8* )&start is our estimate of where we are on the stack,
       since the variable start is itself an item on the stack. */
    return ( UInt8* )start + STACK_SPARE_BYTES < ( UInt8* )&start;
}
#endif


void DestroyPN(PNType * r)
{
    UInt16 i;

    if (r == NULL)
        return;

    if (0 < r->programSize) {
        for (i = 0; i < r->programSize; i++)
            if (r->program[i].operator != NULL) {
                MemPtrFree(r->program[i].operator );
            }
        MemPtrFree(r->program);
    }

    MemPtrFree(r);
}


BOOLEANSEARCH_SECTION static PNType *CombinePN(PNType * p1, PNType * p2,
    OperatorType * o)
{
    UInt16 n1;
    UInt16 n2;
    PNType *out;


    if (p1 == NULL)
        n1 = 0;
    else {
        n1 = p1->programSize;
        if (n1 == 0) {
            DestroyPN( p1 );
            p1 = NULL;
        }
    }

    if (p2 == NULL)
        n2 = 0;
    else {
        n2 = p2->programSize;
        if (n2 == 0) {
            DestroyPN( p2 );
            p2 = NULL;
        }
    }

    out = MemPtrNew(sizeof(PNType));
    if (out == NULL) {
        DestroyPN(p1);
        DestroyPN(p2);
        return NULL;
    }

    out->programSize = n1 + n2 + 1;

    out->program = MemPtrNew(out->programSize * sizeof(InstructionType));

    if (out->program == NULL) {
        MemPtrFree(out);
        DestroyPN(p1);
        DestroyPN(p2);
        return NULL;
    }

    out->program[0].operator = MemPtrNew(StrLen(o->operator ) + 1);
    if (out->program[0].operator == NULL) {
        MemPtrFree(out->program);
        MemPtrFree(out);
        DestroyPN(p1);
        DestroyPN(p2);
        return NULL;
    }

    StrCopy(out->program[0].operator, o->operator );

    out->program[0].arg1Length = n1;
    out->program[0].flags = o->flags;

    if (0 < n1) {
        MemMove(out->program + 1, p1->program, n1 * sizeof(InstructionType));
        MemPtrFree(p1->program);
        MemPtrFree(p1);
    }
    if (0 < n2) {
        MemMove(out->program + 1 + n1, p2->program,
            n2 * sizeof(InstructionType));
        MemPtrFree(p2->program);
        MemPtrFree(p2);
    }
//    puts( out->program[ 0 ].operator );

    return out;
}

BOOLEANSEARCH_SECTION static UInt16 SkipToRParen(OperatorType * in,
    UInt16 start, UInt16 inCount)
{
    UInt16 depth;
    UInt16 i;

    if (inCount < 2 + start) {
        return start;
    }

    depth = 0;
    i = start;

    while (i < inCount) {
        if (in[i].operator[0] == '(')
            depth++;
        if (in[i].operator[0] == ')') {
            if (depth < 1) {
                return start;
            }
            depth--;
            if (depth == 0)
                return i;
        }
        i++;

    }

    return start;
}


BOOLEANSEARCH_SECTION static PNType *CompileToPN(OperatorType * in,
    UInt16 inCount)
{
    UInt16  i;
    /* The following three variables are static in order to reduce stack
       usage.  Since this is a recursive function, we need to be very
       careful with them. */
    static Int16   lowestPrecedence;
    static UInt16  lowestPrecedencePosition;
    static Boolean checkGlobalParens;

    if (inCount == 0 || !StackOK()) {
        return NULL;
    }

    checkGlobalParens = true;

    while (checkGlobalParens && in[0].operator[0] == '(') {
        /*
         * Skip parentheses around everything
         */
        UInt16 right;

        right = SkipToRParen(in, 0, inCount);

        if (2 <= inCount && right == inCount - 1) {
            in++;
            inCount -= 2;
        }
        else {
            checkGlobalParens = false;
        }
    }

    if (inCount == 1) {
        if (0 < in[0].arity)
            return NULL;
        else
            return CombinePN(NULL, NULL, in);
    }

    lowestPrecedence = MAX_PRECEDENCE + 1;
    lowestPrecedencePosition = 0;

    for (i = 0; i < inCount; i++) {
        if (in[i].operator[0] == '(') {
            UInt16 right;

            right = SkipToRParen(in, i, inCount);
            if (right <= i) {
                return NULL;
            }

            i = right;
            continue;
        }

        if (0 < in[i].arity && (0 == i || 1 < in[i].arity) &&
            in[i].precedence < lowestPrecedence) {
            lowestPrecedence = in[i].precedence;
            lowestPrecedencePosition = i;
        }
    }

    if (MAX_PRECEDENCE < lowestPrecedence) {
        return NULL;
    }

    i = lowestPrecedencePosition;
    
    /* At this point, the static variables are no longer safe to use
       due to recursiveness. */

    switch (in[i].arity) {
        case 1:
            if (0 < i) {
                return NULL;
            } else {
                PNType *p1;

                p1 = CompileToPN(in + 1, inCount - 1);

                if (p1 == NULL)
                    return NULL;
                else
                    return CombinePN(p1, NULL, in);
            }
        case 2:
            if (i < 1 || inCount - 1 <= i)
                return NULL;
            else {
                PNType *p1;
                PNType *p2;

                p1 = CompileToPN(in, i);

                if (p1 == NULL)
                    return NULL;

                p2 = CompileToPN(in + i + 1, inCount - (i + 1));

                if (p2 == NULL) {
                    DestroyPN(p1);
                    return NULL;
                }

                return CombinePN(p1, p2, in + i);
            }
        default:
            return NULL;
    }
}



BOOLEANSEARCH_SECTION static void DestroyInProgram(void)
{
    UInt16 i;

    for (i = 0; i < inSize; i++) {
        MemPtrFree(inProgram[i].operator );
    }

    inSize = 0;
}



BOOLEANSEARCH_SECTION static void AddToken(UInt16 tokenNum, Char * arg,
    UInt16 argLen)
{
    UInt16 opLen;

    if (MAX_COMPLEXITY <= inSize) {
        DestroyInProgram();
        return;
    }

    if ((tokens[tokenNum].o.arity == 0 || tokens[tokenNum].o.arity == 1 ||
            tokens[tokenNum].o.operator[0] == '(') &&
        (0 != inSize && (inProgram[inSize - 1].arity == 0 ||
                inProgram[inSize - 1].operator[0] == ')'))) {

        AddToken(IMPLICIT_BINARY_TOKEN, NULL, 0);
        if (inSize == 0)
            return;
        if (MAX_COMPLEXITY <= inSize) {
            DestroyInProgram();
            return;
        }
    }
    opLen = StrLen(tokens[tokenNum].o.operator );

    inProgram[inSize] = tokens[tokenNum].o;
    inProgram[inSize].operator = MemPtrNew(1 + opLen + argLen);

    StrCopy(inProgram[inSize].operator, tokens[tokenNum].o.operator );
    if (0 < argLen) {
        StrNCopy(inProgram[inSize].operator + opLen, arg, argLen);
        inProgram[inSize].operator[opLen + argLen] = 0;
    }

    inSize++;
}




BOOLEANSEARCH_SECTION static Boolean IsSpace(Char c)
{
    return c == ' ' || c == '\t' || c == '\n' || c == '\r';
}



BOOLEANSEARCH_SECTION static Char *SkipSpace(Char * s)
{
    while (IsSpace(*s))
        s++;

    return s;
}




BOOLEANSEARCH_SECTION static Int16 GetNonSpaceDelimitedToken(Char * s)
{
    UInt16 i;

    for (i = 0; i < NUM_TOKENS; i++) {
        if (!tokens[i].spaceDelimited &&
            NULL != tokens[i].text &&
            !NCompareKeywords(tokens[i].text, s, StrLen(tokens[i].text))) {
            return i;
        }
    }

    return -1;
}





BOOLEANSEARCH_SECTION static void TokenizeString(Char * s)
{
    inSize = 0;

    while (0 != *(s = SkipSpace(s))) {
        Int16 tokenNum;
        Char *t;
        UInt16 len;

        tokenNum = GetNonSpaceDelimitedToken(s);

        if (0 <= tokenNum) {
            AddToken(tokenNum, NULL, 0);
            s += StrLen(tokens[tokenNum].text);
            continue;
        }

        t = s;

        while (*t && !IsSpace(*t) && GetNonSpaceDelimitedToken(t) < 0)
            t++;

        len = t - s;

        for (tokenNum = 0; tokenNum < NUM_TOKENS; tokenNum++) {
            if (NULL != tokens[tokenNum].text &&
                tokens[tokenNum].spaceDelimited &&
                StrLen(tokens[tokenNum].text) == len &&
                !NCompareKeywords(tokens[tokenNum].text, s, len)) {
                AddToken(tokenNum, NULL, 0);
                s = t;
                break;
            }
        }

        if (tokenNum < NUM_TOKENS)
            continue;

        if (s[0] == '"' || s[0] == '\'') {
            Char quote = s[0];

            s++;

            t = StrChr(s, quote);

            if (t == NULL) {
                t = s + StrLen(s);
                len = t - s;
            } else {
                len = t - s;
                t++;
            }
        }

        AddToken(IMPLICIT_0ARY_TOKEN, s, len);

        s = t;
    }
}



BOOLEANSEARCH_SECTION void FixUpMatches(Boolean alwaysWild)
{
    /*
     * Fix the wildcards by changing /__wstringz to /WstringZ where W is
     * space if w is nothing, and W is nothing if w is a ?, and likewise
     * for Z. 
     */

    UInt16 i;

    for (i = 0; i < inSize; i++) {
        if (inProgram[i].operator[0] == '/') {
            UInt16 inLength;
            Char *inString;
            Boolean startWild;
            Boolean endWild;

            inString = inProgram[i].operator + 3;

            inLength = StrLen(inString);

            if (inString[0] == '?') {
                startWild = true;
                inString++;
                inLength--;
            } else {
                startWild = false;
            }

            if (inString[inLength - 1] == '?') {
                endWild = true;
                inLength--;
            } else {
                endWild = false;
            }

            startWild = startWild || alwaysWild;
            endWild = endWild || alwaysWild;

            MemMove(inProgram[i].operator + 1 + !startWild, inString, inLength);

            if (!startWild)
                inProgram[i].operator[1] = ' ';

            if (!endWild)
                MemMove(inProgram[i].operator + 1 + !startWild + inLength, " ",
                    2);
            else
                inProgram[i].operator[1 + !startWild + inLength] = 0;

            if (startWild)
                inProgram[i].flags |= FLAG_START_WILD;
            if (endWild)
                inProgram[i].flags |= FLAG_END_WILD;
        }
    }
}



PNType *CompileString(Char * s, Boolean alwaysWild)
{
    TokenizeString(s);

    if (inSize == 0)
        return NULL;
    else {
        PNType *r;

        FixUpMatches(alwaysWild);
        r = CompileToPN(inProgram, inSize);
        DestroyInProgram();
        return r;
    }
}



/* This function may temporarily modify the input string. */
Boolean ApplyPN(Char * string, PNType * p, UInt16 pos)
{
    UInt16 pos2;

    if (p == NULL || p->programSize <= pos || !StackOK())
        return true;

    pos2 = pos + 1 + p->program[pos].arg1Length;

    switch (p->program[pos].operator[0]) {
        case '|':
            return ApplyPN(string, p, pos + 1) || ApplyPN(string, p, pos2);
        case '-':
            return !ApplyPN(string, p, pos + 1);
        case '/':
            return NULL != StrStr(string, p->program[pos].operator + 1);
        case '.':
            if (p->program[pos + 1].operator[0] == '/') {
                Char *q;
                Char *searchString;

                searchString = p->program[pos + 1].operator + 1;

                if (*searchString == 0)
                    return ApplyPN(string, p, pos2);

                q = StrStr(string, searchString);

                if (q == NULL)
                    return false;

                q += StrLen(p->program[pos + 1].operator + 1);

                if (!(p->program[pos + 1].flags & FLAG_END_WILD))
                    q--;

                return ApplyPN(q, p, pos2);
            } else if (p->program[pos2].operator[0] == '/') {
                /* reduce stack usage, but be careful!!! */
                static Char *r;
                static Char *searchString;
                Char *q;
                Char old;
                Boolean retVal;

                searchString = p->program[pos2].operator + 1;

                if (*searchString == 0)
                    return ApplyPN(string, p, pos + 1);

                q = StrStr(string, searchString);

                if (q == NULL)
                    return false;

                while (NULL != (r = StrStr(q + 1, searchString)))
                    q = r;

                if (!(p->program[pos + 1].flags & FLAG_START_WILD))
                    q++;

                old = *q;
                *q = 0;

                retVal = ApplyPN(string, p, pos + 1);

                *q = old;

                return retVal;
            }
            /*
             * drop down to '&' 
             */
        case '&':
            return ApplyPN(string, p, pos + 1) && ApplyPN(string, p, pos2);
        default:
            return true;
    }
}



void DestroyPNCore(PNCoreType * c)
{
    if (c != NULL) {
        UInt16 i;

        for (i = 0; i < c->count; i++)
            if (c->strings[i] != NULL)
                MemPtrFree(c->strings[i]);

        MemPtrFree(c);
    }
}



BOOLEANSEARCH_SECTION static Boolean Match(Char * s, PNCoreType * c)
{
    UInt16 i;

    if (c == NULL)
        return false;

    for (i = 0; i < c->count; i++)
        if (!StrCompare(s, c->strings[i]))
            return true;

    return false;
}



BOOLEANSEARCH_SECTION Char *StringDuplicate(const Char * s)
{
    Char *p;

    p = MemPtrNew(StrLen(s) + 1);

    if (p != NULL)
        StrCopy(p, s);

    return p;
}



BOOLEANSEARCH_SECTION static PNCoreType *IntersectPNCores(PNCoreType * c1,
    PNCoreType * c2)
{
    UInt16 n1;
    UInt16 n2;
    UInt16 i;
    UInt16 outCount;

    if (c1 == NULL || c2 == NULL) {
        if (c1 != NULL)
            DestroyPNCore(c1);
        if (c2 != NULL)
            DestroyPNCore(c2);
            
        return NULL;
    }

    n1 = c1->count;
    n2 = c2->count;

    if (n1 == 0 || n2 == 0) {
        DestroyPNCore(c1);
        DestroyPNCore(c2);
        return NULL;
    }

    outCount = 0;
    for (i = 0; i < n1; i++) {
        if (Match(c1->strings[i], c2)) {
            c1->strings[outCount++] = c1->strings[i];
        } else {
            MemPtrFree(c1->strings[i]);
        }
    }

    c1->count = outCount;

    DestroyPNCore(c2);
    return c1;
}



BOOLEANSEARCH_SECTION static PNCoreType* UnionPNCores(PNCoreType * c1,
    PNCoreType * c2)
{
    UInt16 n1;
    UInt16 n2;
    UInt16 i;
    PNCoreType *c;

    if (c1 == NULL)
        return c2;

    if (c2 == NULL)
        return c1;

    n1 = c1->count;
    n2 = c2->count;

    if (n1 == 0) {
        DestroyPNCore(c1);
        return c2;
    }

    if (n2 == 0) {
        DestroyPNCore(c2);
        return c1;
    }

    c = MemPtrNew(sizeof(PNCoreType) + sizeof(Char *) * (n1 + n2));

    if (c == NULL) {
        /*
         * We are only giving an UNDER-estimate in all of these functions.
         */
        DestroyPNCore(c2);
        return c1;
    }

    c->count = n1;

    MemMove(c->strings, c1->strings, sizeof(Char *) * n1);

    for (i = 0; i < n2; i++) {
        if (!Match(c2->strings[i], c1)) {
            c->strings[c->count++] = c2->strings[i];
        } else {
            MemPtrFree(c2->strings[i]);
        }
    }

    MemPtrFree(c1);
    MemPtrFree(c2);

    return c;
}



PNCoreType *GetPNCore(PNType * p, UInt16 pos, Boolean spaceDelimText)
{
    UInt16 pos2;

    if (p == NULL || p->programSize <= pos || !StackOK())
        return NULL;

    pos2 = pos + 1 + p->program[pos].arg1Length;

    switch (p->program[pos].operator[0]) {
        case '&':
        case '.':
            return UnionPNCores(GetPNCore(p, pos + 1, spaceDelimText), GetPNCore(p,
                    pos2, spaceDelimText));
        case '|':
            return IntersectPNCores(GetPNCore(p, pos + 1, spaceDelimText),
                GetPNCore(p, pos2, spaceDelimText));
        case '/':{
                if (!spaceDelimText) {
                    PNCoreType *c =
                        MemPtrNew(sizeof(PNCoreType) + sizeof(Char *));
                    if (c != NULL) {
                        c->count = 1;
                        c->strings[0] =
                            StringDuplicate(p->program[pos].operator + 1);
                        if (c->strings[0] == 0) {
                            MemPtrFree(c);
                            c = NULL;
                        }
                    }
                    return c;
                } else {
                    Char *start;
                    Char *r;
                    UInt16 length;
                    UInt16 count;
                    PNCoreType *c;

                    if (p->program[pos].operator[1] == ' ')
                        start = p->program[pos].operator + 2;
                    else
                        start = p->program[pos].operator + 1;

                    length = StrLen(start);

                    if (0 < length && start[length - 1] == ' ')
                        length--;

                    if (length == 0)
                        return NULL;

                    r = start;
                    count = 0;

                    while (NULL != (r = StrChr(r + 1, ' '))
                        && r < start + length)
                        count++;

                    c = MemPtrNew(sizeof(PNCoreType) + sizeof(Char *) * (1 +
                            count));

                    r = start;
                    count = 0;

                    do {
                        Char *q;

                        q = StrChr(r, ' ');

                        if (q == NULL)
                            q = r + StrLen(r);

                        c->strings[count] = MemPtrNew(q - r + 1);

                        if (c->strings[count] != NULL) {
                            MemMove(c->strings[count], r, q - r);
                            c->strings[count][q - r] = 0;
                            count++;
                        }

                        if (*q)
                            r = q + 1;
                        else
                            r = q;

                    } while (r < start + length);

                    c->count = count;
                    return c;
                }
            }
        default:
            return NULL;
    }
}



#ifdef DESKTOP_TEST
int main(int argc, char **argv)
{
    int i;

    PNType *p;

    if (argc < 2)
        return 1;


    p = CompileString(argv[1], false);

    printf("%s->", argv[1]);
    if (p != NULL) {
        for (i = 0; i < p->programSize; i++)
            printf("[%s] ", p->program[i].operator );
    } else
        printf("[error]");
    putchar('\n');

    if (p != NULL) {
        PNCoreType *c;

        for (i = 2; i < argc; i++)
            printf("%s: %d\n", argv[i], (int) ApplyPN(argv[i], p, 0));

        c = GetPNCore(p, 0, true);

        if (c == NULL || c->count == 0) {
            puts("Empty core.");
        } else {
            printf("Core: ");
            for (i = 0; i < c->count; i++)
                printf("[%s] ", c->strings[i]);
            putchar('\n');
        }

        DestroyPN(p);
    }

    return 0;
}
#endif

#endif
