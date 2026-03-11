#
#ident	"@(#)Makefile	1.8	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

PROG= login
OBJS= login.o
SRCS= $(OBJS:%.o=%.c)

include ../Makefile.cmd

DFLTD= $(ROOTETC)/default
DIRS= $(DFLTD)

ETCDFLTPROG = $(PROG:%=$(DFLTD)/%)
$(ETCDFLTPROG) := FILEMODE = $(LIBFILEMODE)
$(ETCDFLTPROG) := GROUP = sys
FILEMODE= 4555
OWNER= root

CPPFLAGS += -DSYSV -DCONSOLE='"/dev/console"' -DSECURITY

# libsocket is included for the ruserok() function.
LDLIBS += -lcmd -lgen -lcrypt_i -lc2 -lsocket -lnsl

.KEEP_STATE:

all: $(PROG) $(PROG).dfl $(PROG).mk

$(PROG): $(OBJS)
	$(LINK.c) $(OBJS) -o $@ $(LDLIBS)
	$(POST_PROCESS)

install: all $(DIRS) $(ROOTPROG) $(PROG).dfl $(ETCDFLTPROG)

$(DIRS):
	$(INS.dir)

$(DFLTD)/% : %
	$(MV) $(PROG) $(PROG).save
	$(LN) $(PROG).dfl $(PROG)
	$(INS.file)
	$(RM) $(PROG)
	$(MV) $(PROG).save $(PROG)

clean:
	$(RM) $(OBJS)

lint:	lint_SRCS

include ../Makefile.targ
