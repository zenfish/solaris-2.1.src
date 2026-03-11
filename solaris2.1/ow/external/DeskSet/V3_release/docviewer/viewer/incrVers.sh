#! /bin/sh -

#
# @(#)incrVers.sh	1.15 19 Mar 1992 Copyright 1989 Sun Microsystems, Inc.
#
#
# This shell script sets the version string in version.cc
# To change the version number, set the shell variable VERSION
#
PATH=/usr/ucb:/usr/bin:/bin
SHORTNAME="`echo $0|sed -e 's,.*/,,g'`"
export PATH
Usage() {
	echo "usage: $prog <version string>"
}

trap "/bin/rm -rf $TMPFILE; exit 1" 1 2 3 15

if [ $# -ne 1 ]; then
	Usage
	exit 1
else
	VERSION="$1"
fi

if [ "${VERSION:-NotSet}" = "NotSet" ]; then
	echo "$prog: version argument missing"
	Usage
	exit 1
fi

#STRING="char     *ab_version = \"$VERSION (`date +'%d-%h-%y'`)\";"
STRING="char     *ab_version = \"$VERSION\";"

echo "${STRING}" > version.cc || {
	echo "$prog: error writing to version.cc"
	exit 1
}

exit 0
