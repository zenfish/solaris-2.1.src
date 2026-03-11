#
#ident	"@(#)Makefile	1.6	92/07/14 SMI"
#
# cmd/ypcmd/mknetid/Makefile

PROG = mknetid

include ../../Makefile.cmd

LDLIBS += -ldl -lnsl

OBJS = mknetid.o getname.o 
SRCS = $(OBJS:.o=.c)

TXTS = $(PROG).mk

.KEEP_STATE:

all: $(PROG) $(TXTS)

$(PROG): $(OBJS)
	$(LINK.c) $(OBJS) -o $@ $(LDLIBS)
	$(POST_PROCESS)

install: all $(ROOTUSRSBINPROG)

clean: 
	$(RM) $(OBJS)

clobber: clean 
	$(RM) $(PROG)

FRC:
