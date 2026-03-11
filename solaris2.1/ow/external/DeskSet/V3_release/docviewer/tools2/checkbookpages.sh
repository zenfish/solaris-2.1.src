#!/bin/sh

#
# Compare the page count for file-level documents ("file=yes")
# with the corresponding PostScript file.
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
# Count pages in documents PostScript file.
#
PSPageCount()
{
	docid=$1
	PSFILE=`docinfo -fview "$docid" | awk -F: '{print $2}'`
	PSFILE=$DOCPATH/$BOOK/$PSFILE

	count=`grep %%Page: $PSFILE | wc -l`

	echo $count
}


DOCPATH=`bookinfo -fpspath $BOOK`
PSFILE=
DOCID=


bookdump $BOOK |
	while read DOCID
	do
		docinfo -f file "$DOCID" | grep -s "yes"  ||  continue

		range=`docinfo -f range "$DOCID" | sed -e 's/ //g'`
		[ -n "$range" ] || continue

		doccount="`echo $range | awk -F- '{ print $2 - $1 + 1 }'`"
		pscount=`PSPageCount "$DOCID"`

		if [ $doccount -ne $pscount ] ; then
			Error "page count discrepancy between $DOCID ($doccount pp) and $PSFILE ($pscount pp)"
		fi
	done


exit 0
