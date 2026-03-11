#!/bin/sh

#
# List all files comprising a collection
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



#
# List toc database files
#
listtocfiles $COLLECTION


#
# List search index files
#
listindexfiles $COLLECTION


#
# List postscript files
#
listbooks $COLLECTION		|
	xargs -n1 listbookfiles

exit 0
