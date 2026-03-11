#	Copyright (c) 1989, 1990 by Sun Microsystems, Inc.
#	  All Rights Reserved


#  /usr/src/cmd/lib/fs/hsfs is the directory of all hsfs specific commands
#  whose executable reside in $(INSDIR1) and $(INSDIR2).

ROOT =
TESTDIR = .
INSDIR = $(ROOT)/usr/lib/fs/hsfs
INSDIR2= $(ROOT)/etc/fs/hsfs
INS = install
INC = $(ROOT)/usr/include
CFLAGS = -O -I$(INC)
LDFLAGS = -s



#
#  This is to build all the hsfs commands
#
all:
	@for i in *;\
	do\
	    if [ -d $$i -a -f $$i/$$i.mk ]; \
		then \
		cd  $$i;\
		$(MAKE) -f $$i.mk "INC= $(INC)" "MAKE=$(MAKE)" "AS=$(AS)" "CC=$(CC)" "LD=$(LD)"  "INC=$(INC)" "SHLIBS=$(SHLIBS)" "ROOTLIBS=$(ROOTLIBS)" "ROOT=$(ROOT)" all ; \
		cd .. ; \
	    fi;\
	done

install:
	@for i in *;\
	do\
	    if [ -d $$i -a -f $$i/$$i.mk ]; \
		then \
		cd $$i;\
		$(MAKE) -f $$i.mk "MAKE=$(MAKE)" "AS=$(AS)" "CC=$(CC)" "LD=$(LD)"  "INC=$(INC)" "SHLIBS=$(SHLIBS)" "ROOTLIBS=$(ROOTLIBS)" "ROOT=$(ROOT)" "INS=$(INS)" install ; \
		cd .. ; \
		fi;\
	done

clean:
	@for i in *;\
	do\
	    if [ -d $$i -a -f $$i/$$i.mk ]; \
		then \
			cd $$i;\
			$(MAKE) -f $$i.mk clean; \
			cd .. ; \
		fi;\
	done

clobber:
	@for i in *;\
	do\
	    if [ -d $$i -a -f $$i/$$i.mk ]; \
		then \
			cd $$i;\
			$(MAKE) -f $$i.mk clobber; \
			cd .. ; \
		fi;\
	done

