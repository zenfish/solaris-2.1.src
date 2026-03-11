# @(#)Makefile.4.x 1.4 92/01/20 SMI
# Copyright (c) Sun Microsystems, Inc. 1990
#
# A build environment can be created for this using the sgs/tools
# scripts.  Use `make native' to create the appropriate NSE variant,
# but use `addproto -v native -t 5.0' to populate all the 5.0 headers.
#

OBJS=	rtldlib.o rtld.4.x.o rtsubrs.o div.o umultiply.o rem.o zero.o

all:	${OBJS}
	ld -o ld.so -Bsymbolic -assert nosymbolic -assert pure-text ${OBJS}

%.o:%.s
	as -k -P -I/proto/usr/include -D_SYS_SYS_S -D_ASM $<
	mv -f a.out $*.o

%.o:%.c
	cc -c -O -I/proto/usr/include -pic -D_NO_LONGLONG $<
