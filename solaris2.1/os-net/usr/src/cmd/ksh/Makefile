#
#ident	"@(#)Makefile	1.10	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#

PROG= ksh
LIBSH= libsh.a

include ../Makefile.cmd

OBJS=	arith.o		args.o		blok.o		builtin.o	\
	cmd.o		ctype.o		defs.o		edit.o		\
	echo.o		error.o		expand.o	fault.o		\
	history.o	io.o		jobs.o		macro.o		\
	main.o		msg.o		name.o		print.o		\
	service.o	string.o	stak.o		test.o		\
	word.o		xec.o		emacs.o		vi.o

LIBSHOBJS= \
	adjust.o	assign.o	assnum.o	cannon.o	\
	chkid.o		convert.o	findnod.o	gettree.o	\
	strmatch.o	growaray.o	gsort.o		linknod.o	\
	namscan.o	rjust.o		strdata.o	streval.o	\
	tilde.o		unassign.o	utos.o		valup.o		\
	optget.o

TXTS=	sh/apollo.c sh/editlib.c sh/vfork.c

MAINSRCS= $(OBJS:%.o=sh/%.c)
LIBSHSRCS= $(LIBSHOBJS:%.o=shlib/%.c)
SRCS= $(MAINSRCS) $(LIBSHSRCS)

CPPFLAGS = -DKSHELL -Iinclude $(CPPFLAGS.master)
LDLIBS +=	-lnsl

.KEEP_STATE:

all: $(PROG) $(PROG).mk $(TXTS)

%.o: sh/%.c
	$(COMPILE.c) $<

%.o: shlib/%.c
	$(COMPILE.c) $<

$(LIBSH): $(LIBSHOBJS)
	$(AR) cr $(LIBSH) $(LIBSHOBJS)
	
$(PROG): $(OBJS) $(LIBSH)
	$(LINK.c) $(OBJS) $(LIBSH) -o $@ $(LDLIBS)
	$(POST_PROCESS)

install: all $(ROOTPROG)
	$(RM) $(ROOTBIN)/r$(PROG)
	$(LN) -f $(ROOTBIN)/$(PROG) $(ROOTBIN)/r$(PROG)

clean:
	$(RM) $(OBJS) $(LIBSHOBJS)

lint: lint_SRCS

include ../Makefile.targ
