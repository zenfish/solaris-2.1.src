#!/bin/sh

tree1=/windows/tools/v3/audiotool
tree2=$NMW/src/SCCS_DIRECTORIES/audio/tools/audiotool
export tree1 tree2

filenames=${1-"sccs-filenames"}

echo "running smerge -e -f /dev/null -L ${filenames}"
smerge -e -f /dev/null -L ${filenames} 2>&1 > /dev/null

echo "removing bogus entries from ${filenames}"

mv -f ${filenames} ,${filenames}
egrep -v '(/SCCS\.bak|^\./adatap|^\./atoolp|^\./props|^\./status|^\./panels)' \
	< ,${filenames} > ${filenames}

echo done.
