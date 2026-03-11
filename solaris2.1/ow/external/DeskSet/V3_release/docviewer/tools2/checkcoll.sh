#!/bin/sh

#
# Verify consistency of a document collection
#


USAGE="[collection]"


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
COLLECTION=$1
CheckBookInfo


#
# Check collection's search index
#
checkindex $COLLECTION


#
# Check each book in collection
#
listbooks $COLLECTION	|
	xargs -n1 checkbook


#
# Check collection's cross references (i.e., book links)
#
checkxref $COLLECTION


#
# Check collection's hypertext links
#
listbooks $COLLECTION	|
	xargs -n1 checklinks


#
# Check collection's man pages
#
checkmanpages $COLLECTION


exit 0
