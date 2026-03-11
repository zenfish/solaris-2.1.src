#	Copyright (c) 1988 AT&T
#	  All Rights Reserved

#	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T
#	The copyright notice above does not evidence any
#	actual or intended publication of such source code.

#ident	"@(#)sparc.mk	1.20	92/07/14 SMI"	from SVr4 1.46.1.41

#
#  makefile for libc/sparc
#
#
# The variable PROF is null by default, causing profiled object to be
# maintained.  If profiled object is not desired, the reassignment
# PROF=@# should appear in the make command line.
#

.SUFFIXES: .p .P .A

MAC=
M4=m4
CC=cc
CPP=/usr/lib/cpp
LD=ld
MAKE=make
SED=sed
CFLAGS=-O
SEDSCRIPT=-e "s/^\#ident/.ident/"
PROF=
NONPROF=
PIC=
ABI=
INCLIBC=../inc
INCSPARC=./inc
INC=$(ROOT)/usr/include
DEFLIST=
VERSDEF=-D__STDC__
ASDEFS=$(VERSDEF) -DLOCORE -D_SYS_SYS_S -D_ASM
INCLIST=-I$(INCSPARC) -I$(INCLIBC) -I$(INC)
#---VERSDEF=ansi.def
#---M4DEFS=m4.def $(VERSDEF)

CRT_OBJECTS=\
crt/_ftou.o       crt/cerror.o      crt/_div.o        crt/_rem.o        \
crt/mcount.o      crt/multiply.o    crt/stret1.o      crt/stret2.o      \
crt/stret4.o      crt/umultiply.o

CSU_OBJECTS=\
csu/crt1.o        csu/crti.o        csu/crtn.o

YYY=\
csu/crt0.o        csu/mcrt0.o       \
csu/crti.o        csu/crt1.o        csu/mcrt1.o       \
csu/crtn.o	  csu/pcrt1.o	    csu/pcrti.o       csu/pcrtn.o

FP_OBJECTS=\
fp/finite.o       fp/fp_data.o      fp/fpgetmask.o    fp/fpgetrnd.o	\
fp/fpgetsticky.o  fp/fpsetmask.o    fp/fpsetrnd.o     fp/fpsetsticky.o	\
fp/isnand.o       fp/isnanf.o       fp/logb.o         fp/scalb.o

GEN_OBJECTS=\
gen/abs.o         gen/alloca.o      gen/atof.o        gen/biglitpow.o	\
gen/cuexit.o      gen/dtop.o        gen/ecvt.o        gen/getctxt.o	\
gen/ladd.o        gen/lconstants.o  gen/ldivide.o     gen/lexp10.o	\
gen/llog10.o      gen/lmul.o        gen/lshiftl.o     gen/lsign.o	\
gen/lsub.o        gen/ltostr.o      gen/makectxt.o    gen/memcmp.o	\
gen/memcpy.o      gen/memset.o      gen/ptod.o        gen/setjmp.o	\
gen/sh_data.o     gen/siginfolst.o  gen/sigsetjmp.o   gen/sparc_data.o	\
gen/strcmp.o      gen/strcpy.o      gen/strlen.o      gen/strncmp.o	\
gen/strncpy.o     gen/strtod.o      gen/swapctxt.o

# The following were optimized on the 3b2: gen/frexp.o, gen/ldexp.o

PRINT_OBJECTS=

# The following were optimized on the 3b2: print/doprnt.o, print/fprintf.o,
# print/printf.o, print/sprintf.o, print/vfprintf.o, print/vprintf.o,
# print/vsprintf.o, print/setpospar.o

