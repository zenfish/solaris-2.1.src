#	Copyright (c) 1988, 1989 Sun Microsystems
#	  All Rights Reserved

#ident	"@(#)mkproto.mk	1.2	92/07/14 SMI"	/* SVr4.0 1.5	*/

ROOT=
INC = $(ROOT)/usr/include
TESTDIR = .
INSDIR1 = $(ROOT)/usr/lib/fs/hsfs
INSDIR2 = $(ROOT)/etc/fs/hsfs
INS = install
CFLAGS = -O -I$(INC)
LDFLAGS = -s
OBJS=		main.o dlist.o dlist_path.o dlist_proto.o \
		iso.o util.o

all: mkproto

mkproto: $(OBJS) main.o
	$(CC) $(CFLAGS) $(LDFLAGS) -o mkproto $(OBJS) $(SHLIBS)

$(OBJS): 

%.o:	%.c
	$(CC) $(CFLAGS) $(LDFLAGS) -c $*.c
	
install: mkproto
	@if [ ! -d $(ROOT)/usr/lib/fs ]; \
		then \
		mkdir $(ROOT)/usr/lib/fs; \
		fi;
	@if [ ! -d $(INSDIR1) ]; \
		then \
		mkdir $(INSDIR1); \
		fi;
	$(INS) -f $(INSDIR1) -m 0555 -u bin -g bin $(TESTDIR)/mkproto

clean:     
	-rm -f $(OBJS) 
	
clobber: clean
	rm -f mkproto

