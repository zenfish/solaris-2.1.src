#!/bin/sh
#
#       @(#)add_install_client.sh 1.47 92/08/13 SMI
#
# Copyright (c) 1992 by Sun Microsystems, Inc. 
#
#
# Description:
# 	Setup a server for SVR4 client to run install software
#
# The CDROM has everything needed on the first partition, so there is
# no need to create any partitions/hierachies on the server (besides /tftpboot).
#
# Files (maybe) changed on server:
# /tftpboot/ - directory created/populated with inetboot and links.
# /etc/ethers - if client Ethernet address isn't known AND not running NIS
# /etc/exports || /etc/dfs/dfstab - adds/update export entry for install filesys
# /etc/inetd.conf - to turn on tftpboot daemon
# /etc/bootparams - adds entry for this client
# /etc/hosts - if client IP address not already known to server

# make sure path is ok
PATH=/usr/bin:/usr/etc:/usr/sbin:${PATH}
TMP=/tmp/tmp.$$

#
# Constants
#
USAGE="Usage: $0 [-i ipaddr] [-e ethernetid] [-s server:path] [-c server:path] clientname karch"

#
# Variables 
#
CLIENT_NAME=""
KARCH=""

# Functions:

# dirname might not be installed on this (4.X) machine
dirname () {
    expr ${1-.}'/' : '\(/\)[^/]*//*$' \
      \| ${1-.}'/' : '\(.*[^/]\)//*[^/][^/]*//*$' \
      \| .
}

get_netmask()
{
	HEX_MASK=`/sbin/ifconfig -a 2>/dev/null | \
		while read ifname flags ; do
			read inet ipaddr netmask mask broadcast broadaddr
			if [ "${ifname}" = "lo0:" ]; then
				continue;
			fi
			echo ${mask}
			break
		done`

	f1=`expr $HEX_MASK : '\(..\)......'`
	f2=`expr $HEX_MASK : '..\(..\)....'`
	f3=`expr $HEX_MASK : '....\(..\)..'`
	f4=`expr $HEX_MASK : '......\(..\)'`

	F1=`echo "$f1=d" | adb`
	F2=`echo "$f2=d" | adb`
	F3=`echo "$f3=d" | adb`
	F4=`echo "$f4=d" | adb`

	tmp="$F1.$F2.${F3}.${F4}"
	NET_MASK=`echo $tmp | sed 's/ //g'`
}

# get the network number from an IP addr
# NET_MASK should be set
get_net_num()
{
	NNO1=`expr $1 : '\([0-9]*\)\..*'`
	NNO2=`expr $1 : '[0-9]*\.\([0-9]*\)\..*'`
	NNO3=`expr $1 : '[0-9]*\.[0-9]*\.\([0-9]*\)\..*'`
	NNO4=`expr $1 : '[0-9]*\.[0-9]*\.[0-9]*\.\([0-9]*\)'`

	NNF1=`echo "0t${NNO1}&${f1}=d" | adb`
	NNF2=`echo "0t${NNO2}&${f2}=d" | adb`
	NNF3=`echo "0t${NNO3}&${f3}=d" | adb`
	NNF4=`echo "0t${NNO4}&${f4}=d" | adb`

	tmp="${NNF1}.${NNF2}.${NNF3}.${NNF4}"
	NET_NUM=`echo $tmp | sed 's/ //g'`
}

# Program
#
myname=$0

trap 'echo "${myname}: Aborted"; exit 1' 1 2 3 15


if [ -f /etc/vfstab ]; then
    Iam="FIVEX";
    Opts_df="-k"
    Opts_du="-sk"
    Opts_ps="-ef"
    Opts_ps_pid="-e"
    Cmd_rarpd="in.rarpd"
    PATH=/sbin:/usr/sbin:/usr/bin:/etc:/usr/ucb:/etc/nfs
    SERVER=`uname -n`
elif [ -f /etc/fstab ]; then
    Iam="FOURX";
    Opts_df=""
    Opts_du="-s"
    Opts_ps="-ax"
    Opts_ps_pid="-x"
    Cmd_rarpd="rarpd"
    SERVER=`hostname`
else
    echo "no /etc/fstab or /etc/vfstab, bailing out"
    exit 1      
fi                  