SYS_OBJECTS=\
sys/_nfssys.o     sys/_rename.o     sys/_sigaction.o  sys/_signal.o	\
sys/access.o      sys/acct.o        sys/adjtime.o     sys/alarm.o	\
sys/chdir.o       sys/chmod.o       sys/chown.o       sys/chroot.o	\
sys/close.o       sys/creat.o       sys/dup.o         sys/execve.o	\
sys/exit.o        sys/fchdir.o      sys/fchmod.o      sys/fchown.o	\
sys/fcntl.o       sys/fork.o        sys/fpathconf.o   sys/fstat.o	\
sys/fstatfs.o     sys/fstatvfs.o    sys/fsync.o       sys/fxstat.o	\
sys/getdents.o    sys/getegid.o     sys/geteuid.o     sys/getgid.o	\
sys/getgroups.o   sys/getmsg.o      sys/getpid.o      sys/getpmsg.o	\
sys/getppid.o     sys/getrlimit.o   sys/getuid.o      sys/gtty.o	\
sys/ioctl.o       sys/kill.o        sys/lchown.o      sys/link.o	\
sys/lseek.o       sys/lstat.o       sys/lxstat.o      sys/memcntl.o	\
sys/mincore.o     sys/mkdir.o       sys/mknod.o       sys/mmap.o	\
sys/mount.o       sys/mprotect.o    sys/munmap.o      sys/nice.o	\
sys/nuname.o      sys/open.o        sys/pathconf.o    sys/pause.o	\
sys/pipe.o        sys/plock.o       sys/poll.o        sys/priocntlset.o	\
sys/profil.o      sys/ptrace.o      sys/putmsg.o      sys/putpmsg.o	\
sys/read.o        sys/readlink.o    sys/readv.o       sys/rfsys.o	\
sys/rmdir.o       sys/sbrk.o        sys/seteguid.o    sys/setgid.o	\
sys/setgroups.o   sys/setpgrp.o     sys/setrlimit.o   sys/setsid.o	\
sys/setuid.o      sys/sigaction.o   sys/sigaltstk.o   sys/signal.o	\
sys/sigpending.o  sys/sigprocmsk.o  sys/sigsendset.o  sys/sigsuspend.o	\
sys/stat.o        sys/statfs.o      sys/statvfs.o     sys/stime.o	\
sys/stty.o        sys/symlink.o     sys/sync.o        sys/syscall.o	\
sys/sysconfig.o   sys/sysfs.o       sys/sysinfo.o     sys/syssun.o	\
sys/time.o        sys/times.o       sys/uadmin.o      sys/ucontext.o	\
sys/ulimit.o      sys/umask.o       sys/umount.o      sys/uname.o	\
sys/unlink.o      sys/ustat.o       sys/utime.o       sys/utssys.o	\
sys/vfork.o       sys/wait.o        sys/waitid.o      sys/write.o	\
sys/writev.o      sys/xmknod.o      sys/xstat.o

OBJECTS=$(CRT_OBJECTS) $(CSU_OBJECTS) $(FP_OBJECTS) $(GEN_OBJECTS) $(PRINT_OBJECTS) $(SYS_OBJECTS)

POBJECTS=$(OBJECTS:.o=.p)

PIC_OBJECTS=\
crt/cerror.P      \
fp/dround.P       fp/dspecial.P     fp/faddd.P        fp/fadds.P        \
fp/fcmpd.P        fp/fcmps.P        fp/fdivd.P        fp/fdivs.P        \
fp/fdtos.P        fp/fltod.P        fp/fltos.P        fp/fmuld.P        \
fp/fmuls.P        fp/fnegd.P        fp/fnegs.P        fp/fpstart.P      \
fp/fpstart1.P     fp/fstod.P        fp/ftdtol.P       fp/ftdtou.P       \
fp/ftstol.P       fp/ftstou.P       fp/getflth1.P     fp/getflts1.P     \
fp/isnand.P       fp/logb.P         fp/scalb.P        \
fp/sround.P       fp/sspecial.P     gen/atof.P	\
gen/biglitpow.P   gen/cuexit.P      gen/dtop.P        gen/ecvt.P        \
gen/frexp.P       gen/getctxt.P     gen/ldexp.P       \
gen/ltostr.P      gen/m32_data.P    gen/memcpy.P      gen/ptod.P        \
gen/setjmp.P      gen/sh_data.P     gen/sigsetjmp.P   gen/strcmp.P      \
gen/strcpy.P      gen/strlen.P      gen/strtod.P      \
print/doprnt.P    print/fprintf.P   print/printf.P    print/setpospar.P \
print/sprintf.P   print/vfprintf.P  print/vprintf.P   print/vsprintf.P  \
sys/_rename.P     sys/_sigaction.P  sys/_signal.P     sys/access.P      \
sys/acct.P        sys/alarm.P       sys/chdir.P       sys/chmod.P       \
sys/chown.P       sys/chroot.P      sys/close.P       sys/creat.P       \
sys/dup.P         sys/execl.P       sys/execle.P      sys/execv.P       \
sys/execve.P      sys/exit.P        sys/fchdir.P      sys/fchmod.P      \
sys/fchown.P      sys/fcntl.P       sys/fork.P        \
sys/fpathconf.P   sys/fstat.P       \
sys/fstatvfs.P    sys/fsync.P       sys/fxstat.P      sys/getdents.P    \
sys/getegid.P     sys/geteuid.P     sys/getgid.P      sys/getgroups.P   \
sys/getmsg.P      sys/getpid.P      sys/getpmsg.P     \
sys/getppid.P     \
sys/getrlimit.P   sys/getuid.P      sys/ioctl.P       sys/kill.P        \
sys/lchown.P      sys/link.P        sys/lseek.P       sys/lstat.P       \
sys/lxstat.P      sys/memcntl.P     sys/mincore.P     \
sys/mkdir.P       sys/mknod.P       sys/mmap.P        sys/mount.P       \
sys/mprotect.P    sys/msgsys.P      sys/munmap.P      sys/nice.P        \
sys/nuname.P      sys/open.P        sys/pathconf.P    \
sys/pause.P       sys/pipe.P        \
sys/plock.P       sys/poll.P        sys/priocntlset.P sys/profil.P      \
sys/ptrace.P      sys/putmsg.P      sys/putpmsg.P     \
sys/read.P        sys/readlink.P    sys/readv.P       \
sys/rmdir.P       sys/sbrk.P        sys/semsys.P      sys/setgid.P      \
sys/setgroups.P   sys/setpgrp.P     sys/setrlimit.P   sys/setsid.P      \
sys/setuid.P      sys/shmsys.P      sys/sigaction.P   sys/sigaltstk.P   \
sys/signal.P      sys/sigpending.P  sys/sigprocmsk.P  sys/sigsendset.P  \
sys/sigsuspend.P  sys/stat.P        sys/statvfs.P     sys/stime.P       \
sys/symlink.P     sys/sync.P        sys/syssun.P      sys/syscall.P     \
sys/sysconfig.P   sys/sysinfo.P     \
sys/time.P        sys/times.P       sys/uadmin.P      \
sys/ucontext.P    sys/ulimit.P      sys/umask.P       sys/umount.P      \
sys/uname.P       sys/unlink.P      sys/ustat.P       sys/utime.P       \
sys/vfork.P       \
sys/wait.P        sys/waitid.P      sys/write.P       sys/writev.P      \
sys/xmknod.P      sys/xstat.P

