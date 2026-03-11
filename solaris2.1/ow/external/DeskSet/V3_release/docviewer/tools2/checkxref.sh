#!/bin/sh

#
# Check book references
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
# 
#
Status "checking $BOOK book references"
bookdump $BOOK | xargs -n1 doxref


exit 0