# Parse the command line options. All options must be by a seperated
# by a space
#
while [ "$1"x != "x" ]; do
    case $1 in
    -i)	IP_ADDR="$2";
        if [ ! "$IP_ADDR" ]; then
            echo $USAGE; exit 1;
        fi
        # check with expr
        IP_ADDR=`expr $IP_ADDR : '\([0-9][0-9]*\.[0-9][0-9]*\.[0-9][0-9]*\.[0-9][0-9]*\)'`
        if [ ! "${IP_ADDR}" ] ; then
                echo "mal-formed IP address: $2"
                exit 1
        fi
        shift 2;;
    -e)	ETHER_ADDR="$2";
        if [ ! "$ETHER_ADDR" ]; then
            echo $USAGE; exit 1;
        fi
        ETHER_ADDR=`expr $ETHER_ADDR : '\([0-9a-f][0-9a-f]*\:[0-9a-f][0-9a-f]*\:[0-9a-f][0-9a-f]*\:[0-9a-f][0-9a-f]*\:[0-9a-f][0-9a-f]*\:[0-9a-f][0-9a-f]*\)'`
        if [ ! "${ETHER_ADDR}" ] ; then
                echo "mal-formed Ethernet address: $2"
                exit 1
        fi
        update_ethers=1
        shift 2;;
    -s)	CD_SERVER=`expr $2 : '\(.*\):.*'`
    	CD_PATH=`expr $2 : '.*:\(.*\)'`
        if [ ! "$CD_SERVER" ]; then
            echo $USAGE; exit 1;
        fi
        if [ ! "$CD_PATH" ]; then
            echo $USAGE; exit 1;
        fi
        shift 2;;
    -c)	CONFIG_SERVER=`expr $2 : '\(.*\):.*'`
    	CONFIG_PATH=`expr $2 : '.*:\(.*\)'`
        if [ ! "$CONFIG_SERVER" ]; then
            echo $USAGE; exit 1;
        fi
        if [ ! "$CONFIG_PATH" ]; then
            echo $USAGE; exit 1;
        fi
        shift 2;;
    -*)	# -anything else is an unknown argument
        echo $USAGE;exit 1
        ;;
    [a-zA-Z]*)	# must be the client name
        # ought to be last two things, eh?
        if [ $# -ne 2 ]; then
            echo $USAGE; exit 1;
        fi
        CLIENT_NAME="$1";
        KARCH="$2";
        shift 2
        ;;
    *)	# then all else is spurious
        echo $USAGE;exit 1
        ;;
    esac
done

# see if CLIENT_NAME, KARCH given
#
if [ ! "${CLIENT_NAME}" ]; then
    echo "${myname}: No client name given."
    echo $USAGE
    exit 1
fi
if [ ! "${KARCH}" ]; then
    echo "${myname}: No client kernel architecture given."
    echo $USAGE
    exit 1
fi

#
# no check to see if cdrom is mounted, since it may not be a real CDROM
# Someone might copy all/part of it to some disk someplace.
# We do not care, as long as they maintain
# the hierarchy structure and RUN THIS COMMAND FROM THAT HIERARCHY.
#
# (1) find the path of the hierarchy.
# it may be absolute path
# it may be some relative path
# it may be given in PATH
case ${myname} in
/*)	# absolute path, or found via $PATH (shells turn into abs path)
    CDROM=`dirname ${myname}`
    myname=`expr ${myname} : '.*/\(.*\)' `
    ;;
../*)	# relative path from "../", so we do a bit of clean up
    CDROM=`pwd`/`dirname ${myname}`
    CDROM=`(cd ${CDROM} ; pwd )`
    myname=`expr ${myname} : '.*/\(.*\)' `
    ;;
./*)	# relative path from "./", toss the "./"
    longname=`dirname ${myname}`
    CDROM=`pwd`/` expr ${longname} : '\.\/\(.*\)' `
    # get rid of any strange appendages, like "/" or dot-dots
    CDROM=`(cd ${CDROM} ; pwd )`
    myname=`expr ${myname} : '.*/\(.*\)' `
    ;;
*)	# name found via "." in $PATH
    CDROM=`pwd`
    ;;
esac

# check to see if ${CDROM} is a local filesystem
# because we cannot export it otherwise.
dfout=`df ${Opts_df} ${CDROM} | ( read junk; read where junk; echo $where )`
if [ ! -b ${dfout} ] ; then
    echo "${myname}: \"${dfout}\" is not a local mount of ${CDROM}"
    echo "${myname}: cannot export \"${dfout}\" for install clients"
    exit 1
fi

# (2) check to see if some critical files exist
if [ ! -d ${CDROM}/export/exec/kvm ] ; then
    echo "${myname}: no \"export/exec/kvm\" directory in ${CDROM}"
    exit 1
fi

# XXX maybe do some little more auditing of pkgs?

#
# figure out what the server is using for its database(s)
#
NIS="no"
SERVER_DB=""
if [ -f /var/nis/NIS_COLD_START ]; then
    SERVER_DB="NIS+_client"
    NIS="yes"
elif ( ps ${Opts_ps} | grep "[ /]nisd" > /dev/null ); then
    SERVER_DB="NIS+_server"
    NIS="yes"
elif ( ps ${Opts_ps} | grep "[ /]ypserv" > /dev/null ); then
    SERVER_DB="NIS_server"
    NIS="yes"