ABI_OBJECTS=$(PIC_OBJECTS:.P=.A)

all:
	$(MAKE) -ef sparc.mk prof VERSDEF=$$VERSDEF
	$(MAKE) -ef sparc.mk pic VERSDEF=$$VERSDEF
	$(MAKE) -ef sparc.mk abi VERSDEF=$$VERSDEF
	$(MAKE) -ef sparc.mk nonprof VERSDEF=$$VERSDEF

nonprof: $(OBJECTS)

prof: $(POBJECTS)

pic: $(PIC_OBJECTS)

abi: $(ABI_OBJECTS)

.c.o:
	@echo $*.c:
	$(CC) $(DEFLIST) $(INCLIST) $(CFLAGS)  -c $*.c && mv $(*F).o $*.o

.c.p:
	@echo $*.c:
	$(CC) $(DEFLIST) $(INCLIST) $(CFLAGS) -c -p $*.c  && mv $(*F).o $*.p

.c.P:
	@echo $*.c:
	$(CC) $(DEFLIST) $(INCLIST) $(CFLAGS) -c -DDSHLIB -Kpic $*.c  && mv $(*F).o $*.P

.c.A:
	@echo $*.c:
	$(CC) $(DEFLIST) $(INCLIST) $(CFLAGS) -c -DABI -DDSHLIB -Kpic $*.c  && mv $(*F).o $*.A

.s.o:
	@echo $*.s:
	$(CPP) $(ASDEFS) $(DEFLIST) $(INCLIST) $*.s | \
	$(SED) $(SEDSCRIPT) | \
	$(AS) -o $*.o -

.s.p:
	@echo $*.s:
	$(CPP) $(ASDEFS) $(DEFLIST) -DPROF $(INCLIST) $*.s | \
	$(SED) $(SEDSCRIPT) | \
	$(AS) -o $*.p -

.s.P:
	@echo $*.s:
	$(CPP) $(ASDEFS) $(DEFLIST) -DPIC -DDSHLIB $(INCLIST) $*.s | \
	$(SED) $(SEDSCRIPT) | \
	$(AS) -o $*.P -

.s.A:
	@echo $*.s:
	$(CPP) $(ASDEFS) $(DEFLIST) -DPIC -DDSHLIB -DABI $(INCLIST) $*.s | \
	$(SED) $(SEDSCRIPT) | \
	$(AS) -o $*.A -

crt/_div.s:	crt/divrem.m4.s
	echo 'define(ANSWER,quotient)' | $(M4) - crt/divrem.m4.s > $@

crt/_rem.s:	crt/divrem.m4.s
	echo 'define(ANSWER,remainder)' | $(M4) - crt/divrem.m4.s > $@

