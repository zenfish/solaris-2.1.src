#!/bin/sh

#
# Verify that 'viewman' is working correctly.
#

USAGE=""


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
CheckBookInfo


#
# CheckManPage
#
CheckManPage()
{
	viewman -n          $name > /dev/null 2>&1	||
		Error "no man page for $name"
	viewman -n $section $name > /dev/null 2>&1	||
		Error "no man page for $name($section)"
}


#
# See if 'viewman' can find all the man pages in the collection.
#
Status "checking viewman"
bookinfo -l						|
	grep REFMAN					|
	xargs -n1 bookdump				|
	sed -e 's/<.*>//g'				|
	grep "..*\.[1-8][a-z]*"				|
	while read id
	do
		name=`   echo $id | sed -e 's/\.[1-8][a-z]*//g'`
		section=`echo $id | sed -e 's/.*\.//g'`
		CheckManPage $name $section
	done


exit 0
