#
#ident @(#)Makefile 1.1 92/09/23 SMI
#
# Copyright (c) 1992 by Sun Microsystems, Inc.
#

# makefile for gtconfig and GT microcode

PROG = gtconfig gtutest

#LIB = lib/libgt.a

UTSBASE = ../../../uts

include ../../Makefile.cmd

#SUBDIR = probe quicktest 

OBJS = a.out.o gtio.o util.o coff.o usleep.o

UCODE = $(GT_UCODE) $(GT_DSP0) $(GT_DSP1)
GT_UCODE = gt.ucode
GT_DSP0  = gt.c30.ucode
GT_DSP1  = gt.c31.ucode

BINDIR = /usr/etc
LIBDIR = /usr/lib

LDLIBS = -lm -lelf

# Add location of system headers in case of Cross-compile environment
CPPFLAGS = -I. -I./include -I$(UTSBASE)/sun -I$(UTSBASE)/common -I$(UTSBASE)/sun4c -DSYSV
DEST = .
CFLAGS = -g  

PPWD = `/bin/pwd`
RM = rm -f
OWNER = bin

.KEEP_STATE:

all: $(PROG) $(UCODE)

${SUBDIR}: FRC
	cd $@; ${MAKE} CC=${CC} ${MFLAGS} all

gtconfig: gtconfig.o $(OBJS)
	$(LINK.c) -o $@ $@.o $(OBJS) $(LDLIBS)

gtutest: gtutest.o $(OBJS)
	$(LINK.c) -o $@ $@.o $(OBJS) $(LDLIBS)

gt_lpconfig: $(LIB) $(OBJ1)
	$(CC) $(CFLAGS) -o $@ $(OBJ1) $(LDLIBS)

install: all
	install -d -m 755 -o bin $(DESTDIR)/usr/diag
	install -d $(DESTDIR)/usr/diag/gt
	@set -x;for i in ${SUBDIR}; do \
	(cd $$i; ${MAKE} CC=${CC} ${MFLAGS} DESTDIR=${DESTDIR} CHOWN=$(CHOWN) install); done

	for i in $(BIN); do \
		$(RM) $(DESTDIR)$(BINDIR)/$$i; \
		install -c -s -m 755 -o $(OWNER) \
			$$i $(DESTDIR)$(BINDIR)/$$i ; \
	done ; \
	for i in $(UCODE); do \
		$(RM) $(DESTDIR)$(LIBDIR)/$$i; \
		install -c -m 644 -o $(OWNER) \
			$$i $(DESTDIR)$(LIBDIR)/$$i ; \
	done 

$(LIB): 
	(cd lib; ${MAKE} CC=${CC} ${MFLAGS})

clean:
	 rm -f ${BIN} ${OBJ} ${OBJ1}

FRC:
