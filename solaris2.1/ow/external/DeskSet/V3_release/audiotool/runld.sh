#
# @(#)runld.sh	1.10	92/05/22 SMI
#
# Shell script for linking C++ libAudio routines.  We have
# to do this "by hand" to get all the compiler libraries included
# just once, with libC static and libc and libm dynamic.
# [adapted from ToolTalk "tt_ld"]

# Calling sequence
# runld $(CCLIBDIR) $@ $(LDFLAGS) -- $(OBJECT_FILES) $(LIBS) ...
#

# use for debugging this script
debugging=false

if $debugging ; then
	echo "runld.sh: debugging enabled ..."
fi

CCLIBDIR=$1; shift

BINARY=$1; shift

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

if $debugging ; then
	echo "running $CCLIBDIR/CC -o $BINARY $LDFLAGS -v $*"
	$CCLIBDIR/CC -o $BINARY $LDFLAGS -v $*
	exit $?
fi

if $prof ; then
	if $verbose ; then
		echo "running $CCLIBDIR/CC for profiled link ..."
		$VFLAG=-v
	fi

	$CCLIBDIR/CC -o $BINARY $LDFLAGS $VFLAG $*
	exit $?
fi

# run uname -r to figure out what type of system we're on
if	test "`uname -r`" != "4.1.1" -a "`uname -r`" != "4.1";
then
	# check which version of CC we're using (yes, this is somewhat of
	# a hack).
	if [ -x $CCLIBDIR/cfront ] ; then
		ver=`$CCLIBDIR/cfront < /dev/null | grep "C++ Translator 2.1"`
	fi

	# assume 3.x
	if [ -z "$ver" ] ; then
		echo "Linking for CC 3.0 Environment ..."
		CCLIBDIR=$CCLIBDIR/../SC2.0
		patch=
		values=/usr/ccs/lib/values-Xa.o
		crtn_a=
		crtn_b=$CCLIBDIR/crtn.o
	else
		echo "Linking for CC 2.1 Environment ..."
		patch=$CCLIBDIR/patch $BINARY
		values=/usr/ccs/lib/values-Xa.o
		crtn_a=
		crtn_b=$CCLIBDIR/crtn.o
	fi

	if	ld -dy $LDFLAGS -o $BINARY \
			 $CCLIBDIR/crti.o $CCLIBDIR/crt1.o ${crtn_a} \
			$values \
			-Y P,${CCLIBDIR}:/usr/ccs/lib:/usr/lib \
			$* \
			-Bstatic -lC -Bdynamic -lc ${crtn_b} \
			>/tmp/ld.$$.1.err 2>&1
	then	$CCLIBDIR/c++filt </tmp/ld.$$.1.err
		rm -f /tmp/ld.$$.1.err
		$patch
		exit 0
	else	$CCLIBDIR/c++filt </tmp/ld.$$.1.err
		rm -f /tmp/ld.$$.1.err
		exit 1
	fi
else
	if	ld -dc -dp -e start -X -o $BINARY \
			$CCLIBDIR/crt0.o $CCLIBDIR/cg87/_crt1.o \
			-L$CCLIBDIR/cg87 -L$CCLIBDIR -L$CCLIBDIR/ansi_lib \
			$LDFLAGS $* -Bstatic -lC -lansi -Bdynamic -lc \
			>/tmp/ld.$$.4.err 2>&1
	then	$CCLIBDIR/c++filt </tmp/ld.$$.4.err
		rm -f /tmp/ld.$$.4.err
		$CCLIBDIR/patch $BINARY
		exit 0
	else	$CCLIBDIR/c++filt </tmp/ld.$$.4.err
		rm -f /tmp/ld.$$.4.err
		exit 1
	fi
fi

