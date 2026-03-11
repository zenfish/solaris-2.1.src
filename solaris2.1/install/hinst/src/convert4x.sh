#!/bin/sh
#
#       @(#)convert4x.sh 1.4 92/07/13 SMI
#
# Copyright (c) 1992 by Sun Microsystems, Inc. 
#
# Description:
# 	Put 4.x and 3.x clients into the databases on the new 5.0 server.
#
#
# Files (maybe) changed:
# /tftpboot/ - directory created/populated with inetboot and links.
# /etc/ethers - if client Ethernet address isn't known AND not running NIS
# /etc/exports || /etc/dfs/dfstab - adds/update export entry for install filesys
# /etc/inetd.conf - to turn on tftpboot daemon
# /etc/bootparams - adds entry for this client
# /etc/hosts - if client IP address not already known to server

# make sure path is ok
PATH=/usr/bin:/usr/sbin:${PATH}

#
# Constants
#
USAGE="Usage: ${myname} [full pathname of clients location] [client_name]"

############ Initialization
EXPORT_DIR="/export"
#
# Program
#
myname=$0

#
# Functions:
#

dosharetab() {
    #
    # Examine each clients fstab and make sure the server correctly exports
    # all the entries that this client needs.
    #
    if [ ! -f /etc/dfs/dfstab.orig -a -f /etc/dfs/dfstab ]; then
	note "saving original dfstab in /etc/dfs/dfstab.orig"
	cp /etc/dfs/dfstab /etc/dfs/dfstab.orig
    fi
    rm -f /tmp/fstab.${CL_NM}
    grep "^${SVR}:" ${FSTAB} | \
	awk '{print $1}' | \
	sed -e 's/.*://' > /tmp/fstab.${CL_NM}
    mpts=`wc -l /tmp/fstab.${CL_NM} | (read lines junk; echo $lines)`
    if [ ${mpts} -gt 0 ]
    then
	#
	# Private per client filesystems
	#
	for private in `grep "/${CL_NM}/*$" /tmp/fstab.${CL_NM}`
	do
	    egrep -s "${private}" /etc/dfs/dfstab
	    if [ $? -eq 1 ]; then
		note "adding share entry for ${private} for \"${CL_NM}\" to /etc/dfs/dfstab"

		echo ${private} | egrep -s '/root/'
		if [ $? -eq 0 ]; then
		    echo "share -F nfs -o rw=${CL_NM},root=${CL_NM} ${private}" >> /etc/dfs/dfstab
		    swap=`echo ${private} | sed -e 's,/root/,/swap/,'`
		    egrep -s "/swap/\<${CL_NM}" /etc/dfs/dfstab
		    if [ $? -eq 1 ]; then
			echo "share -F nfs -o rw=${CL_NM},root=${CL_NM} ${swap}" >> /etc/dfs/dfstab
			note "adding share entry for ${swap} for \"${CL_NM}\" to /etc/dfs/dfstab"
		    else
			note "${swap} already shared for \"${CL_NM}\"."
		    fi
		else
		    echo "share -F nfs -o rw=${CL_NM},root=${CL_NM} ${private}" >> /etc/dfs/dfstab
		fi
	    else
		echo ${private} | egrep -s '/root/'
		if [ $? -eq 0 ]; then
		    note "${private} already shared for \"${CL_NM}\"."
		    swap=`echo ${private} | sed -e 's,/root/,/swap/,'`
		    egrep -s "/swap/\<${CL_NM}" /etc/dfs/dfstab
		    if [ $? -eq 1 ]; then
			echo "share -F nfs -o rw=${CL_NM},root=${CL_NM} ${swap}" >> /etc/dfs/dfstab
			note "adding share entry for ${swap} for \"${CL_NM}\" to /etc/dfs/dfstab"
		    else
			note "${swap} already shared for \"${CL_NM}\"."
		    fi
		else
		    note "${private} already shared for \"${CL_NM}\"."
		fi
	    fi
	done
	#
	# Shared Client Filesystems.
	#
	for shared in `egrep -v "/${CL_NM}/*$" /tmp/fstab.${CL_NM}`
	do
	    echo ${shared} | egrep -s '/mail'
	    if [ $? -eq 1 ]; then
		egrep -s "${shared}" /etc/dfs/dfstab
		if [ $? -eq 1 ]; then
		    note "adding share entry for ${shared} to /etc/dfs/dfstab"
		    echo ${shared} | egrep -s '/exec/'
		    if [ $? -eq 0 ]; then
			echo "share -F nfs -o ro ${shared}" >> /etc/dfs/dfstab
		    else
			echo "share -F nfs -o rw ${shared}" >> /etc/dfs/dfstab
		    fi
		else
		    note "${shared} already shared."
		fi
	    else
		echo ${shared} | egrep -s '/spool/mail'
		if [ $? -eq 0 ]; then
		    warn "mail is now in /var/mail"
		fi
	    fi
	done
	#
	# Mail Spool Filesystem.
	#
	egrep -s '/var/mail' /etc/dfs/dfstab
	if [ $? -eq 1 ]; then
	    note "adding share entry for /var/mail to /etc/dfs/dfstab"
	    echo "share -F nfs -o rw /var/mail" >> /etc/dfs/dfstab
	else
	    note "/var/mail already shared."
	fi
    fi
    rm -f /tmp/fstab.${CL_NM}
}

