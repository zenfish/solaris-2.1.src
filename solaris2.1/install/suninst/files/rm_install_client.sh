#!/bin/sh
#
#       @(#)rm_install_client.sh 1.14 92/07/13 SMI
#
# Copyright (c) 1992 by Sun Microsystems, Inc. 
#
# Description:
# 	cleanup a server that previosly had add_install_client run on it
#
# XXX - swap space going away? if swap -d works ok we can swap off a fake file
#	on the CDROM
#

#
# Constants
#
USAGE="Usage: ${myname} clientname"
VERSION="5.0"

#
# Variables 
#
SERVER=`uname -n`
CLIENT_NAME=""
KARCH=""

# make sure path is ok
PATH=/usr/bin:/usr/etc:/usr/sbin:${PATH}
TMP=/tmp/tmp.$$

# Files Modified by the script

# Functions:

# dirname might not be installed on this (4.X) machine
dirname () {
	expr ${1-.}'/' : '\(/\)[^/]*//*$' \
	  \| ${1-.}'/' : '\(.*[^/]\)//*[^/][^/]*//*$' \
	  \| .
}

# Program
#
myname=$0

trap 'echo "${myname}: Aborted"; exit 1' 1 2 3 15

# Script can only be ran as root

[ `/usr/ucb/whoami` = root ]  || {
	echo "Must be root to execute ${myname}"
	exit 1
}

if [ -f /etc/vfstab ]; then
        Iam="FIVEX";
        Opts_df="-k"
        Opts_ps="-e"
        Opt_ps_pid="-e"
elif [ -f /etc/fstab ]; then
        Iam="FOURX";
        Opts_df=""
        Opts_ps="-ax"
        Opt_ps_pid="-x"
else
        echo "${myname}: no /etc/fstab or /etc/vfstab, bailing out"
        exit 1      
fi                  

# Parse the command line options. All options must be seperated by a space
#
if [ $# -ne 1 ] ; then
	echo $USAGE; exit 1;
fi
CLIENT_NAME="$1";

# XXX verify CLIENT_NAME ascii ?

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
elif ( ps ${Opts_ps} | grep "[ /]ypbind" > /dev/null ); then
	SERVER_DB="NIS_client"
	NIS="yes"
elif ( ps ${Opts_ps} | grep "[ /]ypserv" > /dev/null ); then
	SERVER_DB="NIS_server"
	NIS="yes"
else
	echo "Unable to determine name service database"
fi


# XXX - only if NIS really running ?
DOMAIN=`domainname`
# check?

#
# Check to see if IP and ETHER address and BOOTPARAMS have been determined
#

#
# find the IP_ADDR of this client, if not known, complain
# this is needed to find the /tftpboot/config.<ipaddr> file
#
# if NIS, try it first
if [ ${NIS} = "yes" ] ; then
	IP_ADDR=` ypmatch ${CLIENT_NAME} hosts.byname 2> /dev/null | \
		( read addr name; echo $addr ) `
	if [ "${IP_ADDR}" ] ; then
		break;
	fi
fi
if [ ! "${IP_ADDR}" ]; then
	IP_ADDR=`grep "\<${CLIENT_NAME}\>" /etc/hosts | \
		(read addr names; echo $addr ) `
fi
if [ ! "${IP_ADDR}" ]; then
	# XXX list "possible causes/solutions" instead
	echo "${myname}: ERROR: cannot find IP address for $CLIENT_NAME"
	echo "Perhaps the client name is misspelled, or"
	echo "this system may have be (re)configured after add_install_client was run"
	echo "Please enter $CLIENT_NAME IP address into the NIS database or /etc/hosts,"
	echo "then run ${myname} again."
	exit 1
fi

# config filename IP address is not the HEXIP, (for client's sake)
CLEAN="/tftpboot/rm.${IP_ADDR}"

# if it does not already exists, we can not do cleanup
if [ ! -f ${CLEAN} ] ; then
	echo "${myname}: the file \"${CLEAN}\" does not exist."
	echo " cannot do cleanup for ${CLIENT_NAME}"
	exit 1
fi

egrep -s "^${CLIENT_NAME}[ 	]" /etc/bootparams
if [ $? -eq 0 ]; then
	echo "removing ${CLIENT_NAME} from bootparams"
	( echo "/^${CLIENT_NAME}[ 	]" ; echo d ; echo w; echo q ) | \
	  ed /etc/bootparams > /dev/null
fi

if [ -f /etc/bootparams -a ! -s /etc/bootparams ]; then
    echo "removing /etc/bootparams, since it is empty"
    rm /etc/bootparams
fi

#
# clean out exportfs or dfstab
#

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

OLD_PATH=${PATH}
PATH=/usr/ucb:${PATH}
echo -n "removing root=${CLIENT_NAME} from \"${PARTITION}\" entry in /etc"
PATH=${OLD_PATH}
if [ ${Iam} = "FOURX" ]; then
    echo "/exports"
    awk '{
        if ($1 != "'${PARTITION}'") {
            print $0
            next
        }
        start=index($2, "root=")
        if (start == 0) {
            print $0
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
                if (cnt == 1)   # the only host - assume we can unexport the cd
                    next

                printf ("%s %sroot=", $1, head)
                for (j=1; j<=cnt; j++)
                    if (i != j) {
                        printf("%s", hosts[j])
                        if (j+1 != i && j+1 <= cnt)
                            printf(":")
                        else
                            if (j+2 <= cnt)
                                 printf(":")
                    }
                printf ("%s\n", tail )
                next
            }
        print $0                     # host isnt even there
    }' </etc/exports >/tmp/exports.$$
    mv /tmp/exports.$$ /etc/exports

    # unexport, then maybe re-export 
    exportfs -u ${PARTITION}
    if [ -f /etc/exports -a ! -s /etc/exports ]; then
        echo "removing /etc/exports, since it is empty"
        rm /etc/exports
    else
        exportfs -a
    fi

