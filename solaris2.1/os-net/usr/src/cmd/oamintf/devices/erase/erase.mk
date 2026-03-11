#	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T
#	  All Rights Reserved

#	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T
#	The copyright notice above does not evidence any
#	actual or intended publication of such source code.

#ident	"@(#)erase.mk	1.4	92/07/14 SMI"       /* SVr4.0 1.4 */

O_SHFILES=\
	floperase
O_DFILES=\
	Help \
	Menu.erase Form.erase \
	Text.erase2 Text.erase Text.eraserr

all: $(O_SHFILES)

clean:

clobber: clean
	rm -f $(O_SHFILES)

strip size: all
	:

install: all xinstall

PROTO=Prototype
OBJECTS=$(O_SHFILES) $(O_DFILES)
include ../../Install
