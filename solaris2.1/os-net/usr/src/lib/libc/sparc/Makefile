#
#ident	"@(#)Makefile	1.35	92/07/21 SMI"
#
# Copyright (c) 1989,1991 by Sun Microsystems, Inc.
#
# lib/libc/sparc/Makefile
#
# This builds all objects needed for libc, including those derived
# from source under ../port.  crt0.o and friends belong to the compiler.
#
LIBRARY= libc.a
LIB_PIC= libc_pic.a
VERS=	 .1
M4=	 m4
CPP=	 /usr/lib/cpp

# objects are grouped by source directory, except for the few objects
# requiring special treatment in the ordering of the library.  These
# few are found in the FIRSTOBJS and LASTOBJS macros.

# local objects
#
STRETS= stret1.o stret2.o stret4.o

CRTOBJS= \
$(STRETS)	_ftou.o		_div.o		multiply.o	_rem.o \
umultiply.o	mul64.o		divrem64.o

FPOBJS= \
finite.o	fp_data.o	fpgetmask.o	fpgetrnd.o	fpgetsticky.o \
fpsetrnd.o	fpsetsticky.o	isnand.o	isnanf.o \
logb.o		scalb.o \
_Q_add.o	_Q_cmp.o	_Q_cmpe.o	_Q_div.o	_Q_dtoq.o \
_Q_fcc.o	_Q_get_rp_rd.o	_Q_itoq.o	_Q_mul.o	_Q_neg.o \
_Q_qtod.o	_Q_qtoi.o	_Q_qtos.o	_Q_qtou.o	_Q_sqrt.o \
_Q_stoq.o	_Q_sub.o	_Q_utoq.o	_Qfaddsub.o	_Qfcompare.o \
_Qfdiv.o	_Qfmul.o	_Qfpack.o	_Qfunpack.o	_Qfutility.o \
__floatprint.o	__flt_decim.o	__flt_rounds.o	__gconvert.o	__tbl_10_b.o \
__tbl_10_h.o	__tbl_10_s.o	__tbl_2_b.o	__tbl_2_h.o	__tbl_2_s.o \
__tbl_baselg.o	__tbl_fdq.o	__tbl_ntens.o	__tbl_tens.o	__x_power.o \
_base_il.o	_base_il4.o	_base_sup.o	_sprintf_sup.o	_unpack_dble.o \
decimal_bin.o	double_decim.o	econvert.o	file_decim.o	func_decim.o \
gconvert.o	ieee_globals.o	pack_float.o	qeconvert.o \
seconvert.o	string_decim.o	unpack_float.o \
_Q_ulltoq.o	_Q_lltoq.o	_Q_funpackllong.o

GENOBJS= \
_getsp.o      _hidden_dgettext.o	  abs.o         alloca.o      atof.o  \
ecvt.o        getctxt.o     ladd.o        lconstants.o  \
ldivide.o     lexp10.o      llog10.o      lmul.o        lshiftl.o  \
lsign.o       lsub.o        ltostr.o      makectxt.o    memcmp.o  \
memcpy.o      memmove.o	    memset.o      setjmp.o      sh_data.o  \
siginfolst.o  sigsetjmp.o   sparc_data.o  strcmp.o      strcpy.o  \
strlen.o      strncmp.o     strncpy.o     strtod.o      swapctxt.o

SYSOBJS= \
_nfssys.o      _rename.o      _sigaction.o  \
access.o  \
acct.o         adjtime.o      alarm.o        chdir.o        chmod.o  \
chown.o        chroot.o       close.o        creat.o        dup.o  \
execve.o       exit.o         fchdir.o       fchmod.o       fchown.o  \
fcntl.o        fork.o         fpathconf.o    fstat.o        fstatfs.o  \
fstatvfs.o     fsync.o                       getdents.o     getegid.o  \
geteuid.o      getgid.o       getgroups.o    getmsg.o  \
getpmsg.o      getppid.o      getrlimit.o    getuid.o       gtty.o  \
               ioctl.o        lchown.o       link.o         llseek.o \