elif ( ps ${Opts_ps} | grep "[ /]ypbind" > /dev/null ); then
    SERVER_DB="NIS_client"
    NIS="yes"
fi

##############################################################
# locate the correct subnet hostname supported on the local machine.
# check the local host table for any entry that matches the ip address
# of the clients host name.

get_netmask

if [ $NIS = "yes" ]; then
	CLIENT_ADDR=`ypmatch $CLIENT_NAME hosts`
else
	CLIENT_ADDR=`grep "\<${CLIENT_NAME}\>" /etc/hosts`
fi
get_net_num $CLIENT_ADDR
CLIENT_NET_NUM=$NET_NUM

SERVER_ADDR=`/sbin/ifconfig -a | \
	while read ifname flags ; do
		if [ "${ifname}" = "ether" ]; then
			# read ether line from prev interface
			read ifname flags
			if [ $? -ne 0 ]; then
				break
			fi
		fi
		read inet ipaddr junk
		if [ "${ifname}" = "lo0:" ]; then
			continue;
		fi
		get_net_num ${ipaddr}
		if [ "$NET_NUM" != "$CLIENT_NET_NUM" ]; then
			continue;
		fi
		echo ${ipaddr}
		break
	done | sed 's/255/0/g'`

if [ -z "$SERVER_ADDR" ]; then
	echo "Warning: no interface configured for subnet $CLIENT_NET_NUM"
	SUBNET_NAME=$SERVER
else
	# look for subnet host name in the hosts file
	SUBNET_NAME=`grep -v "^#" /etc/hosts | grep "^\<$SERVER_ADDR\>" | \
		line | awk '{ print $2 }'`
	if [ -z "$SUBNET_NAME" ]; then
		echo "Warning: no hostname found for address $SERVER_ADDR"
		SUBNET_NAME=$SERVER
	fi
fi

###############################

# find which version(s) are available on the CDROM
vers=`/bin/ls -d ${CDROM}/export/exec/kvm/*.${KARCH}.* 2>/dev/null`
nvers=`echo $vers | wc -w`
if [ $nvers -eq 0 ] ; then
    echo "The \"${KARCH}\" kernel architecture is not supported on this cd-rom"
    # XXX list supported KARCHes"
    exit 1
elif [ $nvers -eq 1 ] ; then
    # one version is easy
    VERSION=` expr ${vers} : '.*/export/exec/kvm/[a-zA-Z0-9]*\.[a-zA-Z0-9]*\.\(.*\)'`
else
    # XXX what to do with multiple versions?
    echo "Multiple kernel architecture versions not supported"
    exit 1
fi

AARCH=`expr ${vers} : ".*/export/exec/kvm/\(.*\)\.${KARCH}\.${VERSION}"`

# check client kernel and user architecture file trees
if [ ! -d "${CDROM}/export/exec/kvm/${AARCH}.${KARCH}.${VERSION}" ] ; then
    echo "The install root for client \"${CLIENT_NAME}\" does not exist"
    echo "path: ${CDROM}/export/exec/kvm/${AARCH}.${KARCH}.${VERSION}"
    exit 1
fi
if [ ! -d "${CDROM}/export/exec/${AARCH}.${VERSION}/sbin" ] ; then
	if [ ${CD_SERVER}"x" = "x" ]; then
		echo "This system is only set up as a boot server for install clients."
		echo "Use -s to specify a path to an install server."
		exit 1
	fi
else
	if [ ${CD_SERVER}"x" = "x" ]; then
		CD_SERVER=${SUBNET_NAME}
		CD_PATH=${CDROM}
	fi
fi

#
# Do the IP ADDRESS checks
#

# if someone gives IP_ADDR and it doesn't match NIS or /etc/hosts, complain
if [ "${IP_ADDR}" ] ; then
    # check to see if it already exists
    if [ ${NIS} = "yes" ] ; then
        ip_addr=`ypmatch ${CLIENT_NAME} hosts.byname 2> /dev/null | \
            ( read addr name; echo $addr ) `
        if [ "${IP_ADDR}" != "${ip_addr}" ]; then
            echo "IP address found for client \"${CLIENT_NAME}\" in NIS"
            echo "Address in hosts map: ${ip_addr}"
            echo "Fix your NIS maps or run ${myname} using the old address."
            exit 1
        fi
    else
        ip_addr=`grep "\<${CLIENT_NAME}\>" /etc/hosts | \
            (read addr names; echo $addr )`
        if [ "${IP_ADDR}" != "${ip_addr}" ]; then
            echo "IP address found for client \"${CLIENT_NAME}\" /etc/hosts"
            echo "Address: ${ip_addr}"
            echo "Fix /etc/hosts or run ${myname} using the old address."
            exit 1
        fi
    fi
