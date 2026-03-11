#
#ident	"@(#)Makefile	1.6	92/07/22 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#
# cmd/eeprom/Makefile
#

include ../Makefile.cmd

#
# The build build and installation is `interesting'. Although the current
# program implementation supports both sun4 and sun4c (which really means
# supports sunmon and openprom machines, if the header files were straightened
# out), identical versions are installed in /usr/kvm for each machine type
# because (at this point in time) we have no guarentee that a common version
# will be available for all potential sparc machines (eg: ICL, solbourn,...).
#

PROG		= eeprom

#
# Need to make sure bunches of directories exist for installation.
#
ROOTSUN4	= $(ROOT)/sun4
ROOTSUN4C	= $(ROOT)/sun4c
ROOTSUN4M	= $(ROOT)/sun4m
ROOTSUN4D	= $(ROOT)/sun4d
ROOTSUN4E	= $(ROOT)/sun4e
ROOTSUN4USR	= $(ROOTSUN4)/usr
ROOTSUN4CUSR	= $(ROOTSUN4C)/usr
ROOTSUN4MUSR	= $(ROOTSUN4M)/usr
ROOTSUN4DUSR	= $(ROOTSUN4D)/usr
ROOTSUN4EUSR	= $(ROOTSUN4E)/usr
ROOTSUN4USRKVM	= $(ROOTSUN4USR)/kvm
ROOTSUN4CUSRKVM	= $(ROOTSUN4CUSR)/kvm
ROOTSUN4MUSRKVM	= $(ROOTSUN4MUSR)/kvm
ROOTSUN4DUSRKVM	= $(ROOTSUN4DUSR)/kvm
ROOTSUN4EUSRKVM	= $(ROOTSUN4EUSR)/kvm
ROOTSUN4PROG	= $(ROOTSUN4USRKVM)/$(PROG)
ROOTSUN4CPROG	= $(ROOTSUN4CUSRKVM)/$(PROG)
ROOTSUN4MPROG	= $(ROOTSUN4MUSRKVM)/$(PROG)
ROOTSUN4DPROG	= $(ROOTSUN4DUSRKVM)/$(PROG)
ROOTSUN4EPROG	= $(ROOTSUN4EUSRKVM)/$(PROG)

ROOTLINK	= $(ROOTUSRSBIN)/$(PROG)
LINKPATH	= ../kvm/$(PROG)

FILEMODE	= 02555
$(ROOTSUN4) $(ROOTSUN4C) $(ROOTSUN4M) $(ROOTSUN4D) $(ROOTSUN4E) \
	:= OWNER = root
$(ROOTSUN4) $(ROOTSUN4C) $(ROOTSUN4M) $(ROOTSUN4D) $(ROOTSUN4E) \
	:= GROUP = sys
$(ROOTSUN4USR) $(ROOTSUN4CUSR) $(ROOTSUN4MUSR) $(ROOTSUN4DUSR) $(ROOTSUN4EUSR) \
	:= OWNER = bin
$(ROOTSUN4USR) $(ROOTSUN4CUSR) $(ROOTSUNMDUSR) $(ROOTSUN4DUSR) $(ROOTSUN4EUSR) \
	:= GROUP = bin
$(ROOTSUN4USRKVM) $(ROOTSUN4CUSRKVM) $(ROOTSUN4MUSRKVM) $(ROOTSUN4DUSRKVM) \
	$(ROOTSUN4EUSRKVM) \
	:= OWNER = bin
$(ROOTSUN4USRKVM) $(ROOTSUN4CUSRKVM) $(ROOTSUN4MUSRKVM) $(ROOTSUN4DUSRKVM) \
	$(ROOTSUN4EUSRKVM) \
	:= GROUP = bin
$(ROOTSUN4PROG) $(ROOTSUN4CPROG) $(ROOTSUN4MPROG) $(ROOTSUN4DPROG) \
	$(ROOTSUN4EPROG) \
	:= OWNER = bin
$(ROOTSUN4PROG) $(ROOTSUN4CPROG) $(ROOTSUN4MPROG) $(ROOTSUN4DPROG) \
	$(ROOTSUN4EPROG) \
	:= GROUP = sys

SUN4_OBJS	= eeprom.o getdate.o
SUN4C_OBJS	= openprom.o loadlogo.o error.o
SOURCES		= eeprom.c openprom.c error.c loadlogo.c getdate.y

$(SUN4_OBJS)	:= CFLAGS += -I$(ROOT)/usr/share/src/uts/sun4
$(SUN4C_OBJS)	:= CFLAGS += -I$(ROOT)/usr/share/src/uts/sun4c

.KEEP_STATE:

all:	$(PROG)

$(PROG): $(SUN4_OBJS) $(SUN4C_OBJS)
	$(LINK.c) -o $@ $(SUN4_OBJS) $(SUN4C_OBJS)
	$(POST_PROCESS)

install: all $(ROOTSUN4PROG) $(ROOTSUN4CPROG) $(ROOTSUN4MPROG) \
	$(ROOTSUN4DPROG) $(ROOTSUN4EPROG) $(ROOTLINK)

$(ROOTSUN4) $(ROOTSUN4C) $(ROOTSUN4M) $(ROOTSUN4D) $(ROOTSUN4E):
	$(INS.dir)

$(ROOTSUN4USR):		$(ROOTSUN4)
	$(INS.dir)

$(ROOTSUN4CUSR):	$(ROOTSUN4C)
	$(INS.dir)

$(ROOTSUN4MUSR):	$(ROOTSUN4M)
	$(INS.dir)

$(ROOTSUN4DUSR):	$(ROOTSUN4D)
	$(INS.dir)

$(ROOTSUN4EUSR):	$(ROOTSUN4E)
	$(INS.dir)

$(ROOTSUN4USRKVM):	$(ROOTSUN4USR)
	$(INS.dir)

$(ROOTSUN4CUSRKVM):	$(ROOTSUN4CUSR)
	$(INS.dir)

$(ROOTSUN4MUSRKVM):	$(ROOTSUN4MUSR)
	$(INS.dir)

$(ROOTSUN4DUSRKVM):	$(ROOTSUN4DUSR)
	$(INS.dir)

$(ROOTSUN4EUSRKVM):	$(ROOTSUN4EUSR)
	$(INS.dir)

$(ROOTSUN4USRKVM)/%:	% $(ROOTSUN4USRKVM)
	$(INS.file)

$(ROOTSUN4CUSRKVM)/%:	% $(ROOTSUN4CUSRKVM)
	$(INS.file)

$(ROOTSUN4MUSRKVM)/%:	% $(ROOTSUN4MUSRKVM)
	$(INS.file)

$(ROOTSUN4DUSRKVM)/%:	% $(ROOTSUN4DUSRKVM)
	$(INS.file)

$(ROOTSUN4EUSRKVM)/%:	% $(ROOTSUN4EUSRKVM)
	$(INS.file)

$(ROOTLINK):
	-$(RM) $@
	$(SYMLINK) $(LINKPATH) $@

clean:
	-$(RM) $(SUN4_OBJS) $(SUN4C_OBJS) y.tab.c

lint: lint_PROG

include ../Makefile.targ
