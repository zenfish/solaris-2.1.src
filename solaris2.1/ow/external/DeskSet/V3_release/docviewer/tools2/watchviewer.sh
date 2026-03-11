#!/bin/sh

#
# Watch what the viewer is doing
#

USAGE=""

DVWHERE=dvwhere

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
[ $# -eq 0 ]  ||  { Usage ; exit 1; }


while true
do
	WHERE=`$DVWHERE`
	if [ "$WHERE" = "" ] ; then
		Error "where am I?"
		continue;
	fi

	ID=`echo "$WHERE" | awk -f: '{ print $2 }'`
	PAGE=`echo "$WHERE" | awk -f: '{ print $3 }'`
	TITLE=`docinfo -f title "$ID"`

	echo "Page $PAGE of $TITLE	$ID"
done

exit 0