fi

# if don't have ip_addr & using nis
if [ ! "$IP_ADDR" -a ${NIS} = "yes" ]; then
    IP_ADDR=` ypmatch ${CLIENT_NAME} hosts.byname 2> /dev/null | \
            ( read addr name; echo $addr ) `
fi

# if still don't have it, try local
if [ ! "$IP_ADDR" ]; then
    IP_ADDR=`grep "\<${CLIENT_NAME}\>" /etc/hosts |(read addr names;echo $addr)`
    update_hosts=1
fi

# if still don't have it, error
if [ ! "${IP_ADDR}" ]; then
    echo "IP address for $CLIENT_NAME not found in NIS or /etc/hosts"
    echo "Please add it to either NIS, /etc/hosts or specify it using the -i"
    echo "flag and rerun ${myname}."
    exit 1
fi

# if client not in host file & looked for it in host file, update host file
egrep -s "\<${CLIENT_NAME}\>" /etc/hosts
if [ $? -eq 1 -a ${update_hosts}"x" -eq "1x" ]; then
    echo "adding IP address for ${CLIENT_NAME} to /etc/hosts"
    echo "${IP_ADDR} ${CLIENT_NAME}" >> /etc/hosts
fi

#
# Do the ETHERNET ADDRRESS checks
#

# if someone gives ETHER_ADDR and it doesn't match NIS or /etc/ethers, complain
if [ "${ETHER_ADDR}" ] ; then
    # check to see if it already exists
    if [ ${NIS} = "yes" ] ; then
        et_addr=`ypmatch ${CLIENT_NAME} ethers.byname 2> /dev/null | \
            ( read addr name; echo $addr ) `
        if [ "${et_addr}" -a "${ETHER_ADDR}" != "${et_addr}" ]; then
            echo "Ethernet number found for client \"${CLIENT_NAME}\" in NIS"
            echo "Address in ethers map: ${et_addr}"
            echo "Fix your NIS maps or run ${myname} using the old address."
            exit 1
        fi
    else
        # create a null /etc/ethers if it doesn't exist
        if [ ! -f /etc/ethers ] ; then
            cat /dev/null > /etc/ethers
        fi
        et_addr=`grep "\<${CLIENT_NAME}\>" /etc/ethers | \
            (read addr names; echo $addr ) `
        if [ "${ETHER_ADDR}" != "${et_addr}" ]; then
            echo "Ethernet number found for client \"${CLIENT_NAME}\" in"
            echo "/etc/ethers.  Address: ${et_addr}"
            echo "Fix /etc/ethers or run ${myname} using the old address."
            exit 1
        fi
    fi
fi

# if don't have ether_addr & using nis
if [ ! "$ETHER_ADDR" -a ${NIS} = "yes" ]; then
    ethersmap=`ypwhich -t -m ethers.byname`
    # whoops - ypwhich always exits 0, even if no map exists
    ethers=`echo ${ethersmap} | ( read foo junk; echo $foo )`
    if [ ${ethers} = "ypwhich:" ] ; then
        # punt, no map/server exists
        echo "No NIS map/server for ethers.byname found, using /etc/ethers."
    else
        # a map/server exists
        ETHER_ADDR=` ypmatch ${CLIENT_NAME} ethers.byname 2> /dev/null | \
            ( read addr name; echo $addr ) `
        if [ ! "${ETHER_ADDR}" ] ; then
            # XXX The default rarpd won't check /etc/ethers if YP is running
            # XXX and an ethers map exists.  We just have to tell the user to
            # XXX do some system admin stuff.  On 5.X, with NIS+ we may be able
            # XXX to add to ethers.
            echo "\"${CLIENT_NAME}\" does not exist in the ethers NIS map."
            echo "Please add it, and re-run ${myname}"
            exit 1
        fi
    fi
fi

# either NIS was not running, or there is no ethers map...
if [ ! "$ETHER_ADDR" ]; then
    ETHER_ADDR=`egrep "\<${CLIENT_NAME}\>" /etc/ethers | \
        ( read addr name; echo $addr ) `
    if [ $? -eq 0 ]; then
        update_ethers=0
    fi
fi

# if still don't have it, error
if [ ! "${IP_ADDR}" ]; then
    echo "Ethernet number for $CLIENT_NAME not found in either NIS,"
    echo "/etc/ethers or with the -e flag.  Please provide an ethernet"
    echo "address and rerun ${myname}."
	exit 1
fi

if [ ${NIS} != "yes" -a ${update_ethers}"x" -eq "1x" ]; then
    echo "adding Ethernet number for ${CLIENT_NAME} to /etc/ethers"
    echo "${ETHER_ADDR} ${CLIENT_NAME}" >> /etc/ethers
fi

