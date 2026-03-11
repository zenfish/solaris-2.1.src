#!/bin/sh 
#
# Check Links:
# 	Validate links in the PostScript files in a book.
#
# Input:        $1      name of book 
# Environment: BOOKINFO must point to the bookinfo file to use
# Flags:        -v 	Verbose mode
#		-l	local; check only links to the current book
#
# Notes:  uses getopt, so requires sysV optional sw
#
USAGE="[-vl] <bookid>"

# Common utilities
#
Error()         { echo "$PROG: error: $*"; }
Warning()       { echo "$PROG: warning: $*"; }
Status()        { echo "===== $PROG: $*"; }
Usage()         { echo "usage: $PROG: $USAGE"; }
CheckBookInfo() { [ ${BOOKINFO:-""} = "" ]  && NoBookInfo; }
NoBookInfo()    { Error "environment variable BOOKINFO not set"; exit 1; }

PROG=$0

# Get the command-line flags
#
while getopts vl ARG; do
        case $ARG in
                v)      # verbose mode
                        VERBOSE=TRUE
                        ;;
                l)      # local mode 
                        LOCAL="TRUE"
                        ;;
	esac
done

# Shift all options off the stack
#
shift `expr $OPTIND - 1 `

[ $# -eq 1 ]  ||  { Usage ; exit 1; }

BOOK=$1

#checkdocdir $BOOK || exit 1	- is this necessary?

[ $VERBOSE ] && Status checking book $BOOK
[ "$VERBOSE" -a "$LOCAL" ] && 
	Status local mode: only references to $BOOK will be checked

# If in local mode, set up the flag to checkfilelinks, so only local
# references are checked
#
[ $LOCAL ] &&
	LOCAL="-b $BOOK"

#
# Check the PostScript files referenced in the 'view' and 'print' links,
# and indirectly in 'printfile' links of each document in book.
#
listbookfiles $BOOK 	| 
	sort 		| 
	uniq 		| 
	xargs -n1 checkfilelinks -r $BOOK $LOCAL

[ $VERBOSE ] && Status done checking book $BOOK

exit 0
