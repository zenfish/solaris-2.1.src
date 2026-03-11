#!/bin/sh
#
#  @(#)helpviewer_msg.sh	1.5 91/07/31
#
# This script takes C files that use (d)gettext calls and comments;
# extracts the the strings into a <domain>.po file.
#
# the domain is specified in the dgettext call.
#

SOURCEDIR=$1
CURDIR=`pwd`
PORTABLE_MESSAGE_FILE_SUFFIX=po
V3_RELEASE_DIR=$SOURCEDIR/external/DeskSet/V3_release/docviewer
 
 
echo ""
echo ""
echo "Building Viewer Message Catalog"
echo "==============================="
echo ""
 
MESSAGE_FILE=viewer.cat
STRINGFILE=$MESSAGE_FILE
SUBDIRS="viewer usr.lib/libdv include/doc"
cd $V3_RELEASE_DIR
VIEWER_DIR=`pwd`
cd ../../../..
tree_top=`pwd`
XGETTEXT=${tree_top}/proto-tool-Obj-sun4/xgettext
cd $VIEWER_DIR
 
 
# remove any existing .po file
rm -f $CURDIR/${STRINGFILE}.${PORTABLE_MESSAGE_FILE_SUFFIX}
 
# add domain specification
#===================================
#  Add SCCS ID and domain name at
#  top of the file
#===================================

echo "#" > $CURDIR/${STRINGFILE}.${PORTABLE_MESSAGE_FILE_SUFFIX}
echo "#" >> $CURDIR/${STRINGFILE}.${PORTABLE_MESSAGE_FILE_SUFFIX}
echo "domain \"viewer.cat\"" >> $CURDIR/${STRINGFILE}.${PORTABLE_MESSAGE_FILE_SUFFIX}
 
for dir in $SUBDIRS ; do # for every subdirectory
        cd $dir
 
        # get all the file names check into SCCS
        SRCFILES=`ls SCCS/s.*.cc SCCS/s.*.c SCCS/s.*.h | sed -e 's/SCCS\/..//'`
        echo $SRCFILES
 
        echo -n "Checking out $dir files..."
        sccs get $SRCFILES 1> /dev/null
        echo "done."
 
        echo -n "Extracting strings from: "
        for file in $SRCFILES ; do
                echo -n "$file "
                $XGETTEXT -d -P -n -p$CURDIR -o$STRINGFILE $file
        done
 
        cd $VIEWER_DIR
done
