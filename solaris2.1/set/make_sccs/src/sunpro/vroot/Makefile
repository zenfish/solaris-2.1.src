#
#	@(#)Makefile 1.4 87/08/14 Copyright (c) 1986 Sun Microsystems, Inc.
#
#	Build all the vroot sys calls
#

TARGET_RELEASE = 5.0

CPPFLAGS-4.0 = -I. -DSUNPRO
CPPFLAGS-4.1=${CPPFLAGS-4.0}
CPPFLAGS-5.0 = -I. -DSUNPRO -DSYSV 
CPPFLAGS = ${CPPFLAGS-${TARGET_RELEASE}} 

COPTS-g = -g
COPTS   = -O
CFLAGS = ${COPTS${DBX}}

HDRS	= args.h report.h vroot.h

SRCS	= access.c chdir.c chmod.c chown.c chroot.c creat.c execve.c lock.c \
	lstat.c mkdir.c mount.c open.c readlink.c report.c rmdir.c stat.c \
	statfs.c truncate.c unlink.c unmount.c utimes.c vroot.c setenv.c

OBJS	= $(SRCS:.c=.o)

vroot.a: $(OBJS)
	ar rv $@ $(OBJS)

clean:
	rm -f $(OBJS) vroot.a ${AUX}

install:
	echo Nothing to install here









