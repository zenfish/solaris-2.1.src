#
# @(#)runld.sh	1.5 12 Dec 1991 Copyright 1991 Sun Microsystems, Inc.
#
# Shell script for linking C++ libraries.  We have to do this "by
# hand" to get all the compiler libraries included just once, with libC
# static and libc and libm dynamic.
#
# [adapted from audiotool "tt_ld"]

# Calling sequence
# runld $(CCLIBDIR) $@ $(LDFLAGS) -- $(OBJECT_FILES) $(LIBS) ...
#

CCLIBDIR=$1; shift

BINARY=$1; shift
TARGET_SYS=SVR4

exitValue=0
verbose=false
prof=false
debug=false
VFLAG=""

LDFLAGS=""
while	test "$1" != "--" ; do
	case "$1" in
		-g)
			debug=true;
			;;
		-p | -pg)
			prof=true;
			LDFLAGS="$LDFLAGS $1";
			;;
		-v)
			verbose=true;
			;;
		*)
			LDFLAGS="$LDFLAGS $1";
			;;
	esac
	shift
done
shift

if $prof ; then
	if $verbose ; then
		echo "running $CCLIBDIR/CC for profiled link ..."
		$VFLAG=-v
	fi

	$CCLIBDIR/CC -o $BINARY $LDFLAGS $VFLAG $*
	exitValue=$?
else
#
# check TARGET_SYS and run the proper LD command
#
	if [ "$TARGET_SYS" = "SVR4" ]; then
#
# For jup_prebeta1:
#
# CCLIBDIR should be /opt/SUNWste/{bin,SC2.0}. We need the SC2.0 directory
# for crti.o, crt1.o et. al.
#
		CRTDIR="`dirname $CCLIBDIR`/SC2.0"

		/usr/ccs/bin/ld $LDFLAGS -o $BINARY \
			$CRTDIR/crti.o $CRTDIR/crt1.o \
			/usr/ccs/lib/values-Xa.o \
			-Y P,/opt/SUNWspro/SC2.0:/usr/ccs/lib:/usr/lib \
			$* \
			-Bstatic -lC -Bdynamic -lc -lm\
			$CRTDIR/crtn.o > /tmp/ld.$$.1.err 2>&1

			exitValue=$?

	else
		if	ld -dc -dp -e start -X -o $BINARY \
			$CCLIBDIR/crt0.o $CCLIBDIR/cg87/_crt1.o \
			-L$CCLIBDIR/cg87 -L$CCLIBDIR -L$CCLIBDIR/ansi_lib \
			$LDFLAGS $* -Bstatic -lC -lansi -Bdynamic -lc \
			>/tmp/ld.$$.1.err 2>&1; then
			$CCLIBDIR/patch $BINARY

			exitValue=0
		else
			exitValue=1
		fi
	fi
fi
#
# Filter any errors out to the user
#
$CCLIBDIR/c++filt </tmp/ld.$$.1.err
rm -f /tmp/ld.$$.1.err
exit $exitValue
