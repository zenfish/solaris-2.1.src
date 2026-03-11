#
# ident	"@(#)Makefile	1.7	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#
# cmd/lp/Makefile
#

include 	./Makefile.lp

SUBDIRS =	lib cmd etc model filter crontab terminfo

ROOTDIRS =					\
		$(ROOTVAR)/lp			\
		$(ROOTVAR)/lp/logs		\
		$(ROOTLIBLP)			\
		$(ROOTLIBLP)/bin		\
		$(ROOTLIBLP)/model		\
		$(ROOTETCLP)			\
		$(ROOTETCLP)/classes		\
		$(ROOTETCLP)/forms		\
		$(ROOTETCLP)/interfaces	\
		$(ROOTETCLP)/printers		\
		$(ROOTETCLP)/pwheels		\
		$(ROOTVARSP)/lp			\
		$(ROOTVARSP)/lp/admins		\
		$(ROOTVARSP)/lp/requests 	\
		$(ROOTVARSP)/lp/system		\
		$(ROOTVARSP)/lp/fifos		\
		$(ROOTVARSP)/lp/fifos/private 	\
		$(ROOTVARSP)/lp/fifos/public

PRIVATEDIR =	$(ROOTVARSP)/lp/fifos/private
PUBLICDIR =	$(ROOTVARSP)/lp/fifos/public

SYMDIR1 =	$(ROOTVARSP)/lp/admins/lp
SYMDIR2 =	$(ROOTVARSP)/lp/bin
SYMDIR3 =	$(ROOTVARSP)/lp/logs
SYMDIR4 =	$(ROOTETCLP)/logs
SYMDIR5 =	$(ROOTVARSP)/lp/model

$(SYMDIR1) :=	SYMLNKDEST =	../../../../etc/lp
$(SYMDIR2) :=	SYMLNKDEST =	../../../usr/lib/lp/bin
$(SYMDIR3) :=	SYMLNKDEST =	../../lp/logs
$(SYMDIR4) :=	SYMLNKDEST =	../../var/lp/logs
$(SYMDIR5) :=	SYMLNKDEST =	../../../usr/lib/lp/model

ROOTSYMLINKDIRS =	$(SYMDIR1) $(SYMDIR2) $(SYMDIR3) $(SYMDIR4) $(SYMDIR5)

$(PRIVATDIR) :=	DIRMODE =	0771
$(PUBLICDIR) :=	DIRMODE =	0773

.KEEP_STATE:

all:		$(TXTS) $(SUBDIRS)

install:	$(ROOTDIRS) $(ROOTSYMLINKDIRS) $(SUBDIRS)

clean clobber strip lint :	$(SUBDIRS)

$(ROOTDIRS):
		$(INS.dir)

$(ROOTSYMLINKDIRS) :
		-$(RM) $@; $(SYMLINK) $(SYMLNKDEST) $@

$(SUBDIRS):	FRC
		@cd $@; pwd; $(MAKE) $(TARGET)

FRC:
