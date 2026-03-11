#!/bin/sh
#
#       @(#)startup.sh 1.1 92/09/15 SMI
#
# Copyright (c) 1992 by Sun Microsystems, Inc.
#
# run as the 5.0-install root sh
# it sets up the env & runs suninstall
#

# first thing, source /etc/TIMEZONE, so TZ (and maybe others) set
. /etc/TIMEZONE

# since login sets SHELL to /sbin/suninstall
SHELL=/sbin/sh
export SHELL

# set up for L10N
#if [ -s /etc/default/locale ]; then
#    LANG=`cut -f2 -d= /etc/default/locale`
#    export LANG
#fi
TEXTDOMAIN=install
export TEXTDOMAIN

PATH=/sbin:/usr/sbin/install.d:${PATH}
export PATH

# make home dir to a writeable place
HOME=/tmp/root
export HOME
cd ${HOME}

trap "" 1 2 15	# ignore traps

if [ ! "$TERM" ]; then
	TERM=`tail -1 /etc/.sysIDtool.state`
	export TERM
fi

if [ -f /tmp/.sh ]; then
        exec /bin/sh
else
        touch /tmp/.sh
fi
. /sbin/suninstall
