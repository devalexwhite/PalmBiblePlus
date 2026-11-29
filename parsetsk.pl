#!/usr/bin/perl

###############################################################################
#
#   Bible+
#   Copyright (C) 2003 Yih-Chun Hu
#  
#   This program is free software; you can redistribute it and/or
#   modify it under the terms of the GNU General Public License
#   as published by the Free Software Foundation; either version 2
#   of the License, or (at your option) any later version.
#  
#   This program is distributed in the hope that it will be useful,
#   but WITHOUT ANY WARRANTY; without even the implied warranty of
#   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
#   GNU General Public License for more details.
#  
#   You should have received a copy of the GNU General Public License
#   along with this program; if not, write to the Free Software
#   Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA  02111-1307, USA.
#
###############################################################################

#while (<>) { last if (/xJob/); print;} print;while (<>) { last if (/^Job 10:7/); print "x" if (/^Job /); print "$_";} print; print while (<>);

# need to do the right thing with newlines with ;

while (<>) {
  unless (/^[0-9]+ / || (/\./) ||
	  length($_) <= 3) { # the \. exclusion is suboptimal
    if (/^\d+:\d+/) {
      $_ = "0:" . $_;
    } elsif (/^\d+[,;\n ]/) {
      $_ = "0:0:" . $_;
    }


    s/; /\n/g;
    s/-[0-9]+//g;
    #s/,.*//g; # this is suboptimal as well
    s/,/\n/g;
    $a .= $_;
  }
}

$_ = $a;

s/\nGe /\n10:/g;
s/\nEx /\n20:/g;
s/\nLe /\n30:/g;
s/\nNu /\n40:/g;
s/\nDe /\n50:/g;
s/\nJos /\n60:/g;
s/\nJud /\n70:/g;
s/\nRu /\n80:/g;
s/\n1Sa /\n90:/g;
s/\n2Sa /\n100:/g;
s/\n1Ki /\n110:/g;
s/\n2Ki /\n120:/g;
s/\n1Ch /\n130:/g;
s/\n2Ch /\n140:/g;
s/\nEzr /\n150:/g;
s/\nNe /\n160:/g;
s/\nEs /\n190:/g;
s/\nJob /\n220:/g;
s/\nPs /\n230:/g;
s/\nPr /\n240:/g;
s/\nEc /\n250:/g;
s/\nSo /\n260:/g;
s/\nIsa /\n290:/g;
s/\nJer /\n300:/g;
s/\nLa /\n310:/g;
s/\nEze /\n330:/g;
s/\nDa /\n340:/g;
s/\nHo /\n350:/g;
s/\nJoe /\n360:/g;
s/\nAm /\n370:/g;
s/\nOb /\n380:/g;
s/\nJon /\n390:/g;
s/\nMic /\n400:/g;
s/\nNa /\n410:/g;
s/\nHab /\n420:/g;
s/\nZep /\n430:/g;
s/\nHag /\n440:/g;
s/\nZec /\n450:/g;
s/\nMal /\n460:/g;

s/\nMt /\n470:/g;
s/\nMr /\n480:/g;
s/\nLu /\n490:/g;
s/\nJoh /\n500:/g;
s/\nAc /\n510:/g;
s/\nRo /\n520:/g;
s/\n1Co /\n530:/g;
s/\n2Co /\n540:/g;
s/\nGa /\n550:/g;
s/\nEph /\n560:/g;
s/\nPhp /\n570:/g;
s/\nCol /\n580:/g;
s/\n1Th /\n590:/g;
s/\n2Th /\n600:/g;
s/\n1Ti /\n610:/g;
s/\n2Ti /\n620:/g;
s/\nTit /\n630:/g;
s/\nPhm /\n640:/g;
s/\nHeb /\n650:/g;
s/\nJas /\n660:/g;
s/\n1Pe /\n670:/g;
s/\n2Pe /\n680:/g;
s/\n1Jo /\n690:/g;
s/\n2Jo /\n700:/g;
s/\n3Jo /\n710:/g;
s/\nJude /\n720:/g;
s/\nRe /\n730:/g;

s/^Genesis /* 10:/;
s/\nGenesis /\n* 10:/g;
s/\nExodus /\n* 20:/g;
s/\nLeviticus /\n* 30:/g;
s/\nNumbers /\n* 40:/g;
s/\nDeuteronomy /\n* 50:/g;
s/\nJoshua /\n* 60:/g;
s/\nJudges /\n* 70:/g;
s/\nRuth /\n* 80:/g;
s/\nI Samuel /\n* 90:/g;
s/\nII Samuel /\n* 100:/g;
s/\nI Kings /\n* 110:/g;
s/\nII Kings /\n* 120:/g;
s/\nI Chronicles /\n* 130:/g;
s/\nII Chronicles /\n* 140:/g;
s/\nEzra /\n* 150:/g;
s/\nNehemiah /\n* 160:/g;
s/\nEsther /\n* 190:/g;
s/\nxJob /\n* 220:/g;
s/\nPsalms /\n* 230:/g;
s/\nProverbs /\n* 240:/g;
s/\nEcclesiastes /\n* 250:/g;
s/\nSong of Solomon /\n* 260:/g;
s/\nIsaiah /\n* 290:/g;
s/\nJeremiah /\n* 300:/g;
s/\nLamentations /\n* 310:/g;
s/\nEzekiel /\n* 330:/g;
s/\nDaniel /\n* 340:/g;
s/\nHosea /\n* 350:/g;
s/\nJoel /\n* 360:/g;
s/\nAmos /\n* 370:/g;
s/\nObadiah /\n* 380:/g;
s/\nJonah /\n* 390:/g;
s/\nMicah /\n* 400:/g;
s/\nNahum /\n* 410:/g;
s/\nHabakkuk /\n* 420:/g;
s/\nZephaniah /\n* 430:/g;
s/\nHaggai /\n* 440:/g;
s/\nZechariah /\n* 450:/g;
s/\nMalachi /\n* 460:/g;

s/\nMatthew /\n* 470:/g;
s/\nMark /\n* 480:/g;
s/\nLuke /\n* 490:/g;
s/\nJohn /\n* 500:/g;
s/\nActs /\n* 510:/g;
s/\nRomans /\n* 520:/g;
s/\nI Corinthians /\n* 530:/g;
s/\nII Corinthians /\n* 540:/g;
s/\nGalatians /\n* 550:/g;
s/\nEphesians /\n* 560:/g;
s/\nPhilippians /\n* 570:/g;
s/\nColossians /\n* 580:/g;
s/\nI Thessalonians /\n* 590:/g;
s/\nII Thessalonians /\n* 600:/g;
s/\nI Timothy /\n* 610:/g;
s/\nII Timothy /\n* 620:/g;
s/\nTitus /\n* 630:/g;
s/\nPhilemon /\n* 640:/g;
s/\nHebrews /\n* 650:/g;
s/\nJames /\n* 660:/g;
s/\nI Peter /\n* 670:/g;
s/\nII Peter /\n* 680:/g;
s/\nI John /\n* 690:/g;
s/\nII John /\n* 700:/g;
s/\nIII John /\n* 710:/g;
s/\nxJude /\n* 720:/g;
s/\nRevelation of John /\n* 730:/g;

#s/(\d+):(\d+):(\d+)\r\n(\d+):(\d+)/$1:$2:$3\r\n$1:$4:$5/ while (/(\d+):\d+:\d+\r\n\d+:\d+/);

print;
