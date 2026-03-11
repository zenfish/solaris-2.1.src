#
# ident	"@(#)Makefile	1.3	90/09/14 SMI"	/* SVr4.0 1.13	*/
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/lp/lib/lp/Makefile
#

LIBRARY	=	liblp.a

OBJECTS =	Syscalls.o	\
		addlist.o	\
		addstring.o	\
		appendlist.o	\
		alerts.o	\
		charset.o	\
		cs_strcmp.o	\
		cs_strncmp.o	\
		dellist.o	\
		dashos.o	\
		debug.o		\
		dirs.o		\
		duplist.o	\
		files.o		\
		freelist.o	\
		getlist.o	\
		getname.o	\
		getpaths.o	\
		getspooldir.o	\
		isterminfo.o	\
		joinlist.o	\
		lenlist.o	\
		lp_errno.o	\
		makepath.o	\
		makestr.o	\
		mergelist.o	\
		next.o		\
		printlist.o	\
		sdn.o		\
		sprintlist.o	\
		searchlist.o	\
		set_charset.o	\
		set_pitch.o	\
		set_size.o	\
		sop.o		\
		strip.o		\
		syntax.o	\
		tidbit.o	\
		tinames.o	\
		wherelist.o	\
		which.o

TXTFILES=	lp.mk

include		../../../../lib/Makefile.lib

CPPFLAGS =	-I../../include $(CPPFLAGS.master)

.KEEP_STATE:

all install :	$(TXTFILES) $(LIBS)

strip lint :

include		../../../../lib/Makefile.targ
