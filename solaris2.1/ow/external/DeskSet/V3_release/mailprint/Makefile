#
# @(#)Makefile 1.3 - 92/02/21 SMI; Copyright (c) 1990 by Sun Microsystems, Inc.
#

CFILES   = mailprint.c readmsg.c
OFILES   = $(CFILES:.c=.o)
CMDS     = mailprint
MAILLIB= ../maillib/${ARCH}/libmail.a
MYLIBS = ${MAILLIB} ${CELIB} ${TTLIB} -ldl
MANFILE  = mailprint.1
MANSECT  = 1

.KEEP_STATE:

#
# 	Conditional macro to setup the g (symbols included) target
#
g := MYFLAGS += -g

#
# 	Make sure this is above the Makefile.master include
#
all g: $(CMDS)
	
PATH_TO_SUBROOT=../..
include $(PATH_TO_SUBROOT)/Makefile.master

.c.o:
	$(ACC) $(CFLAGS_NOT_ROI_DATA) $(MYFLAGS) -c $<

$(CMDS): $(OFILES) $(MAILLIB)
	$(ACC) $(LDFLAGS) $(CFLAGS_NOT_ROI_DATA) $(MYFLAGS) \
		$(OFILES) -o mailprint $(LIBS) $(MYLIBS)

install: install_bins install_man

#
# uncomment when man page is written...
#
#install_man: $(MANFILE)
#	install -d $(MANDIR)/man$(MANSECT)
#	install -m 644 $(MANFILE) $(MANDIR)/man$(MANSECT)/$(MANFILE)
install_man:

#
#	This is needed for the XView Makefile.master
#
install_sources:

clean:
	rm -f *.o *.pg core $(CMDS) *.orig *.rej
	sccs clean

$(MAILLIB): FRC
	cd ../maillib ; make $(ARCH)/libmail.a

FRC:
.INIT: ${HDRS}
MAILHDRS:; @cd ../maillib; make .INIT

