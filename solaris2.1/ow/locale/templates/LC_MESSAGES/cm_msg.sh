#!/bin/sh
#
# @(#)cm_msg.sh	1.4 91/07/26

#==============================================
#  This shell script extract strings
#  for all the .c files of cm. 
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
DOMAIN='cm.err_msgs cm.labels cm.messages'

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
#  cm subdirectory
#=======================================================

cd ${SOURCEDIR}/external/DeskSet/V3_release/cm
CM_DIR=`pwd`
cd ../../../..
tree_top=`pwd`
cd $CM_DIR
cc_cmd="cc -DXGETTEXT -E -C -I. -I../libdeskset -I${tree_top}/include -I${OPENWINHOME}/include"
msg_path=${tree_top}/locale/templates/LC_MESSAGES
xgettext="${tree_top}/proto-tool-Obj-sun4/xgettext -d -n -p${msg_path} -"

#=====================================================
#  Extract names of all the subdirs from the Makefile
#=====================================================

echo ""
echo "Building list of cm files..."
echo ""

#=========================================
# Get the latest out of SCCS
#=========================================

rm -f getdate.c
sccs get SCCS 2>&1 > /dev/null

#===========================================
#  Generate all the rpc and lex files first
#===========================================

rpc_files='agent.h agent_xdr.c appt.h rtable2_tbl.i rtable2.h rtable2_xdr.c rtable3_tbl.i rtable3.h rtable3_xdr.c rtable2_clnt.c rtable3_clnt.c parser.c parser.h lexer.c'
for i in $rpc_files
do {
	make $i
}
done

#===============================================
#  Now figure out the names of all the .c files
#  to extract strings from
#===============================================

srcs=`awk '
BEGIN {
    flag = 0
}

/^SOURCES.cm[ 	]/ {
    flag = 1
    printf "%s\n", $0
    next
}

/^OBJECTS.cm/ {
    flag = 0
    next
}

{
    if (flag == 1)
	printf "%s\n", $0
	next
} ' Makefile`

final_srcs=`echo $srcs | sed -e "s/SOURCES.cm//" -e "s/=//" -e 's/\n//' -e 's/\\\\//g'`

echo -n "Extracting strings from:  "
for i in $final_srcs 
do {
	echo -n $i" "
	$cc_cmd $i | $xgettext
}
done
echo "" 
