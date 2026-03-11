#!/bin/sh

#
# Check man pages
#

USAGE="[collection]"
VIEWMAN=viewman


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
# See if all standard OpenWindows 2.0 and DocViewer man pages are present.
#
Status "checking OW2 & DocViewer man pages"
cat $COLLECTION.ow2man						|
	grep -v '^#'						|
	grep -v '^$'						|
	awk '{ printf("<OWV2REFMAN>%s.%s\n", $1, $2) }'		|
	xargs docinfo -v 2>&1					|
	sed -e 's/docinfo: can.t find document /error: No man page: /g'


#
# See if all standard SunOS 4.1.1 man pages are present.
#
Status "checking 4.1.1 man pages"
cat $COLLECTION.man						|
	grep -v '^#'						|
	grep -v '^$'						|
	awk '{ printf("<REFMAN%.1s>%s.%s\n", $2, $1, $2) }'	|
	xargs docinfo -v 2>&1					|
	sed -e 's/docinfo: can.t find document /error: No man page: /g'

exit 0
