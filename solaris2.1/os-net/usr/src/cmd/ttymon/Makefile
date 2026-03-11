#
#ident	"@(#)Makefile	1.7	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

PROG= stty ttymon ttyadm sttydefs

STTYOBJ=	stty.o sttytable.o sttyparse.o

TTYMONOBJ=	ttymon.o tmglobal.o tmhandler.o tmpmtab.o tmttydefs.o \
		tmparse.o tmsig.o tmsac.o tmchild.o tmautobaud.o tmterm.o \
		tmutmp.o tmpeek.o tmlog.o tmlock.o tmutil.o tmexpress.o \
		sttytable.o sttyparse.o ulockf.o

TTYADMOBJ=	ttyadm.o tmutil.o admutil.o 

STTYDEFSOBJ=	sttydefs.o admutil.o tmttydefs.o tmparse.o sttytable.o \
		sttyparse.o 

OBJS= $(STTYOBJ) $(TTYMONOBJ) $(TTYADMOBJ) $(STTYDEFSOBJ)
STTYSRC= $(STTYOBJ:%.o=%.c)
TTYMONSRC= $(TTYMONOBJ:%.o=%.c)
TTYADMSRC= $(TTYADMOBJ:%.o=%.c)
STTYDEFSSRC= $(STTYDEFSOBJ:%.o=%.c)
SRCS= $(STTYSRC) $(TTYMONSRC) $(TTYADMSRC) $(STTYDEFSSRC)

include ../Makefile.cmd

# If machine name and /etc/issue file need to be printed 
# before the service prompt is printed, then:  CPPFLAGS += -DSYS_NAME
# If debug is needed, then:  CPPFLAGS += -DDEBUG
ttymon ttyadm sttydefs := LDLIBS += -lnsl
stty := CPPFLAGS += -DEUC
stty := LDLIBS += -lintl
LINTFLAGS = -b -x

LIBSAFD= $(ROOTLIB)/saf
DIRS= $(LIBSAFD)
LIBSAF= ttymon
USRSBINF= sttydefs ttyadm
BINF= stty
ROOTLIBF= $(LIBSAF:%=$(LIBSAFD)/%)
ROOTUSRSBINF= $(USRSBINF:%=$(ROOTUSRSBIN)/%)
ROOTBINF= $(BINF:%=$(ROOTBIN)/%)
$(ROOTLIBF) :=			FILEMODE =	0544
$(ROOTUSRSBINF) :=		FILEMODE =	0755
$(ROOTUSRSBINF) $(ROOTLIBF) :=	OWNER =		root
$(ROOTUSRSBINF) $(ROOTLIBF) :=	GROUP =		sys

$(LIBSAFD)/% : %
	$(INS.file)

.KEEP_STATE:

all: $(PROG) ttymon.mk stty.mk

stty:	$(STTYOBJ)
	$(LINK.c) $(STTYOBJ) -o $@ $(LDLIBS)
	$(POST_PROCESS)

ttymon:	$(TTYMONOBJ)
	$(LINK.c) $(TTYMONOBJ) -o $@ $(LDLIBS)
	$(POST_PROCESS)

ttyadm:	$(TTYADMOBJ)
	$(LINK.c) $(TTYADMOBJ) -o $@ $(LDLIBS)
	$(POST_PROCESS)

sttydefs: $(STTYDEFSOBJ)
	$(LINK.c) $(STTYDEFSOBJ) -o $@ $(LDLIBS)
	$(POST_PROCESS)

install: all $(DIRS) $(ROOTLIBF) $(ROOTUSRSBINF) $(ROOTBINF)
	-$(RM) $(ROOTETC)/getty
	-$(SYMLINK) ../usr/lib/saf/ttymon $(ROOTETC)/getty

$(DIRS):
	$(INS.dir)

clean:
	$(RM) $(OBJS)

lint:
	$(LINT.c) $(STTYSRC)
	$(LINT.c) $(TTYMONSRC)
	$(LINT.c) $(TTYADMSRC)
	$(LINT.c) $(STTYDEFSSRC)

include ../Makefile.targ
