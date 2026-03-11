#! /bin/sh
#
# @(#)update-release.sh	1.1 8/21/92
#

prompt_y_or_n () {
    echo -n "??? $1"
    read ans
    case $ans in
	y*)	return 0 ;;
	*)	return 1 ;;
    esac
}

prompt () {
    /bin/echo -n "??? $1 [$2]: "
    read answer
    if [ -z "$answer" ] ; then
	answer="$2"
    fi    
}

src=/usr/wse/SCCS_DIRECTORIES/pm
dest=/net/jans/export/DeskSet/ow/V3.1/pm
siddir=.

srclist=/tmp/src.$$
destlist=/tmp/dest.$$
commonlist=/tmp/comm.$$
newlist=/tmp/new.$$
rmlist=/tmp/rm.$$
changedlist=/tmp/changed.$$
version=/tmp/version.$$

sccs -p $src/pm/SCCS get pm_version.h -G$version > /dev/null

pmv=`grep PM_VERSION $version | sed -n 's/^.*"\(.*\)"/\1/p'`

echo ""
echo "!!! Releasing Process Manager version $pmv"
echo ""

if prompt_y_or_n "Verify old release? "; then
    echo "+++ Building SID list for destination ..."
    cd $dest
    rm -f OLD_RELEASE.SID
    if snapshot.sh -s OLD_RELEASE; then
	true
    else
	exit 1
    fi    

    cd $siddir
    
    prompt "Enter previous release name" ""

    if sccs get $answer.SID; then
	true
    else
	exit 1
    fi

    echo "+++ Comparing actual contents of $answer with SID list ..."
    echo ""

    diff $dest/OLD_RELEASE.SID $answer.SID

    echo ""

    if prompt_y_or_n "Continue with installation? "; then
	true
    else
	exit 1
    fi
fi

if prompt_y_or_n "Build a SID list for this release? "; then
    sidname=`echo $pmv | tr ' ' '_' | tr -d '()'`
    if prompt_y_or_n "Use release name of $sidname? "; then
	true
    else
	prompt "Enter SID release name" ""
	sidname=$answer
    fi

    echo "+++ Building snapshot (this will take a while) ..."

    cd $siddir

    if snapshot.sh -s $sidname; then
	true
    else
	exit 1
    fi

    echo "+++ Entering SID list into SCCS ..."
    sccs create $sidname.SID

    echo "+++ Done with snapshot."
fi

echo "+++ Building source file list ($src) ..."

cd $src
find . -name 's.*' -print  | sort > $srclist

echo "+++ Building destination file list ($dest) ..."

cd $dest
find . -name 's.*' -print  | sort > $destlist

echo "+++ Building merged lists ..."

comm -12 $srclist $destlist > $commonlist
comm -23 $srclist $destlist > $newlist
comm -13 $srclist $destlist > $rmlist

echo "+++ Identifying changed files ..."
cat $commonlist | while read file; do
    if cmp -s $src/$file $dest/$file; then
	true;
    else
        echo $file >> $changedlist
	echo -n "*"
    fi
done	

echo ""
echo "Done."

if [ -s $changedlist ]; then
    echo "+++ The following files have changed:"
    more $changedlist

    if prompt_y_or_n "Replace changed files? "; then
	cat $changedlist | while read file; do
	    rm -f $dest/$file;
	    cp $src/$file $dest/$file
	    echo -n "*"
	done
    fi
fi

echo ""

if [ -s $newlist ]; then
    echo "+++ The following files are new:"
    more $newlist

    if prompt_y_or_n "Install new files? "; then
	cat $newlist | while read file; do
	    install -d `dirname $dest/$file`
	    cp $src/$file $dest/$file
	    echo -n "*"
	done
    fi
fi

echo ""

if [ -s $rmlist ]; then
    echo "+++ The following files are obsolete:"
    more $rmlist

    if prompt_y_or_n "Remove obsolete files? "; then
	cat $rmlist | while read file; do
	    rm -f $dest/$file
	    echo -n "*"
	done
    fi
fi

echo ""

rm -f $srclist $destlist $commonlist $changedlist $newlist $rmlist $version


