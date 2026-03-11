#! /bin/sh
# Copyright (c) 1991 by Sun Microsystems, Inc.
# @(#)rem_drv.sh	1.3	91/06/27 SMI

#
# This script removes entries from three files: name to major number, 
# minor permissions, and driver_aliases. (/etc/name_to_majo,
# /etc/minor_perm, /etc/driver_aliases)
#
# format of name_to_major:
# name<sp>majornumber
# The file is ordered in increasing major number.
#
# format of minor_perm
# modname:{*,<minor device>} <octal permission> <owner> <group>
# update ordered.
#
# format of driver_aliases
# modname "alias string one" "alias string two" ...
#
# rem_drv <driver_module_filename>
#

set -h

trap '' 1 2 3 15 18

# initialize
SCRIPT=`basename ${0}`
PATH="/usr/bin:/usr/sbin:${PATH}"
NAMEMAJOR="${BASEDIR}/etc/name_to_major"
MINORPERM="${BASEDIR}/etc/minor_perm"
DRVALIAS="${BASEDIR}/etc/driver_aliases"
TMP="/tmp/${SCRIPT}.$$"
DEVFS="${BASEDIR}/devices"
: ${MODULES:="/kernel"}
: ${MODDIR:="${BASEDIR}/${MODULES}/drv"}
: ${MODDIR_1:="${BASEDIR}/usr/${MODULES}/drv"}

lock()
{
	LOCKEDFILE="${1}"
	LOCKFILE="/tmp/`basename ${LOCKEDFILE}`.lck"
	TIMER=3
	while [ ${TIMER} -gt 0 ]
	do
		if [ -f ${LOCKFILE} ]
		then
			sleep 1
		else
			> ${LOCKFILE}
			return 0
		fi
		TIMER=`expr ${TIMER} \- 1`
	done
			
	# see if anyone else is running either add_drv or rem_drv.
	ps -ej | awk ' { print $1" "$2" "$6 } ' > /tmp/lock.$$
	OPGID=`grep "^$$" /tmp/lock.$$ | awk ' { print $2 } '`
	PSDATA=`grep '_drv' /tmp/lock.$$`
	: ${PSDATA:="$$ $$ ${SCRIPT}"}
	rm -f /tmp/lock.$$
	set ${PSDATA}
	INUSE=0
	while [ ! -z "${1}" ]
	do
		if [ "${3}" = "add_drv" -o "${3}" = "rem_drv" ]
		then
			if [ ${1} -ne $$ -a ${2} -ne ${OPGID} ]
			then
				INUSE=1
			fi
		fi
		shift; shift; shift
	done
	if [ \( ${INUSE} -eq 1 \) -a \( -f ${LOCKFILE} \) ]
	then
		echo "\n${SCRIPT}: ${LOCKEDFILE} database currently locked by another program." >&2
		echo "Try again later." >&2
		return 1
	else
		> ${LOCKFILE}
		return 0
	fi
}

unlock()
{
	LOCKFILE="/tmp/`basename ${1}`.lck"
	if [ -f "${LOCKFILE}" ]
	then
		rm -f "${LOCKFILE}"
	fi
	return 0
}

Usage()
{
	echo "Usage: ${SCRIPT} <driver_module>" >&2
	return 0
}

#
# Main
#

UID=`id | sed -e 's/^uid=//' -e 's/(.*//'`
if [ ${UID} -ne 0 ]
then
	echo "${SCRIPT}: You must be root to run this program." >&2
	exit 1
fi

if [ ! -f ${NAMEMAJOR} ] || [ ! -w ${NAMEMAJOR} ]
then
	echo "${SCRIPT}: data file ${NAMEMAJOR} is missing/inaccessible." >&2
	exit 1
fi

if [ ! -f ${MINORPERM} ] || [ ! -w ${MINORPERM} ]
then
	echo "${SCRIPT}: data file ${MINORPERM} is missing/inaccessible." >&2
	exit 1
fi

if [ ! -f ${DRVALIAS} ] || [ ! -w ${DRVALIAS} ]
then
	echo "${SCRIPT}: WARNING: data file ${DRVALIAS} is missing/inaccessable." >&2
fi

