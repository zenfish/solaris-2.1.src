#
#ident	"@(#)Makefile	1.9	92/07/14 SMI"	/* SVr4.0 1.	*/
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

FSTYPE=		nfs
LIBPROG=		umount
ATTMK= $(PROG)

include		../../Makefile.fstype

OBJS= 		$(LIBPROG).o mountxdr.o bindresvport.o 
SRCS=		$(OBJS:%.o=%.c)
LDLIBS +=	-lnsl -lintl

$(LIBPROG):	$(OBJS)
		$(LINK.c)  -o $@ $(OBJS) $(LDLIBS)
		$(POST_PROCESS)

lint:	lint_SRCS

clean:     
	$(RM) $(OBJS)

