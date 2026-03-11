#
# ident	"@(#)Makefile	1.9	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/fs.d/nfs/lockd/Makefile

FSTYPE=		nfs
TYPEPROG=	lockd
ATTMK=		$(TYPEPROG)

include		../../Makefile.fstype

OBJS=		rpc.o xdr_nlm.o xdr_klm.o xdr_sm.o sm_monitor.o prot_main.o \
		prot_pklm.o prot_pnlm.o prot_msg.o prot_libr.o prot_alloc.o \
		prot_free.o prot_proc.o prot_lock.o prot_priv.o \
		prot_share.o hash.o svc_create.o
SRCS=		$(OBJS:%.o=%.c)
LDLIBS +=	-lnsl -lintl

$(TYPEPROG):	$(OBJS)
		$(LINK.c) -o $@ $(OBJS) $(LDLIBS)
		$(POST_PROCESS)

lint:		lint_SRCS

clean:
		$(RM) $(OBJS)
