#!/sbin/sh
#	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T
#	  All Rights Reserved

#	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T
#	The copyright notice above does not evidence any
#	actual or intended publication of such source code.

#ident	"@(#)rmount.sh	1.6	92/07/14 SMI"	/* SVr4.0 1.9.3.1	*/

if u3b2 || sun
then echo "#	mount remote resources
/etc/rfs/rmount \$*
" >rmount
fi
