#!/bin/sh
#
# @(#)ce_msg.sh	1.3 91/07/31
#
# This script extracts the (d)gettext strings from ce_db_build and
# ce_db_merge and writes them to a message file
#
SOURCEDIR=$1
CE_DIR=${SOURCEDIR}/external/DeskSet/V3_release/ce
CURDIR=`pwd`
DOMAIN=ce-msg

#
#  Remove the old message file first
#
rm -f ${CURDIR}/${DOMAIN}.po

#
#  Put the name of the domain at the top
#  of the new message file
#
echo "#" > $CURDIR/${DOMAIN}.po
echo "#" >> $CURDIR/${DOMAIN}.po
echo "domain \"${DOMAIN}\"" >> $CURDIR/${DOMAIN}.po

#
#  Proceed with string extraction
#
cd ${CE_DIR}
CE_DIR=`pwd`
cd ../../../..
tree_top=`pwd`
cd ${CE_DIR}
XGETTEXT="${tree_top}/proto-tool-Obj-sun4/xgettext -d -n -o${DOMAIN} -p${CURDIR}"

MYFILES="ce_db_build.c ce_db_merge.c"
echo -n "Extracting strings from:"

for file in $MYFILES; do
	sccs get $file
	echo -n "$file "
	${XGETTEXT} $file
done
echo "Done extracting strings."

