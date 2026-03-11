#!/bin/sh

#
# List collection cruft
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
# List toc database files
#
listbooks $COLLECTION		|
	awk '{ printf("%s.dir\n", $1);  printf("%s.pag\n", $1); }'


#
# List postscript files
#
listbooks $COLLECTION		|
	xargs -n1 listbookfiles


#
# List search index files
#
listindexfiles $COLLECTION

exit 0