lseek.o        lstat.o        memcntl.o      mincore.o      mkdir.o  \
mknod.o        mmap.o         modctl.o       mount.o        mprotect.o \
munmap.o       nice.o         open.o         pathconf.o     pause.o  \
pipe.o         poll.o         priocntlset.o  profil.o  \
pread.o        ptrace.o       pwrite.o \
putmsg.o       putpmsg.o      read.o         readlink.o  \
readv.o        rfsys.o        rmdir.o        sbrk.o         seteguid.o  \
setgid.o       setgroups.o    setpgrp.o      setrlimit.o    setsid.o  \
setuid.o       sigaction.o    sigaltstk.o                   sigpending.o  \
sigprocmsk.o   sigsendset.o   sigsuspend.o   stat.o         statfs.o  \
statvfs.o      stime.o        stty.o         symlink.o      sync.o  \
syscall.o      sysconfig.o    sysfs.o        sysinfo.o      syssun.o  \
time.o         times.o        uadmin.o       ucontext.o     ulimit.o  \
umask.o        umount.o       uname.o        unlink.o       ustat.o  \
utime.o        utssys.o       vfork.o        wait.o         waitid.o  \
write.o        writev.o       \
utimes.o       fchroot.o      vhangup.o      gettimeofday.o getitimer.o \
setitimer.o

# objects from source under ../port
# the last two objects in PORTGEN come from derived C source
# DYP added for libc routines that are ifdef'd YP.
#
PORTGEN= \
_ctype.o        _loc_data.o     _locale.o       _set_tab.o      _shrd_data.o  \
_xftw.o         a64l.o          abort.o                         assert.o  \
                                atoi.o          atol.o          bsearch.o  \
calloc.o                                        catgets.o       catopen.o  \
cfgetispeed.o   cfgetospeed.o   cfree.o         cfsetispeed.o   cfsetospeed.o  \
cftime.o        clock.o         closedir.o      colldata.o      crypt.o  \
csetlen.o 	ctime.o         ctypefcns.o     div.o		drand48.o  \
dup2.o          euclen.o        execvp.o        fattach.o       fdetach.o  \
ffs.o           fmtmsg.o        frexp.o         ftok.o          ftw.o \
gcvt.o          getcwd.o        getdate.o       getdate_data.o  getdate_gd.o  \
getenv.o        getgrnam.o      gethz.o         getlogin.o  \
getmntent.o     getnetgrent.o   getopt.o        getpw.o         getpwnam.o  \
getspent.o      getsubopt.o     gettxt.o        getusershell.o \
getwidth.o \
getut.o         getutx.o        getvfsent.o \
hsearch.o       import_def.o    initgroups.o  \
insque.o        isastream.o     isatty.o        l64a.o  \
lckpwdf.o       ldexp.o         lfind.o         loadtab.o \
localeconv.o    lsearch.o  \
madvise.o       malloc.o        mbstowcs.o      mbtowc.o        memalign.o \
memccpy.o       memchr.o                                        \
mkdev.o         mkfifo.o        mktemp.o        mkstemp.o       mlock.o \
mlockall.o  \
modf.o          modff.o         mon.o           msync.o         munlock.o  \
munlockall.o    ndbm.o \
nftw.o          nl_langinfo.o   \
opendir.o       opt_data.o      perror.o   \
plock.o		priocntl.o      psiginfo.o \
psignal.o       pt.o            putenv.o        putpwent.o      qsort.o  \
raise.o         rand.o          readdir.o       realpath.o      rename.o  \
rewinddir.o     scrwidth.o	seekdir.o       select.o        setlocale.o \
sigflag.o	siglist.o	signal.o \
sigsend.o       sigsetops.o     sleep.o         ssignal.o  \
str2id.o        str2sig.o       strcat.o        strchr.o        settimeofday.o \
                strcspn.o       strdup.o        strerror.o      strftime.o  \
stricmp.o       strncat.o                                       strpbrk.o  \
strrchr.o       strsignal.o     strspn.o        strstr.o        strtok.o  \
strtol.o        strtoul.o       strxfrm.o       swab.o          swapctl.o  \
sysconf.o       syslog.o        tcdrain.o       tcflow.o        tcflush.o  \
tcgetattr.o     tcgetpgrp.o     tcgetsid.o      tcsendbreak.o   tcsetattr.o  \
tcsetpgrp.o     tell.o          telldir.o       tfind.o         time_comm.o  \
time_data.o     time_gdata.o    tolower.o       toupper.o       truncate.o  \
tsearch.o       ttyname.o       ttyslot.o       valloc.o        waitpid.o  \
wcstombs.o      wctomb.o        \
errlst.o        new_list.o      nsparse.o \
wisprint.o      xgetwidth.o     wdata.o         yp_stubs.o  \
atoll.o		lltostr.o	_ftoull.o	watoll.o \
_ftoll.o	llabs.o		lldiv.o		strtoll.o \
strtoull.o

