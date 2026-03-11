#!/bin/sh
#
#       @(#)chkprobe.sh 1.15 92/08/10 SMI
#
# Copyright (c) 1992 by Sun Microsystems, Inc.
#

# user config file
CHECK_INPUT="${SI_CONFIG_DIR}/${SI_CONFIG_PROG}"

export CHECK_INPUT

# custom probes and comparisons come from this file in config dir
SI_CUSTOM_PROBES_FILE=custom_probes.ok

# output file for install
PROBE_OUTPUT=/tmp/install.input

TMP_FILE=/tmp/probe.tmp.$$
TMP_FORMAT_OUTPUT=/tmp/probe_format_out.$$

# ====================== PROBE FUNCTIONS =========================

probe_hostname() {
	[ -n "${SI_HOSTNAME}" ] && return

	SI_HOSTNAME=`uname -n`
	export SI_HOSTNAME
}

probe_hostaddress() {
	[ -n "${SI_HOSTADDRESS}" ] && return

	# take the 1st ipaddress that is not a loopback
	# hopefully the 0th interface
	SI_HOSTADDRESS=`/sbin/ifconfig -a | \
	while read ifname flags ; do
		read inet ipaddr netmask mask broadcast broadaddr
		if [ "${ifname}" = "lo0:" ]; then
			continue;
		fi
       		echo ${ipaddr}
		break
	done`
	export SI_HOSTADDRESS
}

probe_network() {
	[ -n "${SI_NETWORK}" ] && return

	# take the 1st ipaddress that is not a loopback
	# hopefully the 0th interface
	SI_NETWORK=`/sbin/ifconfig -a | \
	while read ifname flags ; do
		read inet ipaddr netmask mask broadcast broadaddr
		if [ "${ifname}" = "lo0:" ]; then
			continue;
		fi
       		echo ${broadaddr}
		break
	done | sed 's/255/0/g'`

	export SI_NETWORK
}

probe_domainname() {
	[ -n "${SI_DOMAINNAME}" ] && return

	SI_DOMAINNAME=`dmainname`
	export SI_DOMAINNAME
}


#
#
#
# get_diskinfo
#
# Purpose : to set a lot of environment variables with disk information
# 
# Arguments :
#	$1 = disk device (/dev/dks/c0t2d0) i.e. no slice
#
#

get_diskinfo() {
	TMP_VTOC=/tmp/vtoc.$$

	# prtvtoc uses raw device.  must convert and add slice.
	g_d_basename=`basename $1`
	g_d_slice=0
	# work around prtvtoc bug
	while [ ${g_d_slice} -ne 7 ]
	do
		prtvtoc /dev/rdsk/${g_d_basename}s${g_d_slice} > ${TMP_VTOC}
		if [ $? -eq 0 ]; then
			break
		fi
		g_d_slice=`expr ${g_d_slice} + 1`
	done
	eval `awk 'BEGIN { tot = 1 } 
		$3 == "bytes/sector" 	{ bytes_p_sec = $2 } 
		$3 == "sectors/track"	{ sec_p_track = $2 } 
		$3 == "tracks/cylinder"	{ track_p_cyl = $2 } 
		$3 == "sectors/cylinder" { sec_p_cyl  = $2 } 
		$4 == "cylinders"	{ cyls	      = $2 } 
		# round down, just to be sure we do not over estimate
	END { 
		mbytes_p_disk= ((bytes_p_sec * sec_p_track) / 1048576) * \
					track_p_cyl * cyls;

		# be accurate in the mbytes_p_cyl, but integerize
		# mbytes_p_disk after this
		printf("mbytes_p_cyl=%f;export  mbytes_p_cyl;", \
							mbytes_p_disk/cyls);
		mbytes_p_disk=int(mbytes_p_disk);
	     	printf("mbytes_p_disk=%d;export mbytes_p_disk;", mbytes_p_disk);
		printf("bytes_p_sec=%d;  export bytes_p_sec;", 	bytes_p_sec);
		printf("track_p_cyl=%d;  export track_p_cyl;", 	track_p_cyl);
		printf("sec_p_cyl=%d;    export sec_p_cyl;", 	sec_p_cyl);
		printf("sec_p_track=%d;  export sec_p_track;",	sec_p_track);
		printf("cyls=%d;	 export cyls",  	cyls);

	}' ${TMP_VTOC}`

	rm -f ${TMP_VTOC}
}

