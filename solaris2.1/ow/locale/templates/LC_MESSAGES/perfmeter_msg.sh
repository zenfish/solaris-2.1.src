#!/bin/sh
#
# @(#)perfmeter_msg.sh	1.4 91/09/30

#==============================================
#  This shell script extract strings
#  for all the .c files of perfmeter. 
#==============================================

#==================================================
#  Variable initialization
# 
#  SOURCEDIR is being passed in from the Makefile
#  cc_cmd = command used to cpp all the .c files
#  msg_path = where the resultant .po file resides
#  xgettext = xgettext command line
#
#==================================================

SOURCEDIR=$1
CURDIR=`pwd`
DOMAIN='perfmeter.message perfmeter.label'

#=========================
#  Remove old .po files
#=========================

for i in $DOMAIN
do {
    rm -f ${CURDIR}/$i.po
}
done

#=======================================================
#  Find out where the top of the tree is in relation to
#  perfmeter subdirectory
#=======================================================

cd ${SOURCEDIR}/external/DeskSet/V3_release/perfmeter
PERFMETER_DIR=`pwd`
cd ../../../..
tree_top=`pwd`
cd $PERFMETER_DIR
cc_cmd="cc -DXGETTEXT -E -C -I. -I../libdeskset -I../ce -I../maillib -I${tree_top}/include -I${OPENWINHOME}/include"
msg_path=${tree_top}/locale/templates/LC_MESSAGES
xgettext="${tree_top}/proto-tool-Obj-sun4/xgettext -d -n -p${msg_path} -"

#=====================================================
#  Extract names of all the subdirs from the Makefile
#=====================================================

echo ""
echo "Building list of perfmeter files..."
echo ""

#=========================================
#  Get the messages from individual .c's
#=========================================

sccs get SCCS 2>&1 > /dev/null
srcs=`awk '
BEGIN {
    flag = 0
}

/^CFILESALL[ 	]/ {
    flag = 1
    printf "%s\n", $0
    next
}

/^HDRS/ {
    flag = 0
    next
}

{
    if (flag == 1)
	printf "%s\n", $0
	next
} ' Makefile`

final_srcs=`echo $srcs | sed -e "s/CFILES//" -e "s/=//" -e 's/\n//' -e 's/\\\\//g'`

echo -n "Extracting strings from:  "
for i in $final_srcs 
do {
	echo -n $i" "
	$cc_cmd $i | $xgettext
}
done
echo "" 