start_daemons() {
    #
    # check if tftpd, rarpd, rpc.bootparamd enabled, running. if not, start it
    # (tftpd started from inetd.conf)
    #
    if grep '^#tftp[ 	]' /etc/inetd.conf > /dev/null ; then
	# found it, so it must be disabled, use our friend ed to fix it
	note "enabling tftp in /etc/inetd.conf"
	( echo "/^#tftp/" ; echo "s/#//" ; echo "w"; echo "w"; echo "q") | ed -s /etc/inetd.conf >/dev/null

	# but wait, we have to send a HUP to tell it to re-read inetd.conf
	pid=`ps -e | grep '[ /]inetd' | (read pid junk ; echo $pid)`
	kill -HUP $pid
    fi
    # check for correctness of entry in inetd.conf
    Tftpd=`grep '^tftp[ 	]' /etc/inetd.conf | (read svc sock prot wait who path junk ; echo $path)`
    if [ ${Tftpd}"x" = "x" ] ; then
	die "tftp entry not found in /etc/inetd.conf" 1
    fi
    if [ ! -x ${Tftpd} ] ; then
	die "tftp program (${Tftpd}) not found or not executable" 1
    fi

    # rarpd - normally started from rc.local or equivalent
    if (ps -ef | grep "[ /]in.rarpd[ 	]" > /dev/null);  then
	: # found it, no need to start
    else
	if [ ! -x /usr/sbin/in.rarpd ] ; then
	    die "/usr/sbin/in.rarpd program not found or executable" 1
	fi
	note "starting rarpd"
	/usr/sbin/in.rarpd -a
    fi

    # rcp.bootparamd - normally started from rc.local or equivalent
    if (ps -ef | grep '[ /]rpc.bootparamd$' > /dev/null);  then
	: # found it, no need to start
    else
	if [ ! -x /usr/sbin/rpc.bootparamd ] ; then
	    die "/usr/sbin/rpc.bootparamd program not found or executable" 1
	fi
	note "starting bootparamd"
	/usr/sbin/rpc.bootparamd
    fi

    # nfsd & mountd - only started when exports or dfs/dfstab are there
    if (ps -e | grep '[ /]nfsd$' > /dev/null);  then
	: # found it already
    else
	# start it
	/usr/lib/nfs/nfsd -a 8 &
	note "starting nfsd's"
    fi
    if (ps -e | grep '[ /]mountd$' > /dev/null);  then
	: # found it already
    else
	# start it
	/usr/lib/nfs/mountd &
	note "starting nfs mountd"
    fi

    # re-share 
    shareall
}

