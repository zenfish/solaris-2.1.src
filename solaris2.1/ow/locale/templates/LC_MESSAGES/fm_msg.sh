#!/bin/sh
#
# @(#)fm_msg.sh	1.3 91/07/26

#==============================================
#  This shell script extract strings
#  for all the .c files of filemgr. 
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
DOMAIN='fm.error fm.label fm.message'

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
#  filemgr subdirectory
#=======================================================

cd ${SOURCEDIR}/external/DeskSet/V3_release/filemgr
FILEMGR_DIR=`pwd`
cd ../../../..
tree_top=`pwd`
cd $FILEMGR_DIR
cc_cmd="cc -DXGETTEXT -E -C -I. -I${tree_top}/include -I../libdeskset -I../ce -I${OPENWINHOME}/include"
msg_path=${tree_top}/locale/templates/LC_MESSAGES
xgettext="${tree_top}/proto-tool-Obj-sun4/xgettext -d -n -p${msg_path} -"

#=====================================================
#  Extract names of all the subdirs from the Makefile
#=====================================================

echo ""
echo "Building list of filemgr files..."
echo ""

#=========================================
#  Get the messages from individual .c's
#=========================================

#sccs get SCCS 2>&1 > /dev/null
srcs=`awk '
BEGIN {
    flag = 0
}

/^CFILESALL/ {
    flag = 1
    printf "%s\n", $0
    next
}

/^OBJFILES/ {
    flag = 0
    next
}

{
    if (flag == 1)
	printf "%s\n", $0
	next
} ' Makefile`

final_srcs=`echo $srcs | sed -e "s/CFILESALL//" -e "s/=//" -e 's/\n//' -e 's/\\\\//g'`

echo -n "Extracting strings from:  "
for i in $final_srcs 
do {
	echo -n $i" "
	$cc_cmd $i | $xgettext
}
done
echo "" 
