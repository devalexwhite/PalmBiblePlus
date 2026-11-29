use File::Copy;

open IN, $ARGV[0] or die "Can't open rcp file";

$line = ( grep (/VERSION\s+ID\s+1/, <IN>) )[ 0 ];

close IN;

if ( $line eq "" ) {
    die "Failure to find version string.";
}

$line =~ /VERSION\s+ID\s+1\s+\"(.*)\"/;
$ver  = $1;
$ver  =~ s/\./_/g;
$newName = $ARGV[1];
$newName =~ s/\.zip$/-$ver.zip/;

$ARGV[1] eq $newName or copy($ARGV[1],$newName) or die "Can't copy";

print $newName;
