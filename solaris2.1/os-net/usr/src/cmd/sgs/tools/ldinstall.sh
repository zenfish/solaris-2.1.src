#! /bin/sh
#
#ident	"@(#)ldinstall.sh	1.2	92/07/14 SMI"
#
# This script installs an `ld' (presumably a 4.1 native version) into the
# specified execset 5.0 family member.
#
#  -e	specify an alternative execset.

Execset=

Usage="usage: ldinstall: [-e execset] file"
set -- `getopt e:x $*`
if [ $? -ne 0 ] ; then
	echo $Usage
	exit 1
fi
for Arg in $*
do
	case $Arg in
	-e) Execset=$2 ; shift 2 ;;
	-x) set -x ; shift ;;
	--) shift ; break ;;
	-*) echo $Usage ; exit 1 ;;
	esac
done   


# Does the file exist.

File=$1
if [ "$File" = "" ] ; then
	echo $Usage
	exit 1
fi
if [ ! -f $File ] ; then
	echo "ldinstall: file `\$File' does not exist"
	exit 1
fi


# If an execset is not specified use the one associated with this environment.

if [ "$Execset" = "" ] ; then
	Execset=`nseenv info -e 2> /dev/null`
	if [ $? -ne 0 ] ; then
		echo "ldinstall: unable to determine execset."
		exit 1
	fi
fi
Execset=`echo $Execset`

Rootdir=`nseexecset -e $Execset -t sun4 5.0 -h sun4 4.1 prefix`
if [ $? -ne 0 ] ; then
	echo "ldinstall: unable to determine execset rootdir"
	exit 1
fi

# Move any original ld out of the way (if one can't be found take it as an
# error that the specified execset is not of the crosstools type).

if [ ! -f $Rootdir/usr/BWOS/sun4-4.1/os/usr/ccs/bin/ld ] ; then
	echo "ldinstall: this isn't a crosstools execset"
	exit 1
fi

mv	$Rootdir/usr/BWOS/sun4-4.1/os/usr/ccs/bin/ld \
	$Rootdir/usr/BWOS/sun4-4.1/os/usr/ccs/bin/ld.`date +%m%d%y`
cp	$File \
	$Rootdir/usr/BWOS/sun4-4.1/os/usr/ccs/bin/ld

if [ $? -eq 0 ] ; then
	echo "execset $Execset \`usr/BWOS/sun4-4.1/os/usr/ccs/bin/ld' updated"
	exit 0
else
	echo "unable to update execset $Execset \`usr/BWOS/sun4-4.1/os/usr/ccs/bin/ld'"
	mv      $Rootdir/usr/BWOS/sun4-4.1/os/usr/ccs/bin/ld.`date +%m%d%y` \
		$Rootdir/usr/BWOS/sun4-4.1/os/usr/ccs/bin/ld
	exit 1
fi
