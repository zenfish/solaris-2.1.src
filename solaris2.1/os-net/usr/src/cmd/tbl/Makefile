#
# ident	"@(#)Makefile	1.5	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#
# cmd/tbl/Makefile
#

include		../Makefile.cmd

LDLIBS += -lintl

PROG =		tbl

SRCS =		t0.c t1.c t2.c t3.c t4.c t5.c t6.c t7.c	\
		t8.c t9.c tb.c tc.c te.c tf.c tg.c ti.c	\
		tm.c ts.c tt.c tu.c tv.c

OBJS =		$(SRCS:%.c=%.o)

.KEEP_STATE :

all :		$(PROG)

$(PROG):	$(OBJS)
		$(LINK.c) -o $@ $(OBJS) $(LDLIBS)
		$(POST_PROCESS)

install :	all $(ROOTPROG)

clean : 
		$(RM) $(OBJS)

lint:		lint_SRCS

strip :
		$(STRIP) $(PROG)

include		../Makefile.targ