crt/stret1.o:	crt/stret.s
	@echo "crt/stret.s (-DSTRET1):"
	$(CPP) -DSTRET1 $(ASDEFS) $(DEFLIST) $(INCLIST) crt/stret.s | \
	$(SED) $(SEDSCRIPT) | \
	$(AS) -o $@ -

crt/stret1.p:	crt/stret.s
	@echo "crt/stret.s (-DSTRET1):"
	$(CPP) -DSTRET1 $(ASDEFS) $(DEFLIST) -DPROF $(INCLIST) crt/stret.s | \
	$(SED) $(SEDSCRIPT) | \
	$(AS) -o $@ -

crt/stret1.P:	crt/stret.s
	@echo "crt/stret.s (-DSTRET1):"
	$(CPP) -DSTRET1 $(ASDEFS) $(DEFLIST) -DPIC -DDSHLIB $(INCLIST) crt/stret.s | \
	$(SED) $(SEDSCRIPT) | \
	$(AS) -o $@ -

crt/stret1.A:	crt/stret.s
	@echo "crt/stret.s (-DSTRET1):"
	$(CPP) -DSTRET1 $(ASDEFS) $(DEFLIST) -DPIC -DDSHLIB -DABI $(INCLIST) crt/stret.s | \
	$(SED) $(SEDSCRIPT) | \
	$(AS) -o $@ -

crt/stret2.o:	crt/stret.s
	@echo "crt/stret.s (-DSTRET2):"
	$(CPP) -DSTRET2 $(ASDEFS) $(DEFLIST) $(INCLIST) crt/stret.s | \
	$(SED) $(SEDSCRIPT) | \
	$(AS) -o $@ -

crt/stret2.p:	crt/stret.s
	@echo "crt/stret.s (-DSTRET2):"
	$(CPP) -DSTRET2 $(ASDEFS) $(DEFLIST) -DPROF $(INCLIST) crt/stret.s | \
	$(SED) $(SEDSCRIPT) | \
	$(AS) -o $@ -

crt/stret2.P:	crt/stret.s
	@echo "crt/stret.s (-DSTRET2):"
	$(CPP) -DSTRET2 $(ASDEFS) $(DEFLIST) -DPIC -DDSHLIB $(INCLIST) crt/stret.s | \
	$(SED) $(SEDSCRIPT) | \
	$(AS) -o $@ -

crt/stret2.A:	crt/stret.s
	@echo "crt/stret.s (-DSTRET2):"
	$(CPP) -DSTRET2 $(ASDEFS) $(DEFLIST) -DPIC -DDSHLIB -DABI $(INCLIST) crt/stret.s | \
	$(SED) $(SEDSCRIPT) | \
	$(AS) -o $@ -

crt/stret4.o:	crt/stret.s
	@echo "crt/stret.s (-DSTRET4):"
	$(CPP) -DSTRET4 $(ASDEFS) $(DEFLIST) $(INCLIST) crt/stret.s | \
	$(SED) $(SEDSCRIPT) | \
	$(AS) -o $@ -

crt/stret4.p:	crt/stret.s
	@echo "crt/stret.s (-DSTRET4):"
	$(CPP) -DSTRET4 $(ASDEFS) $(DEFLIST) -DPROF $(INCLIST) crt/stret.s | \
	$(SED) $(SEDSCRIPT) | \
	$(AS) -o $@ -

crt/stret4.P:	crt/stret.s
	@echo "crt/stret.s (-DSTRET4):"
	$(CPP) -DSTRET4 $(ASDEFS) $(DEFLIST) -DPIC -DDSHLIB $(INCLIST) crt/stret.s | \
	$(SED) $(SEDSCRIPT) | \
	$(AS) -o $@ -

crt/stret4.A:	crt/stret.s
	@echo "crt/stret.s (-DSTRET4):"
	$(CPP) -DSTRET4 $(ASDEFS) $(DEFLIST) -DPIC -DDSHLIB -DABI $(INCLIST) crt/stret.s | \
	$(SED) $(SEDSCRIPT) | \
	$(AS) -o $@ -

