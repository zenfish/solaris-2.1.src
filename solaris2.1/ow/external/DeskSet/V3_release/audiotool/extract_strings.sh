#!/bin/sh
#
# @(#)extract_strings.sh	1.2	92/06/05 SMI
#
# front end to xgettext to extract message strings
#
# usage: extract_strings target-system xgettext-path domain directory
#
# takes stdin and appends to directory/domain.po file
#

TMPFILE=msgtmp$$

TARG_SYS=$1
XGETTEXT=$2
DOMAIN=$3
DIR=$4

if [ -z "$TARG_SYS" -o -z "$XGETTEXT" -o -z "$DOMAIN" -o -z "$DIR" ] ; then
	echo "usage: `basename $0` target-system xgettext-path domain directory"
	exit 1;
fi

echo "Extracting strings for ${TARG_SYS} ..."

if [ "$TARG_SYS" = "SUNOS" ] ; then
        echo "Running: ${XGETTEXT} -d -n - -p ${DIR} -o ${DOMAIN}.po"
	${XGETTEXT} -d -n - -p ${DIR} -o ${DOMAIN}.po
elif [ "${TARG_SYS}" = "SVR4" -o "${TARG_SYS}" = "XFP" ] ; then
	# no catenation. write to a tmp file, then catenate to the
	# actual message file
        echo "Running: ${XGETTEXT} -p ${DIR} -d ${TMPFILE} -n -a -"
	${XGETTEXT} -p ${DIR} -d ${TMPFILE} -n -a -
	if [ ! -f ${DIR}/${TMPFILE}.po ] ; then
	   echo "Error creating strings: no file $TMPFILE"
	   exit 1
	fi
	# no msg file yet. create one by putting domain name in it
	if [ ! -f ${DIR}/${DOMAIN}.po ]; then
	   echo domain '"'${DOMAIN}'"' > ${DIR}/${DOMAIN}.po
	fi
	grep -v '^domain' ${DIR}/${TMPFILE}.po >> ${DIR}/${DOMAIN}.po

	rm -f ${DIR}/${TMPFILE}.po
else
	echo "Unrecognized TARGET_SYS: $TARGET_SYS"
	exit1
fi
