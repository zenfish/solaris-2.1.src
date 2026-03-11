#!/bin/sh

#
# Verify a book's book database is in order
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
# Verify book database exists and is valid.
#
TOCPATH=`bookinfo -ftocpath $BOOK` ||
{
	Error "can't find book info for $BOOK"
	exit 1
}

Status "checking $BOOK basic consistency"
{ checkfile -ztf $TOCPATH/$BOOK.dir	&&
  checkfile -ztf $TOCPATH/$BOOK.pag; }   ||
{
	Error "book database does not exist or is unreadable: $TOCPATH/$BOOK"
	exit 1
}

docinfo "<$BOOK>" ||
{
	Error "$BOOK book database may be corrupt (can't find top level entry)"
	exit 1
}


#
# Do LDA consistency check
#
Status "checking $BOOK LDA consistency"
bookcheck $BOOK


#
# Check TOC page ranges
#
Status "checking $BOOK page ranges"
rangecheck $BOOK


exit 0
