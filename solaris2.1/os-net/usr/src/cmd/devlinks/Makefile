#
#ident	"@(#)Makefile	1.5	92/09/04 SMI"
#
# Copyright (c) 1991 by Sun Microsystems, Inc.
#
# cmd/devlinks/Makefile
#

include ../Makefile.cmd

PROG= 	tapes disks ports devlinks audlinks
LIBS=	libdevfs/libdevfs.a

DEVLINK= devlink.tab

LIBSUBDIRS=libdevfs

# common objects shared by all programs
COMMONSRC = utils.c
COMMONOBJ = $(COMMONSRC:%.c=%.o)

# srcs
SRCS = $(COMMONSRC) $(PROG:%=%.c)

# objects
OBJECTS = $(SRCS:%.c=%.o)

ROOTDEVLINK = $(DEVLINK:%=$(ROOTETC)/%)

LDLIBS += -lgen -lkvm -lelf -lintl

CPPFLAGS += -Ihdrs

TOUCHTIME= 0101000070
OWNER= root
GROUP= sys
FILEMODE= 755
$(ROOTDEVLINK) := FILEMODE = 644

$(CH)$(ROOTDEVLINK):= INS.file += ;$(TOUCH) $(TOUCHTIME) $@

all :=		TARGET= all
install :=	TARGET= install
clean :=	TARGET= clean
clobber :=	TARGET= clobber
lint :=		TARGET= lint

.KEEP_STATE:

all: $(LIBSUBDIRS) $(PROG) $(DEVLINK)

$(PROG): $(COMMONOBJ) $(LIBS)

# build rule
%: %.c $(COMMONOBJ)
	$(LINK.c) -o $@ $< $(COMMONOBJ) $(LIBS) $(LDLIBS)
	$(POST_PROCESS)

install: all $(ROOTUSRSBINPROG) $(ROOTDEVLINK)

clean:	$(LIBSUBDIRS)
	$(RM) $(OBJECTS)

lint:	lint_SRCS $(LIBSUBDIRS)

$(LIBSUBDIRS): FRC
	@cd $@; pwd; $(MAKE) $(TARGET)

FRC:

include ../Makefile.targ

# additional dependency for clobber which is defined in ../Makefile.targ
clobber: $(LIBSUBDIRS)