# sets SI_ROOTDISK and SI_ROOTDISKSIZE
# XXX - internal function for now - only used on preinstall
probe_rootdisksize() {
	[ -n "${SI_ROOTDISK}" ] && [ -n "${SI_ROOTDISKSIZE}" ] && return 0

	# if /tmp/.preinstall exists, it may have the rootdisk already setup
	if [ -f /tmp/.preinstall ] ; then
		TMP_ROOTDISK=`cat /tmp/.preinstall`
		if [ -b "${TMP_ROOTDISK}" ] ; then
			SI_ROOTDISK=${TMP_ROOTDISK}
			export SI_ROOTDISK
			get_diskinfo `expr ${SI_ROOTDISK} : '\(.*\)s[0-7]'`
			SI_ROOTDISKSIZE=${mbytes_p_disk}
			export SI_ROOTDISKSIZE
			return 0
		fi
	fi

	# well, probe for which disks are here, maybe only one.
	# XXX this may go away if root disk only defined for preinstall
	probe_disks
	if [ ${SI_NUMDISKS} -eq 1 ];then 
		SI_ROOTDISK="${SI_DISKLIST}s0"
		export SI_ROOTDISK
		get_diskinfo `expr ${SI_ROOTDISK} : '\(.*\)s[0-7]'`
		SI_ROOTDISKSIZE=${mbytes_p_disk}
		export SI_ROOTDISKSIZE
		return 0
	fi

	# XXX - future - make rootdisk well defined when not preinstall?
	return 1
}

# XXX - no std cmp_ func - don't document for now?
# XXX - currently only used to try for root disk
probe_disks() {
	[ -n "${SI_DISKLIST}" ] && [ -n "${SI_DISKSIZES}" ] && \
	[ -n "${SI_NUMDISKS}" ] && return

	echo '0\nquit' | format > /tmp/disks.tmp 2> /dev/null
	tmp_disk_list=`awk '/<.*>/ {printf("/dev/dsk/%s ",$2)}' /tmp/disks.tmp`
	SI_NUMDISKS="0"
	for t_disk in ${tmp_disk_list}
	do  
		SI_NUMDISKS=`expr ${SI_NUMDISKS} + 1`
		if [ "${SI_DISKLIST}X" = "X" ]; then
			SI_DISKLIST="${t_disk}"
			get_diskinfo ${t_disk}
			SI_DISKSIZES=${mbytes_p_disk}
		else
			SI_DISKLIST="${SI_DISKLIST},${t_disk}"
			get_diskinfo ${t_disk}
			SI_DISKSIZES="${SI_DISKSIZES},${mbytes_p_disk}"
		fi
	done
	export SI_DISKLIST 
	export SI_DISKSIZES
	export SI_NUMDISKS
}

