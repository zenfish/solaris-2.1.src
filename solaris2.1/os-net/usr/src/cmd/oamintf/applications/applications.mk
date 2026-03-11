#	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T
#	  All Rights Reserved

#	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T
#	The copyright notice above does not evidence any
#	actual or intended publication of such source code.

#ident	"@(#)applications.mk	1.3	92/07/14 SMI"       /* SVr4.0 1.6 */

HELPFILES=Help 
HELPDEST=applmgmt/Help 

O_DFILES=\
	appl.menu

all :

clean: 

clobber: clean

size strip: all
	:

install: all xinstall

PROTO=../Prototype
OBJECTS=$(HELPFILES) $(O_DFILES)
OBJDEST=$(HELPDEST)
include ../Install
