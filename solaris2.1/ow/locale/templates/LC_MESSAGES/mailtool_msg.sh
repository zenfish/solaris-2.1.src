#!/bin/sh
#
# @(#)mailtool_msg.sh	1.5 91/07/31

#==============================================
#  This shell script extract strings
#  for all the .c files of mailtool. 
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
DOMAIN=mailtool.text

#=========================
#  Remove old .po files
#=========================

rm -f ${CURDIR}/${DOMAIN}.po
#===================================
#  Add SCCS ID and domain name at
#  top of the file
#===================================

echo "#" > $CURDIR/${DOMAIN}.po
echo "#" >> $CURDIR/${DOMAIN}.po
echo "domain \"${DOMAIN}\"" >> $CURDIR/${DOMAIN}.po

#=======================================================
#  Find out where the top of the tree is in relation to
#  mailtool subdirectory
#=======================================================

cd ${SOURCEDIR}/external/DeskSet/V3_release/mailtool
MAILTOOL_DIR=`pwd`
cd ../../../..
tree_top=`pwd`
cd $MAILTOOL_DIR
cc_cmd="cc -E -C -I. -I../libdeskset -I../ce -I../maillib -I${tree_top}/include -I${tree_top}/proto-sun4-4.1/include -I${OPENWINHOME}/include"
msg_path=${tree_top}/locale/templates/LC_MESSAGES
xgettext="${tree_top}/proto-tool-Obj-sun4/xgettext -d -n -c STRING_EXTRACTION -o${DOMAIN} -p${msg_path} -"

#=====================================================
#  Extract names of all the subdirs from the Makefile
#=====================================================

echo ""
echo "Building list of mailtool files..."
echo ""

#=========================================
#  Get the messages from individual .c's
#=========================================

#sccs get SCCS 2>&1 > /dev/null
srcs=`awk '
BEGIN {
    flag = 0
}

/^CFILESALL[ 	]/ {
    flag = 1
    printf "%s\n", $0
    next
}

/^ICONS/ {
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
	echo $i
	$cc_cmd $i | $xgettext
	echo $i
}
done
echo "" 
