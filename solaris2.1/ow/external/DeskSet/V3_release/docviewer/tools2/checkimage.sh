#!/bin/sh

#
# Verify Docudisc CDROM image
#
# Verifies that files listed in '$COLLECTION.files'
# are present and have the correct ownership and permissions.
#
# This script does NOT do much verification on the collection
# itself (the contents of the _data directory), but is more concerned
# with the CDmanager, installation, DocViewer binaries, etc.
#
# Assumes there is a file in the current directory
# containing a list of files that should appear on the
# collection's CD-ROM image.
# This file should be named '$COLLECTION.files'.
#
# Each line of the file should look like:
#
#	filename	code
#
# where code is one of:
#	'r' designates regular file
#	'X' designates executable file
#	'D' designates the AnswerBook _data directory
#	    (contains the actual AnswerBook book data)
#
# Comment lines (beginning with '#') are ignored.
#

USAGE="[collection name] [image_path]"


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
[ $# -eq 2 ]  ||  { Usage ; exit 1; }
COLLECTION=$1
IMAGEPATH=$2
FILES=$COLLECTION.files


#
# Verify executables
#
Status "verifying $COLLECTION executables ($IMAGEPATH)"
grep 'X$' $FILES			|
	awk '{ print $1 }'		|
	sed -e "s,^,$IMAGEPATH/,g"	|
	xargs checkfile -tf -z -o bin -g bin -p 755


#
# Verify non-executables
#
Status "verifying $COLLECTION non-executables ($IMAGEPATH)"
grep 'r$' $FILES			|
	awk '{ print $1 }'		|
	sed -e "s,^,$IMAGEPATH/,g"	|
	xargs checkfile -tf -z -o bin -g bin -p 644


#
# Verify everything in _data subdirectory
#
Status "verifying $COLLECTION _data subdirectory ($IMAGEPATH)"
DATADIR=`grep 'D$' $FILES  |  awk '{ print $1 }'`
if [ X"$DATADIR" = "X" ] ; then
	Error "no _data (D) entry in $FILES"
	exit 0
fi
DATADIR="$IMAGEPATH/$DATADIR"
if [ -d $DATADIR ] ; then
	find $IMAGEPATH -type d -print			|
		xargs checkfile -td -o bin -g bin -p 755

	find $DATADIR -type f -print			|
		xargs checkfile -tf -o bin -g bin -p 644
else
	Error "error in _data directory"
fi


#
# Check for trash
#
FINDTMP=/tmp/find.$$
Status "checking for extraneous files in CD image"

find $IMAGEPATH -name _data -prune -o -type f -print	|
	sed -e "s,^$IMAGEPATH/,,g"			|
	sort > $FINDTMP

grep -v '^#' $FILES					|
	awk '{ print $1 }'				|
	sort						|
	diff - $FINDTMP					|
	grep '^> '					|
	sed -e 's/> //g'

rm -f $FINDTMP


exit 0