else # FIVEX

    echo "/dfs/dfstab"
    awk '{
        if ($NF != "'${PARTITION}'") {
            print $0
            next
        }

        del=0  # set to 1 if we should delete the whole entry
        out=""
        for (f=1; f <= NF; f++) {
            if (substr($f, 1, 1) != "-")
                out=out $f " "
            else {
                if (substr($f, 2, 1) != "o") {  # only care about -o flag
                    out=out $f " " $(f+1) " "
                    f++
                }
                else {
                    # got -o, look at each arg
                    if (length($f) == 2) {    # check for contiguous args
                        f++
                        s=$f
                    }
                    else
                        s=substr($f,3)
                    cnt=split(s, args, ",")
                    out=out "-o"
                    for (i=1; i<=cnt; i++) {
                        # look for root= entries
                        if (substr(args[i],1,5) != "root=") {
                            out=out args[i]
                        }
                        else {
                            h=substr(args[i],6)
                            hcnt=split(h, hosts, ":")
                            rp=0    # keep track if root= printed
                            for (j=1; j<=hcnt; j++)
                                if (hosts[j] != "'${CLIENT_NAME}'") {
                                    if (rp == 0) {
                                        if (i > 1) out=out ","
                                        out=out "root="
                                        rp=1
                                    }
                                    out=out hosts[j]
                                    if (hosts[j+1] != "'${CLIENT_NAME}'" &&                                             j+1 <= hcnt)
                                        out=out ":"
                                    else if (j+2 <= hcnt)
                                        out=out ":"
                                }
                                else if (hcnt == 1) del=1     # delete it
                           if (i < cnt) out=out ","
                        }
                    }
                    out=out " "
                }
            }
        }
        if (del == 0) print out
    }' </etc/dfs/dfstab >/tmp/dfstab.$$
    mv /tmp/dfstab.$$ /etc/dfs/dfstab

    # re-share
    shareall

fi

. ${CLEAN}

rm -f ${CLEAN}

cnt=`ls /tftpboot | wc -l`
if [ ${cnt} -eq 1 -a -h /tftpboot/tftpboot ]; then
    echo "removing /tftpboot"
    rm /tftpboot/tftpboot
    rmdir /tftpboot

    # clean up inetd.conf
    if grep '^tftp[ 	]' /etc/inetd.conf > /dev/null ; then
        # found it, so it must be enabled, use ed to fix it
        echo "disabling tftp in /etc/inetd.conf"
        ( echo "/^tftp/" ; echo "s/^/#/" ; echo "w"; echo "w"; echo "q" ) | \
            ed -s /etc/inetd.conf >/dev/null
        # send a HUP to tell it to re-read inetd.conf
        pid=`ps ${Opt_ps_pid} |grep '[ /]inetd' | ( read pid junk ; echo $pid )`
        kill -HUP $pid
    fi
fi

exit 0
