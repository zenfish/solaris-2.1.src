#!/bin/sh -x
#
# @(#)olwm_msg.sh	1.6 91/07/31

#==============================================
#  This shell script extract strings
#  for all the .c files of olwm.  However, for now
#  only the I18N level 3 files are included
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
DOMAIN='olwm_messages'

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

#=====================================================
#  Extract names of all the subdirs from the Makefile
#=====================================================

echo ""
echo "Building list of olwm files..."
echo ""
cd ${SOURCEDIR}/bin/olwm
OLWM_DIR=`pwd`
cd ../..
tree_top=`pwd`
cd $OLWM_DIR
cc_cmd="cc -DOW_I18N_L3 -E -C -I. -I${tree_top}/include"
msg_path=${tree_top}"/locale/templates/LC_MESSAGES"
xgettext="${tree_top}/proto-tool-Obj-sun4/xgettext -d -n -c STRING_EXTRACTION -o${DOMAIN} -p${msg_path} -"

#=========================================
#  Get the messages from individual .c's
#=========================================

sccs clean 2>&1 > /dev/null
make populate 2>&1 > /dev/null
srcs=`awk '
BEGIN {
    flag = 0
}

/^SOURCES[ 	]/ {
    flag = 1
    printf "%s\n", $0
    next
}

/^OBJECTS/ {
    flag = 0
    next
}

{
    if (flag == 1)
	printf "%s\n", $0
	next
} ' Makefile`

final_srcs=`echo $srcs | sed -e "s/SOURCES//" -e "s/=//" -e 's/\n//' -e 's/\\\\//g'`

echo -n "Extracting strings from:  "
for i in $final_srcs 
do {
	echo -n $i" "
	$cc_cmd $i | $xgettext
}
done
echo "" 
