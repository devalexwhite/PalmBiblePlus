// PUBLIC DOMAIN

#include <stdio.h>

#define CAPITAL( base, letter ) \
        { base,   131, letter }, /* PSILI */                     \
        { base+1, 132, letter }, /* DASIA */                     \
        { base+2, 135, letter }, /* PSILI_VARIA */       \
        { base+3, 136, letter }, /* DASIA_VARIA */       \
        { base+4, 133, letter }, /* PSILI-OXIA */                \
        { base+5, 134, letter }, /* DASIA_OXIA */        \
        { base+6, 137, letter }, /* PSILI_PERISPOMENI */ \
        { base+7, 138, letter }  /* DASIA_PERISPOMENI */

unsigned int extraConvert[][3] = {
 CAPITAL( 0x1F08, 65 ), // Alpha
 CAPITAL( 0x1F18, 69 ), // Epsilon
 CAPITAL( 0x1F28, 72 ), // Eta
 CAPITAL( 0x1F38, 73 ), // Iota
 CAPITAL( 0x1F48, 79 ), // Omicron
 CAPITAL( 0x1F58, 85 ), // Upsilon
 CAPITAL( 0x1F68, 86 ), // Omega
 { 0x1FEC, 132, 82 }  // CAPITAL_RHO_DASIA
};
#define NUM_EXTRAS ( sizeof extraConvert / sizeof* extraConvert )

