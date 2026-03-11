#	Copyright (c) 1989, 1990 Sun Microsystems, Inc.
#	  All Rights Reserved

#ident	"@(#)mount.mk	1.2	92/07/14 SMI"	/* SVr4.0 1.5	*/

TESTDIR = .
INSDIR1 = $(ROOT)/usr/lib/fs/hsfs
INSDIR2 = $(ROOT)/etc/fs/hsfs
INS = install
CFLAGS = -O -I$(INC)
LDFLAGS = -s
INC = $(ROOT)/usr/include
OBJS=	mount.o

all: mount

mount:	$(OBJS) 
	$(CC) -I$(INC) $(CFLAGS) $(LDFLAGS) -o mount $(OBJS) $(ROOTLIBS)

%.o:	%.c
	$(CC) -I$(INC) $(CFLAGS) $(LDFLAGS) -c $*.c

install: mount
	@if [ ! -d $(ROOT)/usr/lib/fs ]; \ 
		then \
		mkdir $(ROOT)/usr/lib/fs; \ 
		fi; 
	@if [ ! -d $(INSDIR1) ]; \ 
		then \ 
		mkdir $(INSDIR1); \ 
		fi; 
	@if [ ! -d $(ROOT)/etc/fs ]; \ 
		then \ 
		mkdir $(ROOT)/etc/fs; \ 
		fi; 
	@if [ ! -d $(INSDIR2) ]; \ 
		then \ 
		mkdir $(INSDIR2); \ 
		fi; 
	$(INS) -f $(INSDIR1) -m 0555 -u bin -g bin $(TESTDIR)/mount 
	$(INS) -f $(INSDIR2) -m 0555 -u bin -g bin $(TESTDIR)/mount


clean:     
	-rm -f $(OBJS) 
	
clobber: clean
	rm -f mount

