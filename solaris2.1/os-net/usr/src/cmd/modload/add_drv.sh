#! /bin/sh
# Copyright (c) 1991 by Sun Microsystems, Inc.
# @(#)add_drv.sh	1.6	91/07/08 SMI

# This script appends to the name to major number binding file,
# (/etc/name_to_major)
#
# format of name_to_major:
# name<sp>majornumber
# The file is ordered in increasing major number. If it isn't, then
# this script will make it that way!
#
# This script also updates the minor node permissions file,
# (/etc/minor_perm)
#
# format of minor_perm:
# modname:{*,<minor device>} <octal permission> <owner> <group>
# Update ordered.
#
# This script also updates the driver_aliases file,
# (/etc/driver_aliases)
#
# format of driver_aliases:
# modname "alias string one" "alias string two" ...
#
# Usage: (note: any intro(1) legal form accepted).
# add_drv [-m '<minor_device_perm>, ...']
# [-i '<identify_name, ...>'] [ -d <driver_module>] <driver_module>

set -h

trap '' 1 2 3 15 18

# initialize
SCRIPT=`basename ${0}`
PATH="/usr/bin:/usr/sbin:${PATH}"
IDENTF=""
MODNAME=""
NAMEMAJOR="${BASEDIR}/etc/name_to_major"
MINORPERM="${BASEDIR}/etc/minor_perm"
DRVALIASES="${BASEDIR}/etc/driver_aliases"
TMPA="/tmp/${SCRIPT}a.$$"
TMPB="/tmp/${SCRIPT}b.$$"
TMPC="/tmp/${SCRIPT}c.$$"
SORTTMP="/tmp/${SCRIPT}s.$$"
MAJTMP="/tmp/${SCRIPT}maj.$$"
DM="/tmp/deleted_mappings"
IDENTF="/tmp/identify.$$"
ARGLIST="/tmp/arglist.$$"
PERMF="/tmp/perm.$$"
rm -f ${IDENTF} ${PERMF}

: ${MODULES:="/kernel"}
: ${DRVDIR:="${BASEDIR}/${MODULES}/drv"}
: ${DRVDIR_1:="${BASEDIR}/usr/${MODULES}/drv"}
: ${DEVICES:="${BASEDIR}/devices"}

#
# functions
#

lock()
{
	LOCKED_FILE="${1}"
	LOCKFILE="/tmp/`basename ${LOCKED_FILE}`.lck"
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
		echo "\n${SCRIPT}: ${LOCKED_FILE} database currently locked by another program." >&2
		echo "Try again later." >&2
		return 1
	else
		# after all this, the file is free.
		> ${LOCKFILE}
		return 0
	fi
}

#
# Removes a lock
#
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
	echo "Usage: ${SCRIPT} [-d <driver_module>] \\\n[-m '<permission>','<...>'] [-i '<identify_name> <...>'] <driver_module>" >&2
	echo "\n\nExample:\n${SCRIPT} -m '* 0666 bin bin','a 0644 root sys' -i 'acme,sd new,sd' sd" >&2
	echo "\nAdd the 'sd' driver to the system, with identify names: acme,sd and new,sd.\nEvery minor node will have the permission 0666, and be owned by bin with\ngroup bin, except for minor device 'a', will be owned by root,\ngroup sys, and have a permission of 0644." >&2
	return 0
}

