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
OBJS= labelit.o

all: labelit

labelit: $(OBJS) 
	$(CC) $(CFLAGS) $(LDFLAGS) -o labelit $(OBJS) $(SHLIBS)

$(OBJS): 

%.o:	%.c
	$(CC) $(CFLAGS) $(LDFLAGS) -c $*.c
	
install: labelit
	@if [ ! -d $(ROOT)/usr/lib/fs ]; \
		then \
		mkdir $(ROOT)/usr/lib/fs; \
		fi;
	@if [ ! -d $(INSDIR1) ]; \
		then \
		mkdir $(INSDIR1); \
		fi;
	$(INS) -f $(INSDIR1) -m 0555 -u bin -g bin $(TESTDIR)/labelit

clean:     
	-rm -f $(OBJS) 
	
clobber: clean
	rm -f labelit

