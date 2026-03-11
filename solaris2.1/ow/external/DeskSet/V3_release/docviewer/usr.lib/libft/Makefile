# @(#)Makefile	1.5 - 91/02/13

#
# hack alert: libft.a is just checked in, and is not exported to anyone...
#

all:

ROOTPATH=../../
include $(ROOTPATH)Makefile.master

LIBFT		= libft.a
SUNOS_LIBFTX	= libft.a-SUNOS
SVR4_LIBFTX	= libft.a-SVR4
LIBFTX		= $($(TARGET_SYS)_LIBFTX)


.INIT:

.KEEP_STATE:


all:		$(LIBFT)

$(LIBFT):	$(LIBFTX)
		rm -f $@
		sccs get -p $(LIBFTX) > $@
		chmod +w $@
		$(RANLIB) $@
		chmod -w $@

install:	all

clean:
