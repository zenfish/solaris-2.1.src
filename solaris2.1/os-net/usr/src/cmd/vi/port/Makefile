#
#ident	"@(#)Makefile	1.10	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

PROG= ex
LIBPROGS= expreserve exrecover

EXOBJS=	bcopy.o ex.o ex_addr.o ex_cmds.o ex_cmds2.o \
	ex_cmdsub.o ex_data.o ex_extern.o ex_get.o \
	ex_io.o ex_put.o ex_re.o ex_set.o ex_subr.o \
	ex_temp.o ex_tty.o ex_unix.o ex_v.o ex_vadj.o \
	ex_vget.o ex_vmain.o ex_voper.o ex_vops.o \
	ex_vops2.o ex_vops3.o ex_vput.o ex_vwind.o \
	printf.o
EXRECOVEROBJS=	exrecover.o ex_extern.o
OBJS= $(EXOBJS) expreserve.o exrecover.o
SRCS= $(OBJS:%.o=%.c)
TXTS = READ_ME makeoptions asfix.c70 ex.news port.mk.370 port.mk.70	\
	port.mk.c70 port.mk.usg ovdoprnt.s ovprintf.c rofix

include ../../Makefile.cmd

CPPFLAGS +=  -DUSG -DSTDIO -DVMUNIX -DTABS=8 -DSINGLE -DTAG_STACK
LDLIBS += -lmapmalloc -lcurses -lcrypt_i -lgen -lw -lintl
CLOBBERFILES += $(LIBPROGS)

ROOTLIBPROGS= $(LIBPROGS:%=$(ROOTLIB)/%)

.KEEP_STATE:

all: $(PROG) $(LIBPROGS) $(TXTS)

$(PROG): $(EXOBJS)
	$(LINK.c) $(EXOBJS) -o $@ $(LDLIBS)
	$(POST_PROCESS)

exrecover:	$(EXRECOVEROBJS)
	$(LINK.c) $(EXRECOVEROBJS) -o $@ $(LDLIBS)
	$(POST_PROCESS)

install: all $(ROOTPROG) $(ROOTLIBPROGS)
	$(RM) $(ROOTBIN)/vi ; \
	$(RM) $(ROOTBIN)/view ; \
	$(RM) $(ROOTBIN)/edit ; \
	$(RM) $(ROOTBIN)/vedit ; \
	$(LN) -f $(ROOTBIN)/$(PROG) $(ROOTBIN)/vi
	$(LN) -f $(ROOTBIN)/$(PROG) $(ROOTBIN)/view
	$(LN) -f $(ROOTBIN)/$(PROG) $(ROOTBIN)/edit
	$(LN) -f $(ROOTBIN)/$(PROG) $(ROOTBIN)/vedit

clean:
	$(RM) $(OBJS)

lint: lint_SRCS

include ../../Makefile.targ