#
# done with ETHERNET ADDRESS
#

# CLEAN file is used so rm_install_client can undo (most of) the setup
CLEAN="/tftpboot/rm.${IP_ADDR}"

# if config file already exists, run the cleanup - before checking tftpboot
if [ -f ${CLEAN} ] ; then
    # do the cleanup (of old failed stuff)
    if [ ! -x ${CDROM}/rm_install_client ] ; then
        echo "WARNING: could not execute: ${CDROM}/rm_install_client"
        echo "  cannot clean up preexisting install client \"${CLIENT_NAME}\""
        echo "  continuing anyway"
    else
        echo "cleaning up preexisting install client \"${CLIENT_NAME}\""
        ${CDROM}/rm_install_client ${CLIENT_NAME}
    fi
fi

#
# see if the server has the space we need in /tftpboot
# clean file and inetboot
#
# use an architecture specific version of inetboot, if one exists
aInetboot=${CDROM}/export/exec/${AARCH}.${VERSION}/lib/fs/nfs/inetboot.${KARCH}
if [ ! -f ${aInetboot} ]; then
    aInetboot=${CDROM}/export/exec/${AARCH}.${VERSION}/lib/fs/nfs/inetboot
fi

# if we already have the inetboot, only need about 6 more k
Inetboot="inetboot.${KARCH}.${VERSION}"

if [ -f /tftpboot/${Inetboot} ]; then
    diskneeded=0
else
    diskneeded=`du ${Opts_du} ${aInetboot} | ( read size name; echo $size )`
fi
# in one place, we HARDCODE the magic number of 6 (Kbytes)
diskneeded=`expr $diskneeded + 6`

if [ ! -d /tftpboot ]; then
    # see if / has the space
    diskavail=`df ${Opts_df} "/" | tail -1 | awk '{print $4}'`
    echo "making /tftpboot"
    mkdir /tftpboot
        chmod 775 /tftpboot
        ln -s . /tftpboot/tftpboot
else
    diskavail=`df ${Opts_df} "/tftpboot" | tail -1 | awk '{print $4}'`
fi
if [ ${diskneeded} -gt ${diskavail} ] ; then
    echo "Not enough space in/for /tftpboot"
    echo "  needed: ${diskneeded}K, have: ${diskavail}K"
    exit 1
fi

# get domain name only if NIS really running
if [ ${NIS} = "yes" ]; then
    DOMAIN=`domainname`
    if [ ${DOMAIN}"x" = "x" ] ; then
        echo "domainname returned NULL domain"
        exit 1
    fi
    NISSERVER=`ypwhich`
    if [ $? -ne 0 -o ${NISSERVER}"x" = "x" ] ; then
        echo "ypwhich failed to find an NIS server"
        exit 1
    fi
    NISIP=`ypmatch ${NISSERVER} hosts`
    # since ypwhich is valid, assume NISIP is ok too
fi

#
# Check to see if ETHER address and BOOTPARAMS have been determined
#


# get server IP address - it has to be in the server /etc/hosts
SERVER_IP_ADDR=` grep "\<${SUBNET_NAME}\>" /etc/hosts | \
    ( read ip nm; echo $ip ) `
if [ ${SERVER_IP_ADDR}"x" = "x" ] ; then
    echo "No server ip address for ${SUBNET_NAME} in /etc/hosts"
    exit 1
fi

#
# look for the partition name of the CDROM directory
# get name to look up in the /etc/exports or dfstab file.
#

# first check if the name is already in exports
if [ ${Iam} = "FOURX" ]; then
    if grep "^${CDROM}[ 	]" /etc/exports > /dev/null 2>&1 ; then 
        # CDROM already there
        PARTITION=$CDROM
    fi
else   # FIVEX
    if grep "${CDROM}[ 	]*$" /etc/dfs/dfstab > /dev/null ; then 
        # already there
        PARTITION=$CDROM
    fi
fi

if [ $PARTITION"X" = "X" ]; then
    # CDROM is not already in exports, figure partition
    df ${Opts_df} | grep "^/dev" | awk '{ print $6 }' | sort -r > $TMP
    PARTITION=$CDROM
    # the assumption by sorting it in reverse order is the first one it hits
    # should be the filesystem it belongs too.
    for i in `cat $TMP`
    do
        if [ "$i" != "$CDROM" ]; then
             dir=`echo $i | awk '{
                                 if ( length($1) < length(CDROM) ) {
                                      print substr(CDROM,1,length($1))
                                 }
                            }' CDROM=$CDROM`
         else
             dir=$CDROM
         fi
         if [ "$i" = "$dir" ]; then
             PARTITION=$dir
             break
         fi
    done
fi
if [ $CDROM != $PARTITION ]; then
    echo "$CDROM directory is located in partition $PARTITION"
fi

