#
#ident	"@(#)Makefile	1.21	91/11/12 SMI"	/* SVr4.0 %I	*/
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/sendmail/aux/Makefile
#
include		../../Makefile.cmd

PROG= 		mailstats mconnect vacation mailcompat aliasadm

OBJS= 		$(PROG:%=%.o) zns.o

SRCS= 		$(PROG:%=%.c) zns.c

OTHERSRC= 	../src/convtime.c

OTHEROBJ=	$(OTHERSRC:../src/%.c=%.o)

include		../../Makefile.cmd

LDLIBS +=	-lsocket -lnsl

NISLIB = # comment this back in when ZNS works -lnis

CPPFLAGS =	-I../include -I../src -DSYSV $(CPPFLAGS.master)


# build rule
%.o: ../src/%.c
	$(COMPILE.c) $<
	$(POST_PROCESS_O)

.KEEP_STATE:

all:		$(PROG)

vacation:	vacation.o convtime.o
	$(LINK.c) vacation.o convtime.o -o $@ $(LDLIBS)
	$(POST_PROCESS)

aliasadm:	aliasadm.o zns.o nisedit.o
	$(LINK.c) aliasadm.o zns.o nisedit.o -o $@ $(NISLIB) $(LDLIBS)
	$(POST_PROCESS)

install:	all $(ROOTPROG)

clean:
	$(RM) $(OBJS) $(OTHEROBJ)

lint:		lint_PROG



include	../../Makefile.targ
