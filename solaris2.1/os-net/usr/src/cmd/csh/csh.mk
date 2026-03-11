#	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T
#	  All Rights Reserved

#	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T
#	The copyright notice above does not evidence any
#	actual or intended publication of such source code.

#ident	"@(#)csh.mk	1.4	90/07/02 SMI"	/* SVr4.0 1.6	*/


#		PROPRIETARY NOTICE (Combined)
#
#This source code is unpublished proprietary information
#constituting, or derived under license from AT&T's UNIX(r) System V.
#In addition, portions of such source code were derived from Berkeley
#4.3 BSD under license from the Regents of the University of
#California.
#
#
#
#		Copyright Notice 
#
#Notice of copyright on this source code product does not indicate 
#publication.
#
#	(c) 1986,1987,1988,1989  Sun Microsystems, Inc
#	(c) 1983,1984,1985,1986,1987,1988,1989  AT&T.
#	          All rights reserved.

#
# Copyright (c) 1980 Regents of the University of California.
# All rights reserved.  The Berkeley Software License Agreement
# specifies the terms and conditions for redistribution.
#
#
# C Shell with process control; VM/UNIX VAX Makefile
# Bill Joy UC Berkeley; Jim Kulp IIASA, Austria
#
# To profile, put -DPROF in DEFS and -pg in CFLAGS, and recompile.

.KEEP_STATE:
.FRC:

BINS = csh
BINDIR = ${ROOT}/usr/bin
LOCAL_HDRS = sh.h sh.local.h sh.dir.h param.h sh.char.h sh.proc.h sh.tconst.h
#DEFS=	-DTELL -DVFORK -DFILEC -DDBG -DTRACE
DEFS=	-DTELL -DVFORK -DFILEC -DBSD_COMP -DFIVE
#MBCHAR= -DMBCHAR	# Define this to make multibyte char version.
#CFLAGS=	$(DEFS) $(MBCHAR) -O
#CFLAGS=	$(DEFS) $(MBCHAR)  -\# -I${ROOT}/usr/include -O 
CFLAGS=	-s $(DEFS) $(MBCHAR) -O
LINK_LIBS=	-lcurses

# doprnt.* removed from OBJS for Sun.
SRCS=	printf.c sh.char.c sh.dir.c sh.dol.c sh.err.c \
	sh.exec.c sh.exp.c sh.file.c sh.func.c sh.glob.c sh.hist.c sh.init.c \
	sh.lex.c sh.misc.c sh.parse.c sh.print.c sh.proc.c sh.sem.c sh.set.c \
	sh.time.c sh.tchar.c sh.tconst.c sh.debug.c sh.c \
	bcopy.c bzero.c rindex.c getwd.c gethostname.c getrusage.c killpg.c \
        wait3.c signal.c index.c alloc.c setpriority.c stubs.c setpgrp.c \
	getpagesize.c

OBJS=	printf.o sh.char.o sh.dir.o sh.dol.o sh.err.o \
	sh.exec.o sh.exp.o sh.file.o sh.func.o sh.glob.o sh.hist.o sh.init.o \
	sh.lex.o sh.misc.o sh.parse.o sh.print.o sh.proc.o sh.sem.o sh.set.o \
	sh.time.o sh.tchar.o sh.tconst.o sh.debug.o sh.o \
	bcopy.o bzero.o rindex.o getwd.o gethostname.o getrusage.o killpg.o \
        wait3.o signal.o index.o alloc.o setpriority.o stubs.o setpgrp.o \
	getpagesize.o


.INIT:  $(HDRS) $(LOCAL_HDRS)

bins: $(BINS)

# Special massaging of C files for sharing of strings
.c.o:
	$(CC) -c $(CFLAGS) $*.c


# strings.o must be last since it can change when previous files compile
csh: $(OBJS) 
	rm -f csh
	$(CC) $(OBJS) -o csh $(LINK_LIBS)


sh.char.o sh.init.o sh.tconst.o:

sh.tconst.h: sh.tconst.c make.sh.tconst.h.ed 	#sh.tconst.h is made 
	rm -f sh.tconst.h
	ed sh.tconst.c < make.sh.tconst.h.ed 	#from sh.tconst.c
	chmod 777 sh.tconst.h
	
install: $(BINS)
	$(INS) -f $(BINDIR) -m 755 -u bin -g bin $(BINS)

install_h:

clean:
	-rm -rf $(OBJS) core a.out sh.tconst.o

clobber: clean
	-rm -rf $(BINS)
