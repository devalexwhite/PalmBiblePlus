/* $Id: tsktopdr.c,v 1.4 2005/08/16 12:35:40 arpruss Exp $ */
/*****************************************************************************

    Bible+
    Copyright (C) 2003 Yih-Chun Hu
    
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

#include <stdio.h>

#define MAX_REFS     128
#define MAX_LINE_LEN 256
#define MAX_COMM_SZ  2*1024*1024

#define MAX_REC_LEN  4096

// here's the format
// record 000: bookct then repeating booknum, loc
// a book record looks like: chapct, chaploc[0]
// a chap record looks like: vsct, vsloc[0] (plus one)

typedef struct ref_t {
    int book, chapter, verse, count;
    struct ref_t *next;
    int rbook[MAX_REFS], rchap[MAX_REFS], rvs[MAX_REFS];
} ref;

ref *head = NULL;
ref **tail = &head;

int main(int argc, char **argv)
{
    FILE *fp;
    char buf[MAX_LINE_LEN];
    int bk, ch, vs, obk, och, ovs;
    ref *curr = NULL;

    unsigned long chapterrec[258];
    unsigned long bookrec[258];
    unsigned long verrec[256];
    unsigned char *entirething = malloc(MAX_COMM_SZ);
    unsigned long *verwrite = entirething;

    int flag = 0;
    int loc = 0;
    int i;

    if (argc < 2) {
        fprintf(stderr, "Syntax: %s filename\n", *argv);
        exit(0);
    }

    bzero(buf, sizeof(buf));

    fp = fopen(argv[1], "r");
    while (!feof(fp)) {
        fgets(buf, MAX_LINE_LEN, fp);
        if (buf[MAX_LINE_LEN - 1] != '\0' || buf[strlen(buf) - 1] != '\n') {
            fprintf(stderr, "Read overlong line \"%s...\"\n", buf);
            exit(0);
        }

        if (sscanf(buf, "* %d:%d:%d", &bk, &ch, &vs) == 3) {
            if (curr && !curr->verse) {
                curr->verse = vs;
                goto setold;
            }

            curr = *tail = malloc(sizeof(ref));
            curr->book = bk;
            curr->chapter = ch;
            curr->verse = vs;
            curr->count = 0;
            tail = &curr->next;
            goto setold;
        } else if (sscanf(buf, "%d:%d:%d", &bk, &ch, &vs) == 3) {
        } else if (sscanf(buf, "%d:%d", &ch, &vs) == 2) {
            bk = obk;
        } else if (sscanf(buf, "%d", &vs) == 1) {
            bk = obk;
            ch = och;
        } else {
            printf("Couldn't parse line %s", buf);
            continue;
        }

        if (!bk)
            bk = curr->book;
        if (!ch)
            ch = curr->chapter;

#if 0
        if (curr->book == 230 && curr->chapter == 1 && curr->verse == 2)
            printf("%d %d %d\n", bk, ch, vs);
#endif

        if (curr->count >= MAX_REFS) {
            fprintf(stderr, "Too many refs for %d:%d:%d",
                curr->book, curr->chapter, curr->verse);
            exit(0);
        }

        curr->rbook[curr->count] = bk;
        curr->rchap[curr->count] = ch;
        curr->rvs[curr->count] = vs;
        curr->count++;

      setold:
        obk = bk;
        och = ch;
        ovs = vs;
    }

    *tail = NULL;

    verrec[0] = bookrec[0] = chapterrec[0] = 0;

    for (curr = head; curr; curr = curr->next) {
        if (flag) {
            if (och != curr->chapter || obk != curr->book) {
                chapterrec[chapterrec[0] + 1] = loc;

                for (; bookrec[0] != och; bookrec[++bookrec[0]] = loc);

                for (i = 0; i < chapterrec[0] + 2; i++) {
                    *(unsigned long *) (entirething + loc) =
                        htonl(chapterrec[i]);
                    loc += 4;
                }

                chapterrec[0] = 0;
            }

            if (obk != curr->book) {
                if (obk > curr->book) {
                    fprintf(stderr,
                        "Books not monotone! %d %d %d -> %d %d %d\n", obk, och,
                        ovs, curr->book, curr->chapter, curr->verse);
                    exit(0);
                }

                verrec[verrec[0] * 2 + 1] = obk;
                verrec[verrec[0] * 2 + 2] = loc;
                verrec[0]++;

                for (i = 0; i <= bookrec[0]; i++) {
                    *(unsigned long *) (entirething + loc) = htonl(bookrec[i]);
                    loc += 4;
                }

                // write out the current book
                bookrec[0] = 0;
            }
        } else {
            flag = 1;
        }

        for (; chapterrec[0] != curr->verse; chapterrec[++chapterrec[0]] = loc);

#if 0
        if (chapterrec[0] != curr->verse) {
            fprintf(stderr, "oops, something bad happened? %d %d",
                chapterrec[0], curr->verse);
            exit(0);
        }
#endif

        for (i = 0; i < curr->count; i++) {
            *(unsigned short *) (entirething + loc) = htons(curr->rbook[i]);
            loc += 2;
            entirething[loc++] = curr->rchap[i];
            entirething[loc++] = curr->rvs[i];
        }

        och = curr->chapter;
        obk = curr->book;
    }

    ////////// write out last chap

    chapterrec[chapterrec[0] + 1] = loc;

    for (; bookrec[0] != och; bookrec[++bookrec[0]] = loc);

    for (i = 0; i < chapterrec[0] + 2; i++) {
        *(unsigned long *) (entirething + loc) = htonl(chapterrec[i]);
        loc += 4;
    }

    verrec[verrec[0] * 2 + 1] = obk;
    verrec[verrec[0] * 2 + 2] = loc;
    verrec[0]++;

    for (i = 0; i <= bookrec[0]; i++) {
        *(unsigned long *) (entirething + loc) = htonl(bookrec[i]);
        loc += 4;
    }

    ////////// finished write out last chap

#if 0
    for (i = 0; i <= verrec[0] * 2; i++)
        printf("%d ", verrec[i]);
#endif

    printf("\nFinished: %d %d\n", loc, verrec[0] * 8 + 4);
    fclose(fp);

#if 1
    for (i = 0; i < (loc / MAX_REC_LEN); i++) {
        sprintf(buf, "%03d.0.0.pdr", i + 1);
        fp = fopen(buf, "w");
        fwrite(entirething + (i * MAX_REC_LEN), MAX_REC_LEN, 1, fp);
        fclose(fp);
    }
    if (loc % MAX_REC_LEN) {
        sprintf(buf, "%03d.0.0.pdr", i + 1);
        fp = fopen(buf, "w");
        fwrite(entirething + (i * MAX_REC_LEN), loc % MAX_REC_LEN, 1, fp);
        fclose(fp);
    }

    if (loc != (i * MAX_REC_LEN) + (loc % MAX_REC_LEN)) {
        fprintf(stderr, "oops, messed up while writing!\n");
        exit(0);
    }

    for (i = 0; i <= verrec[0] * 2; i++)
        *verwrite++ = htonl(verrec[i]);

    fp = fopen("000.0.0.pdr", "w");
    fwrite(entirething, verrec[0] * 8 + 4, 1, fp);
    fclose(fp);
#endif
}
