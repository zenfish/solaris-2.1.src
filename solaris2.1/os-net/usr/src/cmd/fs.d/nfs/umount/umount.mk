#	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T
#	  All Rights Reserved

#	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T
#	The copyright notice above does not evidence any
#	actual or intended publication of such source code.

#ident	"@(#)umount.mk	1.4	92/07/14 SMI" /* from SVR4 K14*/
##ident	"@(#)nfs.cmds:nfs/umount/umount.mk	1.5"
BINS= umount
OBJS= umount.o mountxdr.o bindresvport.o
SRCS= $(OBJS:.o=.c)
INC = $(ROOT)/usr/include
INCSYS = $(ROOT)/usr/include/sys
INS = install
INSDIR = $(ROOT)/usr/lib/fs/nfs

CPPFLAGS=
CFLAGS= $(CPPFLAGS) -I$(INC)
LINTFLAGS= -hbax $(CPPFLAGS)
LDFLAGS = -s
#COFFLIBS= -lrpc -ldes -lnsl_s -lnet -ltrans -linet
COFFLIBS= -lrpc -ldes -lnsl  -linet -lnet -lfoo
#ELFLIBS = -dy -lnsl -lrpc -ldes -lnet -ltrans -linet
ELFLIBS= -lnsl -ldl_stubs -ltcpip -lstraddr -lnsl

all: $(BINS)

$(BINS): $(OBJS)
	if [ x$(CCSTYPE) = xCOFF ] ; \
	then	$(CC) -o $@ $(OBJS) $(LDFLAGS) $(LDLIBS) $(COFFLIBS) ; \
	else	$(CC) -o $@ $(OBJS) $(LDFLAGS) $(LDLIBS) $(ELFLIBS) ; \
	fi

install: all
	if [ ! -d $(INSDIR) ] ; \
	then mkdir -p $(INSDIR); \
	fi
	if [ ! -d $(ROOT)/etc/fs/nfs ] ; \
	then mkdir -p $(ROOT)/etc/fs/nfs ; \
	fi
	$(INS) -f $(INSDIR) $(BINS)
	rm  -f $(ROOT)/etc/fs/nfs/$(BINS)
	ln  -s  /usr/lib/fs/nfs/$(BINS) $(ROOT)/etc/fs/nfs/$(BINS)

lint:
	lint $(LINTFLAGS) $(SRCS)

tags: $(SRCS)
	ctags $(SRCS)

clean:
	-rm -f $(OBJS)

clobber: clean
	-rm -f $(BINS)
