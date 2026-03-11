#
#ident	"@(#)Makefile	1.6	91/11/22 SMI"
#
# Copyright (c) 1989-91 by Sun Microsystems, Inc.
#
# cmd/nserve/Makefile

PROG=	TPnserve nserve 

TPOBJ=	TPnserve.o nsrec.o nsfunc.o nsdb.o
TPSRC=	$(TPOBJ:%.o=%.c)
NSSRC=	nserve.c
OBJS=	$(TPOBJ) nserve.o

include ../Makefile.cmd

CPPFLAGS += -DLOGGING -DLOGMALLOC
LDLIBS += -lns -lnsl -lcrypt_i
#LLIB= $(ROOT)/usr/src/lib/libns/llib-lns.ln  (this may be wrong)

TXTS= nserve.mk

ROOTSYMLINK= $(ROOT)/usr/nserve
ROOTRFSD= $(ROOTLIB)/rfs
ROOTETCRFSD=$(ROOTETC)/rfs

ROOTRFSPROG= $(PROG:%=$(ROOTRFSD)/%)
ROOTLINKEDPROG= $(PROG:%=$(ROOTETCRFSD)/%)
SYMETCRFS= ../../usr/lib/rfs

$(ROOTRFSPROG) := FILEMODE = 0550

.KEEP_STATE:

all: $(PROG) $(TXTS)

TPnserve: $(TPOBJ)
	$(LINK.c) $(TPOBJ) -o $@ $(LDLIBS)
	$(POST_PROCESS)

install: all $(ROOTRFSPROG) $(ROOTSYMLINK) $(ROOTLINKEDPROG)

$(ROOTRFSD)/% : %
	$(INS.file)

$(ROOTSYMLINK):
	$(RM) $@; $(SYMLINK) ../etc/rfs $@

$(ROOTLINKEDPROG):
	$(RM) $@; $(SYMLINK) $(SYMETCRFS)/$(@F) $@

clean:
	$(RM) $(OBJS)

lint:
	$(LINT.c) -pua $(TPSRC) $(LLIB)
	$(LINT.c) -pua $(NSSRC) $(LLIB)

include ../Makefile.targ
