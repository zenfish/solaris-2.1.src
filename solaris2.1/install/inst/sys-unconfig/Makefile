#
# @(#)Makefile 1.6 92/06/17 SMI
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/sys-unconfig/Makefile
#

PROG =		sys-unconfig
OBJS =		sys-unconfig.o
SRCS =		$(OBJS:.o=.c)
TXTS =

NATIVECC =	$(CC)

OPTFLAG = -g
MCSSTRING=@\(\#\)SunOS\ 5.0\ FCS\ June\ 1992

# Following variables define where to find header files
LOCAL    =	.
RELATED  =	../sysidtool

CPPFLAGS +=	$(OPTFLAG) $(LOCAL:%=-I%) $(RELATED:%=-I%)

LIBADMAPM =	-ladmapm -ladmagt -ladmsec -ladmcom -lrpcsvc

LDLIBS +=	$(LIBADMAPM) -lintl

.KEEP_STATE:

all: 		$(PROG) $(TXTS)

$(PROG):	$$(OBJS)
		$(LINK.c) -o $@ $(OBJS) $(LDLIBS)

strip:
	strip $(PROG)
	mcs -d $(PROG)
	mcs -a ${MCSSTRING} $(PROG)

lint:		lint_SRCS

clean:
	$(RM) $(OBJS) $(PROG)