##########################################################################
# now we have gathered all the needed information, configure the server
# part. 1 - things that are shared by all clients
#
# check /etc/exports or /etc/dfs/dfstab for existing export of the CDROM
#
# grep for CDROM path, if not there, put it there and export it
if [ ${Iam} = "FOURX" ]; then
    if [ ! -f /etc/exports.orig -a -f /etc/exports ]; then
        echo "saving original exports in /etc/exports.orig"
        cp /etc/exports /etc/exports.orig
    fi


    if grep "^${PARTITION}[ 	]" /etc/exports > /dev/null 2>&1 ; then 
        # PARTITION already there
        echo "Adding root=${CLIENT_NAME} to \"${PARTITION}\" entry in /etc/exports"
        awk '{
            if ($1 != "'${PARTITION}'") {
                print $0
                next
            }
            start=index($2, "root=")
            if (start == 0) {
                printf ("%s,root=%s\n", $0, "'${CLIENT_NAME}'")
                next
            }
            head=substr($2, 1, start-1)
            tmp=substr($2, start+5) 
            end=index(tmp, ",")
            if (end != 0) {
                tail=substr(tmp, end)
                tmp=substr(tmp, 1, end-1) 
            }
            cnt=split(tmp, hosts, ":")
            for (i=1; i<=cnt; i++)
                if (hosts[i] == "'${CLIENT_NAME}'") {
                    print $0
                    next
                }
            printf ("%s	%sroot=", $1, head)
            for (i=1; i<=cnt; i++)
                printf("%s:", hosts[i])
            printf ("%s%s\n", "'${CLIENT_NAME}'", tail )
        }' </etc/exports >/tmp/$$
        mv /tmp/$$ /etc/exports

    # just tack on a line at the end.
    else
        echo "Adding \"${PARTITION}	-ro,root=${CLIENT_NAME}\" to /etc/exports."
        echo "${PARTITION}	-ro,root=${CLIENT_NAME}" >> /etc/exports
    fi

    # unexport, then re-export 
    #exportfs -u ${PARTITION} >/dev/null 2>&1
    exportfs -a

else   # FIVEX

    if [ ! -f /etc/dfs/dfstab.orig -a -f /etc/dfs/dfstab ]; then
        echo "saving original dfstab in /etc/dfs/dfstab.orig"
        cp /etc/dfs/dfstab /etc/dfs/dfstab.orig
    fi
    if grep "${PARTITION}[ 	]*$" /etc/dfs/dfstab > /dev/null ; then 
        # already there
        echo "Adding root=${CLIENT_NAME} to ${PARTITION} entry in /etc/dfs/dfstab"
        awk '{
            if ($NF != "'${PARTITION}'") {
                print $0
                next
            }

            added=0   # keep track if client added before mnt pnt printed
            for (f=1; f <= NF; f++) {
                flag=substr($f, 1, 1)
                if (flag != "-") {
                    if (f == NF && added == 0)
                        printf("-o ro,root=%s ", "'${CLIENT_NAME}'")
                    printf("%s ", $f)
                }
                else {
                    flag=substr($f, 2, 1)
                    if (flag != "o") {  # only care about -o flag
                        printf("%s %s ", $f, $(f+1))
                        f++
                    }
                    else {
                        if (length($f) == 2) {    # check for contiguous args
                            printf("-o ")
                            f++
                        }
                        added=1  # this block adds client to export list
                        start=index($f, "root=")
                        if (start == 0) {
                            printf ("%s,root=%s ", $f, "'${CLIENT_NAME}'")
                            continue
                        }
                        head=substr($f, 1, start-1)
                        tmp=substr($f, start+5) 
           	            end=index(tmp, ",")
                        if (end != 0) {
                            tail=substr(tmp, end)
                            tmp=substr(tmp, 1, end-1) 
                        }
                        cnt=split(tmp, hosts, ":")
                        for (i=1; i<=cnt; i++)
                            if (hosts[i] == "'${CLIENT_NAME}'") {
                                printf("%s ", $f)
                                break
                            }
                        if (i <= cnt) continue
                        printf ("%sroot=", head)
                        for (i=1; i<=cnt; i++)
                            printf("%s:", hosts[i])
                        printf ("%s%s ", "'${CLIENT_NAME}'", tail )
                    }
                }
            }
            printf("\n")
        }' </etc/dfs/dfstab >/tmp/$$
        mv /tmp/$$ /etc/dfs/dfstab
    else
        echo "Adding \"share -F nfs -o ro,root=${CLIENT_NAME} ${PARTITION}\" to /etc/dfs/dfstab."
        echo "share -F nfs -o ro,root=${CLIENT_NAME} ${PARTITION}" >> /etc/dfs/dfstab
    fi

    # re-share 
    shareall

fi

