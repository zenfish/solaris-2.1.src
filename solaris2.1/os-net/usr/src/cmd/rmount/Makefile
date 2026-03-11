#
# ident	"@(#)Makefile	1.3	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/rmount/Makefile

PROG=		rmount rmnttry rumount 

include ../Makefile.cmd

SRCS=		rmount.c rmnttry.c rumount.c fqn.c mntlock.c rd_rmnttab.c \
		wr_rmnttab.c
RMOBJECTS=	rmount.o mntlock.o rd_rmnttab.o wr_rmnttab.o fqn.o
RUOBJECTS=	rumount.o mntlock.o rd_rmnttab.o wr_rmnttab.o fqn.o
RTOBJECTS=	rmnttry.o mntlock.o rd_rmnttab.o wr_rmnttab.o fqn.o

OBJS=	$(SRCS:.c=.o)

# for lint
RMSRC=	$(RMOBJECTS:%.o=%.c)
RUSRC=	$(RUOBJECTS:%.o=%.c)
RTSRC=	$(RTOBJECTS:%.o=%.c)

ROOTRFS = $(ROOT)/etc/rfs
ROOTRFSPROG= $(PROG:%=$(ROOTRFS)/%)

# If machine name and /etc/issue file need to be printed
# before the service prompt is printed, then:  CPPFLAGS += -DSYS_NAME
# If debug is needed, then:  CPPFLAGS += -DDEBUG

LDLIBS += -lns
LINTFLAGS = -b -x
OWNER= root
GROUP= sys

$(ROOTRFS)/rmnttry := FILEMODE = 550

# install rule
$(ROOTRFS)/%: %
	$(INS.file)

.KEEP_STATE:

all: $(PROG) rmount.mk

rmount:		$(RMOBJECTS)
	$(LINK.c) $(RMOBJECTS) -o $@ $(LDLIBS)

rumount: 	$(RUOBJECTS)
	$(LINK.c) $(RUOBJECTS) -o $@ $(LDLIBS)

rmnttry:	$(RTOBJECTS)
	$(LINK.c) $(RTOBJECTS) -o $@ $(LDLIBS)

install: all $(ROOTRFSPROG)

clean:
	$(RM) $(OBJS)

lint:
	$(LINT.c) $(RMSRC)
	$(LINT.c) $(RUSRC)
	$(LINT.c) $(RTSRC)

include ../Makefile.targ
