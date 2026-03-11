#! /bin/sh
#
# ident	"@(#)decatem.sh	1.2	92/07/14 SMI"
#
# This script decats any source files from the specified directory lists.
# This script is normally run in a child of an `ld' environment, files are
# not checked out, but are simply moved over their originals, this 
# prevents the NSE from generating conflicts should the environment later be
# resynced.
#
#  -x	print commands and arguments as they are executed.

Usage="usage: decatem: [-x]"
set -- `getopt x $*`
if [ $? -ne 0 ] ; then
	echo $Usage
	exit 1
fi
for Arg in $*
do
	case $Arg in
	-x) set -x ; shift ;;
	--) shift ; break ;;
	-*) echo $Usage ; exit 1 ;;
	esac
done   


# Define the list of directories from which to locate source files.

Dirs="/usr/src/cmd/sgs/ld/sparc		\
      /usr/src/cmd/sgs/ld/common	\
      /usr/src/cmd/sgs/ld/debug"


for File in `find $Dirs -name "*.c" -print`
do
	cat $File | decat > $File.$$
	if [ $? -ne 0 ] ; then
		echo "decatem: problem decating file $File, skipping"
		continue
	else
		diff $File $File.$$ > /dev/null
		if [ $? -ne 0 ] ; then
			rm -f $File.orig
			mv $File $File.orig
			mv $File.$$ $File
			echo "decatem: file $File"
		else	
			rm -f $File.$$
		fi
	fi
done