# GENTXTS = portable source unused because of sparc-specific source, see TXTS
GENTXTS= \
abs.c     atof.c    ecvt.c     memcmp.c   memcpy.c  memmove.c	memset.c  \
strcmp.c  strcpy.c  strlen.c  strncmp.c  strncpy.c  strtod.c

PORTPRINT= \
doprnt.o  fprintf.o  printf.o  sprintf.o  vfprintf.o  vprintf.o  vsprintf.o

PORTSTDIO= \
_filbuf.o   _findbuf.o  _flsbuf.o   _wrtchk.o   clearerr.o  \
ctermid.o   cuserid.o   data.o      doscan.o    fdopen.o    feof.o  \
ferror.o    fgetc.o     fgets.o     fileno.o    flush.o     fopen.o  \
fpos.o      fputc.o     fputs.o     fread.o     fseek.o     ftell.o  \
fwrite.o    getc.o      getchar.o   getpass.o   gets.o      getw.o  \
popen.o     putc.o      putchar.o   puts.o      putw.o  \
rewind.o    scanf.o     setbuf.o    setvbuf.o   system.o    tempnam.o  \
tmpfile.o   tmpnam.o    ungetc.o

PORTSYS= \
execl.o   execle.o  execv.o   lockf.o   msgsys.o  nfssys.o  \
semsys.o  shmsys.o

# XXX - Note: the lists of FIRSTOBJS and LASTOBJS are taken directly
#	from the original AT&T source makefile. This ordering might
#	not have made any sense for a 3b2 and it is even less likely
#	to make sense for SunOS/sparc. The lists are maintained (for
#	now) to maintain the mechanism. One should also consider that
#	the ordering which might optimize search time for a static
#	archive probably has no relationship to the ordering which
#	will minimize memory usage for a dynamic library.
FIRSTOBJS= atexit.o
MOSTOBJS= $(CRTOBJS) $(GENOBJS) $(FPOBJS) $(SYSOBJS) \
	$(PORTGEN) $(PORTPRINT) $(PORTSTDIO) $(PORTSYS)
LASTOBJS= fpsetmask.o kill.o getpid.o cerror.o cuexit.o

OBJECTS= $(FIRSTOBJS) $(MOSTOBJS) $(LASTOBJS)


# libc build rules
objs/%.o profs/%.o pics/%.o: crt/%.c
	$(COMPILE.c) -o $@ $<
	$(POST_PROCESS_O)

objs/%.o profs/%.o pics/%.o: crt/%.s
	$(BUILD.s)
	$(POST_PROCESS_O)

objs/%.o profs/%.o pics/%.o: gen/%.c
	$(COMPILE.c) -o $@ $<
	$(POST_PROCESS_O)

objs/%.o profs/%.o pics/%.o: gen/%.s
	$(BUILD.s)
	$(POST_PROCESS_O)

objs/%.o profs/%.o pics/%.o: fp/%.c
	$(COMPILE.c) -o $@ $<
	$(POST_PROCESS_O)

objs/%.o profs/%.o pics/%.o: fp/%.s
	$(BUILD.s)
	$(POST_PROCESS_O)

objs/%.o profs/%.o pics/%.o: sys/%.c
	$(COMPILE.c) -o $@ $<
	$(POST_PROCESS_O)

objs/%.o profs/%.o pics/%.o: sys/%.s
	$(BUILD.s)
	$(POST_PROCESS_O)
#
# libc build rules for objects built from "portable" source in ../port
objs/%.o profs/%.o pics/%.o %.o: ../port/gen/%.c
	$(COMPILE.c) -o $@ $<
	$(POST_PROCESS_O)

objs/%.o profs/%.o pics/%.o: ../port/print/%.c
	$(COMPILE.c) -o $@ $<
	$(POST_PROCESS_O)

objs/%.o profs/%.o pics/%.o: ../port/stdio/%.c
	$(COMPILE.c) -o $@ $<
	$(POST_PROCESS_O)

objs/%.o profs/%.o pics/%.o: ../port/sys/%.c
	$(COMPILE.c) -o $@ $<
	$(POST_PROCESS_O)

# include common library definitions
include ../../Makefile.lib

CPPFLAGS= -Dsparc -Iinc -I../inc $(RTLDINC) $(CPPFLAGS.master)
ASDEFS=   -D__STDC__ -D_ASM $(CPPFLAGS)
ASFLAGS=  -P $(ASDEFS)
DYNFLAGS += -e __rtboot
LDLIBS=  -ldl

