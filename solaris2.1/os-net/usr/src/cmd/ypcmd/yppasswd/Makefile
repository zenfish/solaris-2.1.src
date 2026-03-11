#
#ident	"@(#)Makefile	1.4	92/02/12 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#
# cmd/ypcmd/yppasswd/Makefile

BINPROG = yppasswd
PROG= $(BINPROG)
RPCGEN= /bin/rpcgen

include ../../Makefile.cmd

#installed directories
RPCSVC= $(ROOT)/usr/include/rpcsvc
ROOTDIRS= $(RPCSVC)

# include library definitions
LDLIBS += -lrpcsvc -lnsl

HDRFILE= yppasswd.h
IHDRFILE= $(HDRFILE:%=$(RPCSVC)/%)

OBJS= $(YPPASSWDOBJ)
YPPASSWDOBJ= yppasswd.o $(COMMONOBJ)
COMMONOBJ= yppasswdxdr.o
SRCS= $(OBJS:%.o=%.c)

IBINPROG=	$(BINPROG:%=$(ROOTBIN)/%)

#conditional assignments
$(IBINPROG) := OWNER=root
$(IBINPROG) := GROUP=other
$(IBINPROG) := FILEMODE=4755

$(IHDRFILE) := OWNER=bin
$(IHDRFILE) := GROUP=bin
$(IHDRFILE) := FILEMODE=644

#install rules

$(RPCSVC)/%: %
	$(INS.file)

.KEEP_STATE:

all: $(PROG) $(TXTS)

yppasswd: $(YPPASSWDOBJ) 
	$(LINK.c) $(LDLIBS) $(YPPASSWDOBJ) -o $@
	$(POST_PROCESS)

#yppasswdxdr.c: yppasswd.h yppasswd.x
#	$(RPCGEN) -c yppasswd.x -o yppasswdxdr.c
	
install: all $(ROOTDIRS) $(IBINPROG) $(IHDRFILE)

$(ROOTDIRS):
	$(INS.dir)

clean:
	$(RM) $(OBJS)

# include library targets
include ../../Makefile.targ
