#!/bin/sh

if [ -z "$1" ] ; then
	echo "usage: $0 [-b build-dir] [-o update-opts] file"
fi

build=/windows/tools/v3/audiotool
opts="-c -p"

while echo "$1" | grep -s '^-' ; do

    if [ "$1" = "-b" ] ; then
	    build="$2"
	    shift; shift
    fi

    if [ "$1" = "-o" ] ; then
	    opts="$2"
	    shift; shift
    fi
done

dev=/import/nmw/src/SCCS_DIRECTORIES/audio/tools/audiotool 

dir=`dirname $1`
file=`basename $1`
sid=`sccs prt -y $1 | awk '{print $3;}'`

perl smerge-update.pl $opts $build $dev $dir $file $sid
