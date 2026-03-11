#! /bin/sh 
#
# Check Links:
# 	Validate Docudisc-style links in a PostScript file against the book
# database.
#
# Input: $1      	name of file
# Environment: BOOKINFO must point to the bookinfo file to use
# Flags: -v 		Verbose mode
#	 -b <bookid>	book mode; check only links to the specified book
#	 -r <bookid>	report book; add specified book id to error
#			messages, to help sort output
#
# Notes:  uses getopt, so requires sysV optional sw
# 	currently only checks view links.
#
USAGE="[-vb <bookid> -r <bookid> ] <file>"

# Common utilities
#
Error()         { echo "$PROG: error: $*"; }
Warning()       { echo "$PROG: warning: $*"; }
Status()        { echo "===== $PROG: $*"; }
Usage()         { echo "usage: $PROG: $USAGE"; }
CheckBookInfo() { [ ${BOOKINFO:-""} = "" ]  && NoBookInfo; }
NoBookInfo()    { Error "environment variable BOOKINFO not set"; exit 1; }

PROG=$0
BOOK="."

# Get the command-line flags
#
while getopts vb:r: ARG; do
        case $ARG in
                v)      # verbose mode
                        VERBOSE=TRUE
                        ;;
                b)      # book mode 
                        BOOK=$OPTARG
                        ;;
                r)      # report book 
                        RPT="$OPTARG"
                        ;;
	esac
done

# Shift all options off the stack
#
shift `expr $OPTIND - 1 `

[ $# -eq 1 ]  ||  { Usage ; exit 1; }

[ "$VERBOSE" ] && Status checking $1

[ "$VERBOSE" -a $BOOK != "." ] && Status only validating links to $BOOK

# Check the view links
#
grep '^%%Link:' $1 	| 	# find links
	grep ':view:' 	|	# make sure they are view links
    	sed -e "s/.*%%Link:[^:]*:[^:]*:[^:]*:view://" -e "s/:$//"  |
				# remove the uninteresting portions, 
				# and strip trailing ":"s
      	sort 		| 
        uniq 		|	# only check each unique link once
	grep -e $BOOK 	|	# only check local references, if set
	while read LINK ; do
		docinfo $LINK ||
			Error bad view link in $RPT, $1"	"$LINK
	done

exit 0
