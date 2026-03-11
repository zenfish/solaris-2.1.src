#!/bin/sh
#
# Check Page View:
# 	Uses the Viewer to scan through the pages of a book,
# reporting on pages which break the Viewer.
#
# Input:        $1      name of book 
# Environment: BOOKINFO must point to the bookinfo file to use
# Flags:        -v 	Verbose mode
#		-q	Quiet Mode; only report errors
#		-r	Remote mode; run the viewer on another system
#
# Notes:  uses basename and getopt, so requires sysV optional sw
#	This script assumes that only one Viewer is running on the
# system.  Don't abuse it's trust.
#
USAGE="[-vq r <host>] <bookid>"

# Common utilities
#
Error()         { echo "$PROG: error: $*"; }
Warning()       { echo "$PROG: warning: $*"; }
Status()        { echo "===== $PROG: $*"; }
Usage()         { echo "usage: $PROG: $USAGE"; }
CheckBookInfo() { [ ${BOOKINFO:-""} = "" ]  && NoBookInfo; }
NoBookInfo()    { Error "environment variable BOOKINFO not set"; exit 1; }

#
# Routine to check if the Viewer died; if so, attempt to restart it.
# exit if the viewer won't restart.
#
# Inputs: Current page #, last known location
#
# Note explicit use of PS_CMD, so that the script will operate in svr4 and sunos environments
#
checkviewer() 
{
    $PS_CMD -axl | grep -i "docviewer" > /dev/null ||
	{
	DATE=`date '+%m/%d %H:%M'`
	Error Viewer process gone! $DATE, page $1, after $2
	# 
	# Don't restart the viewer a second time in the same place
	#
	if [ "$RESTART" != $2 ] ; then
		[ $QUIET ] || Status Attempting to restart Viewer
		[ $RUNHOST ] && EXEC="rsh $RUNHOST"
		$EXEC viewopen "$2" || 
	    	{
			Error Viewer restart failed.
			exit 1
	    	}
		RESTART=$2
	else
		Status Aborting to avoid endless loop! $DATE, after $2
		exit 1
	fi

	return 0	# return good signal if Viewer restarted
	}

    return 1		# return False if Viewer is running
}		# end of checkviewer
	    
# Variables
#
PROG=`basename $0`
PAGE=0				# Page count variable

# Check the environment
#
CheckBookInfo

# Get the command-line flags
#
while getopts vqr: ARG; do
        case $ARG in
                v)      # verbose mode
                        VERBOSE=TRUE
                        ;;
                q)      # quiet mode 
                        QUIET=TRUE
                        ;;
                r)      # remote mode 
                        RUNHOST=$OPTARG
                        VO_ARGS="-display $OPTARG:0"
	esac
done

# Shift all options off the stack
#
shift `expr $OPTIND - 1 `

[ $# -eq 1 ]  ||  { Usage ; exit 1; }

# find the correct ps 
#
if [ -x /usr/ucb/ps ] ; then
	PS_CMD=/usr/ucb/ps
else
	PS_CMD=ps
fi

BOOK=$1

[ $VERBOSE ] && Status Running $0
[ $QUIET ] || Status checking book $BOOK
[ $VERBOSE ] && Status Starting at: `date '+%m/%d %H:%M'`

#
# Open the book/Start the Viewer
#
viewopen $VO_ARGS "<$BOOK>"

# 
# Get the number of pages for the book
#
NUMPAGES=`docinfo -f range "<$BOOK>" | awk '{ print $3 }' `

[ $QUIET ] || Status Number of pages for $BOOK is: $NUMPAGES

#
# Get to work: loop over the number of pages, and load the next page:
#
while [ $PAGE -lt $NUMPAGES ] ; do
    #
    #	Open the next page
    #
    PAGE=`expr $PAGE + 1`
    viewopen $VO_ARGS "view::next" ||
    {
	checkviewer $PAGE $OLD_LOC ||
	    Error Could not open page: `date '+%m/%d %H:%M'`, page $PAGE, after $OLD_LOC
	if [ "$RETRY" = "$OLD_LOC" ] ; then
		# if we've tried this page before, quit
		Status Aborting to avoid loop! `date '+%m/%d %H:%M'` after $OLD_LOC
		break
	else
    		PAGE=`expr $PAGE - 1`
		RETRY=$OLD_LOC
		continue
	fi
    }

    #
    # Make sure we really went somewhere
    #
    LOC="`dvwhere | sed s"/view://" `"

    if [ ! "$LOC" ] ; then
	if checkviewer $PAGE $OLD_LOC ; then
    	    PAGE=`expr $PAGE - 1`
	else
	    Warning Could not get location: `date '+%m/%d %H:%M'`, page $PAGE, after $OLD_LOC
	fi

    elif [ $LOC = "$OLD_LOC" ] ; then
	Error Location unchanged: `date '+%m/%d %H:%M'`, page $PAGE, $OLD_LOC
    else 
	OLD_LOC=$LOC
	[ $VERBOSE ] && Status Displaying page $PAGE, $LOC
    fi
done

viewopen $VO_ARGS "view::next" &&
	Error Extra pages after end of book 

[ $QUIET ] || Status done checking book $BOOK

exit 0
