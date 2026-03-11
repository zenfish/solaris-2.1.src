#!/usr/local/bin/perl
#
# usage: smerge-update build-tree dev-tree dir file-name sid [sid ...]
#
# update the build SCCS tree with deltas from the development
# tree. prompts for CRT # and bug ID to reference if none specified yet.

$debug = 0;
$copy = 1;
$fast = 1;

while ( $#ARGV >= 0 && (@ARGV[0] =~ /^-/) ) {
    if ( @ARGV[0] =~ /^-DEBUG/ ) {
	$debug = 1;
	printf STDERR "DEBUG mode enabled\n";
	shift;
    } elsif ( @ARGV[0] =~ /^-c/ ) {
	$copy = 0;
	printf STDERR "CRT mode enabled\n";
	shift;
    } elsif ( @ARGV[0] =~ /^-p/ ) {
	printf STDERR "PROMPT mode enabled\n";
	$fast = 0;
	shift;
    } else {
	printf STDERR "warning: '%s' bad arg, ignored\n", @ARGV[0];
	shift;
    }
}

$build_tree = @ARGV[0]; shift;
$dev_tree   = @ARGV[0]; shift;
$dir        = @ARGV[0]; shift;
$file       = @ARGV[0]; shift;
@sidlist    = @ARGV;

# $pager =  $ENV{'PAGER'};
# $pager = "more" if (length($pager) == 0);

if ((length($build_tree) == 0) ||
    (length($dev_tree) == 0) ||
    (length($dir) == 0) ||
    (length($file) == 0) ||
    ($#sidlist < 0))
{
    print "usage: smerge-update built_tree dev_tree dir file sid [sid ...]\n";
    exit(1);
}

print "";
print "build_tree = $build_tree\n";
print "dev_tree   = $dev_tree\n";
print "dir        = $dir\n";
print "file       = $file\n";
print "sid list   = @sidlist\n";
print "";

# check out the last version from the build tree. go through the
# list of new SID's and present user with comments and optionally
# diff's. ask user to either exclude or update with SID.

$tmpfile = "," . $file;
$newfile = "," . $file . ".new";
$dev_sfile = $dev_tree . "/" . $dir . "/SCCS/s." . $file;
$bld_sfile = $build_tree . "/" . $dir . "/SCCS/s." . $file;
$bld_dir = $build_tree . "/" . $dir;
$dev_dir = $dev_tree . "/" . $dir;
$comments= "," . $file . ".comments";
$exclude = "";

chdir($bld_dir);

unlink($tmpfile);
print "sccs get -k $bld_dir/$file -G$tmpfile\n" if $debug;
print `sccs get -k $bld_dir/$file -G$tmpfile`;

foreach $sid ( @sidlist ) {
    print "checking SID $sid ...\n";

    &dohistory();

    $ok = 0;
    $first = 1;
    while ( ! $ok ) {
	if ( $fast && $first ) {
	    $todo = "c";
	    $first = 0;		# in case of errors
	} else {
	    print "(c)heckin, (h)istory, (d)iff, (e)xclude, (n)ext, (q)uit? [chdenq]: ";
	    $todo = <STDIN>;
	    chop($todo);
	    print "\n";
	}

	if ( $todo eq "c" ) {
	    $status = &docheckin();
	    if ( ! $status ) {
		print "checkin failed\n";
	    } else {
		# &doexclude();
		$ok=1;
	    }
	} elsif ( $todo eq "h" ) {
	    &dohistory();
	} elsif ( $todo eq "d" ) {
	    &dodiffs();
	} elsif ( $todo eq "e" ) {
	    &doexclude();
	    $ok=1;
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

sub doexclude
{
    if ( length($exclude) == 0) {
	$exclude = "-x" . $sid;
    } else {
	$exclude = $exclude . "," . $sid;
    }
}

sub docheckin
{
    # gather the comments from the new sccs file 
    $spipe="sccs prs -r$sid $dev_sfile |";

    open(spipe) || die "can't open pipe for $spipe";

    $cout = ">" . $comments; 
    open(cout) || die "can't open output file $comments";

    $cstart=0;

    $hasbugid=0;		# check for bugid/crt already in comments
    $hascrt=0;

    while(<spipe>) {
	chop;

	next if (/^[\s]*$/);	# ignore empty line(?!)

	if (/^COMMENTS:/) {
	    $cstart = 1;
	    print "Original comment:\n"; 
	    next;
	}

	if ( $cstart ) {
	    $hascrt = 1 if ( /^CRT Approved:/ );
	    $hasbugid = 1 if ( /^Related Bug ID/ );
	    print "$_\n";
	    print cout "$_\\\n";
	}
    }
    close(spipe);
    close(cout);

    # get CRT & BugID

    if ( ! $copy ) {
	$crt = "";
	while ( ! $hascrt ) {
	    print "\n";
	    print "Enter CRT \#: ";
	    $crt = <STDIN>;
	    chop($crt);
	    
	    if ( length($crt) <= 0 ) {
		print "can't check in w/o a CRT \#, reenter (or ^C to quit)\n";
		return 0;
	    } else {
		$hascrt = 1;
	    }
	}
	
	$bugid = "";
	if ( ! $hasbugid ) {
	    print "Enter Bug ID's \#: ";
	    $bugid = <STDIN>;
	    chop($bugid);
	}
    }

    if ( ! $debug ) {
	&runcmd("sccs edit $file");
	$bckup="," . $file;
	unlink($bckup);
	rename($file, $bckup);
	&runcmd("sccs get -k -r$sid $exclude $dev_sfile -G$file");
    }

    # open pipe to sccs delta and stuff comments into it

    if ( ! $debug ) {
	$spipe = "|sccs delta $file";

	open(spipe) || die "can't open pipe to $spipe\n";
	open(comments) || die "can't open comments file\n";
	
	# first dump out CRT/Bug ID #'s if set (and not there already)
	if ( ! $copy ) {
	    print spipe "CRT Approved: \#$crt\\\n" if (length($crt));
	    print spipe "Related Bug ID's: $bugid\\\n" if (length($bugid));
	}

	# add all the original comments
	while(<comments>) {
	    print spipe $_;
	}

	if ( $copy ) {
	    print spipe "\n";
	}

	close(spipe);
	close(comments);
    } else {
	# first dump out CRT/Bug ID #'s if set (and not there already)
	print "CRT Approved: \#$crt\\\n" if (length($crt));
	print "Related Bug ID's: $bugid\\\n" if (length($bugid));

	open(comments) || die "can't open comments file\n";
	
	while(<comments>) {
	    print $_;
	}
	close(comments);
    }

    # now that the checkin is done, check out a copy of the latest
    # rev and that's our new basis for diffs.

    unlink($tmpfile);
    print "sccs get -k $file -G$tmpfile\n" if $debug;
    print `sccs get -k $file -G$tmpfile`;

    return 1;
}

sub dodiffs
{
    unlink($newfile);
    &runcmd("sccs get -k -r$sid $exclude $dev_sfile -G$newfile");
    &iruncmd("diff -c $tmpfile $newfile");
}

sub dohistory
{
    &iruncmd("sccs prs -r$sid $dev_sfile");
}

sub doexit
{

    unlink($newfile);
    unlink($tmpfile);
    unlink($comments);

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

