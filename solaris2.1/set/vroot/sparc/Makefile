#
#
# @(#)Makefile 1.3 90/07/31 SMI
#
#	Build all the vroot sys calls
#

AR	= ar
CPP	= /usr/ccs/lib/cpp
CPPFLAGS = -I. -I$(SRCDIR) -DSUNPRO
COPTS	= -O
CFLAGS	= $(COPTS) $(CPPFLAGS)
MAKEFILENAME=Makefile
RANLIB= echo

include ../src/Makefile.common

#
# make DEPEND is broken wrt to SVr4.
#

access.o: ../src/access.c
access.o: ../src/vroot.h
access.o: ../src/args.h
chdir.o: ../src/chdir.c
chdir.o: ../src/vroot.h
chdir.o: ../src/args.h
chmod.o: ../src/chmod.c
chmod.o: ../src/vroot.h
chmod.o: ../src/args.h
chown.o: ../src/chown.c
chown.o: ../src/vroot.h
chown.o: ../src/args.h
chroot.o: ../src/chroot.c
chroot.o: ../src/vroot.h
chroot.o: ../src/args.h
creat.o: ../src/creat.c
creat.o: ../src/vroot.h
creat.o: ../src/args.h
execve.o: ../src/execve.c
execve.o: ../src/vroot.h
execve.o: ../src/args.h
lock.o: ../src/lock.c
lstat.o: ../src/lstat.c
lstat.o: ../src/vroot.h
lstat.o: ../src/args.h
mkdir.o: ../src/mkdir.c
mkdir.o: ../src/vroot.h
mkdir.o: ../src/args.h
mount.o: ../src/mount.c
mount.o: ../src/vroot.h
mount.o: ../src/args.h
open.o: ../src/open.c
open.o: ../src/vroot.h
open.o: ../src/args.h
readlink.o: ../src/readlink.c
readlink.o: ../src/vroot.h
readlink.o: ../src/args.h
report.o: ../src/report.c
report.o: ../src/report.h
rmdir.o: ../src/rmdir.c
rmdir.o: ../src/vroot.h
rmdir.o: ../src/args.h
stat.o: ../src/stat.c
stat.o: ../src/vroot.h
stat.o: ../src/args.h
statfs.o: ../src/statfs.c
statfs.o: ../src/vroot.h
statfs.o: ../src/args.h
truncate.o: ../src/truncate.c
truncate.o: ../src/vroot.h
truncate.o: ../src/args.h
unlink.o: ../src/unlink.c
unlink.o: ../src/vroot.h
unlink.o: ../src/args.h
unmount.o: ../src/unmount.c
unmount.o: ../src/vroot.h
unmount.o: ../src/args.h
utimes.o: ../src/utimes.c
utimes.o: ../src/vroot.h
utimes.o: ../src/args.h
vroot.o: ../src/vroot.c
vroot.o: ../src/vroot.h
vroot.o: ../src/args.h
setenv.o: ../src/setenv.c
