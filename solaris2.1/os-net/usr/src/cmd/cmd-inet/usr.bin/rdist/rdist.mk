#	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T
#	  All Rights Reserved

#	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T
#	The copyright notice above does not evidence any
#	actual or intended publication of such source code.

#ident	"@(#)rdist.mk	1.4	92/07/14 SMI"        /* SVr4.0 1.12 */

#
# +++++++++++++++++++++++++++++++++++++++++++++++++++++++++
# 		PROPRIETARY NOTICE (Combined)
# 
# This source code is unpublished proprietary information
# constituting, or derived under license from AT&T's UNIX(r) System V.
# In addition, portions of such source code were derived from Berkeley
# 4.3 BSD under license from the Regents of the University of
# California.
# 
# 
# 
# 		Copyright Notice 
# 
# Notice of copyright on this source code product does not indicate 
# publication.
# 
# 	(c) 1986,1987,1988.1989  Sun Microsystems, Inc
# 	(c) 1983,1984,1985,1986,1987,1988,1989  AT&T.
# 	          All rights reserved.
#  
#

DASHO=		-O
MORECPP=	-DSYSV -DSTRNET
INC=		$(ROOT)/usr/include
USRBIN=		$(ROOT)/usr/bin
USRUCB=		$(ROOT)/usr/ucb
SYMLINK=	/usr/bin/ln -s
INSTALL=	install

CFLAGS=		$(DASHO) $(MORECPP) -I$(INC)
LIBS=		$(LDLIBS) -lsocket -lnsl -lgen

OBJS=		docmd.o expand.o gram.o lookup.o main.o server.o

all:		rdist

rdist:		$(OBJS)
		$(CC) -o rdist  $(CFLAGS) $(LDFLAGS) $(OBJS) $(LIBS)

install:	all
		$(INSTALL) -f $(USRBIN) -m 04555 -u root -g bin rdist
		rm -f $(USRUCB)/rdist
		$(SYMLINK) ../bin/rdist $(USRUCB)/rdist

clean:
		rm -f $(OBJS) core a.out gram.c

clobber:	clean
		rm -f rdist

FRC:

#
# Header dependencies
#

docmd.o:	docmd.c \
		defs.h \
		$(INC)/stdio.h \
		$(INC)/ctype.h \
		$(INC)/errno.h \
		$(INC)/pwd.h \
		$(INC)/grp.h \
		$(INC)/dirent.h \
		$(INC)/sys/types.h \
		$(INC)/sys/param.h \
		$(INC)/sys/stat.h \
		$(INC)/sys/time.h \
		$(INC)/netinet/in.h \
		$(INC)/setjmp.h \
		$(INC)/netdb.h \
		$(INC)/signal.h \
		$(FRC)

expand.o:	expand.c \
		defs.h \
		$(INC)/stdio.h \
		$(INC)/ctype.h \
		$(INC)/errno.h \
		$(INC)/pwd.h \
		$(INC)/grp.h \
		$(INC)/dirent.h \
		$(INC)/sys/types.h \
		$(INC)/sys/param.h \
		$(INC)/sys/stat.h \
		$(INC)/sys/time.h \
		$(INC)/netinet/in.h \
		$(FRC)

gram.o:		gram.y \
		defs.h \
		$(INC)/stdio.h \
		$(INC)/ctype.h \
		$(INC)/errno.h \
		$(INC)/pwd.h \
		$(INC)/grp.h \
		$(INC)/dirent.h \
		$(INC)/sys/types.h \
		$(INC)/sys/param.h \
		$(INC)/sys/stat.h \
		$(INC)/sys/time.h \
		$(INC)/netinet/in.h \
		$(FRC)

lookup.o:	lookup.c \
		defs.h \
		$(INC)/stdio.h \
		$(INC)/ctype.h \
		$(INC)/errno.h \
		$(INC)/pwd.h \
		$(INC)/grp.h \
		$(INC)/dirent.h \
		$(INC)/sys/types.h \
		$(INC)/sys/param.h \
		$(INC)/sys/stat.h \
		$(INC)/sys/time.h \
		$(INC)/netinet/in.h \
		$(FRC)

main.o:		main.c \
		defs.h \
		$(INC)/stdio.h \
		$(INC)/ctype.h \
		$(INC)/errno.h \
		$(INC)/pwd.h \
		$(INC)/grp.h \
		$(INC)/dirent.h \
		$(INC)/sys/types.h \
		$(INC)/sys/param.h \
		$(INC)/sys/stat.h \
		$(INC)/sys/time.h \
		$(INC)/netinet/in.h \
		$(FRC)

server.o:	server.c \
		defs.h \
		$(INC)/stdio.h \
		$(INC)/ctype.h \
		$(INC)/errno.h \
		$(INC)/pwd.h \
		$(INC)/grp.h \
		$(INC)/dirent.h \
		$(INC)/sys/types.h \
		$(INC)/sys/param.h \
		$(INC)/sys/stat.h \
		$(INC)/sys/time.h \
		$(INC)/netinet/in.h \
		$(INC)/signal.h \
		$(FRC)
