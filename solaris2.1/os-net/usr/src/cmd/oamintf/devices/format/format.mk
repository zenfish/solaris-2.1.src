#	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T
#	  All Rights Reserved

#	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T
#	The copyright notice above does not evidence any
#	actual or intended publication of such source code.

#ident	"@(#)format.mk	1.4	92/07/14 SMI"       /* SVr4.0 1.6 */

O_SHFILES=
O_DFILES=\
	Help \
	Menu.format Form.format Text.format Text.fmtok Text.fmterr

all: $(O_SHFILES)

clean:

clobber: clean

size strip: all
	:	

install: all xinstall

PROTO=Prototype
OBJECTS=$(O_SHFILES) $(O_DFILES)
include ../../Install
