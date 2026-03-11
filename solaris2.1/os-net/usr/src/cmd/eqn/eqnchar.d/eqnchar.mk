#	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T
#	  All Rights Reserved

#	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T
#	The copyright notice above does not evidence any
#	actual or intended publication of such source code.

#     Portions Copyright(c) 1988, Sun Microsystems, Inc.
#     All Rights Reserved

#ident	"@(#)eqnchar.mk	1.3	90/11/07 SMI"	/* SVr4.0 1.2	*/

ROOT=

DIR= $(ROOT)/usr/share/lib

# Files which live in the current directory and are copied to the destination.
#
FILES=	eqnchar 

all:	${FILES}

install:
	-mkdir $(DIR)/pub
	$(CH)-chmod 755 $(DIR)/pub
	$(CH)-chgrp bin $(DIR)/pub
	$(CH)-chown bin $(DIR)/pub
	$(INS) -f $(DIR)/pub -u bin -g bin -m 644 $(FILES)

clean:
