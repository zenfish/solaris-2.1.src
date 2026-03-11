
#
#ident	"@(#)Makefile	1.4	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/dispadmin/Makefile
#

PROG= dispadmin
RT=   RT$(PROG)
TS=   TS$(PROG)
PROGS= $(PROG) $(RT) $(TS)

include ../Makefile.cmd

TXTS= $(PROG).mk

ROOTDIR=	$(ROOT)/usr/lib/class
ROOTDIRS=	$(ROOTDIR) $(ROOTDIR)/RT $(ROOTDIR)/TS
ROOTPROG=	$(PROG:%=$(ROOTUSRSBIN)/%)
ROOTRT=		$(RT:%=$(ROOTDIR)/RT/%)
ROOTTS=		$(TS:%=$(ROOTDIR)/TS/%)

LDLIBS += -lgen
OWNER = bin
GROUP = bin

# this would be simpler if we renamed rtdispadmin.c and tsdispadmin.c
OBJECTS= $(PROG).o rt$(PROG).o ts$(PROG).o subr.o

# conditional assignments, because of above names
$(PROG):=	OBJ= $(PROG).o
$(RT):=		OBJ= rt$(PROG).o
$(TS):=		OBJ= ts$(PROG).o

# install rules
$(ROOTDIR)/% \
$(ROOTDIR)/RT/% \
$(ROOTDIR)/TS/% : %
	$(INS.file)

.KEEP_STATE:
 
all: $(PROGS) $(TXTS)

$(PROGS): $$(OBJ) subr.o
	$(LINK.c) -o $@ $(OBJ) subr.o $(LDLIBS)
	$(POST_PROCESS)

install: all $(ROOTDIRS) $(ROOTPROG) $(ROOTRT) $(ROOTTS)

$(ROOTDIRS):
	$(INS.dir)

clean:
	$(RM) $(OBJECTS)
 
lint:   lint_SRCS
 
include ../Makefile.targ