archive:
	#
	# Note that "archive" is invoked with libc/object as current directory.
	#
	# figure out the correct ordering for all the archive modules
	mv cuexit.o cuexit.x
	mv signal.o signal.x
	mv kill.o kill.x
	mv getpid.o getpid.x
	mv cerror.o cerror.x
	mv fpsetmask.o fpsetmask.x
	mv atexit.o atexit.x
	-rm -f old_toupper.o old_tolower.o
	ls | grep '\.o$$' | xargs $(LORDER) | tsort >objlist
	mv cuexit.x cuexit.o
	mv signal.x signal.o
	mv kill.x kill.o
	mv getpid.x getpid.o
	mv cerror.x cerror.o
	mv fpsetmask.x fpsetmask.o
	mv atexit.x atexit.o
	#
	# build the archive with the modules in correct order.
	$(AR) q ../lib.libc atexit.o
	xargs $(AR) q ../lib.libc <objlist
	$(AR) q ../lib.libc signal.o fpsetmask.o kill.o getpid.o \
	cerror.o cuexit.o
	$(PROF)#
	$(PROF)# build the profiled library archive, first renaming the
	$(PROF)#	.p (profiled object) modules to .o
	if [ "$(PROF)" != "@#" ]; \
	then \
		find . -name '*.p' -print | \
		while read i; do mv $$i `basename $$i .p`.o ; done ; \
		xargs $(AR) q ../libp.libc <objlist; \
	fi

shared:
	#
	# Note that "shared" is invoked with libc/object as current directory
	#
	-rm -rf shared
	mkdir shared
	cp `cat ../$(MACHINE)/shared_objects | grep -v "\#"` shared
	rm -f `cat ../$(MACHINE)/shared_objects | grep "^[^\.\#]" | sed 's/\.P/.o/'`
	#
	# create the shared portion of the library
	cd shared; \
		$(LD) -o ../../libc.so.1 -dy -G -e _rt_boot -h /usr/lib/libc.so.1 -ztext -zdefs -Bsymbolic `cat ../../$(MACHINE)/shared_objects | grep -v "\#"`
	#
	# get rid of extraneous rtld file
	-rm rtabiaddr.o
	#
	# figure out the correct ordering for all the archive modules
	mv cerror.o cerror.x
	mv fpstart0.o fpstart0.x
	mv getflth0.o getflth0.x
	mv getflts0.o getflts0.x
	mv fpsetmask.o fpsetmask.x
	-rm -f old_toupper.o old_tolower.o
	ls | grep '\.o$$' | xargs $(LORDER) | tsort >objlist
	mv cerror.x cerror.o
	mv fpstart0.x fpstart0.o
	mv getflth0.x getflth0.o
	mv getflts0.x getflts0.o
	mv fpsetmask.x fpsetmask.o
	#
	# build the archive with the modules in correct order.
	xargs $(AR) q ../libc.so <objlist
	$(AR) q ../libc.so cerror.o ../libc.so.1 \
		fpstart0.o getflth0.o getflts0.o fpsetmask.o
	if [ "$(MAC)" = BMAUMAC ] ; then \
		$(AR) d ../libc.so fpstart0.o ; \
	fi

abi_lib:
	#
	# Note that "abi" is invoked with libc/object as current directory
	#
	-rm -rf shared
	mkdir shared
	cp `cat ../$(MACHINE)/abi_objects | grep -v "\#"` shared
	rm -f `cat ../$(MACHINE)/abi_objects | grep "^[^\.\#]" | sed 's/\.A/.o/'`
	#
	# create the shared portion of the library
	cd shared; \
		$(LD) -o ../../ld.so.1 -dy -G -e _rt_boot -h /usr/lib/ld.so.1 -ztext -zdefs -Bsymbolic `cat ../../$(MACHINE)/abi_objects | grep -v "\#"`
	#
	# figure out the correct ordering for all the archive modules
	mv cerror.o cerror.x
	mv fpstart0.o fpstart0.x
	mv getflth0.o getflth0.x
	mv getflts0.o getflts0.x
	mv fpsetmask.o fpsetmask.x
	-rm -f old_toupper.o old_tolower.o
	ls | grep '\.o$$' | xargs $(LORDER) | tsort >objlist
	mv cerror.x cerror.o
	mv fpstart0.x fpstart0.o
	mv getflth0.x getflth0.o
	mv getflts0.x getflts0.o
	mv fpsetmask.x fpsetmask.o
	#
	# build the archive with the modules in correct order.
	xargs $(AR) q ../libabi.so <objlist
	$(AR) q ../libabi.so cerror.o ../ld.so.1 \
		fpstart0.o getflth0.o getflts0.o fpsetmask.o
	if [ "$(MAC)" = BMAUMAC ] ; then \
		$(AR) d ../libabi.so fpstart0.o ; \
	fi

clean:
	-rm -f *.o
	-rm -f *.p
	-rm -f *.P
	-rm -f *.A
	-rm -f *.s
	-rm -f crt/_div.s crt/_rem.s
	-rm -f */*.o
	-rm -f */*.p
	-rm -f */*.P
	-rm -f */*.A

clobber: clean
