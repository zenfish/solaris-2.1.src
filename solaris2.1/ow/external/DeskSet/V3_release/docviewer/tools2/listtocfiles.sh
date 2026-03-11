#!/bin/sh

#
# List all toc database files for a collection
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
# Get toc directory path
#
TOCPATH=`bookinfo -ftocpath $COLLECTION` ||
{
	Error "can't find TOC path for collection $COLLECTION"
	exit 1
}

[ $TOCPATH = "" ] &&
{
	Error "no TOC path specified for $COLLECTION"
	exit 1
}


#
# List toc database files
#
listbooks $COLLECTION							|
	sed -e "s,.*,$TOCPATH/&,g"					|
	awk '{ printf("%s.dir\n", $1);  printf("%s.pag\n", $1); }'


exit 0
