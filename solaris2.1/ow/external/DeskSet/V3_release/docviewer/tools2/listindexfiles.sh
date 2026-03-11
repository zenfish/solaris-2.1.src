#!/bin/sh

#
# List files comprising search index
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
# Get search path
#
SEARCHPATH=`bookinfo -fsearchpath $COLLECTION` ||
{
	Error "can't find book info for $COLLECTION"
	exit 1
}

[ $SEARCHPATH != "" ] ||
{
	Error "no search index specified for $COLLECTION"
	exit 1
}

CNAME=`basename $SEARCHPATH`
SEARCHPATH=`dirname $SEARCHPATH`

SUFFIXES="cat cfg cix dct ref"

set -- $SUFFIXES
while [ $1 ] ; do
	echo $SEARCHPATH/$CNAME.$1
	shift 1
done

echo $SEARCHPATH/fultext.ftc
echo $SEARCHPATH/Keys


exit 0
