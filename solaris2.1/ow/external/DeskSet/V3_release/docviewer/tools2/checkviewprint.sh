#!/bin/sh
#
# Check Viewprint:
# 	Tests viewprint/LDA by printing each section of a book
# to a temp file, reporting on pages which fail, produce 
# zero-length files or files with the wrong number of pages
#
# Input:        $1      name of book 
# Environment: BOOKINFO must point to the bookinfo file to use
# Flags:        -v 	Verbose mode
#		-q	Quiet Mode; only report errors
#
# Notes:  uses basename and getopt, so requires sysV optional sw
#	Some of the print files are likely to be big, so pick the
#	temporary directory carefully
#
USAGE="[-vq] <bookid>"

TEMPDIR=/tmp
TEMPFILE=$TEMPDIR/checkviewprint.$$

# Common utilities
#
Error()         { echo "$PROG: error: $*"; }
Warning()       { echo "$PROG: warning: $*"; }
Status()        { echo "===== $PROG: $*"; }
Usage()         { echo "usage: $PROG: $USAGE"; }
CheckBookInfo() { [ ${BOOKINFO:-""} = "" ]  && NoBookInfo; }
NoBookInfo()    { Error "environment variable BOOKINFO not set"; exit 1; }

# Variables
#
PROG=`basename $0`

# Get the command-line flags
#
while getopts vl ARG; do
        case $ARG in
                v)      # verbose mode
                        VERBOSE=TRUE
                        ;;
                q)      # quiet mode 
                        QUIET=TRUE
                        ;;
	esac
done

# Shift all options off the stack
#
shift `expr $OPTIND - 1 `

[ $# -eq 1 ]  ||  { Usage ; exit 1; }

BOOK=$1

[ $VERBOSE ] && Status Running $0
[ $QUIET ] || Status checking book $BOOK

#
# Get to work: List the ids for the book, and for each id
# try to print it out.
#
bookdump $BOOK |
    while read ID ; do
	#
	# Try to print the ID; redirect stderr into stdout, so we see it.
	#
	if viewprint -f $TEMPFILE $ID 2>&1 ; then
	    #
	    # Now see if we got a real PostScript file from it
	    # we can use checkps for this, since the file is identical
	    # to the AnswerBook version.
	    #
	    checkps $TEMPFILE 2>&1 | sed "s:$TEMPFILE:$ID:g"

	    #
	    # One last check; does it appear to have the right
	    # number of pages?
	    # Get the number of pages from the LDA;
	    # "range" returns "<start> - <end>", so we need to subtract
	    #
	    LDAPAGES=`docinfo -f range "$ID" | awk '{ print 1+$3-$1 }' `

	    #
	    # Now figure out the number of pages the file thinks it
	    # has.  Sometimes there are duplicate %%Pages comments -
	    # just take the first one.
	    #
	    ACTUAL=`egrep '^%%Pages:[       ]*[0-9].*$' $TEMPFILE   |\
                	head -1 | awk '{ print $2 }'`

	    [ "$LDAPAGES" ] &&
	    {
		#
		# OK, we don't always have the range in the LDA,
		# if not, skip the test.
		#
		[ $LDAPAGES = $ACTUAL ] ||
			Error "Wrong number of pages printed for $ID,"\
			    "expected $LDAPAGES pages, got $ACTUAL pages"
	    }

	    [ $VERBOSE ] &&
		Status Printed $ID, $ACTUAL pages printed.

	else
		Error viewprint failed for id $ID
	fi
    done

[ $QUIET ] || Status done checking book $BOOK

#
# Clean up
#
[ -f $TEMPFILE ] && rm -f $TEMPFILE

exit 0
