#!/bin/sh
#
# this will merge SCCS trees from the SCCS master source tree to the
# SCCS build tree.
#

SCCSMASTER=/import/nmw/src/SCCS_DIRECTORIES/audio/tools/audiotool
SCCSBUILD=/windows/tools/v3/audiotool

DIRS=". icon include loadsave segment config playctl reclevel meter libaudio guide guide/include guide/libguidexv guide/libguide"

# first cd to $SCCSBUILD and rename all SCCS directories out of the
# way.

cd $SCCSBUILD

for i in $DIRS ; do
	echo "saving $i/SCCS as $i/SCCS.bak in $SCCSBUILD"
	if [ -d $i/SCCS.bak ] ; then
		echo "$i/SCCS.bak exists. remove? (y/n) [y]"
		read ans
		if [ "$ans" = "n" ] ; then
			echo "skipping $i"
			continue
		fi
	fi
	rm -rf $i/SCCS.bak
	if [ ! -d $i/SCCS ]; then
		echo "warning: $SCCSBUILD/$i/SCCS doesn't exist"
		continue
	fi
	mv -f $i/SCCS $i/SCCS.bak
done

cd $SCCSMASTER

for i in $DIRS ; do
	echo ""
	echo "copying $SCCSMASTER/$i/SCCS to $SCCSBUILD/$i"
	if [ ! -d $i/SCCS ]; then
		echo "$SCCSMASTER/$i/SCCS doesn't exist!"
		exit 1
	fi
	if [ -d $SCCSBUILD/$i/SCCS ] ; then
		echo "$SCCSBUILD/$i/SCCS exists, skipping."
		continue
	fi
	# use tar, it's the safest ...
	tar cf - $i/SCCS | ( cd $SCCSBUILD ; tar xvBpf - )
	if [ $? != 0 ] ; then
		echo "error copying $SCCSMASTER/$i/SCCS. exitting".
		exit $?
	fi
done