#
# Check for /tftpboot, create if necessary
#
if [ ! -d /tftpboot ]; then
    echo "Setting up /tftpboot"
    mkdir /tftpboot
    chmod 775 /tftpboot
    ln -s . /tftpboot/tftpboot
fi

#
# check if tftpd, rarpd, rpc.bootparamd enabled, running. if not, start it
# (tftpd started from inetd.conf)
if grep '^#tftp[ 	]' /etc/inetd.conf > /dev/null ; then
    # found it, so it must be disabled, use our friend ed to fix it
    echo "enabling tftp in /etc/inetd.conf"
    ( echo "/^#tftp/" ; echo "s/#//" ; echo "w"; echo "w"; echo "q" ) | \
        ed -s /etc/inetd.conf >/dev/null

    # but wait, we have to send a HUP to tell it to re-read inetd.conf
    pid=`ps ${Opts_ps_pid} | grep '[ /]inetd' | ( read pid junk ; echo $pid )`
    kill -HUP $pid
fi
# check for correctness of entry in inetd.conf
Tftpd=`grep '^tftp[ 	]' /etc/inetd.conf | \
    ( read svc sock prot wait who path junk ; echo $path ) `
if [ ${Tftpd}"x" = "x" ] ; then
    echo "tftp entry not found in /etc/inetd.conf"
    exit 1
fi
if [ ! -x ${Tftpd} ] ; then
    echo "tftp program (${Tftpd}) not found or not executable"
    exit 1
fi

# rarpd - normally started from rc.local or equivalent
if ( ps ${Opts_ps} | grep "[ /]${Cmd_rarpd}[ 	]" > /dev/null ) ; then
    : # found it, no need to start
else
    Cmd_rarpd=`which ${Cmd_rarpd}`
    if [ ! -x ${Cmd_rarpd} ] ; then
        echo "rarpd program (${Cmd_rarpd}) not found or executable"
        exit 1
    fi
    echo "starting rarpd"
    ${Cmd_rarpd} -a
fi

# if this system is 5.x, may need to fix nsswitch.conf for bootparams
if [ ${Iam} = "FIVEX" ]; then
    egrep -s '^bootparams:[ 	]nis \[NOTFOUND=return\] files$' \
             /etc/nsswitch.conf
    if [ $? -eq 0 ]; then
        ( echo "/bootparams:" ; echo "c" ; echo "bootparams: files nis"; echo "." ; echo "w" ; echo "w" ; echo "q" ) | ed -s /etc/nsswitch.conf > /dev/null
        echo "changed bootparams entry in /etc/nsswitch.conf"
    fi
fi

# rcp.bootparamd - normally started from rc.local or equivalent
if ( ps ${Opts_ps} | grep '[ /]rpc.bootparamd$' > /dev/null ) ; then
    : # found it, no need to start
else
    Bpd=`which rpc.bootparamd`
    if [ ! -x ${Bpd} ] ; then
        echo "bootparamd program (${Bpd}) not found or executable"
        exit 1
    fi
    echo "starting bootparamd"
    rpc.bootparamd
fi

# nfsd & mountd - only started when exports or dfs/dfstab are there
if [ ${Iam} = "FOURX" ] ; then
    if ( ps -x | grep -s '[0-9][ 	]*(nfsd)' > /dev/null ) ; then
        : # found it
    else
        # start it - really ought to pay attention to number in rc.local
        nfsd 8 &
        echo "starting nfsd's"
    fi
    # kind of redundant to check separately for mountd
    if ( ps -x | grep '[0-9][ 	]*rpc.mountd' > /dev/null ) then
        : # found it
    else
        # start it - using the sequence cribbed from rc.local
        echo "starting mountd"
        if [ -f /etc/security/passwd.adjunct ] ; then
            # Warning! Turning on port checking may deny access to
            # older versions (pre-3.0) of NFS clients.
            rpc.mountd
            echo "nfs_portmon/W1" | adb -w /vmunix /dev/kmem >/dev/null 2>&1
        else
            rpc.mountd -n
        fi
    fi
else # Iam FIVEX
    if ( ps -e | grep '[ /]nfsd$' > /dev/null ) ; then
        : # found it already
    else
        # start it
        /usr/lib/nfs/nfsd -a 8 &
        echo "starting nfsd's"
    fi
    if ( ps -e | grep '[ /]mountd$' > /dev/null ) ; then
        : # found it already
    else
        # start it
        /usr/lib/nfs/mountd &
        echo "starting nfs mountd"
    fi
fi

##########################################################################
# now we have gathered all the needed information, configure the server
# part. 2 - things that are specific to this client