probe_askdisk() {
	#
	# use format to probe for disks
	echo '0\nquit' | format > ${TMP_FORMAT_OUTPUT}.1 2> /dev/null
	
	awk '/<.*>/' ${TMP_FORMAT_OUTPUT}.1 > ${TMP_FORMAT_OUTPUT} 
	
	#
	# the ed step should leave you with something like...
	# 0. c0t0d0 <SUN0327 cyl 1545 alt 2 hd 9 sec 46>
	# 1. c0t1d0 <Quantum ProDrive 105S cyl 974 alt 2 hd 6 sec 35>
	# 2. c0t2d0 <SUN0669 cyl 1614 alt 2 hd 15 sec 54>
	# 3. c0t3d0 <SUN0207 cyl 1254 alt 2 hd 9 sec 36>
	
	# now add up how many disks there are
	ndisks=`cat ${TMP_FORMAT_OUTPUT} | wc -l`
	
	while :
	do
		cat ${TMP_FORMAT_OUTPUT} >/dev/tty
		gettext "Please choose a disk: " > /dev/tty
	
		read answer < /dev/tty
		if [ $answer -ge 0 -a $answer -lt ${ndisks} ]; then
			answer=`expr ${answer} + 1`
			disk=`awk 'NR == '${answer}' {print $2}' \
							${TMP_FORMAT_OUTPUT}`
			break;
		else
			(gettext "INVALID RESPONSE"; echo) > /dev/tty
		fi
	done

	echo ${disk}

	rm -f ${TMP_FORMAT_OUTPUT}*
}	

probe_arch() {
	[ -n "${SI_ARCH}" ] && return

	SI_ARCH=`uname -p`
	export SI_ARCH
}

probe_karch() {
	[ -n "${SI_KARCH}" ] && return

	SI_KARCH=`uname -m`
	export SI_KARCH
}

# XXX add timeout
probe_userchoice() {
	[ -n "${SI_USERCHOICE}" ] && return

	gettext "XXX choice: " > /dev/tty
	read choice < /dev/tty
	SI_USERCHOICE=${choice}
	export SI_USERCHOICE
}

# XXX add timeout
probe_userswap() {
	[ -n "${SI_USERSWAP}" ] && return

	gettext "XXX swap: " > /dev/tty
	read choice < /dev/tty
	SI_USERSWAP=${choice}
	export SI_USERSWAP
}

probe_hostid() {
	[ -n "${SI_HOSTID}" ] && return

	SI_HOSTID=`hostid`
	export SI_HOSTID
}

probe_model() {
	[ -n "${SI_MODEL}" ] && return

	SI_MODEL=`prtconf -p | awk ' {
			if ($1 == "Node") {
				print substr($0, 6, length($0) - 5)
				exit
			}
		}'`
	export SI_MODEL
}

probe_memsize() {
	[ -n "${SI_MEMSIZE}" ] && return

	SI_MEMSIZE=`prtconf | awk '/^Memory/ {print $3}'`
	export SI_MEMSIZE
}

# Since we are always running off the media, /cdrom/.cdtoc will always be
# there.  If there are mulitple releases, SI_OSNAME will be a commad
# separated concatenation of the release names.
#
# XXX - this should be changed to read a release TOC file, .cdtoc, and
# XXX - return the latest release on the
# XXX - CDROM, How will this be determined???
# 
# XXX - no std cmp_ func - don't document for now?
probe_osname() {
	[ -n "${SI_OSNAME}" ] && return

	grep PRODDIR /cdrom/.cdtoc | sed 's/PRODDIR=//' >> ${TMP_FILE}

	proddirs=`sort ${TMP_FILE} | uniq`

	for i in ${proddirs}
	do
	    	if [ "${SI_OSNAME}X" = "X" ]; then
			SI_OSNAME="$i"
		else
			SI_OSNAME="${SI_OSNAME},$i"
		fi
	done
	export SI_OSNAME
}

#======================== comparisons ==================================

# exact match with SI_HOSTNAME
cmp_hostname () {
	probe_hostname

	if [ ${SI_HOSTNAME}"X" = $1"X" ]; then
		return 0
	else
		return 1
	fi
}

# exact match with SI_HOSTADDRESS
cmp_hostaddress () {
	probe_hostaddress

	if [ ${SI_HOSTADDRESS}"X" = $1"X" ]; then
		return 0
	else
		return 1
	fi
}

# exact match with SI_NETWORK
cmp_network () {
	probe_network

	if [ ${SI_NETWORK}"X" = $1"X" ]; then
		return 0
	else
		return 1
	fi
}

# exact match with SI_DOMAINNAME
cmp_domainname () {
	probe_domainname

	if [ ${SI_DOMAINNAME}"X" = $1"X" ]; then
		return 0
	else
		return 1
	fi
}

