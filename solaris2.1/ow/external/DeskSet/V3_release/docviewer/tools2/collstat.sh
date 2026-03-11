#!/bin/sh

#
# Get collection statistics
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


#
# Count number of books in collection
#
BookCount()
{
	listbooks $COLLECTION			|
		wc -l
}


#
# Count number of hypertext links in collection
#
LinkCount()
{
	listbooks $COLLECTION			|
		while read book ; do
			DOCPATH=`bookinfo -fpspath $book`
			find $DOCPATH/$book -type f -print
		done				|
		xargs grep '^%%Link:'		|
		wc -l
}


#
# Count number of documents in collection
#
DocCount()
{
	listbooks $COLLECTION			|
		xargs -n1 bookdump		|
		wc -l
}


#
# Count number of pages in collection
#
PageCount()
{
	TOTAL=0
	for bookid in `listbooks $COLLECTION`
	do
		range=`docinfo -f range "<$bookid>" | sed -e 's/ //g'`
		[ -n "$range" ] || continue
		count="`echo $range | awk -F- '{ print $2 - $1 + 1 }'`"
		TOTAL=`expr $TOTAL + $count`
		echo "$bookid": $count
	done
	echo $TOTAL
}


#
# Count number of man pages in collection
#
ManPageCount()
{
	listbooks $COLLECTION			|
		grep REFMAN			|
		xargs -n1 bookdump		|
		wc -l
}


#
# Count number of searchable items in collection's search index
#
SearchItemCount()
{
	FULPATH=`bookinfo -fsearchpath $COLLECTION`
	FULPATH=`dirname $FULPATH`
	export FULPATH
	ftcout $COLLECTION		|
		grep '^f 65'		|
		wc -l
}


#
# Count number of search terms in collection's search index
# (including numbers)
#
SearchTermCount()
{
	FULPATH=`bookinfo -fsearchpath $COLLECTION`
	FULPATH=`dirname $FULPATH`
	export FULPATH
	ftiprt $COLLECTION		|
		awk '{ print $5 }'	|
		wc -l
}


#
# Get subsection-level page statistics for collection
# List the number of pages in each leaf-level subsection
#
SubsectionPageStats()
{
	echo -n "====== Subsection page statistics: "
	listbooks $COLLECTION			|
		xargs -n1 bookdump		|
		while read docid
		do
			child="`docinfo -f child $docid`"
			[ -n "$child" ] && continue
			range="`docinfo -f range $docid`"
			[ -n "$range" ] || continue
			count="`echo $range | awk '{ print $3 - $1 + 1 }'`"

			book="`echo $docid | sed -e 's/.*<//g' -e 's/>.*//g'`"
			echo "$book $count"
		done				|
		sort +1 -rn			|
		uniq -c
}


prog=`basename $0`
[ $# -eq 1 ]  ||  { Usage ; exit 1; }
COLLECTION=$1
CheckBookInfo


echo "====== Number of books: `BookCount`"

echo "====== Number of hypertext links: `LinkCount`"

echo "====== Number of documents: `DocCount`"

echo "====== Number of manual pages: `ManPageCount`"

echo "====== Total pages: `PageCount`"

echo "====== Searchable items: `SearchItemCount`"

echo "====== Search terms in index: `SearchTermCount`"

#echo "====== Subsection page statistics: "
#SubsectionPageStats

exit 0
