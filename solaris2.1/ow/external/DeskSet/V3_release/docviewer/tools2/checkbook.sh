#!/bin/sh

#
# Check a book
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
# Check consistency of book's TOC database,
#
Status "checking $BOOK TOC database"
checkbookdb $BOOK


#
# Check book's PostScript files
#
Status "checking $BOOK PostScript files"
checkpsfiles $BOOK


#
# Check book's page count.
#
Status "checking $BOOK page counts"
checkbookpages $BOOK


#
# Check for cruft in book's PS directory
#
Status "checking $BOOK for cruft"
listbookcruft $BOOK | sed -e 's,^,$prog: warning: cruft: ,g'


exit 0