# range match with SI_ROOTDISKSIZE
# $1 is a range specified as x-y
# XXX - internal function for now - only used on preinstall
# XXX - root disk needs to be well defined before exposing
cmp_rootdisksize () {
	probe_rootdisksize

	# check if root disk known
	if [ ${SI_ROOTDISK}"X" = "X" ]; then
		return 1
	fi
	t_lower=`expr $1 : '\([0-9]*\)-[0-9]*'`
	t_upper=`expr $1 : '[0-9]*-\([0-9]*\)'`

	if [ ${SI_ROOTDISKSIZE} -ge ${t_lower} -a \
	     ${SI_ROOTDISKSIZE} -le ${t_upper} ]; then
		return 0
	else 
		return 1
	fi
}

# exact match with SI_ARCH
cmp_arch () {
	probe_arch

	if [ ${SI_ARCH}"X" = $1"X" ]; then
		return 0
	else
		return 1
	fi
}

# exact match with SI_KARCH
cmp_karch () {
	probe_karch

	if [ ${SI_KARCH}"X" = $1"X" ]; then
		return 0
	else
		return 1
	fi
}

# exact match with SI_MODEL
cmp_model () {
	probe_model

	if [ "${SI_MODEL}X" = "${1}X" ]; then
		return 0
	else
		return 1
	fi
}

# range match with SI_MEMSIZE
cmp_memsize () {
	probe_memsize

	t_lower=`expr $1 : '\([0-9]*\)-[0-9]*'`
	t_upper=`expr $1 : '[0-9]*-\([0-9]*\)'`

	if [ ${SI_MEMSIZE} -ge ${t_lower} -a \
	     ${SI_MEMSIZE} -le ${t_upper} ]; then
		return 0
	else 
		return 1
	fi
}

# exact match with SI_USERCHOICE
cmp_userchoice () {
	probe_userchoice

	if [ ${SI_USERCHOICE} -eq $1 ]; then
		return 0
	else
		return 1
	fi
}

# exact match with SI_HOSTID
cmp_hostid () {
	probe_hostid

	if [ ${SI_HOSTID}"X" = $1"X" ]; then
		return 0
	else
		return 1
	fi
}
# ignores constant, always matches true
cmp_any () {
	return 0
}

#======================== External Functions  ==============================

# source custom comparisons.
# XXX this may go away for initial release
# XXX or maybe just don't expose?
if [ -x ${SI_CONFIG_DIR}/${SI_CUSTOM_PROBES_FILE} ]; then
	gettext "Loading user defined probe and match routines...."; echo
	.  ${SI_CONFIG_DIR}/${SI_CUSTOM_PROBES_FILE}
fi
 
#======================== Internal Functions=========================

not_q() {
	n_ret_val=${1}
	case ${n_ret_val} in
	0) [ ${not_flag} -eq 1 ] && n_ret_val=1;;
	1) [ ${not_flag} -eq 1 ] && n_ret_val=0;;
	esac
	not_flag=0
	return ${n_ret_val}
}

#======================== Interpreter  ==============================

# read in the rules file, tossing comments as you go
cif=`while read first rest ; do 
	case ${first} in 
	\#*)	# comment 
		continue 
		;;
	"")	# blank line
		continue
		;;
	esac

	# XXX may want to add in "NL" or something in following echo
	# XXX	so parse is more reliable
	# XXX	like enforce 2 args on probe lines, 4, 7, 10... or more on
	# XXX       others  

	# append the clean, canonical parts to cif.

	# take out comments at end of line
	# this does have the side effect of not allowing any '#' to be in
	# the grammer, but that is acceptable. 
	echo ${first} ${rest} | sed 's/\#.*$//'

done < ${CHECK_INPUT}`

