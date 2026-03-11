#	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T
#	  All Rights Reserved

#	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T
#	The copyright notice above does not evidence any
#	actual or intended publication of such source code.

#ident	"@(#)nfs.mk	1.5	92/07/16 SMI"
#
# makefile for nfs.cmds
#
# These are the nfs specific subcommands for the generic distributed file
# system administration commands, along with many other nfs-specific
# administrative commands
#

ROOT =
TESTDIR = .
INC = $(ROOT)/usr/include
INS = install
CFLAGS = -O
#COMMANDS=libnfs automount biod bootpd dfmounts dfshares exportfs mount mountd nfsd nfsstat share showmount umount unshare
#nfsstat wont build till fixes to nm stuff is done
COMMANDS=automount dfmounts dfshares exportfs mount mountd nfsd share showmount umount unshare
FRC =

all:
	@for i in $(COMMANDS);\
		do cd $$i;\
		echo "====> $(MAKE) -f $$i.mk -k \"MAKE=$(MAKE)\" \"AS=$(AS)\" \"CC=$(CC)\" \"LD=$(LD)\" \"FRC=$(FRC)\" \"INC=$(INC)\" \"MORECPP=$(MORECPP)\" \"DASHO=$(DASHO)\"";\
		make -f $$i.mk -k "MAKE=$(MAKE)" "AS=$(AS)" "CC=$(CC)" "LD=$(LD)" "FRC=$(FRC)" "INC=$(INC)" "MORECPP=$(MORECPP)" "DASHO=$(DASHO)";\
		cd ..;\
	done;

install: 
	@for i in $(COMMANDS);\
		do cd $$i;\
		echo "====> $(MAKE) -f $$i.mk -k install \"MAKE=$(MAKE)\" \"AS=$(AS)\" \"CC=$(CC)\" \"LD=$(LD)\" \"FRC=$(FRC)\" \"INC=$(INC)\" \"MORECPP=$(MORECPP)\" \"DASHO=$(DASHO)\"";\
		make -f $$i.mk -k install "MAKE=$(MAKE)" "AS=$(AS)" "CC=$(CC)" "LD=$(LD)" "FRC=$(FRC)" "INC=$(INC)" "MORECPP=$(MORECPP)" "DASHO=$(DASHO)";\
		cd ..;\
	done;

clean:
	@for i in $(COMMANDS);\
	do\
		cd $$i;\
		echo $$i;\
		make -f $$i.mk clean;\
		cd .. ;\
	done

clobber:
	@for i in $(COMMANDS);\
		do cd $$i;\
		echo $$i;\
		make -f $$i.mk clobber;\
		cd .. ;\
	done
	rm -rf libnfs.a

FRC:
