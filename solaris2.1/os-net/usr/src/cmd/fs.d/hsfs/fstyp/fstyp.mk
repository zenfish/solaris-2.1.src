#	Copyright (c) 1989, 1990 Sun Microsystems, Inc.
#	  All Rights Reserved

ROOT=
INC = $(ROOT)/usr/include
TESTDIR = .
INSDIR1 = $(ROOT)/usr/lib/fs/hsfs
INSDIR2 = $(ROOT)/etc/fs/hsfs
INS = install
CFLAGS = -O -I$(INC)
LDFLAGS = -s
OBJS= fstyp.o

all: fstyp

fstyp: $(OBJS) 
	$(CC) $(CFLAGS) $(LDFLAGS) -o fstyp $(OBJS) $(SHLIBS)

$(OBJS): 

%.o:	%.c
	$(CC) $(CFLAGS) $(LDFLAGS) -c $*.c
	
install: fstyp
	@if [ ! -d $(ROOT)/usr/lib/fs ]; \
		then \
		mkdir $(ROOT)/usr/lib/fs; \
		fi;
	@if [ ! -d $(INSDIR1) ]; \
		then \
		mkdir $(INSDIR1); \
		fi;
	$(INS) -f $(INSDIR1) -m 0555 -u bin -g bin $(TESTDIR)/fstyp

clean:     
	-rm -f $(OBJS) 
	
clobber: clean
	rm -f fstyp

