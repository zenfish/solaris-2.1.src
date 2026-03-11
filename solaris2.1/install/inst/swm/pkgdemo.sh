#! /bin/sh

OS=`uname -r`
DIR=`dirname $0`

if [ ! -d $DIR ]; then
	echo "$DIR does not appear to be mounted on your machine."
	exit
fi

if [ $OS = "5.0" ]; then
	$DIR/pkgdemo.svr4
elif [ $OS = "4.1" -o $OS = "4.1.1" -o $OS = "4.1.2" ]; then
	$DIR/pkgdemo.bsd
else
	echo "I don't know what OS release you are running.  If you know, you"
	echo "can run one of $DIR/pkgdemo.svr4 or $DIR/pkgdemo.bsd by hand."
	exit
fi