#
# returns the next available major number.
# Assumes that moddev returns the highest legal major number.
#
# Note: assumes the name_to_major file is LOCKED.
#
getmajor()
{

	ARG=$1

	MAXMAJOR=`tail -1 ${NAMEMAJOR} | awk '{print $2}'`
	if [ ${MAXMAJOR} -lt ${ARG} ] 
	then
		ARG=`expr ${ARG} + 1`
		echo ${ARG}
		return 0
	fi

	MINMAJOR=`head -1 ${NAMEMAJOR} | awk '{print $2}'`
	ARG=`expr ${ARG} + 1`
	if [ ${MINMAJOR} -gt ${ARG} ] 
	then
		echo ${ARG} 
		return 0
	fi

 
	sort -n +1 -2 ${NAMEMAJOR} > ${SORTTMP}
	if [ ${?} -ne 0 ]
	then
		echo "${SCRIPT}: Sort failed on ${NAMEMAJOR}" >&2
		rm -f ${SORTTMP}
		return 1
	else
		awk -f - $SORTTMP << !End!Awk!Script > ${MAJTMP}
		BEGIN {
			premajor = ${ARG};
			majspace = 0;
			found = 0;
		}
		{
			major = \$2;

			majspace = major - premajor;
			if (!found && majspace > 1) {
				printf("%d\n", (premajor + 1));
				found++;
			} else {
				if (major > premajor)
					premajor = major;
			}
		}
		END {
			if (!found)
				printf("%d\n", (major + 1));
		}
!End!Awk!Script

		major=`cat ${MAJTMP}`
		if [ ${major} -gt `moddev` ]
		then
			echo "${SCRIPT}: No available major numbers." >&2
			return 1
		else
			echo ${major}
			return 0
		fi
	fi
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
	echo "${SCRIPT}: data file ${MINORPERM} is missing/inacessible." >&2
	exit 1
fi

while getopts d:i:m: opt
do
	case ${opt} in
	d)
		# Use the same major number as
		# this module does.
		DUP="${OPTARG}"
	;;
	i)
		# We can have a list of identify names... Each
		# name is delimited by a space.
		IDNAMES="${OPTARG}"
		for IDNAME in `echo "${IDNAMES}"`
		do
			if grep -w ${IDNAME} ${DRVALIASES} > /dev/null 2>&1
			then
				echo "${SCRIPT}: Alias name ${IDNAME} already in use" >&2
				rm -f ${IDENTF}
				exit 1
			else
				if grep -w ${IDNAME} ${NAMEMAJOR} > /dev/null 2>&1
				then
					echo "${SCRIPT}: Alias name ${IDNAME} already in use as a driver name." >&2
					rm -f ${IDENTF}
					exit 1
				else
					echo "${IDNAME}" >>${IDENTF}
				fi
			fi
		done 
	;;
	m)
		# permission entries. also could be a list. Each name
		# is delimited by a comma. 
		echo "${OPTARG}"  | awk '\
		BEGIN { FS = ","; err = "cat >&2"; }
		{
			# initialize for arg,arg minor name
			prev = 0;
			for (count = 1; count <= NF; count++) {
				FS = " ";
				split($count, i);
				# check for the minor name to be arg,arg
                                if (i[2] == "") {
                                        if ($count == NF) {
                                                printf("Too few arguments: (%s), skipping.\n", $count) |  err;
                                                continue;
                                        }
                                        prev = count;
                                        continue;
                                }
				if (i[4] == "") {
					if (prev != 0) {
						printf("Missing token: (%s,%s), skipping.\n",$prev, $count) | err;
					} else {
						printf("Missing token: (%s), skipping.\n", $count) | err;
					}
					prev = 0;
					continue;
				}
				if (i[5] != "") {
					if (prev != 0) {
						printf("Too many arguments: (%s,%s), skipping.\n", $prev, $count) |  err;
					} else {
						printf("Too many arguments: (%s), skipping.\n", $count) |  err;
					}
					prev = 0;
					continue;
				}
				if (i[2] < "0000" || i[2] > "4777") {
					printf("Bad mode: '%s', skipping.\n", i[2]) |  err;
					prev = 0;
					continue;
				}
                                if (prev != 0) {
                                        printf("%s,", $prev);
                                        prev = 0;
				}
				printf("%s\n", $count);
			}
		}' > ${PERMF}
	;;
	\?)
		Usage
		rm -f ${PERMF} ${IDENTF}
		exit 1
	esac
done

