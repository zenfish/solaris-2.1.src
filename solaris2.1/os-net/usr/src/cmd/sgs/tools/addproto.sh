#! /bin/sh
#
#ident	"@(#)addproto.sh	1.5	92/07/14 SMI"
#
# This script inspects the /proto area of the presently activated environment
# and for each file found updates the /proto area of the sepecified variant.
#
#  -f	Force each file to be updated.
#  -t	type of variant to add 4.1 or 5.0.

Force=no
Type=4.1
Variant=sun4-4.1

Usage="usage: addproto: [-f] [-t type] [-v variant]"
set -- `getopt ft:v:x $*`
if [ $? -ne 0 ] ; then
	echo $Usage
	exit 1
fi
for Arg in $*
do
	case $Arg in
	-f) Force=yes ; shift ;;
	-t) Type=$2 ; shift 2 ;;
	-v) Variant=$2 ; shift 2 ;;
	-x) set -x ; shift ;;
	--) shift ; break ;;
	-*) echo $Usage ; exit 1 ;;
	esac
done   

# Make sure the specified variant exists (refer addvar.sh).

Variants=`nseenv info -v 2> /dev/null`
#if [ $? -ne 0 ] ; then
#	echo "addproto: command must be run in an activated environment"
#	exit 1
#fi

echo $Variants | fgrep $Variant 2>&1 > /dev/null
if [ $? -ne 0 ] ; then
	 echo "addproto: variant $Variant does not exist"
	 exit 1
fi


# Make sure the variant type is known.

if [ "$Type" != 4.1 -a "$Type" != 5.0 ] ; then
	echo "addproto: invalid type specified (either 4.1 or 5.0)"
fi


# Find the required files and copy them to the new variant.

if [ "$Type" = "4.1" ] ; then
	Files='echo
	       /proto/usr/include/elf.h
	       /proto/usr/include/libelf.h
	       /proto/usr/include/linenum.h
	       /proto/usr/include/link.h
	       /proto/usr/include/nlist.h
	       /proto/usr/include/stdarg.h
	       /proto/usr/include/storclass.h
	       /proto/usr/include/syms.h
	       /proto/usr/include/sys/elf.h
	       /proto/usr/include/sys/elftypes.h
	       /proto/usr/include/sys/elf_SPARC.h
	       /proto/usr/lib/libelf.so'
else
	Files='find /proto -type f ! -name ".[tn]*" -print'
fi

for Oldfile in `$Files`
do
	Newfile=`/usr/nse/etc/bpf`/var-$Variant/working$Oldfile 
	Newdir=`dirname $Newfile`

	if [ ! -f $Newdir ] ; then
		mkdir -p $Newdir
		if [ $? -ne 0 ] ; then
			continue
		fi
	fi

	if [ ! -f "$Newfile" -o "$Force" = "yes" ] ; then
		rm -f          $Newfile 2> /dev/null
		echo "creating $Newfile"
		cp  $Oldfile   $Newfile
	fi
done

# Make sure the files that have been moved become visible to the tfs.

tflush
exit 0
