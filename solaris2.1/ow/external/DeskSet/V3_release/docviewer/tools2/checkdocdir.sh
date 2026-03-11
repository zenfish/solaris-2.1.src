#!/bin/sh

#
# Validate book's PostScript file directory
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



DOCPATH=`bookinfo -fpspath $BOOK` ||
{
	Error "can't find book info for $BOOK"
	exit 1
}


#
# See if directory containing PS files exists
#
checkfile -td $DOCPATH/$BOOK ||
{
	Error "document directory non-existent or unreadable: $DOCPATH/$BOOK"
	exit 1
}


exit 0
