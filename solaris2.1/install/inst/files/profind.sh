#!/bin/sh
#
#       @(#)profind.sh 1.12 92/07/13 SMI
#
# Copyright (c) 1992 by Sun Microsystems, Inc. 
#
# search the hierarchy for an install configuration directory
# if one is found, leave it set up as SI_CONFIG_DIR
#

SI_CONFIG_DIR=/tmp/install_config
PRO_PROG=rules.ok

#trap "" 1 2 15	# ignore traps

floppy ()
{
    # XXX no point in checking the device, since drvconfig always creates it,
    #     even on machines with no floppy
    # if [ -b /dev/diskette ]; then

    # check status of floppy - still prints msgs if no floppy though
    eject -q floppy >/dev/null 2>&1
    if [ $? -eq 0 ]; then
        mount -o ro /dev/diskette ${SI_CONFIG_DIR} >/dev/null 2>&1
        if [ $? -eq 0 ]; then
            if [ -f ${SI_CONFIG_DIR}/${PRO_PROG} ]; then
                echo "using floppy."
                exit 0
            else
                umount ${SI_CONFIG_DIR}
            fi
        fi
    fi
}

bootparams()
{
    set -- `/sbin/bpgetfile -retries 1 install_config`
    if [ $1"X" != "X" ]; then
        mount -o ro $2:$3 ${SI_CONFIG_DIR} >/dev/null 2>&1
        if [ $? -eq 0 ]; then
            if [ -f ${SI_CONFIG_DIR}/${PRO_PROG} ]; then
                echo "using $1:$3"
                exit 0
            else
                umount ${SI_CONFIG_DIR}
            fi
        fi
    fi
}

cdrom()
{
    if [ -f /tmp/.preinstall ]; then
        if [ -f /cdrom/.install_config/${PRO_PROG} ]; then
            echo "using defaults."
            rmdir ${SI_CONFIG_DIR}
            ln -s /cdrom/.install_config ${SI_CONFIG_DIR}
            exit 0
        fi
    fi
}

# start here
PATH=/usr/ucb:${PATH}
echo -n "Searching for auto-install directory..."
mkdir ${SI_CONFIG_DIR} 2> /dev/null
floppy
bootparams
# cdrom should always be last
cdrom
echo "none found"
exit 1