unsigned int GreekKeys_to_unicode[][2]= {
    { 0x00,	0x0000	},
    { 0x01,	0x0001	},
    { 0x02,	0x0002	},
    { 0x03,	0x0003	},
    { 0x04,	0x0004	},
    { 0x05,	0x0005	},
    { 0x06,	0x0006	},
    { 0x07,	0x0007	},
    { 0x08,	0x0008	},
    { 0x09,	9	}, /* FIXME: Should be a tab */
    { 0x0A,	0x000A	},
    { 0x0B,	0x000B	},
    { 0x0C,	0x000C	},
    { 0x0D,	0x000D	},
    { 0x0E,	0x000E	},
    { 0x0F,	0x000F	},
    { 0x10,	0x0010	},
    { 0x11,	0x0011	},
    { 0x12,	0x0012	},
    { 0x13,	0x0013	},
    { 0x14,	0x0014	},
    { 0x15,	0x0015	},
    { 0x16,	0x0016	},
    { 0x17,	0x0017	},
    { 0x18,	0x2026	},
    { 0x19,	0x19 	}, 
    { 0x1A,	0x001A	},
    { 0x1B,	0x001B	},
    { 0x1C,	0x001C	},
    { 0x1D,	0x001D	},
    { 0x1E,	0x001E	},
    { 0x1F,	0x001F	},
{ 32, ' ' },
{ 33, 0x03F2 },
{ 34, '"' },
{ 35, 0x03CB },
{ 36, 0x231E },
{ 37, 0x03F2 },
{ 38, 0x1FB3 },
{ 39, '\'' },
{ 40, '(' },
{ 41, ')' },
{ 42, 42 },
{ 43, 0x037A },
{ 44, ',' },
{ 45, '-' },
{ 46, '.' },
{ 47, '/' },
{ 48, '0' },
{ 49, '1' },
{ 50, '2' },
{ 51, '3' },
{ 52, '4' },
{ 53, '5' },
{ 54, '6' },
{ 55, '7' },
{ 56, '8' },
{ 57, '9' },
{ 58, 0x0387 },
{ 59, 0x037E },
{ 60, '<' },
{ 61, 0x1FE5 },
{ 62, '>' },
{ 63, 63 },
{ 64, 0x1FE3 },
{ 65, 0x0391 },
{ 66, 0x0392 },
{ 67, 0x03A8 },
{ 68, 0x0394 },
{ 69, 0x0395 },
{ 70, 0x03A6 },
{ 71, 0x0393 },
{ 72, 0x0397 },
{ 73, 0x0399 },
{ 74, 0x039E },
{ 75, 0x039A },
{ 76, 0x039B },
{ 77, 0x039C },
{ 78, 0x039D },
{ 79, 0x039F },
{ 80, 0x03A0 },
{ 81, 0x03E0 },
{ 82, 0x03A1 },
{ 83, 0x03A3 },
{ 84, 0x03A4 },
{ 85, 0x03A5 },
{ 86, 0x03A9 },
{ 87, 0x03DC },
{ 88, 0x03A7 },
{ 89, 0x0398 },
{ 90, 0x0396 },
{ 91, '[' },
{ 92, '\\' },
{ 93, ']' },
{ 94, 94 },
{ 95, '[' },
{ 96, 0x0323 },
{ 97, 0x03B1 },
{ 98, 0x03B2 },
{ 99, 0x03C8 },
{ 100, 0x03B4 },
{ 101, 0x03B5 },
{ 102, 0x03C6 },
{ 103, 0x03B3 },
{ 104, 0x03B7 },
{ 105, 0x03B9 },
{ 106, 0x03BE },
{ 107, 0x03BA },
{ 108, 0x03BB },
{ 109, 0x03BC },
{ 110, 0x03BD },
{ 111, 0x03BF },
{ 112, 0x03C0 },
{ 113, 0x03DE },
{ 114, 0x03C1 },
{ 115, 0x03C3 },
{ 116, 0x03C4 },
{ 117, 0x03C5 },
{ 118, 0x03C9 },
{ 119, 0x03C2 },
{ 120, 0x03C7 },
{ 121, 0x03B8 },
{ 122, 0x03B6 },
{ 123, '{' },
{ 124, '|' },
{ 125, '}' },
{ 126, 0x2020 },
{ 127, 127 },
    /* diacritics */
{ 128, 0x0300 },
{ 129, 0x0301 },
{ 130, 0x0302 },
{ 131, 0x0313 },
{ 132, 0x0314 },
{ 133, 0x1FCE }, // Should be: UC.COMBINING_COMMA_ABOVE (0x0313) + UC.COMBININ_ACUTE_ACCENT (0x0301)
{ 134, 0x1FDE }, // Should be: UC.COMBINING_REVERSED_COMMA_ABOVE (0x0314) + UC.COMBINING_ACUTE_ACCENT (0x0301)
{ 135, 0x1FCD }, // Should be: UC.COMBINING_COMMA_ABOVE (0x0313) +  UC.COMBINING_GRAVE_ACCENT (0x0300)
{ 136, 0x1FDD }, // Should be: UC.COMBINING_REVERSED_COMMA_ABOVE (0x0314) + UC.COMBINING_GRAVE_ACCENT (0x0300)
{ 137, 0x1FCF }, // Should be: UC.COMBINING_COMMA_ABOVE (0x0313) +  UC.COMBINING_CIRCUMFLEX_ACCENT (0x0302)
{ 138, 0x1FDF }, // Should be: UC.COMBINING_REVERSED_COMMA_ABOVE (0x0314) + UC.COMBINING_CIRCUMFLEX_ACCENT (0x0302)
    /* non-diacritics */
{ 139, 0x1F71 },
{ 140, 0x1F70 },
{ 141, 0x1FB6 },
{ 142, 0x1F00 },
{ 143, 0x1F01 },
{ 144, 0x1F04 },
{ 145, 0x1F05 },
{ 146, 0x1F02 },
{ 147, 0x1F03 },
{ 148, 0x1F06 },
{ 149, 0x1F07 },
{ 150, 0x1FB4 },
{ 151, 0x1FB2 },
{ 152, 0x1FB7 },
{ 153, 0x1F80 },
{ 154, 0x1F81 },
{ 155, 0x1F84 },
{ 156, 0x1F85 },
{ 157, 0x1F82 },
{ 158, 0x1F83 },
{ 159, 0x1F86 },
{ 160, 0x00A0 },
{ 161, 0x1F73 },
{ 162, 0x1F72 },
{ 163, 0x1FE2 },
{ 164, 0x1F10 },
{ 165, 0x1F11 },
{ 166, 0x1F14 },
{ 167, 0x1F15 },
{ 168, 0x1F12 },
{ 169, 0x1F13 },
{ 170, 0x1F87 },
{ 171, ']' },
{ 172, 0x00AC },
{ 173, 0x00AD },
{ 174, 0x1F75 },
{ 175, 0x1F74 },
{ 176, 0x1FC6 },
{ 177, 0x1F20 },
{ 178, 0x1F21 },
{ 179, 0x1F24 },
{ 180, 0x1F25 },
{ 181, 0x1F22 },
{ 182, 0x1F23 },
{ 183, 0x1F26 },
{ 184, 0x1F27 },
{ 185, 0x1FC4 },
{ 186, 0x1FC2 },
{ 187, 0x1FC7 },
{ 188, 0x1F90 },
{ 189, 0x1F91 },
{ 190, 0x1F94 },
{ 191, 0x1F95 },
{ 192, 0x1F92 },
{ 193, 0x1F93 },
{ 194, 0x1F96 },
{ 195, 0x1F97 },
{ 196, 0x1FF3 },
{ 197, 0x1F7D },
{ 198, 0x1F7C },
{ 199, 0x1FF6 },
{ 200, 0x1F60 },
{ 201, 0x1F61 },
{ 202, 0x1F64 },
{ 203, 0x1F65 },
{ 204, 0x1F62 },
{ 205, 0x1F63 },
{ 206, 0x1F66 },
{ 207, 0x1F67 },
{ 208, 0x1FF4 },
{ 209, 0x1FF2 },
{ 210, 0x1FF7 },
{ 211, 0x1FA0 },
{ 212, 0x1FA1 },
{ 213, 0x1FA4 },
{ 214, 0x1FA5 },
{ 215, 0x1FA2 },
{ 216, 0x1FA3 },
{ 217, 0x1FA6 },
{ 218, 0x1FA7 },
{ 219, 0x1F77 },
{ 220, 0x1F76 },
{ 221, 0x1FD6 },
{ 222, 0x1F30 },
{ 223, 0x1F31 },
{ 224, 0x1F34 },
{ 225, 0x1F35 },
{ 226, 0x1F32 },
{ 227, 0x1F33 },
{ 228, 0x1F36 },
{ 229, 0x1F37 },
{ 230, 0x1F7B },
{ 231, 0x1F7A },
{ 232, 0x1FE6 },
{ 233, 0x1F50 },
{ 234, 0x1F51 },
{ 235, 0x1F54 },
{ 236, 0x1F55 },
{ 237, 0x1F52 },
{ 238, 0x1F53 },
{ 239, 0x1F56 },
{ 240, 0x1F57 },
{ 241, 0x1F79 },
{ 242, 0x1F78 },
{ 243, 0x03CA },
{ 244, 0x1F40 },
{ 245, 0x1F41 },
{ 246, 0x1F44 },
{ 247, 0x1F45 },
{ 248, 0x1F42 },
{ 249, 0x1F43 },
{ 250, 0x1FC3 },
{ 251, 0x03DA },
{ 252, 0x231F },
{ 253, 0x1FD3 },
{ 254, 0x1FD2 },
{ 255, 0x00FF }
};