############ Print an error and exit
die () {
    echo "${myname}: $1 - Exiting..."
    exit $2
}

############ Print a warning
warn () {
    echo "    WARNING: $1"
}

############ Print a warning
note () {
    echo "    $1"
}

############ dirname might not be installed on this (4.X) machine
dirname () {
    expr ${1-.}'/' : '\(/\)[^/]*//*$' \
      \| ${1-.}'/' : '\(.*[^/]\)//*[^/][^/]*//*$' \
      \| .
}

trap 'die "Aborted" 1' 1 2 3 15

if [ -f /etc/vfstab ]; then
    PATH=/sbin:/usr/sbin:/usr/bin:/etc:/usr/ucb:/etc/nfs
    SVR=`uname -n`
else
    die "Script does not run under SunOS 4.x" 1
fi                  


#
# Parse the command line options. All options must be by a seperated
# by a space
#
while [ "$1"x != "x" ]; do
    case $1 in
    -*)	# -anything else is an unknown argument
        die "${USAGE}" 1
        ;;
    /[a-zA-Z/]*)	# must be the name of the directory where clients live.
        EXPORT_DIR="$1";
        shift 1
        ;;
    [a-zA-Z]*)	# must be a client name
        CL_NM="$1";
        shift 1
        ;;
    *)	# then all else is spurious
	die "${USAGE}" 1
        ;;
    esac
done

