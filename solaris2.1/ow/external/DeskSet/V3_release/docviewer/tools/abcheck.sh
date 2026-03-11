#!/bin/sh
#
# @(#)abcheck.sh	1.1 12 Mar 1991 Copyright 1990, 1991 Sun Microsystems, Inc.
#
# Check basic AnswerBook configuration info
#
# Exit status 0 means everything is okay
#
# Usage:
#	ab_checkenv
#

prog=`echo $0 | sed -e 's,.*/,,g'`


#
# Make sure BOOKINFO is set
#
[ ${BOOKINFO:-"NotSet"} != "NotSet" ]		||
[ -r $HOME/.bookinfo ]				||
[ -r /etc/bookinfo ]				||
{
	echo "$prog: environment variable BOOKINFO not set"
	exit 1
}


#
# Check TOC database path.
#
tocpath=`bookinfo -b docudisc`
[ -r $tocpath/docudisc.dir ]			&&
[ -r $tocpath/docudisc.pag ]			||
{
	echo "$prog: TOC database not found"
	exit 1
}


#
# Check PostScript path.
#
pspath=`bookinfo -d docudisc`
[ -d $pspath ]					||
{
	echo "$prog: PostScript directory not found"
	exit 1
}


#
# Check search index.
# Search path is either a full path name for the search index, e.g.:
#
#		/usr/docudisc/sr_index/docudisc
#
# or a specification for a remote index:
#
#		docudisc@search_host
#
# If it's the former, just make sure the right files are there.
# If it's the latter, make sure the Ful/Text search daemon (ftserver)
# has an entry either in the NIS services.byname map (if NIS is running)
# or in /etc/services.
#
searchpath=`bookinfo -s docudisc`

if [ "`echo "$searchpath" | grep @`" = "$searchpath" ]
then
	if /usr/etc/rpcinfo -p | grep -s ypbind
	then
		ypcat services | grep -s fultext	||
		{
			echo "$prog: no NIS services entry for fultext"
			exit 1
		}
	else
		grep -s fultext /etc/services		||
		{
			echo "$prog: no /etc/services entry for fultext"
			exit 1
		}
	fi
else
	[ -r $searchpath.cfg ]				||
	{
		echo "$prog: search index configuration error"
		exit 1
	}
fi


exit 0