BUILD.s=  $(AS) $(ASFLAGS) $< -o $@

# libc method of building an archive, using AT&T ordering
BUILD.AR= $(RM) $@ ; \
	$(AR) q $@ $(FIRSTOBJS:%=$(DIR)/%) && \
	$(AR) q $@ `$(LORDER) $(MOSTOBJS:%=$(DIR)/%)| $(TSORT)` && \
	$(AR) q $@ $(LASTOBJS:%=$(DIR)/%)

# extra files for the clean target
CLEANFILES= crt/_div.s crt/_rem.s crt/_rtld.s ../port/gen/errlst.c ../port/gen/new_list.c 

# the TXTS macro is used for NSE bootstrapping.
TXTS=	inc/SYS.h inc/PIC.h ../port/port.mk $(GENTXTS:%=../port/gen/%)

# list of C source for lint
SRCS= \
gen/atof.c        gen/getctxt.c     gen/ecvt.c	\
gen/lconstants.c  gen/ldivide.c     gen/lexp10.c      gen/llog10.c  \
gen/lmul.c        gen/ltostr.c      gen/makectxt.c    \
gen/sh_data.c     gen/siginfolst.c  gen/sigsetjmp.c   gen/strtod.c  \
gen/swapctxt.c  \
sys/sigaction.c  sys/_signal.c  \
$(PORTGEN:%.o=../port/gen/%.c)      $(PORTPRINT:%.o=../port/print/%.c)  \
$(PORTSTDIO:%.o=../port/stdio/%.c)  $(PORTSYS:%.o=../port/sys/%.c)  \
../port/gen/atexit.c

# conditional assignments
$(DYNLIB) $(LIB_PIC):= CRTOBJS += _rtbootld.o
pics/%.o:=  ASFLAGS += -K pic

# Files in fp subdirectory which need base.il inline template
IL=	_base_sup.o	decimal_bin.o	double_decim.o	__floatprint.o \
	__gconvert.o	__tbl_fdq.o	__x_power.o
$(IL:%=objs/%) $(IL:%=pics/%) $(IL:%=profs/%) := CFLAGS += fp/base.il

objs/mul64.o pics/mul64.o profs/mul64.o := CFLAGS += crt/mul64.il

.KEEP_STATE:

all: $(TXTS) $(LIBS) $(PLIB) $(LIB_PIC)

$(LINTLIB):= SRCS=llib-lc
$(LINTLIB):= LINTFLAGS=-nvx
$(LINTLIB):= TARGET_ARCH=

# object files that depend on inline template.
$(IL:%=objs/%) $(IL:%=pics/%) $(IL:%=profs/%): fp/base.il
objs/mul64.o pics/mul64.o profs/mul64.o: crt/mul64.il

# include common library targets
include ../../Makefile.targ

$(LIB_PIC) := DIR = pics
$(LIB_PIC): pics $$(PICS)
	$(BUILD.AR)
	$(POST_PROCESS_A)


# special cases
$(STRETS:%=objs/%) \
$(STRETS:%=profs/%) \
$(STRETS:%=pics/%): crt/stret.s
	$(AS) $(ASFLAGS) -DSTRET$(@F:stret%.o=%) crt/stret.s -o $@
	$(POST_PROCESS_O)

crt/_div.s:	crt/divrem.m4.s
	$(M4) -DANSWER=quotient crt/divrem.m4.s > $@

crt/_rem.s:	crt/divrem.m4.s
	$(M4) -DANSWER=remainder crt/divrem.m4.s > $@

crt/_rtbootld.s:	crt/_rtboot.s crt/_rtld.c
	$(CC) $(CPPFLAGS) -O -S crt/_rtld.c -o crt/_rtld.s
	$(CAT) crt/_rtboot.s crt/_rtld.s > $@
	$(RM) crt/_rtld.s

# derived C source and related explicit dependencies
#
../port/gen/errlst.c + \
../port/gen/new_list.c: ../port/gen/errlist ../port/gen/errlist.awk
	cd ../port/gen; pwd; $(AWK) -f errlist.awk < errlist

objs/errlst.o \
pics/errlst.o \
profs/errlst.o: ../port/gen/errlst.c

objs/new_list.o \
pics/new_list.o \
profs/new_list.o: ../port/gen/new_list.c

# explicit dependency for the NSE, needed because the build from
# above does not use the all target.
$(LIBRARY): $(TXTS)