#
# creation of bootparams file entry
#
# /etc/bootparams should override YP bootparams entry if it is before
#   the "+" that says go to NIS.
# a previous /etc/bootparams entry should supersede a later entry
#
# However, if a different server responds to the rarp request, the client
# will go to that server for bootparam info & get wrong info out of NIS,
# thus, ask sysadm to update NIS bootparam map if needed.
#

if [ "${CONFIG_SERVER}" ]; then
	add_config="	install_config=${CONFIG_SERVER}:${CONFIG_PATH}"
fi

BOOTPARAMS="${CLIENT_NAME} \
root=${SUBNET_NAME}:${CDROM}/export/exec/kvm/${AARCH}.${KARCH}.${VERSION} \
	install=${CD_SERVER}:${CD_PATH} ${add_config}"

# check if using NIS & entry for this client already in map
if [ ${NIS} = "yes" ]; then
    ypwhich -m | egrep -s "^bootparams "
	if [ $? -eq 0 ]; then  # found the map in NIS
        ypcat -k bootparams | egrep -s "^${CLIENT_NAME} "
        if [ $? -eq 0 ] ; then
            echo "\"${CLIENT_NAME}\" has an entry in the NIS bootparams map."
            echo "Please update it with the following entry:"
            echo ${BOOTPARAMS}
            echo
        fi
    fi
fi

# does an old entry already exist?
echo "updating /etc/bootparams"
grep "^${CLIENT_NAME}[ 	]" /etc/bootparams > /dev/null 2>&1
if [ $? -eq 0 ]; then
    # old entry exists, hide it
    ( echo "/^${CLIENT_NAME}[ 	]" ; echo "i" ; \
      echo "${BOOTPARAMS}" ; echo '.'; echo "w"; echo "wq" ) | \
    ed /etc/bootparams > /dev/null
elif [ -s /etc/bootparams ] ; then
    bootp_last=`tail -1 /etc/bootparams`
    if [ "+" = "$bootp_last" ]; then 
        ed_cmd=i 
    else 
        ed_cmd=a 
    fi 
    # no old entry, just tack ours on to end, but before "+"
    ( echo "/^+" ; echo $ed_cmd ; \
      echo "${BOOTPARAMS}" ; echo '.'; echo "w"; echo "q" ) | \
    ed /etc/bootparams > /dev/null
else
    # no /etc/bootparams, this is easy
    echo "${BOOTPARAMS}" >> /etc/bootparams
fi

#
# start creating clean up file
#
echo "#!/sbin/sh" > ${CLEAN}			# (re)create it
echo "# cleanup file for ${CLIENT_NAME} - sourced by rm_install_client" >> ${CLEAN}
# NYD turn off traps ??? probably so

#
# tftpboot symlinks for IP address
#
HEXIP=`echo $IP_ADDR |\
awk -F. '{
        IP_HEX = sprintf("%0.2x%0.2x%0.2x%0.2x", $1,$2,$3,$4)
        print IP_HEX 
        }' | tr '[a-z]' '[A-Z]'`

HEXIPARCH=${HEXIP}.`echo ${KARCH} | tr '[a-z]' '[A-Z]'`

echo "rm /tftpboot/${HEXIP}" >> ${CLEAN}
echo "rm /tftpboot/${HEXIPARCH}" >> ${CLEAN}

if [ -h /tftpboot/${HEXIP} ]; then
    # save it, and stash the cleanup command
    mv /tftpboot/${HEXIP} /tftpboot/${HEXIP}-
    echo "mv /tftpboot/${HEXIP}- /tftpboot/${HEXIP}" >> ${CLEAN}
fi
if [ -h /tftpboot/${HEXIPARCH} ]; then
    # save it, and stash the cleanup command
    mv /tftpboot/${HEXIPARCH} /tftpboot/${HEXIPARCH}-
    echo "mv /tftpboot/${HEXIPARCH}- /tftpboot/${HEXIPARCH}" >> ${CLEAN}
fi

if [ ! -f /tftpboot/${Inetboot} ]; then
    # install inet boot program
    echo "copying inetboot to /tftpboot"
    cp ${aInetboot} /tftpboot/${Inetboot}
    chmod 755 /tftpboot/${Inetboot}
fi
OLDWD=`pwd`
cd /tftpboot
ln -s ${Inetboot} ${HEXIP}
ln -s ${Inetboot} ${HEXIPARCH}
cd ${OLDWD}

#
# put final clean up commands into clean files
#
echo 'cnt=`ls -l /tftpboot | egrep '${Inetboot}' | wc -l `' >> ${CLEAN}
echo 'if [ ${cnt} -eq 1 ]; then' >> ${CLEAN}
echo "    echo \"removing /tftpboot/${Inetboot}\"" >> ${CLEAN}
echo "    rm /tftpboot/${Inetboot}" >> ${CLEAN}
echo "fi" >> ${CLEAN}
rm $TMP 2> /dev/null

exit 0
