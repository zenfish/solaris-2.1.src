#!/bin/sh
#
#       @(#)make_rr.sh 1.2 92/07/13 SMI
#
# Copyright (c) 1992 by Sun Microsystems, Inc. 
#
# make a Rock Ridge filesystem image from a ufs filesystem
#
# args: 1) mnt point of ufs filesystem, 2) dir for ymi tools
#

ymi=/ymi
image_loc=/space
MyName=$0

yorn() {
	while true
	do
		echo -n "$1"
		read ans
		case $ans in
		[yY]*)
			retval=0
			break
			;;
		[nN]*)
			retval=1
			break
			;;
		*)
			;;
		esac
	done
	return $retval
}

if [ $# -ne 2 ]; then
	echo "Usage: ${MyName} <base_directory> <release>"
	exit 1
fi

if [ ! -d "$1" ]; then
	echo "${MyName}: $1 is not a directory"
	exit 1
fi

if [ ! -d "$ymi/$2" ]; then
	echo "${MyName}: $ymi/$2 is not a directory"
	exit 1
fi

if [ ! -f "$ymi/$2/volume.inf" ]; then
	echo "${MyName}: $ymi/$2/volume.inf does not exist"
	exit 1
fi

echo "${MyName}: removing old intermediate files ($ymi/*.fil)."
rm -f $ymi/$2/*.fil

if [ -f $image_loc/image.$2 ]; then
	
	yorn "$image_loc/image.$2 exists, overwrite [ y or n ]? "
	if [ $? -ne 0 ]; then
		echo "${MyName}: aborted, rename $image_loc/image.$2 and try again."
		exit 1
	else
		echo "${MyName}: removing old image($image_loc/image.$2)."
		rm -f $image_loc/image.$2
	fi
fi
date
echo Begin makedisc $ymi/$2 $1 $image_loc/image.$2 500
$ymi/makedisc -w -R -d -v -l -t /ymi/$2 $1 $image_loc/image.$2 500
mdstat=$?
echo End   makedisc $ymi/$2 $1 $image_loc/image.$2 500
date
if [ $mdstat -eq 0 ]; then
	echo RR build complete
else
	echo "Error: check the error log in $ymi/$2/errorlog.fil"
fi
