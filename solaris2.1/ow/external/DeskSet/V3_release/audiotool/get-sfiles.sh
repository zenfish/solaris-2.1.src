#!/bin/sh
build_tree=/windows/tools/v3/audiotool
dev_tree=$NMW/src/SCCS_DIRECTORIES/audio/tools/audiotool
export build_tree dev_tree
# generate a list of file names
( cd $build_tree ; find . -name 's.*' -print ; \
	cd $build_tree ; find . -name 's.*' -print ) | fgrep -v SCCS.bak | \
	sort -u