if [ $# -ne 0 ]; then
    die "${USAGE}" 1
fi

#
# check to see if some critical files exist
#
if [ ! -d ${EXPORT_DIR}/exec/kvm ] ; then
    die "No \"${EXPORT_DIR}/exec/kvm\" found." 1
fi

#
# figure out what the server is using for its database(s)
#
NIS="no"
SVR_DB=""
if [ -f /var/nis/NIS_COLD_START ]; then
    SVR_DB="NIS+_client"
    NIS="yes"
elif (ps -ef | grep "[ /]nisd" > /dev/null); then
    SVR_DB="NIS+_server"
    NIS="yes"
elif (ps -ef | grep "[ /]ypserv" > /dev/null); then
    SVR_DB="NIS_server"
    NIS="yes"
elif (ps -ef | grep "[ /]ypbind" > /dev/null); then
    SVR_DB="NIS_client"
    NIS="yes"
fi

# get domain name only if NIS really running
if [ ${NIS} = "yes" ]; then
    DOMAIN=`domainname`
    if [ ${DOMAIN}"x" = "x" ] ; then
	die "domainname returned NULL domain" 1
    fi
    NISSVR=`ypwhich`
    if [ $? -ne 0 -o ${NISSVR}"x" = "x" ] ; then
	die "ypwhich failed to find an NIS server" 1
    fi
    NISIP=`ypmatch ${NISSVR} hosts`
    # since ypwhich is valid, assume NISIP is ok too
fi

#
# Get the SVRS IP address
#
SVR_IP_ADDR=` grep "\<${SVR}\>" /etc/hosts | \
    (read ip nm; echo $ip)`
if [ ${SVR_IP_ADDR}"x" = "x" ] ; then
    die "No server IP address for ${SVR} in /etc/hosts" 1
fi



# finish initializing
ROOT_DIR="${EXPORT_DIR}/root"
cd ${ROOT_DIR}
if [ $? -ne 0 ]
then
    die "Problems changing directory to ${ROOT_DIR}" 1
fi

if [ ! "${CL_NM}" ]; then
    CLS=`echo * | sed  -e 's/templates//'`
else
    CLS="${CL_NM}"
fi
for CL_NM in ${CLS}
do
    # Find the fstab that came from 4.x land.

    FSTAB=${CL_NM}/etc/fstab
    if [ -f ${FSTAB} ]
    then
	echo "${CL_NM}:"
	IP_ADDR=""
	ETHER_ADDR=""
	KARCH=""
	AARCH=""
	VERSION=""
	OS=""
	CLS_SVR=""
	arch=`grep "4\.1" ${FSTAB} | awk '/kvm/ {print $1}' | sed -e 's,.*kvm/,,'`
	CLS_SVR=`grep "4\.1" ${FSTAB} | awk '/kvm/ {print $1}' | sed -e 's,:.*$,,'`
	split=`echo ${arch} | sed -e 's/\./ /'`
	set -- ${split}
	if [ $# -eq 2 ]
	then
	    KARCH=$1
	    OS=$2
	    VERSION=`echo ${OS} | sed -e 's/\./ /' | awk '{print $2}'`
	    AARCH=`echo ${KARCH} | sed -e 's/\(sun.\).*/\1/'`

	    HOSTS=${CL_NM}/etc/hosts
	    if [ -f ${HOSTS} ]
	    then
		IP_ADDR=`grep "\<${CL_NM}\>" ${HOSTS} | awk '{print $1}'`
	    else
		die "Client \"${CL_NM}\" does not seem to have an etc/hosts" 1
	    fi
	    # find which version(s) are available for clients.
	    vers=`/bin/ls -d ${EXPORT_DIR}/exec/kvm/${KARCH}.sunos.${VERSION} 2>/dev/null`
	    nvers=`echo ${vers} | wc -w`
	    if [ ${nvers} -eq 0 ] ; then
		warn "The \"${KARCH}\" kernel architecture for version ${VERSION} is not supported."
		note "Supported Architechtures are:"
		/bin/ls -d ${EXPORT_DIR}/exec/kvm/*.sunos.* | \
			sed -e 's,.*kvm/,,' | \
			sed -e 's/\./ /' | \
			awk '{print $1,$2}' | \
			sed -e 's/sunos\.//' | \
			awk '{print "    " $1,$2}'
		exit 1
	    elif [ ${nvers} -eq 1 ] ; then
		# one version is easy
		VERSION=` expr ${vers} : '.*sunos\.\(.*\)'`
	    else
		# XXX what to do with multiple versions?
		die "Multiple kernel architecture versions not supported" 1
	    fi

	    # check client kernel and user architecture file trees
	    if [ ! -d "${EXPORT_DIR}/exec/kvm/${KARCH}.sunos.${VERSION}" ] ; then
		warn "The Kernel Architecture Support for client \"${CL_NM}\" does not exist"
		die "path: ${EXPORT_DIR}/exec/kvm/${KARCH}.sunos.${VERSION}" 1
	    fi
	    if [ ! -d "${EXPORT_DIR}/exec/${AARCH}.sunos.${VERSION}" ] ; then
		warn "The /usr Support for client \"${CL_NM}\" does not exist"
		die "path: ${EXPORT_DIR}/exec/${AARCH}.sunos.${VERSION}" 1
	    fi

	    #
	    # Do the IP ADDRESS checks
	    #

	    # if someone gives IP_ADDR and it doesn't match NIS or /etc/hosts, complain
	    if [ "${IP_ADDR}" ] ; then
		# check to see if it already exists
		if [ ${NIS} = "yes" ] ; then
		    ip_addr=`ypmatch ${CL_NM} hosts.byname 2> /dev/null | \
			(read addr name; echo $addr)`
		    if [ "${ip_addr}" -a "${IP_ADDR}" != "${ip_addr}" ]; then
			warn "IP address found for client \"${CL_NM}\" in NIS"
			note "Address in hosts map: ${ip_addr}"
			die "Fix your NIS maps." 1
		    fi
		else
		    ip_addr=`grep "\<${CL_NM}\>" /etc/hosts | \
			(read addr names; echo $addr)`
		    if [ "${IP_ADDR}" != "${ip_addr}" ]; then
			warn "IP address found for client \"${CL_NM}\" /etc/hosts"
			note "Address: ${ip_addr}"
			die "Fix /etc/hosts." 1
		    fi
		fi
	    fi

	    # if don't have ip_addr & using nis
	    if [ ! "${IP_ADDR}" -a ${NIS} = "yes" ]; then
		IP_ADDR=`ypmatch ${CL_NM} hosts.byname 2> /dev/null | \
			(read addr name; echo $addr)`
	    fi

	    # if still don't have it, try local
	    if [ ! "${IP_ADDR}" ]; then
		IP_ADDR=`grep "\<${CL_NM}\>" /etc/hosts (read addr names; echo $addr)`
	    fi

	    # if still don't have it, error
	    if [ ! "${IP_ADDR}" ]; then
		warn "IP address for \"${CL_NM}\" not found in NIS or /etc/hosts"
		die "Please add it to either NIS or /etc/hosts." 1
	    fi

	    # If we found the IP_ADDR and it isn't in hosts, add it.

	    grep -s "\<${CL_NM}\>" /etc/hosts > /dev/null 2>&1
	    if [ $? -eq 1 ]; then
		note "adding IP address for \"${CL_NM}\" to /etc/hosts"
		echo "${IP_ADDR}	${CL_NM}" >> /etc/hosts
	    fi

	    #
	    # Do the ETHERNET ADDRRESS checks
	    #

	    #
	    # See is /var/adm/messages has a reference to this hosts 
	    # ethernet address.
	    # (This is tacky, but is a good starting point.)
	    #
	    MESSAGES="${CL_NM}/var/adm/messages"
	    if [ -s ${MESSAGES} ]
	    then
		ETHER_ADDR=`grep 'Ethernet address =' ${MESSAGES}* | sed -n -e '$s/.*Ethernet address = //p'`
	    fi

	    # if found ETHER_ADDR above and it doesn't match NIS or /etc/ethers, complain
	    if [ "${ETHER_ADDR}" ] ; then
		# check to see if it already exists
		if [ ${NIS} = "yes" ] ; then
		    et_addr=`ypmatch ${CL_NM} ethers.byname 2> /dev/null | \
			(read addr name; echo $addr)`
		    if [ "${et_addr}" -a "${ETHER_ADDR}" != "${et_addr}" ]; then
			warn "Ethernet number found for client \"${CL_NM}\" in NIS"
			note "Address in ethers map: ${et_addr}"
			die "Fix your NIS maps." 1
		    fi
		else
		    # create a null /etc/ethers if it doesn't exist
		    if [ ! -f /etc/ethers ] ; then
			cat /dev/null > /etc/ethers
		    fi
		    et_addr=`grep "\<${CL_NM}\>" /etc/ethers | \
			(read addr names; echo $addr)`
		    if [ "${ETHER_ADDR}" != "${et_addr}" ]; then
			warn "Ethernet number found for client \"${CL_NM}\" in"
			note "/etc/ethers.  Address: ${et_addr}"
			die "Fix /etc/ethers." 1
		    fi
		fi
	    fi

	    # if don't have ether_addr & using nis
	    if [ ! "${ETHER_ADDR}" -a ${NIS} = "yes" ]; then
		ethersmap=`ypwhich -t -m ethers.byname`
		# whoops - ypwhich always exits 0, even if no map exists
		ethers=`echo ${ethersmap} | (read foo junk; echo $foo)`
		if [ ${ethers} = "ypwhich:" ] ; then
		    # punt, no map/server exists
		    warn "No NIS map/server for ethers.byname found, using /etc/ethers."
		else
		    # a map/server exists
		    ETHER_ADDR=`ypmatch ${CL_NM} ethers.byname 2> /dev/null | \
			(read addr name; echo $addr)`
		    if [ ! "${ETHER_ADDR}" ] ; then
			# XXX The default in.rarpd won't check /etc/ethers:
			# XXX
			# XXX /etc/nsswitch.conf file allows the user to
			# XXX change this under 5.0, by putting the 'files'
			# XXX entry first, the user will be able to get the
			# XXX in.rarpd, rpc.bootparamd to read the 'files' first
			# XXX or ONLY read the 'files'.
			# XXX
			# XXX For example (Go 'files' then NIS):
			# XXX	ethers:     files nis [NOTFOUND=return]
			# XXX	bootparams: files nis [NOTFOUND=return]
			# XXX
			# XXX             (Go 'files' ONLY):
			# XXX	ethers:     files [NOTFOUND=return]
			# XXX	bootparams: files [NOTFOUND=return]
			# XXX
			# XXX This will work, iff there are no other rarpd's 
			# XXX and/or bootparamd's running on the subnet.  If
			# XXX a 4.x version of either is running on the subnet,
			# XXX and NIS is also active who ever answers first will
			# XXX be taken to be the authoritative source, which 
			# XXX may not be desirable.  More than one rarpd or
			# XXX bootparamd on the same subnet can cause some
			# XXX unique race conditions and problems.
			warn "\"${CL_NM}\" does not exist in the ethers NIS map."
			note "Will add the entry to /etc/ethers, see nsswitch.conf(4)"
			note "for additional information."
		    fi
		fi
	    fi

	    # either NIS was not running, or there is no ethers map...
	    if [ ! "${ETHER_ADDR}" ]; then
		ETHER_ADDR=`grep "\<${CL_NM}\>" /etc/ethers | \
		    (read addr name; echo $addr)`
	    fi

	    # if still don't have it, error
	    if [ ! "${ETHER_ADDR}" ]; then
		warn "Ethernet number for \"${CL_NM}\" not found in either NIS"
		die "or /etc/ethers. Please provide an ethernet address." 1
	    fi

	    grep -s "\<${CL_NM}\>" /etc/ethers > /dev/null 2>&1
	    if [ $? -eq 1 ]; then
		note "adding Ethernet number for \"${CL_NM}\" to /etc/ethers"
		echo "${ETHER_ADDR} ${CL_NM}" >> /etc/ethers
	    fi

	    #
	    # done with ETHERNET ADDRESS
	    #

	    #
	    # see if the server has the space we need in /tftpboot
	    # clean file and inetboot
	    #
	    # if we already have the inetboot, only need about 6 more k
	    Inetboot=${EXPORT_DIR}/exec/kvm/${KARCH}.sunos.${VERSION}/stand/boot.${KARCH}
	    TftpInetboot="/tftpboot/boot.${KARCH}.sunos.${VERSION}"
	    if [ -f ${TftpInetboot} ]; then
		diskneeded=0
	    else
		diskneeded=`du -s ${Inetboot} | (read size name; echo $size)`
	    fi
	    # in one place, we HARDCODE the magic number of 6 (Kbytes)
	    diskneeded=`expr ${diskneeded} + 6`

	    if [ ! -d /tftpboot ]; then
		# see if / has the space
		diskavail=`df -k "/" | tail -1 | awk '{print $4}'`
		note "Creating /tftpboot Directory"
		mkdir /tftpboot
		chmod 775 /tftpboot
		ln -s . /tftpboot/tftpboot
	    else
		diskavail=`df -k "/tftpboot" | tail -1 | awk '{print $4}'`
	    fi
	    if [ ${diskneeded} -gt ${diskavail} ] ; then
		warn "Not enough space in/for /tftpboot"
		die "  needed: ${diskneeded}K, have: ${diskavail}K" 1
	    fi

	    if [ ! -s ${TftpInetboot} ]; then
		# install inet boot program
		note "Copying ${Inetboot} to ${TftpInetboot}"
		cp ${Inetboot} ${TftpInetboot}
		chmod 755 ${TftpInetboot}
	    fi

	    ####################################################################
	    # Per Client Configuration
	    ####################################################################
	    #
	    # creation of bootparams file entry
	    #
	    # /etc/bootparams should override YP bootparams entry if it is
	    # before the "+" that says go to NIS.
	    #
	    # a previous /etc/bootparams entry should supersede a later entry
	    #
	    # However, if a different server responds to the rarp request,
	    # the client will go to that server for bootparam info & get
	    # wrong info out of NIS, thus, ask sysadm to update NIS bootparam
	    # map if needed.
	    ####################################################################
	    BOOTPARAMS="${CL_NM}\
			    root=${SVR}:${EXPORT_DIR}/root/${CL_NM} \
			    dump=${SVR}:${EXPORT_DIR}/swap/${CL_NM} \
			    swap=${SVR}:${EXPORT_DIR}/swap/${CL_NM}"

	    # check if using NIS & entry for this client already in map
	    if [ ${NIS} = "yes" ]; then
		ypwhich -m | egrep -s "^bootparams "
		    if [ $? -eq 0 ]; then  # found the map in NIS
		    ypcat -k bootparams | egrep -s "^${CL_NM} "
		    if [ $? -eq 0 ] ; then
			warn "\"${CL_NM}\" has an entry in the NIS bootparams map."
			note "Will add entry to /etc/bootparms, see nsswitch.conf(4)"
			note "for additional information."
		    fi
		fi
	    fi

	    # does an old entry already exist?
	    OLDBOOTPARAMS=`grep "^${CL_NM}[ 	]" /etc/bootparams 2> /dev/null`
	    if [ $? -eq 0 ]; then
		warn "\"${CL_NM}\" has an entry in the /etc/bootparams:"
		note "${OLDBOOTPARAMS}"
		note "Entry will be hidden by preceeding it with new entry:"
		note "${BOOTPARAMS}"
		# old entry exists, hide it
		( echo "/^${CL_NM}[ 	]" ; echo "i" ; \
		  echo "${BOOTPARAMS}" ; echo '.'; echo "w"; echo "wq") | \
		ed /etc/bootparams > /dev/null
	    elif [ -f /etc/bootparams -a -s /etc/bootparams ] ; then
		# no old entry, just tack ours on to end, but before "+"
		( echo "/^+" ; echo "i" ; \
		  echo "${BOOTPARAMS}" ; echo '.'; echo "w"; echo "wq") | \
		ed /etc/bootparams > /dev/null
		note "Adding /etc/bootparams entry for ${CL_NM}"
	    else
		# no /etc/bootparams, this is easy
		note "Adding /etc/bootparams entry for ${CL_NM}"
		echo "${BOOTPARAMS}" >> /etc/bootparams
	    fi

	    #
	    # tftpboot symlinks for IP address
	    #
	    HEXIP=`echo ${IP_ADDR} |\
	    awk -F. '{
		    IP_HEX = sprintf("%0.2x%0.2x%0.2x%0.2x", $1,$2,$3,$4)
		    print IP_HEX 
		    }' | tr [a-z] [A-Z]`

	    HEXIPARCH=${HEXIP}.`echo ${KARCH} | tr [a-z] [A-Z]`

	    OLDWD=`pwd`
	    cd /tftpboot
	    if [ -f ${HEXIP} -o -h ${HEXIP} ]; then
		note "Moving /tftpboot/${HEXIP} to /tftpboot/${HEXIP}-"
		mv ${HEXIP} ${HEXIP}-
	    else
		note "Creating /tftpboot/${HEXIP}"
	    fi
	    ln -s ${TftpInetboot} ${HEXIP}
	    if [ -f ${HEXIPARCH} -o -h ${HEXIPARCH} ]; then
		note "Moving /tftpboot/${HEXIPARCH} to /tftpboot/${HEXIPARCH}-"
		mv ${HEXIPARCH} ${HEXIPARCH}-
	    else
		note "Creating /tftpboot/${HEXIPARCH}"
	    fi
	    ln -s ${TftpInetboot} ${HEXIPARCH}
	    cd ${OLDWD}
	    #
	    # We need to add all the entries to /etc/dfs/dfstab for this
	    # Client
	    #
	    dosharetab
	else
	    die "Client \"${CL_NM}\" architechture is not determinable" 1
	fi
    else
	echo "${CL_NM}:"
	warn "\"${CL_NM}\" does not appear to be a SunOS 4.x client -- Skipped."
    fi
done

#
# We now kick the appropriate daemons 
#
echo "Shared Daemon Startup:"
start_daemons

exit 0
