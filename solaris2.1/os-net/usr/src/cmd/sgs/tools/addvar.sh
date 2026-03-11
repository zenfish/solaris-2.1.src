#! /bin/sh
#
#ident	"@(#)addvar.sh	1.4	92/07/14 SMI"
#
# This script adds a new variant to the present environment.  By default a
# variant suitable for the creation of a cross (4.1) ELF ld(1) is created,
# otherwise, under the 5.0 type a debugging variant is provided.
# A number of variant descriptors and symbolic links are added to the variant
# to allow the correct builds and any reconciles to be propagated correctly.
#
#  -t	type of variant to add 4.1 or 5.0.
#  -v 	Specify the variant name to produce (defaults to sun4-4.1)
#  -x	print commands and arguments as they are executed (undocumented)

Varlog=/tmp/addvar.$$

trap 'trap "" 0 1 2 3 15 ; rm -rf $Varlog.* ; exit $Error' 0 1 2 3 15

Variant=sun4-4.1
Type=4.1
Error=1

Usage="usage: addvar: [-t type] [-v variant]"
set -- `getopt t:v:x $*`
if [ $? -ne 0 ] ; then
	echo $Usage
	exit $Error
fi
for Arg in $*
do
	case $Arg in
	-t) Type=$2 ; shift 2 ;;
	-v) Variant=$2 ; shift 2 ;;
	-x) set -x ; shift ;;
	--) shift ; break ;;
	-*) echo $Usage ; exit $Error ;;
	esac
done   

# Make sure the variant type is known.

if [ "$Type" != 4.1 -a "$Type" != 5.0 ] ; then
	echo "addvar: invalid type specified (either 4.1 or 5.0)"
	exit $Error
fi


# Make sure we are in an activated environment and the variant does not
# already exist.

Variants=`nseenv info -v 2> /dev/null`
#if [ $? -ne 0 ] ; then
#	echo "addvar: command must be run in an activated environment"
#	exit $Error
#fi

echo $Variants | fgrep $Variant	2>&1 > /dev/null
if [ $? -eq 0 ] ; then
	echo "addvar: variant $Variant already exists"
	exit $Error
fi


# Add the new variant to the environment.

nsevar add $Variant
if [ $? -ne 0 ] ; then
	exit $Error
fi


# To allow the target execset appropriate for the defined Type to be established when
# this new variant is activated make sure the appropriate variant descriptors exit.

touch $Varlog
Desc=`nsevar info $Variant`

echo $Desc | fgrep "TARGET_ARCH = -sun4" 2>&1 > /dev/null
if [ $? -ne 0 ] ; then
	echo "unassign $Variant TARGET_ARCH"			>> $Varlog
	echo "yes"						>> $Varlog
	echo "assign   $Variant TARGET_ARCH -sun4"		>> $Varlog
	echo "yes"						>> $Varlog
fi
if [ "$Type" = "4.1" ] ; then
	echo $Desc | fgrep "TARGET_RELEASE = 4.1" 2>&1 > /dev/null
	if [ $? -ne 0 ] ; then
		echo "unassign $Variant TARGET_RELEASE"		>> $Varlog
		echo "yes"					>> $Varlog
		echo "assign   $Variant TARGET_RELEASE 4.1"	>> $Varlog
		echo "yes"					>> $Varlog
	fi
else
	echo $Desc | fgrep "TARGET_RELEASE = 5.0" 2>&1 > /dev/null
	if [ $? -ne 0 ] ; then
		echo "unassign $Variant TARGET_RELEASE"		>> $Varlog
		echo "yes"					>> $Varlog
		echo "assign   $Variant TARGET_RELEASE 5.0"	>> $Varlog
		echo "yes"					>> $Varlog
	fi
fi


# Add any addition variant descriptors required for the cross-ld.

echo "assign $Variant SRC /usr/src"				>> $Varlog
echo "yes"							>> $Varlog
echo "assign $Variant ROOT /proto"				>> $Varlog
echo "yes"							>> $Varlog

if [ "$Type" = "4.1" ] ; then
	echo "assign $Variant ENVCPPFLAGS1 -DNSE"		>> $Varlog
	echo "yes"						>> $Varlog
	echo "assign $Variant ENVCPPFLAGS2 -DLD_4X_BUILD"	>> $Varlog
	echo "yes"						>> $Varlog
	echo "assign $Variant ENVCPPFLAGS3 -I/proto/usr/include">> $Varlog
	echo "yes"						>> $Varlog
	echo "assign $Variant ENVLDFLAGS1 -Bstatic"		>> $Varlog
	echo "yes"						>> $Varlog
	echo "assign $Variant ENVLDFLAGS2 -L/proto/usr/lib"	>> $Varlog
	echo "yes"						>> $Varlog
	echo "assign $Variant ENVLDLIBS1 /usr/nse/lib/comp.int.a">> $Varlog
	echo "yes"						>> $Varlog
fi

if [ "$Type" = "5.0" ] ; then
	echo "assign $Variant ENVCPPFLAGS1 -DDEBUG"		>> $Varlog
	echo "yes"						>> $Varlog
	echo "assign $Variant DFLT_DYNAMIC_LD  YES"		>> $Varlog
	echo "yes"						>> $Varlog
fi

echo "quit"							>> $Varlog


# Don't check for an error.  As the NSE always complains about adding variant
# descriptors to a child, it will always return 1.

2>&1  nsevar -i < $Varlog > /dev/null


# Set up a number of variant specific links.  These links insure that a
# reconcile from the environment will proceed correctly (gets over NSE bugs).
# Ignor errors as the NSE database may already be set (NSE bug).

nsesymlink add -v $Variant /usr/src/cmd/sgs/inc/sparc		\
			   /usr/src/cmd/sgs/inc/mach
nsesymlink add -v $Variant /usr/src/cmd/sgs/ld/sparc		\
			   /usr/src/cmd/sgs/ld/mach
nsesymlink add -v $Variant /usr/src/cmd/sgs/rtld/sparc		\
			   /usr/src/cmd/sgs/rtld/mach
nsesymlink add -v $Variant /usr/src/lib/libelf/sparc		\
			   /usr/src/lib/libelf/mach

Error=0
