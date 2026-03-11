#!/bin/sh

tree1=/windows/tools/v3/audiotool
tree2=$NMW/src/SCCS_DIRECTORIES/audio/tools/audiotool
export tree1 tree2

filenames=${1-"sccs-filenames"}

#echo running smerge -e -l ${filenames}
rm -f domerge.sh domerge.errs
smerge -e -l ${filenames} > domerge.sh 2> domerge.errs

if [ ! -s domerge.errs ] ; then
	chmod +x domerge.sh
	echo 'smerge done. run "domerge.sh" to merge source trees"'
else
	echo 'Smerge errors:'
	cat domerge.errs
fi
