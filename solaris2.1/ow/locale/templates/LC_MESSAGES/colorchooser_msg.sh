#!/bin/sh
#
# @(#)colorchooser_msg.sh	1.3 91/07/31

#==============================================
#  This shell script extract strings
#  for all the .c files of colorchooser. 
#==============================================

#==================================================
#  Variable initialization
# 
#  SOURCEDIR is being passed in from the Makefile
#  cc_cmdd = command used to cpp all the .c files
#  msg_path = where the resultant .po file resides
#  xgettext = xgettext command line
#
#==================================================

SOURCEDIR=$1
CURDIR=`pwd`
DOMAIN='colorchooser.message'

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
#  colorchooser subdirectory
#=======================================================

cd ${SOURCEDIR}/external/DeskSet/V3_release/colorchooser
BINDER_DIR=`pwd`
cd ../../../..
tree_top=`pwd`
cd $BINDER_DIR
cc_cmd="cc -E -C -I. -I../libdeskset -I${tree_top}/include -I${OPENWINHOME}/include"
msg_path=${tree_top}/locale/templates/LC_MESSAGES
xgettext="${tree_top}/proto-tool-Obj-sun4/xgettext -d -n -o${DOMAIN} -p${msg_path} -"

#=====================================================
#  Extract names of all the subdirs from the Makefile
#=====================================================

echo ""
echo "Building list of colorchooser files..."
echo ""

#=========================================
#  Get the messages from individual .c's
#=========================================

sccs get SCCS 2>&1 > /dev/null
srcs=`awk '
BEGIN {
    flag = 0
}

/^C_FILES[ 	]/ {
    flag = 1
    printf "%s\n", $0
    next
}

/^H_FILES/ {
    flag = 0
    next
}

{
    if (flag == 1)
	printf "%s\n", $0
	next
} ' Makefile`

final_srcs=`echo $srcs | sed -e "s/C_FILES//" -e "s/=//" -e 's/\n//' -e 's/\\\\//g'`

echo -n "Extracting strings from:  "
for i in $final_srcs 
do {
	echo -n $i" "
	$cc_cmd $i | $xgettext
}
done
echo ""
