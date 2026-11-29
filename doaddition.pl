#    COPYRIGHT AND PERMISSION NOTICE
#
#    Copyright (c) 2004 Alexander R. Pruss
#
#    All rights reserved.
#
#    Permission is hereby granted, free of charge, to any person obtaining a
#    copy of this software and associated documentation files (the "Software"),
#    to deal in the Software without restriction, including without limitation
#    the rights to use, copy, modify, merge, publish, distribute, and/or sell
#    copies of the Software, and to permit persons to whom the Software is
#    furnished to do so, provided that the above copyright notice(s) and this
#    permission notice appear in all copies of the Software and that both the
#    above copyright notice(s) and this permission notice appear in supporting
#    documentation.
#
#    THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY
#    KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
#    MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT OF
#    THIRD PARTY RIGHTS. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR HOLDERS
#    INCLUDED IN THIS NOTICE BE LIABLE FOR ANY CLAIM, OR ANY SPECIAL INDIRECT OR
#    CONSEQUENTIAL DAMAGES, OR ANY DAMAGES WHATSOEVER RESULTING FROM LOSS OF USE,
#    DATA OR PROFITS, WHETHER IN AN ACTION OF CONTRACT, NEGLIGENCE OR OTHER
#    TORTIOUS ACTION, ARISING OUT OF OR IN CONNECTION WITH THE USE OR
#    PERFORMANCE OF THIS SOFTWARE.

$ver = `grep ^VERSION PalmBible.rcp | awk -F\\\" '{print \$2}'`;
chop($ver);

while(<>) {
    s/\@backslash\@$/\\/g;
    s/0.99/$ver/g;
    $inputLine = $_;
    if ( /^WORDLIST / ) {
        $inWordList = 1;
    }
    elsif ( /^BEGIN/ && $inWordList ) {
        $inListBody = 1;
    }
    elsif ( /^END/ && $inListBody ) {
        $inWordList = 0;
        $inListBody = 0;
    }
    elsif ( $inListBody ) {
        s/(0[xX][0-9a-fA-F]+)/hex($1)/eg;
        while ( s/([0-9]+)\s*\+\s*([0-9]+)/$1+$2/eg ) {};
        if ( /[^\f\t\n\r 0-9]/ ) {
            die "Error in: $_";
        }
    }
    print;
}

