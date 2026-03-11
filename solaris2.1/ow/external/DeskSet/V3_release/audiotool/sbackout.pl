#!/usr/local/bin/perl
#
# usage: sbackout file
#
# backout SCCS changes from the given file.

if ( @ARGV[0] =~ /^-DEBUG/ ) {
    $debug = 1;
    shift;
} else {
    $debug = 0;
}


if ($#ARGV < 0) {
    print "usage: sbackout file [file ...]\n";
    exit(1);
}

@files       = @ARGV;
$sid	     = "";

foreach $file ( @files ) {
    print "doing $file\n";
    print "\n";

    $ok = 0;
    while ( ! $ok ) {
	if ( ! &dohistory() ) {
	    next;
	}

	print "(b)ackout, (n)ext file, (q)uit? [bhnq]: ";
	$todo = <STDIN>;
	chop($todo);
	print "\n";

	if ( $todo eq "b" ) {
	    $status = &dobackout();
	} elsif ( $todo eq "h" ) {
	    &dohistory();
	} elsif ( $todo eq "n" ) {
	    $ok=1;
	} elsif ( $todo eq "q" ) {
	    &doexit(1);
	} else {
	    print "invalid input '$todo', please re-enter\n";
	}
    }
    print "\n";
}

sub dobackout
{
    # do an sccs fix on the current SID 
    &runcmd("sccs fix -r$sid $file");

    $save = $file . "-" . $sid;
    unlink($save);
    rename($file, $save);

    &runcmd("sccs unedit $file");

    return 1;
}

sub dohistory
{
    # bogus. this prints a blank line first, so `` won't work.
    # `sccs prt -y $file`;

    $pcmd = "sccs prt -y $file |";
    open(pcmd) || die "can't open pipe to $pcmd";
    while (<pcmd>) {
	next if (/^[	 ]*$/);	# skip blank line
	split;
	$sid = $_[2];
	last;
    }
    close(pcmd);

    printf "SID = %s\n", $sid;

    $hfile =  $file . "-" . $sid . ".HIST";
    unlink($hfile);
    $hfile = ">" . $file . "-" . $sid . ".HIST";

    $pcmd = "sccs prs -r$sid $file |";

    open(pcmd) || die "can't open pipe $pcmd";
    open(hfile) || die "can't open file $hfile";
    
    # save history to hist file for this rev
    while(<pcmd>) {
	print $_;
	print hfile $_;
    }
    close(pcmd);
    close(hfile);

    return 1;
}

sub doexit
{

    exit($_);
}

# run a cmd and exit if there's an error
sub runcmd
{
    local($cmd) = @_;

    print "$cmd\n" if $debug;
    print `$cmd`;
    if ( $? != 0 ) {
	print "$cmd failed\n";
	&doexit(1);
    }
}

# run a cmd and ignore exit status
sub iruncmd
{
    local($cmd) = @_;

    print "$cmd\n" if $debug;
    print `$cmd`;
}

