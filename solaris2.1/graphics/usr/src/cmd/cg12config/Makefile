#
# @(#)Makefile 2.10 90/10/03 SMI
#

# makefile for gsconfig and GP microcode

RELEASE_DATE=Sep 1992
RELEASE:sh=uname -rv

ALL = gsconfig

GSCONFIG_SRC = gsconfig.c gputil.c gp2util.c util.c cg12util.c usleep.c
GSCONFIG_OBJ = $(GSCONFIG_SRC:.c=.o)

DESTDIR =
BINDIR = /usr/etc
LIBDIR = /usr/lib

UTS  = ../../uts
RM = rm -f
OWNER = bin

# compilation flags

INC = -I$(UTS)/sun

# $$SRC/utssun
OPTIM = -O
READONLY = 
#CPPFLAGS= $(INC) -DSYSV -DCG12DEBUG -DGPCONFIG_DEBUG
CPPFLAGS= $(INC) -DSYSV
CFLAGS = $(OPTIM) $(READONLY)
LDFLAGS = -s

.KEEP_STATE:

all: $(ALL)

cg12util.c:	coff.h

gsconfig: $(GSCONFIG_OBJ)
	$(LINK.c) -o $@ $(GSCONFIG_OBJ)
	mcs -d -a "@(#)SunOS $(RELEASE) $(RELEASE_DATE)" $@

install: $(ALL)
	-set +e ; \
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

clean:
	$(RM) a.out core errs* $(ALL) *.o

oldclean:
	$(RM) a.out core errs* $(ALL) *.o
	for i in $(SUBDIR) ; do (cd $$i; $(MAKE) -$(MAKEFLAGS) $@); done

spotless: clean
	$(RM) junk* tmp* temp* *.BAK *.CKP .[a-z]*
	for i in $(SUBDIR) ; do (cd $$i; $(MAKE) -$(MAKEFLAGS) $@); done
