#
# ident	"@(#)Makefile	1.4	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/oamintf/Makefile

# include global definitions
include ../../Makefile.master

SUBDIRS = libintf applications backup_serv restore_serv \
	devices edsysadm files interface \
	intf_install intf_reloc intf_remove networks syssetup \
	machinemgmt softwaremgmt usermgmt 

TXTS = oamintf.mk Install Prototype

all :=		TARGET = all
install :=	TARGET = install
clean :=	TARGET = clean
clobber :=	TARGET = clobber
lint :=		TARGET = lint

.KEEP_STATE:

all : $(TXTS) $(SUBDIRS)

install clean clobber lint : $(SUBDIRS)

$(SUBDIRS): FRC
	@cd $@; pwd; $(MAKE) $(TARGET)

FRC:
