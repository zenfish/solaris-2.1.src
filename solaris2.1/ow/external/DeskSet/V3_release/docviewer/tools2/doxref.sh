#!/bin/sh

#
# Check book links for title and label consistency
#

USAGE="[docid]"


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
DOCID=$1
CheckBookInfo



#
# Decide whether this is a book link.
# If its child id is of the form '<bookid>', then it is.
# Otherwise, just exit.
#
LINKID=`docinfo -fchild "$DOCID"`
key=`echo "$LINKID" | sed -e 's/.*>//g'`
[ "$key" != "" ] && exit 0


#
# Compare titles of the original entry and its book link.
# They should match.
#
doctitle=`docinfo -f title "$DOCID"`
linktitle=`docinfo -f title "$LINKID"`

[ "$doctitle" = "$linktitle" ]		||
{
	Error "titles don't match for $DOCID ($doctitle) and $LINKID ($linktitle)"
	exit 1
}


#
# Compare labels of the original entry and its book link.
# They should match.
#
doclabel=`docinfo -f label "$DOCID"`
linklabel=`docinfo -f label "$LINKID"`

[ "$doclabel" = "$linklabel" ]		||
{
	Error "labels don't match for $DOCID ($doclabel) and $LINKID ($linklabel)"
	exit 1
}


exit 0
