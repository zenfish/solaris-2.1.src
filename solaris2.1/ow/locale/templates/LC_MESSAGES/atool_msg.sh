#!/bin/sh
#
# @(#)atool_msg.sh 1.6 91/07/02; SMI
#
# This script takes C files that use (d)gettext calls and comments;
# extracts the the strings into a <domain>.po file.
#
# the domain is specified in the dgettext call.
#

SOURCEDIR=$1
GUIDEHOME=/net/jans/export/guide/sun4
#GXV="env LD_LIBRARY_PATH=$OPENWINHOME/lib $GUIDEHOME/bin/gxv"

LD_LIBRARY_PATH="$OPENWINHOME/lib:$LD_LIBRARY_PATH"
export

V3_RELEASE_DIR=$SOURCEDIR/external/DeskSet/V3_release/audiotool
SUBDIRS="reclevel playctl segment loadsave config"

CMD=`basename $0`

#
# run files through the C preprocessor to resolve i18n macros, but don't
# remove comments.  Then run output through xgettext program from 
# i18N environment
#
# find reclevel playctl segment loadsave config atool* -name \*.\[ch\] -exec grep -si dget {} \; -print
# 
#

CURDIR=`pwd`
DOMAINNAME=atool
STRINGFILE=${DOMAINNAME}_labels.po
rm -f ${STRINGFILE}

cd $V3_RELEASE_DIR
ATOOL_DIR=`pwd`
cd ../../../..
tree_top=`pwd`
XGETTEXT=${tree_top}/proto-tool-Obj-sun4/xgettext
cd $ATOOL_DIR

if [ ! -s include/multimedia ] ; then
	ln -s ../libaudio include/multimedia
fi


#
# Check out all the include files not under the main or subdirectories
#
for INCLUDE_DIR in $SUBDIRS include include/multimedia ; do
	cd $INCLUDE_DIR

	# get all the file names check into SCCS
	FILES=`ls SCCS/*.[hp]* | sed -e 's/SCCS\/..//'`

	echo -n "Checking out include files:..."
	sccs get $FILES 1> /dev/null
	echo "done."

	cd $ATOOL_DIR
done

#
# Check out all the icons too!
#
cd $ATOOL_DIR/icon

# get all the file names check into SCCS
FILES=`ls SCCS/s.* | sed -e 's/SCCS\/..//'`

echo -n "Checking out icons:..."
sccs get $FILES 1> /dev/null
echo "done."

cd $ATOOL_DIR


# create new file and add domain specification
echo "domain \"atool_labels\"" > $CURDIR/${STRINGFILE}

for dir in . $SUBDIRS ; do # for every subdirectory and the current directory
	cd $dir

	# get all the file names check into SCCS
	SRCFILES=`ls SCCS/*.[ch] | sed -e 's/SCCS\/..//'`
	echo $SRCFILES

	echo -n "Checking out $dir files..."
	sccs get $SRCFILES 1> /dev/null
	echo "done."

	# get the guide GIL file
#	GILFILE=`ls SCCS/*.G 2> /dev/null | sed -e 's/SCCS\/..//'`
#	if [ $GILFILE ] ; then
#		echo -n "Create guide files..."
#		sccs get $GILFILE 1> /dev/null
#		# XXX work around an alpha gxv deficiency
#		# should use the -p option
#		$GXV -g -p ${DOMAINNAME} $GILFILE  1> /dev/null
#		GFILES=`ls *ui.[ch]`
#		echo "done."
#	else
#		unset GFILES
#	fi

	echo -n "Extracting strings from: "
	for file in $SRCFILES $GFILES ; do
		echo -n "$file "
		# run file through C preprocessor to resolve I18N macros
		cc -E -C -DATOOL_INTL -I. -I${ATOOL_DIR}/include \
			-I${ATOOL_DIR}/libaudio -I../libdeskset \
			-I${tree_top}/include \
			-I${tree_top}/proto-sun4-4.1/include \
			-I${OPENWINHOME}/include \
			-I${GUIDEHOME}/include \
			$file | $XGETTEXT -
	#
	# Append the new messages to the existing .po file
	# Iff there's more than one line in the file
	#
			if test -s ${STRINGFILE}
			then flag=`wc -l ${STRINGFILE} | awk '{printf $1}'`
			    if test $flag -gt 1
			    then tail +2 ${STRINGFILE} >> $CURDIR/$STRINGFILE
			    fi
			fi
			rm -f ${DOMAINNAME}_labels.po
	done

	echo "done
	"

	rm -f ${DOMAINNAME}_labels.po ${dir}_ui.h *stubs.BAK *stubs.delta
	if [ "$dir" != "." ] ; then 
		rm -f atool.G
	fi


	cd $ATOOL_DIR
done
