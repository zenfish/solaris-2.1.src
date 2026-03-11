#!/bin/sh

tree1=$NMW/src/SCCS_DIRECTORIES/audio/tools/audiotool.v3-release
tree2=$NMW/src/SCCS_DIRECTORIES/audio/tools/audiotool
export tree1 tree2

smerge -e -f /dev/null -l sccs-filenames
