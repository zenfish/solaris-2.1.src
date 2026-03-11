#!/bin/sh
#
# @(#)xview_msg.sh	1.6 91/07/31

#==============================================
#  This shell script goes through the entire
#  XView source hierarchy and extract strings
#  for all the .c files.  However, for now
#  only the I18N level 3 files are included
#==============================================

#==================================================
#  Variable initialization
# 
#  SOURCEDIR is being passed in from the Makefile
#  CURDIR is the current directory
#  cc_cmd = command used to cpp all the .c files
#  msg_path = where the resultant .po file resides
#  xgettext = xgettext command line
#
#==================================================

SOURCEDIR=$1
CURDIR=`pwd`
cc_cmd="cc -E -DXGETTEXT -C -I. -I${SOURCEDIR}/include"

#=====================================================
#  Extract names of all the subdirs from the Makefile
#=====================================================

echo ""
echo "Building list of XView subdirectories..."
echo ""
cd ${SOURCEDIR}/lib/libxview
XVIEW_DIR=`pwd`
cd ../..
tree_top=`pwd`
cd $XVIEW_DIR
xgettext="${tree_top}/proto-tool-Obj-sun4/xgettext -d -n -p${CURDIR} -"

sccs get Makefile 2>&1 > /dev/null

subdirs=`awk '
BEGIN {
    flag = 0
}

/^SUBDIRS[ \t]/ {
    flag = 1
    print $3
    next
}

/'SUBDIR.sundae'/ {
    flag = 0
    next
}

{ 
    if (flag == 1)
	print $1
	next
} ' Makefile`

#========================================
#  Get the list of files from SOURCES
#  and SOURCES.sa macros
#========================================

for f in $subdirs 
do {
    cd $f
    sccs get Makefile 2>&1 > /dev/null
    srcs=`awk '
    BEGIN {
	flag = 0
    }

    /^SOURCES[ 	]/ {
	flag = 1
	print $3
	next
    }

    /CFILES/ {
	flag = 0
	next
    }

    /^SOURCES.sa/ {
	flag = 0
	next
    }

    {
	if (flag == 1)
	    print $1
	    next
    } ' Makefile`
    sa_srcs=`awk '
    BEGIN {
	flag = 0
    }

    /^SOURCES.sa/ {
	flag = 1
	print $3
	next
    }

    /^OBJECTS[ 	]/ {
	flag = 0
	next
    }

    {
	if (flag == 1)
	    print $1
	    next
    } ' Makefile`
    sccs get $srcs $sa_srcs 2>&1 > /dev/null

#=========================================
#  Get the messages from individual .c's
#=========================================

    echo -n "Extracting strings from:  "
    for i in $srcs $sa_srcs
    do {
	echo $i" "
	$cc_cmd $i | $xgettext
    }
    done
    cd ..
}
done
