#!/bin/sh
#
# @(#)pm_msg.sh	1.2 91/06/20

#==============================================
#  This shell script extract strings
#  for all the .c files of pm. 
#==============================================

#==================================================
#  Variable initialization
# 
#  SOURCEDIR is being passed in from the Makefile
#  cc_pmd = command used to cpp all the .c files
#  msg_path = where the resultant .po file resides
#  xgettext = xgettext command line
#
#==================================================

SOURCEDIR=$1
CURDIR=`pwd`
DOMAIN='pm_errors pm_ui'

#=========================
#  Remove old .po files
#=========================

for i in ${DOMAIN}
do {
    rm -f ${CURDIR}/$i.po
}
done

#=======================================================
#  Find out where the top of the tree is in relation to
#  pm subdirectory
#=======================================================

cd ${SOURCEDIR}/external/DeskSet/V3_release/pm/pm
PM_DIR=`pwd`
cd ../../../../..
tree_top=`pwd`
cd $PM_DIR
cc_cmd="cc -E -C -I. -I../include -I../../tooltalk/lib/api/c -I../libdeskset -I../ce -I${tree_top}/include -I${OPENWINHOME}/include"
msg_path=${tree_top}/locale/templates/LC_MESSAGES
xgettext="${tree_top}/proto-tool-Obj-sun4/xgettext -d -n -p${msg_path} -"

#=====================================================
#  Extract names of all the subdirs from the Makefile
#=====================================================

echo ""
echo "Building list of pm files..."
echo ""

#=========================================
#  Get the messages from individual .c's
#=========================================

sccs get SCCS 2>&1 > /dev/null
srcs=`awk '
BEGIN {
    flag = 0
}

/^SOURCES.c/ {
    flag = 1
    printf "%s\n", $0
    next
}

/^SOURCES.h/ {
    flag = 0
    next
}

{
    if (flag == 1)
	printf "%s\n", $0
	next
} ' Makefile`

final_srcs=`echo $srcs | sed -e "s/SOURCES\.c//" -e "s/=//" -e 's/\n//' -e 's/\\\\//g'`

echo -n "Extracting strings from:  "
for i in $final_srcs 
do {
	echo -n $i" "
	$cc_cmd $i | $xgettext
}
done
echo "" 
