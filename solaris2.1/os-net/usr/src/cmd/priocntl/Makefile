#
#ident	"@(#)Makefile	1.8	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#
# cmd/priocntl/Makefile
#

PROG= priocntl

PRIOCNTLOBJ=	$(PROG).o subr.o

PRIOCNTLSRC= $(PRIOCNTLOBJ:%.o=%.c)
OBJS= $(PRIOCNTLOBJ) rt$(PROG).o ts$(PROG).o
SRCS= $(OBJ:%.o=%.c)

include ../Makefile.cmd

CLASSD = $(ROOTLIB)/class
RTD = $(CLASSD)/RT
TSD = $(CLASSD)/TS
DIRS = $(CLASSD) $(RTD) $(TSD)

RTPROG = RT$(PROG)
TSPROG = TS$(PROG)
ROOTRTPROG = $(RTD)/$(RTPROG)
ROOTTSPROG = $(TSD)/$(TSPROG)

LDLIBS += -lgen -lc2
$(ROOTUSRSBINPROG) := FILEMODE = 04555
$(ROOTUSRSBINPROG) := OWNER= root
$(ROOTUSRSBINPROG) := GROUP= root
CLOBBERFILES += $(RTPROG) $(TSPROG)

# installation rules
$(RTD)/% : %
	$(INS.file)

$(TSD)/% : %
	$(INS.file)

.KEEP_STATE:

all: $(PROG) $(RTPROG) $(TSPROG) $(PROG).mk

$(PROG): $(PRIOCNTLOBJ)
	$(LINK.c) $(PRIOCNTLOBJ) -o $@ $(LDLIBS)
	$(POST_PROCESS)

$(RTPROG): rt$(PRIOCNTLOBJ)
	$(LINK.c) rt$(PRIOCNTLOBJ) -o $@ $(LDLIBS)
	$(POST_PROCESS)

$(TSPROG): ts$(PRIOCNTLOBJ)
	$(LINK.c) ts$(PRIOCNTLOBJ) -o $@ $(LDLIBS)
	$(POST_PROCESS)

install: all $(DIRS) $(ROOTPROG) $(ROOTRTPROG) $(ROOTTSPROG)

$(DIRS):
	$(INS.dir)

clean:
	$(RM) $(OBJS)

lint:
	$(LINT.c) $(PRIOCNTLSRC)
	$(LINT.c) rt$(PRIOCNTLSRC)
	$(LINT.c) ts$(PRIOCNTLSRC)

include ../Makefile.targ
