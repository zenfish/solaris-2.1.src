#!/bin/sh -x
#
# @(#)clock_msg.sh	1.4 91/09/18

#==============================================
#  This shell script extract strings
#  for all the .c files of clock. 
#==============================================

#==================================================
#  Variable initialization
# 
#  SOURCEDIR is being passed in from the Makefile
#  cc_clockd = command used to cpp all the .c files
#  msg_path = where the resultant .po file resides
#  xgettext = xgettext command line
#
#==================================================

SOURCEDIR=$1
CURDIR=`pwd`
DOMAIN='clock.error clock.label clock.message'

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
#  clock subdirectory
#=======================================================

cd ${SOURCEDIR}/external/DeskSet/V3_release/clock
CLOCK_DIR=`pwd`
cd ../../../..
tree_top=`pwd`
cd $CLOCK_DIR
cc_cmd="cc -DXGETTEXT -E -C -I. -I../libdeskset -I../ce -I${tree_top}/include -I${OPENWINHOME}/include"
msg_path=${tree_top}/locale/templates/LC_MESSAGES
xgettext="${tree_top}/proto-tool-Obj-sun4/xgettext -d -n -p${msg_path} -"

#=====================================================
#  Extract names of all the subdirs from the Makefile
#=====================================================

echo ""
echo "Building list of clock files..."
echo ""

#=========================================
#  Get the messages from individual .c's
#=========================================

sccs get SCCS 2>&1 > /dev/null
srcs=`awk '
BEGIN {
    flag = 0
}

/^CFILES_USER/ {
    flag = 1
    printf "%s\n", $0
    next
}

/^CFILES_NO_DISTRIBUTE/ {
    flag = 0
    next
}

{
    if (flag == 1)
	printf "%s\n", $0
	next
} ' Makefile`

final_srcs=`echo $srcs | sed -e "s/CFILES_USER//" -e "s/=//" -e 's/\n//' -e 's/\\\\//g'`

echo "Extracting strings from:  "
for i in $final_srcs 
do {
	echo $i" "
	$cc_cmd $i | $xgettext
}
done
echo "" 
