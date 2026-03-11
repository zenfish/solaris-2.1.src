#!/bin/sh
#
#       @(#)suninstall.sh 1.24 92/09/15 SMI
#
# Copyright (c) 1992 by Sun Microsystems, Inc.
#
# run as the 5.0-install root sh
# it sets up the env & puts the user into ttinstall
#

SI_CONFIG_DIR=/tmp/install_config
export SI_CONFIG_DIR
SI_CONFIG_PROG=rules.ok
export SI_CONFIG_PROG
# used for checking compatible rules file
MY_VERSION=1

if [ -f ${SI_CONFIG_DIR}/${SI_CONFIG_PROG} ]; then
	ver_line=`egrep "# version=" ${SI_CONFIG_DIR}/${SI_CONFIG_PROG}`
	if [ $? -ne 0 ]; then
		gettext "Warning: Invalid auto-install rules file"; echo
	else
		VERSION=`expr "${ver_line}" : '.*version=\(.*\) .*'`
		if [ $VERSION -gt $MY_VERSION ]; then
gettext "Warning: auto-install rules version is greater then expected"; echo
		else
			gettext "Checking auto-install profile..."; echo
			. /sbin/chkprobe
		fi
	fi
fi

# if SI_CLASS is set, auto-install params are initialized.
# check if ok to run auto-install
# if preinst or passed in install flg, then ok
if [ "${SI_CLASS}" ]; then
	if [ -f /tmp/.preinstall -o -f /tmp/.install_boot ]; then
		do_auto_install=y
	fi
fi

if [ "${SI_BEGIN}" -a X"${SI_BEGIN}" != "X-" -a "$do_auto_install" = "y" ]; then
	if [ ! -f "${SI_CONFIG_DIR}/${SI_BEGIN}" ]; then
		echo `gettext "no begin file: "` ${SI_BEGIN} | \
			tee -a /tmp/begin.log
	else
		. ${SI_CONFIG_DIR}/${SI_BEGIN} 2>&1 | tee -a /tmp/begin.log
	fi
fi

if [ "$do_auto_install" = "y" ]; then
	if [ "${SI_PROFILE}" ]; then
		if [ -f "${SI_PROFILE}" ]; then
			pfinstall ${SI_PROFILE} ${SI_ROOTDISK}
		else
			# missing SI_PROFILE file
			echo `gettext "Error: missing class file: "` $SI_PROFILE
			sleep 5
    			exec ttinstall
		fi

	fi
	# SI_CLASS must have been "-", so SI_PROFILE was not set.
else
    exec ttinstall
fi

if [ "${SI_FINISH}" -a X"${SI_FINISH}" != "X-" ]; then
	if [ ! -f "${SI_CONFIG_DIR}/${SI_FINISH}" ]; then
		echo `gettext "no finish file: "` ${SI_FINISH} | \
			tee -a /tmp/finish.log
	else
		. ${SI_CONFIG_DIR}/${SI_FINISH} 2>&1 | tee -a /tmp/finish.log
	fi
	mv /tmp/finish.log /a/var/sadm/finish.log
fi

if [ "${SI_BEGIN}" -a X"${SI_BEGIN}" != "X-" ]; then
	mv /tmp/begin.log /a/var/sadm/begin.log
fi
reboot
