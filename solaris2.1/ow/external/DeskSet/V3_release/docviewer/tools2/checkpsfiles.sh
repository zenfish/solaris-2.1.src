#!/bin/sh

#
# Validate PostScript files in a book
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

checkdocdir $BOOK || exit 1


#
# Check the PostScript files referenced in the 'view' and 'print' links,
# and indirectly in 'printfile' links of each document in book.
#
listbookfiles $BOOK | sort | uniq | xargs checkps


exit 0