FILE* myfopen( char* fname, char* mode )
{
   FILE *f;
   f = fopen( fname, mode );
   if ( f == NULL ) {
       fprintf( stderr, "Error opening %s.\n", fname );
       exit( 5 );
   }
   return f;
}

main( int argc, char** argv )
{
   FILE *f;
   FILE *g;
   int c1, c2;
   if ( argc != 3 ) {
        fprintf(stderr, "ucc2greekkeys inputname outputname\n"
                        "  Convert pre-composed UTF-16LE Greek text to GreekKeys\n");
        exit( 4 );
   }
   f = myfopen( argv[ 1 ], "rb" );
   g = myfopen( argv[ 2 ], "wb" );
   while ( -1 != ( c1 = fgetc( f ) ) ) {
        unsigned value;
        int i;
        c2 = fgetc( f );
        value = c1 + 256*c2;
        if ( value == 0x0313 || value == 0x314 ) {
            unsigned value2;
            value2 = fgetc( f );
            value2 += 256 * fgetc( f );
            if ( value2 == 0x301 || value2 == 0x300 || value2 == 0x302 ) {
                if ( value == 0x313 && value2 == 0x301 ) {
                    fputc( 133, g );
                }
                if ( value == 0x313 && value2 == 0x300 ) {
                    fputc( 135, g );
                }
                if ( value == 0x313 && value2 == 0x302 ) {
                    fputc( 137, g );
                }
                if ( value == 0x314 && value2 == 0x301 ) {
                    fputc( 134, g );
                }
                if ( value == 0x314 && value2 == 0x300 ) {
                    fputc( 136, g );
                }
                if ( value == 0x314 && value2 == 0x302 ) {
                    fputc( 138, g );
                }
                if ( value == 0x313 && value2 == 0x301 ) {
                    fputc( 133, g );
                }
                if ( value == 0x313 && value2 == 0x300 ) {
                    fputc( 135, g );
                }
                if ( value == 0x313 && value2 == 0x302 ) {
                    fputc( 137, g );
                }
            }
            else {
                if ( value == 0x313 ) {
                    fputc( 131, g );
                }
                else {
                    fputc( 132, g );
                }
                value = value2;
            }
        }

        for ( i = 0 ; i < 256; i++ ) {
            if ( value == GreekKeys_to_unicode[ i ][ 1 ] ) {
                value = i;
                break;
            }
        }
        if ( i == 256 ) {
            for ( i = 0 ; i < NUM_EXTRAS; i++ ) {
                 if ( value == extraConvert[ i ][ 0 ] ) {
                     fputc( extraConvert[ i ][ 1 ], g );
                     value = extraConvert[ i ][ 2 ];
                     break;
                 }
            }
        }
        fputc( value, g );
   }
   return 0;
}
