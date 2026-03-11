#!/bin/sh
#
#       @(#)sulogin.sh 1.2 92/07/13 SMI
#
# Copyright (c) 1992 by Sun Microsystems, Inc. 
#
# run as the Solaris install root single user sh
#

SHELL=/sbin/sh
export SHELL

# make home dir to a writeable place
HOME=/tmp/root
export HOME
cd ${HOME}
/sbin/sh