if [ ${#} -ne 1 ]
then
	Usage
	exit 1
else
	MODNAME="${1}"
fi

# Try to unload the module. Don't worry about return value.
MODID=`modinfo | grep "  ${MODNAME} (" | sed 1q | awk '{ print $1 }'`

if [ X${MODID} != X ]
then
	if modunload -i ${MODID} > /dev/null 2>&1
	then
		:
	else
		echo "${SCRIPT}: WARNING: Could not unload the module '${MODNAME}'.\nIf you wish to 'add_drv' the module ${MODNAME} before rebooting, the new\nmodule will not get modloaded.  If you 'add_drv' the module '${MODNAME}'\nplease reboot for the new module to take effect."

	fi
fi

# Map entries from minor perm, if any.
lock ${MINORPERM} || exit 1
if grep "^${MODNAME}:" ${MINORPERM} > /dev/null 2>&1
then
	if sed -e "/^${MODNAME}:/d" ${MINORPERM} > ${TMP}
	then
		mv ${TMP} ${MINORPERM}
	else
		echo "${SCRIPT}: WARNING: could not remove ${MODNAME} entries from ${MINORPERM}.\nCorrupted ${MINORPERM} file?" >&2
		rm -f ${TMP}
	fi
fi
unlock ${MINORPERM}

# Remove entry from name to major.
# Not an error if an entry was missing from one file or another. Probably
# should be, but this implementation permits a user to "fix" a corrupted
# binding file.
lock ${NAMEMAJOR} || exit 1
if grep "^${MODNAME} " ${NAMEMAJOR} > /dev/null 2>&1
then
	grep "^${MODNAME} " ${NAMEMAJOR} > /tmp/${MODNAME}_mapping 
	grep "^${MODNAME} " ${NAMEMAJOR} >> /tmp/deleted_mappings
	if sed -e "/^${MODNAME} /d" ${NAMEMAJOR} > ${TMP}
	then
		mv ${TMP} ${NAMEMAJOR}
	else
		echo "${SCRIPT}: error occurred when trying to remove ${MODNAME} entries from ${NAMETOMAJOR}.\nCorrupted ${NAMETOMAJOR} file??" >&2
		unlock ${NAMEMAJOR}
		rm -f ${TMP}
		exit 1
	fi
else
	echo "${SCRIPT}: WARNING: module ${MODNAME} was not in ${NAMEMAJOR}." >&2
fi

# Remove driver entries from devfs namespace. We need to keep the name to
# major file locked while we do this to prevent another add_drv from
# reusing the major number before we're finished.
awk -f - ${DRVALIAS} << !END!AWK > ${TMP}
/^${MODNAME}/   {
for (i = 2; i <= NF; i++) {
print \$i
}
}
!END!AWK
if [ -s ${TMP} ]
then
	for NAME in `cat ${TMP}`
	do
		for NODE in  `find ${DEVFS} \( -name "${NAME}@*" -o -name "${NAME}:*" \) \( -type c -o -type b \) -print`
		do
			rm -f ${NODE}
			if [ -c ${NODE} ]
			then
				echo "${SCRIPT}: WARNING: Cannot remove node: ${NODE} from devfs namespace." >&2
				echo "Remove manually." >&2
			fi
		done
	done
fi
rm -f ${TMP}
for NODE in  `find ${DEVFS} \( -name "${MODNAME}@*" -o -name "${MODNAME}:*" \) \( -type c -o -type b \) -print`
do
	rm -f ${NODE}
	if [ -c ${NODE} ]
	then
		echo "${SCRIPT}: WARNING: Cannot remove node: ${NODE} from devfs namespace." >&2
		echo "Remove manually." >&2
	fi
done
unlock ${NAMEMAJOR}

# remove entries from drv_alias file.
if [ -f ${DRVALIAS} -a -w ${DRVALIAS} ]
then
	lock ${DRVALIAS} || exit 1
	if grep "^${MODNAME} " ${DRVALIAS} > /dev/null 2>&1
	then
		if sed -e "/^${MODNAME} /d" ${DRVALIAS} > ${TMP}
		then
			mv ${TMP} ${DRVALIAS}
		else
			echo "${SCRIPT}: WARNING: error occurred when trying to remove ${MODNAME} entries from ${DRVALIAS} file.\nCorrupted ${DRVALIAS} file?" >&2
			rm -f ${TMP}
		fi
	fi
	unlock ${DRVALIAS}
fi

# create reconfigure file.
> ${BASEDIR}/reconfigure
exit 0
