#!/bin/sh

#
# List all non-collection files on a CD image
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


checkfile -ztf $COLLECTION.execs	||  exit 1
checkfile -ztf $COLLECTION.nonexecs	||  exit 1

cat $COLLECTION.execs
cat $COLLECTION.nonexecs

exit 0
