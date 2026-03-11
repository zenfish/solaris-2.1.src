######################################################################
#
# @(#)Makefile 1.2 11/4/92 21:20:11
#
# Copyright (c) 1991 by Sun Microsystems, Inc.
#
# Comment:
#
# REVISION HISTORY
#
# 03/31/91     Roger Pham      Originated
#
######################################################################

CC = cc

HAWKII = -DHWARE -DHK2 -DHFE_HARDWARE

CFLAGS = -g -sb $(HAWKII)

#CFLAGS = -O
#CFLAGS = -g

SRCS =	gtprobe.c gtlib.c \
	device_info.c gt_info.c \
	testhsa.c testmia.c rp_xsum.c usleep.c

OBJ = $(SRCS:.c=.o)

HFILES	= gtprobe.h
# RFILES	= README

all: gtprobe

gtprobe:  $(OBJ) $(HFILES) $(RFILES)
	$(CC) $(CFLAGS) $(OBJ) -lm -o $@

install: all
	install -s -m 755 -o root gtprobe $(DESTDIR)/usr/diag

clean:
	rm -f gtprobe *.o
purge:
	rm -f gtprobe *.o *.h README *.c