# last argument had better be module.
shift `expr ${OPTIND} \- 1`
if [ ${#} -ne 1 ]
then
	Usage
	rm -f ${PERMF} ${IDENTF}
	exit 1
else
	MODNAME=`basename ${1}`
	__X=`dirname ${1}`
	if [ ${__X} = . ]
	then
		if [ ./${MODNAME} = ${1} ]
		then
			DRVDIR=${__X}
		else
			: ${DRVDIR:="${MODULES}/drv"}
		fi
	else
		DRVDIR=${__X}
	fi
	if [ ! -f ${DRVDIR}/${MODNAME} -a ! -f ${DRVDIR_1}/${MODNAME} ]
	then
		echo "${SCRIPT}: module ${DRVDIR}/${MODNAME} doesn't exist." >&2
		rm -f ${PERMF} ${IDENTF}
		exit 1
	fi
fi

#
# Update the name_to_major file.
#

lock ${NAMEMAJOR} || exit 1

# Sanity check: look for duplicates
NUM=`grep "^${MODNAME} " ${NAMEMAJOR}`
if [ ${?} -eq 0 ]
then
	echo "${SCRIPT}:  module/major: ${NUM} already bound." >&2
	unlock ${NAMEMAJOR}
	rm -f ${PERMF} ${IDENTF}
	exit 1
fi

if grep -w ${MODNAME} ${DRVALIASES} > /dev/null 2>&1
then
	echo "${SCRIPT}: ${MODNAME} already in use as an alias." >&2
	unlock ${NAMEMAJOR}
	rm -f ${PERMF} ${IDENTF}
	exit 1
fi
# See if the user wants to use the same major num as another module.
if [ ! -z "${DUP}" ]
then
	MAJOR=`grep -w "^${DUP} " ${NAMEMAJOR} | awk ' { print $2 } '`
	if [ ${?} -ne 0 ]
	then
		echo "${SCRIPT}: Sorry. The ${DUP} driver has not been added." >&2
		echo "Add ${DUP}, then add ${MODNAME}." >&2
		unlock ${NAMEMAJOR}
		rm -f ${PERMF} ${IDENTF}
		exit 1
	fi
else
	# get the next major number.
	if [ -s /tmp/${MODNAME}_mapping ]
	then
		cat /tmp/${MODNAME}_mapping > ${TMPA}
		MAJOR=`cat /tmp/${MODNAME}_mapping | awk '{ print $2}'`
		rm -f /tmp/${MODNAME}_mapping
		if [ -s ${DM} ]
		then
			if sed -e "/^${MODNAME} /d" ${DM} > ${TMPC}
			then
				mv ${TMPC} ${DM}
				rm -f ${TMPC}
			fi
		fi
	else
		MAJOR=-1
		while :
		do
			MAJOR=`getmajor ${MAJOR}`
			if [ ${?} -ne 0 ]
			then
				unlock ${NAMEMAJOR}
				rm -f ${PERMF} ${IDENTF}
				exit 1
			fi
			if [ -s ${DM} ]
			then
				OLD=`egrep "[ 	]${MAJOR}$" ${DM}`
				if [ ! -n ${OLD:-""} ]
				then
					break
				fi
				OLDMAJ=`echo $OLD | awk '{print $2}'`
				if [ ! -n ${OLDMAJ:-""} ]
				then
					break
				fi
				if [ ${OLDMAJ} -eq ${MAJOR} ]
				then
					OLDNAME=`echo $OLD | awk '{print $1}'`
					if [ ${MODNAME} = ${OLDNAME:-""} ]
					then
						if sed -e "/^${MODNAME} /d" ${DM} > ${TMPC}
						then
							mv ${TMPC} ${DM}
							rm -f ${TMPC}
						fi
						break
					fi
				else
					break
				fi
			else
				break
			fi
		done
		echo "${MODNAME} ${MAJOR}" > ${TMPA}
	
	fi
fi

# add the new entries to name to major file.
if cat ${NAMEMAJOR} ${TMPA} | sort -n +1 -2 > ${TMPB}
then
	if mv ${TMPB} ${NAMEMAJOR}
	then
		rm -f ${TMPA} ${TMPB} ${MAJTMP} ${SORTTMP}
	else
		echo "${SCRIPT}: update to ${NAMEMAJOR} FAILED!" >&2
		unlock ${NAMEMAJOR}
		rm -f ${TMPA} ${TMPB} ${MAJTMP} ${SORTTMP} ${PERMF} ${IDENTF}  

		exit 1
	fi
else
        echo "${SCRIPT}: update to ${NAMEMAJOR} FAILED!" >&2 
        unlock ${NAMEMAJOR}
        rm -f ${TMPA} ${TMPB} ${MAJTMP} ${SORTTMP} ${PERMF} ${IDENTF}
 
        exit 1
fi
unlock ${NAMEMAJOR}

# If necessary, update the minor_perm file. No syntax checking
# is done. If we can't get the lock for MINORPERM, undo the change
# to NAMEMAJOR.
if [ -f ${PERMF} ]
then
	if lock ${MINORPERM}
	then
		:
	else
		echo "${SCRIPT}: Backing out changes..." >&2
		rm -f ${PERMF} ${IDENTF}
		rem_drv ${MODNAME}
		exit 1
	fi
	sed -e "s/^/${MODNAME}:/" ${PERMF} >> ${MINORPERM}
	if [ ${?} -ne 0 ]
	then
		echo "${SCRIPT}: WARNING: update to ${MINORPERM} FAILED." >&2
		echo "Add ${MODNAME}: entries to ${MINORPERM} manually." >&2
	fi
	unlock ${MINORPERM}
	rm -f ${PERMF}
fi

# Add identify names to driver aliases file, if specified.
if [ -f ${IDENTF} ]
then
	if lock ${DRVALIASES}
	then
		echo "${MODNAME} ${IDNAMES}" >> ${DRVALIASES}
		unlock ${DRVALIASES}
	else
		echo "${SCRIPT}: Backing out changes..." >&2
		rm ${IDENTF}
		rem_drv ${MODNAME}
		exit 1
	fi
	while read IDENTIFY
	do
		echo " -a "${IDENTIFY} >>${ARGLIST}
	done < ${IDENTF}
	rm -f ${IDENTF}
fi

# Add driver to devfs namespace.
if [ ! -f /tmp/${MODNAME}_mapping ]
then
	if [ -s ${ARGLIST} ]
	then
		if drvconfig -b -i ${MODNAME} -m ${MAJOR} `cat ${ARGLIST}`
		then
			:
		else
			echo "${SCRIPT}: Major number ${MAJOR} already being used" >&2
			echo "Backing out changes..." >&2
			rem_drv ${MODNAME}
			exit 1
		fi
	else
		if drvconfig -b -i ${MODNAME} -m ${MAJOR}
		then
			:
		else
			echo "${SCRIPT}: Major number ${MAJOR} already being used" >&2
			echo "Backing out changes..." >&2
			rem_drv ${MODNAME}
			exit 1
		fi
	fi
	if drvconfig -i ${MODNAME} -r ${DEVICES}
	then
		:
	else
		echo "${SCRIPT}: WARNING: Driver configuration failed. Perhaps the\nhardware for the ${MODNAME} driver is not yet installed?\nIf so, simply shutdown your system (init 0), and install the hardware\nand boot your system." >&2 
		touch ${BASEDIR}/reconfigure
	fi
else
	echo "" >&2
	echo "${SCRIPT}: NOTE: Reboot your system so that the new driver is loaded." >&2
	echo "" >&2
	touch ${BASEDIR}/reconfigure
	rm -f /tmp/${MODNAME}_mapping
	if [ -s ${DM} ]
	then
		if sed -e "/^${MODNAME} /d" ${DM} > ${TMPC}
		then
			mv ${TMPC} ${DM}
			rm -f ${TMPC}
		fi
	fi
fi
# run disks, tapes, etc.
	devlinks -r /${BASEDIR}
	disks -r /${BASEDIR}
	ports -r /${BASEDIR}
	tapes -r /${BASEDIR}
rm -f ${ARGLIST}


exit 0
