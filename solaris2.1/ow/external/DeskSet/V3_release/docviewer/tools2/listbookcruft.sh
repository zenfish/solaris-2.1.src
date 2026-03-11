#!/bin/sh

#
# List all the cruft in a book document (PS) directory
#

USAGE="[bookid]"


#
# Common utilities
#
Error()		{ echo "$prog: error: $*"; }
Warning()	{ echo "$prog: warning: $*"; }
Status()	{ echo "===== $prog: $*"; }
Usage()		{ echo "usage: $prog: $USAGE"; }
CheckBookInfo()	{ [ ${BOOKINFO:-""} = "" ]  && NoBookInfo; }
NoBookInfo()	{ Error "environment variable BOOKINFO not set"; exit 1; }


prog=`basename $0`
[ $# -eq 1 ]  ||  { Usage ; exit 1; }
BOOK=$1
CheckBookInfo


#
# Make sure document directory exists
#
checkdocdir $BOOK || exit 1

DOCPATH=`bookinfo -fpspath $BOOK`


#
# Generate a list of all files we *expect* to be there (listbookfiles)
# and a list of all files that actually *are* there (find ...).
# Merge the two lists and find files that are not in both lists (sort ...).
# Of those files, the ones that appear in the document directory (xargs ls ...)
# are the cruft.
#
{ listbookfiles $BOOK ; find $DOCPATH/$BOOK -print ; }	| \
	sort | uniq -u					| \
	xargs ls -1d 2> /dev/null			| \
	grep -v "^$DOCPATH/$BOOK$"


exit 0