# read and parse each line of the rules file, now in "cif"
# (put there so environment variables can get and stay set)
not_flag=0
set -- ${cif}
while [ $# -gt 1 ]; do
	first=$1
	if [ "${first}X" = "!X" ]; then
		not_flag=1
		shift
		first=$1
	fi
	second=$2
	shift; shift

	# check for quoted 2nd arg
	if [ "$second" = "-" ]; then
		arg="--"
	else
		arg=$second
	fi
	q=`expr $arg : '\(.\).*'`
	if [ "$q" = "'" ]; then
		q=`expr $arg : '.*\(.\)'`
		while [ "$q" != "'" ];
		do
			second="$second $1"

			if [ "$1" = "-" ]; then
				arg="--"
			else
				arg=$1
			fi
			q=`expr $arg : '.*\(.\)'`

			shift
		done
	fi

	# if probe function, then run it 
	if [ ${first}"X" = "probeX" ]; then
		# find the probe function
		probe_${second}
		continue
	fi

	# must be a comparison, so go compare things
	# XXX check for at least three more args!
	third=$1		# either BEGIN or &&
	fourth=$2		# either CLASS or ! or a comparison
	fifth=$3		# either FINISH or ...
	shift; shift; shift

	#XXX find comparison function
	#XXX not there?
	#XXX	complain
	#XXX	continue

	# run the comparison function
	cmp_${first} "${second}"
	not_q $?
	saverc=$?		# if ever non-zero, no match, but keep
				# parsing  

	# if &&, we have more comparisons to do
	while [ ${third}"X" = "&&X" ]; do
		# run next comparison
		first=${fourth}
		if [ "${first}X" = "!X" ]; then
			not_flag=1
			first=${fifth}
			second=${1}
			shift
		else
			second=${fifth}
		fi

		# check for quoted 2nd arg
		if [ "$second" = "-" ]; then
			arg="--"
		else
			arg=$second
		fi
		q=`expr $arg : '\(.\).*'`
		if [ "$q" = "'" ]; then
			q=`expr $arg : '.*\(.\)'`
			while [ "$q" != "'" ];
			do
				second="$second $1"

				if [ "$1" = "-" ]; then
					arg="--"
				else
					arg=$1
				fi
				q=`expr $arg : '.*\(.\)'`

				shift
			done
		fi

		third=${1}
		fourth=${2}
		fifth=${3}
		shift; shift; shift

		if [ ${saverc} -eq 0 ] ; then
			cmp_${first} "${second}"
			not_q $?
			rc=$?
			if [ $rc -ne 0 ]; then
				saverc=1
				continue
			fi
		fi
	done

	if [ $saverc -ne 0 ]; then
		not_flag=0
		continue
	fi

	# good comparisons, assign SI_BEGIN, SI_CLASS and SI_FINISH, and scram
	SI_BEGIN=${third}; export SI_BEGIN
	SI_CLASS=${fourth}; export SI_CLASS
	SI_FINISH=${fifth}; export SI_FINISH
	break
done

# XXX even though checked by check, should we check for files BEGIN, FINISH?
if [ "${SI_BEGIN}" -a X"${SI_BEGIN}" != "X-" ]; then
	echo `gettext "auto-install begin script: ${SI_BEGIN}"`
fi
if [ "${SI_CLASS}" ]; then
	if [ "X${SI_CLASS}" = "X-" ]; then
		# null profile
		unset SI_PROFILE
	elif [ "X${SI_CLASS}" = "X=" ]; then
		# create a temporary profile file
		echo `gettext "auto-installing with derived class ${SI_BEGIN}"`
		SI_PROFILE="${PROBE_OUTPUT}"
		export SI_PROFILE
	else
		echo `gettext "auto-installing with the ${SI_CLASS} class"`
		SI_PROFILE=${SI_CONFIG_DIR}/${SI_CLASS}
		export SI_PROFILE
	fi
fi
if [ "${SI_FINISH}" -a X"${SI_FINISH}" != "X-" ]; then
	echo `gettext "auto-install finish script: ${SI_FINISH}"`
fi
