#!/bin/sh
#
#  @(#)prep_msg.sh	1.1 91/06/11
#

#==============================================================
#  This script gets all the header files needed by the DeskSet
#  tools out before string extraction begins
#==============================================================

SOURCEDIR=$1
CURDIR=`pwd`
COMMON_HDRS='ce libdeskset maillib pm/include/pm pm/include/pm_private tooltalk/lib/api/c'

cd ${SOURCEDIR}/external/DeskSet/V3_release
TOOLS_DIR=`pwd`

#=========================================================
#  Cd into each directories and get the header files out
#=========================================================

for i in ${COMMON_HDRS} 
do
    cd ${TOOLS_DIR}/$i
    sccs get SCCS/s.*.h
done

