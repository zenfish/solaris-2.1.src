/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)sysent.c	1.40	92/08/07 SMI"	/* SVr4.0 1.51	*/

#include "sys/param.h"
#include "sys/types.h"
#include "sys/systm.h"

/*
 * This table is the switch used to transfer to the appropriate
 * routine for processing a system call.  Each row contains the
 * number of arguments expected, a switch that tells systrap()
 * in trap.c whether a setjmp() is not necessary, and a pointer
 * to the routine.
 */

int	access(), alarm(), auditsys(), brk();
int	chdir(), chmod(), chown(), chroot();
int	close(), creat(), dup(), exec(), exece(), fcntl(), fork(), fork1();
int	fstat(), fsync(), getgid(), getpid(), getuid(), gtime(), gtty();
int	ioctl(), kill(), link(), lseek(), mknod();
int	mount(), msgsys(), nice(), nosys(), nullsys(), open();
int	pause(), pipe(), profil(), pread(), pwrite(), read();
int	rename(), rexit();
int	semsys(), setgid(), setpgrp(), setuid(), shmsys();
int	ssig(), sigprocmask(), sigsuspend(), sigaltstack();
int	sigaction(), sigpending(), sigwait(), setcontext();
int	stat(), stime(), stty(), syssync(), sysacct(), times(), ulimit();
int	getrlimit(), setrlimit();
int	umask(), umount(), unlink(), utime(), utssys(), wait(), write();
int	readv(), writev();
int	rmdir(), mkdir(), getdents(), statfs(), fstatfs();
int	sysfs(), getmsg(), poll(), putmsg(), uadmin();
int	lstat(), symlink(), readlink();
int	setgroups(), getgroups(), fchdir(), fchown(), fchmod();
int	statvfs(), fstatvfs();
int	llseek();

int	priocntlsys();
int	waitsys();
int	sigsendsys();
int	mincore(), smmap(), mprotect(), munmap();
int	vfork();
int	xstat(), lxstat(), fxstat();
int	xmknod();
int	uname(), lchown();
int	getpmsg(), putpmsg();
int	memcntl();
int	sysconfig();
int	adjtime();
int	systeminfo();
int	setegid(), seteuid();

int	syslwp_create(), syslwp_exit(), syslwp_suspend();
int	syslwp_continue(), lwp_info(), lwp_kill(), lwp_self();
int	yield(), lwp_wait(), lwp_setprivate(), lwp_getprivate();

int	lwp_mutex_lock(), lwp_mutex_unlock();
int	lwp_sema_v(), lwp_sema_p();
int	lwp_cond_wait(), lwp_cond_signal(), lwp_cond_broadcast();

int	pathconf(), fpathconf();

/*
 *	++++++++++++++++++++++++
 *	++  SunOS4.1 Buyback  ++
 *	++++++++++++++++++++++++
 *
 *	fchroot, utimes, vhangup, gettimeofday
 */

int	fchroot();
int	utimes();
int	vhangup();
int	gettimeofday();
int	getitimer(), setitimer();
#ifdef	TRACE
int	vtrace();
#endif

#ifdef MEGA
int	uexch();
#endif /* MEGA */

int	modctl();


#define	LOCK NULL

struct sysent sysent[] =
{
	0, 0, nosys, LOCK,		/*  0 (was indir) */
	1, 0, rexit, LOCK,		/*  1 = exit */
	0, 0, fork, LOCK,		/*  2 = fork */
	3, ASYNC | IOSYS, read, LOCK,	/*  3 = read */
	3, ASYNC | IOSYS, write, LOCK,	/*  4 = write */
	3, 0, open, LOCK,		/*  5 = open */
	1, 0, close, LOCK,		/*  6 = close */
	0, 0, wait, LOCK,		/*  7 = wait */
	2, 0, creat, LOCK,		/*  8 = creat */
	2, 0, link, LOCK,		/*  9 = link */
	1, 0, unlink, LOCK,		/* 10 = unlink */
	2, 0, exec, LOCK,		/* 11 = exec */
	1, 0, chdir, LOCK,		/* 12 = chdir */
	0, 0, gtime, LOCK,		/* 13 = time */
	3, 0, mknod, LOCK,		/* 14 = mknod */
	2, 0, chmod, LOCK,		/* 15 = chmod */
	3, 0, chown, LOCK,		/* 16 = chown */
	1, 0, brk, LOCK,		/* 17 = brk */
	2, 0, stat, LOCK,		/* 18 = stat */
	3, 0, lseek, LOCK,		/* 19 = lseek */
	0, 0, getpid, LOCK,		/* 20 = getpid */
	6, 0, mount, LOCK,		/* 21 = mount */
	1, 0, umount, LOCK,		/* 22 = umount */
	1, 0, setuid, LOCK,		/* 23 = setuid */
	0, 0, getuid, LOCK,		/* 24 = getuid */
	1, 0, stime, LOCK,		/* 25 = stime */
	0, 0, nosys, LOCK,		/* 26 (was ptrace) */
	1, 0, alarm, LOCK,		/* 27 = alarm */
	2, 0, fstat, LOCK,		/* 28 = fstat */
	0, 0, pause, LOCK,		/* 29 = pause */
	2, 0, utime, LOCK,		/* 30 = utime */
	2, 0, stty, LOCK,		/* 31 = stty */
	2, 0, gtty, LOCK,		/* 32 = gtty */
	2, 0, access, LOCK,		/* 33 = access */
	1, 0, nice, LOCK,		/* 34 = nice */
	4, 0, statfs, LOCK,		/* 35 = statfs */
	0, 0, syssync, LOCK,		/* 36 = sync */
	2, 0, kill, LOCK,		/* 37 = kill */
	4, 0, fstatfs, LOCK,		/* 38 = fstatfs */
	3, 0, setpgrp, LOCK,		/* 39 = setpgrp */
	0, 0, nosys, LOCK,		/* 40 (was cxenix) */
	1, 0, dup, LOCK,		/* 41 = dup */
	0, 0, pipe, LOCK,		/* 42 = pipe */
	1, 0, times, LOCK,		/* 43 = times */
	4, 0, profil, LOCK,		/* 44 = prof */
	0, 0, nosys, LOCK,		/* 45  (was proc lock) */
	1, 0, setgid, LOCK,		/* 46 = setgid */
	0, 0, getgid, LOCK,		/* 47 = getgid */
	2, 0, ssig, LOCK,		/* 48 = sig */
	0, 0, nosys, LOCK,		/* 49 (was msgsys; now loadable) */
	0, 0, nosys, LOCK,		/* 50 (was sys3b) */
	0, 0, nosys, LOCK,		/* 51 (was sysacct; now loadable) */
	0, 0, nosys, LOCK,		/* 52 (was shmsys; now loadable) */
	0, 0, nosys, LOCK,		/* 53 (was semsys; now loadable) */
	3, 0, ioctl, LOCK,		/* 54 = ioctl */
	3, 0, uadmin, LOCK,		/* 55 = uadmin */
#ifdef MEGA
	3, 0, uexch, LOCK,		/* 56 = uexch */
#else
	0, 0, nosys, LOCK,		/* 56 */
#endif /* MEGA */
	4, 0, utssys, LOCK,		/* 57 = utssys */
	1, 0, fsync, LOCK,		/* 58 = fsync */
	3, 0, exece, LOCK,		/* 59 = exece */
	1, 0, umask, LOCK,		/* 60 = umask */
	1, 0, chroot, LOCK,		/* 61 = chroot */
	3, 0, fcntl, LOCK,		/* 62 = fcntl */
	2, 0, ulimit, LOCK,		/* 63 = ulimit */

	/*
	 * The following 6 entries were reserved for the UNIX PC.
	 */
	0, 0, nosys, LOCK,		/* 64 = nosys */
	0, 0, nosys, LOCK,		/* 65 = nosys */
	0, 0, nosys, LOCK,		/* 66 = nosys */
	0, 0, nosys, LOCK,		/* 67 = file locking call */
	0, 0, nosys, LOCK,		/* 68 = local system calls */
	0, 0, nosys, LOCK,		/* 69 = inode open */

	0, 0, nosys, LOCK,		/* 70 (was advfs) */
	0, 0, nosys, LOCK,		/* 71 (was unadvfs) */
	0, 0, nosys, LOCK,		/* 72 (was notused) */
	0, 0, nosys, LOCK,		/* 73 (was notused) */
	0, 0, nosys, LOCK,		/* 74 (was rfstart) */
	0, 0, nosys, LOCK,		/* 75 (was sigret (SunOS)) */
	0, 0, nosys, LOCK,		/* 76 (was rdebug) */
	0, 0, nosys, LOCK,		/* 77 (was rfstop) */
	0, 0, nosys, LOCK,		/* 78 (was rfsys) */
	1, 0, rmdir, LOCK,		/* 79 = rmdir */
	2, 0, mkdir, LOCK,		/* 80 = mkdir */
	3, 0, getdents, LOCK,		/* 81 = getdents */
	0, 0, nosys, LOCK,		/* 82 (was libattach) */
	0, 0, nosys, LOCK,		/* 83 (was libdetach) */
	3, 0, sysfs, LOCK,		/* 84 = sysfs */
	4, 0, getmsg, LOCK,		/* 85 = getmsg */
	4, 0, putmsg, LOCK,		/* 86 = putmsg */
	3, 0, poll, LOCK,		/* 87 = poll */
	2, 0, lstat, LOCK,		/* 88 = lstat */
	2, 0, symlink, LOCK,		/* 89 = symlink */
	3, 0, readlink, LOCK,		/* 90 = readlink */
	2, 0, setgroups, LOCK,		/* 91 = setgroups */
	2, 0, getgroups, LOCK,		/* 92 = getgroups */
	2, 0, fchmod, LOCK,		/* 93 = fchmod */
	3, 0, fchown, LOCK,		/* 94 = fchown */
	3, 0, sigprocmask, LOCK,	/* 95 = sigprocmask */
	1, 0, sigsuspend, LOCK,		/* 96 = sigsuspend */
	2, 0, sigaltstack, LOCK,	/* 97 = sigaltstack  */
	3, 0, sigaction, LOCK,		/* 98 = sigaction */
	2, 0, sigpending, LOCK,		/* 99 = sigpending */
	2, 0, setcontext, LOCK,		/* 100 = setcontext */
	0, 0, nosys, LOCK,		/* 101 (was evsys) */
	0, 0, nosys, LOCK,		/* 102 (was evtrapret) */
	2, 0, statvfs, LOCK,		/* 103 = statvfs */
	2, 0, fstatvfs, LOCK,		/* 104 = fstatvfs */
	0, 0, nosys, LOCK,		/* 105 = not used */
	0, 0, nosys, LOCK,		/* 106 (was nfssys; now loadable) */
	4, 0, waitsys, LOCK,		/* 107 = waitset */
	2, 0, sigsendsys, LOCK,		/* 108 = sigsendset */
	0, 0, nosys, LOCK,		/* 109 = was hrtsys */
	0, 0, nosys, LOCK,		/* 110 = was acancel */
	0, 0, nosys, LOCK,		/* 111 = was async */
	4, 0, priocntlsys, LOCK,	/* 112 = priocntlsys */
	2, 0, pathconf, LOCK,		/* 113 = pathconf */
	3, 0, mincore, LOCK,		/* 114 = mincore */
	6, 0, smmap, LOCK,		/* 115 = mmap */
	3, 0, mprotect, LOCK,		/* 116 = mprotect */
	2, 0, munmap, LOCK,		/* 117 = munmap */
	2, 0, fpathconf, LOCK,		/* 118 = fpathconf */
	0, 0, vfork, LOCK,		/* 119 = vfork */
	1, 0, fchdir, LOCK,		/* 120 = fchdir */
	3, 0, readv, LOCK,		/* 121 = readv */
	3, 0, writev, LOCK,		/* 122 = writev */
	3, 0, xstat, LOCK,		/* 123 = xstat expanded stat */
	3, 0, lxstat, LOCK,		/*
					 * 124 = lxstat expanded symbolic
					 * link stat
					 */
	3, 0, fxstat, LOCK,		/* 125 = fxstat expanded fd stat */
	4, 0, xmknod, LOCK,		/* 126 = xmknod for dev_t expansion */
	0, 0, nosys, LOCK,		/* 127 = was clocal */
	2, 0, setrlimit, LOCK,		/* 128 = setrlimit */
	2, 0, getrlimit, LOCK,		/* 129 = getrlimit */
	3, 0, lchown, LOCK,		/* 130 = lchown */
	6, 0, memcntl, LOCK,		/* 131 = memcntl */
	5, 0, getpmsg, LOCK,		/* 132 = getpmsg */
	5, 0, putpmsg, LOCK,		/* 133 = putpmsg */
	2, 0, rename, LOCK,		/* 134 = rename */
	1, 0, uname, LOCK,		/* 135 = uname */
	1, 0, setegid, LOCK,		/* 136 = setegid */
	1, 0, sysconfig, LOCK,		/* 137 = sysconfig */
	2, 0, adjtime, LOCK,		/* 138 = adjtime */
	3, 0, systeminfo, LOCK,		/* 139 = systeminfo */
	0, 0, nosys, LOCK,		/* 140 = reserved */
	1, 0, seteuid, LOCK,		/* 141 = seteuid */
#ifdef	TRACE
	3, 0, vtrace, LOCK,		/* 142 = vtrace */
#else
	0, 0, nosys, LOCK,		/* 142 = reserved */
#endif	/* TRACE */
	0, 0, fork1, LOCK,		/* 143 = fork1 */
	1, 0, sigwait, LOCK,		/* 144 = sigwait */
	1, 0, lwp_info, LOCK,		/* 145 = lwp_info */
	0, 0, yield, LOCK,		/* 146 = yield */
	1, 0, lwp_sema_p, LOCK,		/* 147 = lwp_sema_p */
	1, 0, lwp_sema_v, LOCK,		/* 148 = lwp_sema_v */
	0, 0, nosys, LOCK,		/* 149 = reserved */
	0, 0, nosys, LOCK,		/* 150 = reserved */
	0, 0, nosys, LOCK,		/* 151 = reserved */
	4, 0, modctl, LOCK,		/* 152 = modctl */
	1, 0, fchroot, LOCK,		/* 153 = fchroot */
	2, 0, utimes, LOCK,		/* 154 = utimes */
	0, 0, vhangup, LOCK,		/* 155 = vhangup */
	1, 0, gettimeofday, LOCK,	/* 156 = gettimeofday */
	2, 0, getitimer, LOCK,		/* 157 = getitimer */
	3, 0, setitimer, LOCK,		/* 158 = setitimer */
	2, 0, syslwp_create, LOCK,	/* 159 = lwp_create */
	0, 0, syslwp_exit, LOCK,	/* 160 = lwp_exit */
	1, 0, syslwp_suspend, LOCK,	/* 161 = lwp_stop */
	1, 0, syslwp_continue, LOCK,	/* 162 = lwp_continue */
	2, 0, lwp_kill, LOCK,		/* 163 = lwp_kill */
	0, 0, lwp_self, LOCK,		/* 164 = lwp_get_id */
	1, 0, lwp_setprivate, LOCK,	/* 165 = lwp_setprivate */
	0, 0, lwp_getprivate, LOCK,	/* 166 = lwp_getprivate */
	2, 0, lwp_wait, LOCK,		/* 167 = lwp_wait */
	1, 0, lwp_mutex_unlock, LOCK,	/* 168 = lwp_mutex_unlock */
	1, 0, lwp_mutex_lock, LOCK,	/* 169 = lwp_mutex_lock */
	3, 0, lwp_cond_wait, LOCK,	/* 170 = lwp_cond_wait */
	1, 0, lwp_cond_signal, LOCK,	/* 171 = lwp_cond_signal */
	1, 0, lwp_cond_broadcast, LOCK,	/* 172 = lwp_cond_broadcast */
	4, ASYNC | IOSYS, pread, LOCK,	/* 173 = pread */
	4, ASYNC | IOSYS, pwrite, LOCK,	/* 174 = = pwrite  */
	/* Note that long long offset counts is two arguments */
	4, 0, llseek, LOCK,		/* 175 = llseek */
	0, 0, nosys, LOCK,		/* 176 = reserved loadable syscalls */
	0, 0, nosys, LOCK,		/* 177 = reserved loadable syscalls */
	0, 0, nosys, LOCK,		/* 178 = reserved loadable syscalls */
	0, 0, nosys, LOCK,		/* 179 = reserved loadable syscalls */
	0, 0, nosys, LOCK,		/* 180 = reserved loadable syscalls */
	0, 0, nosys, LOCK,		/* 181 = reserved loadable syscalls */
	0, 0, nosys, LOCK,		/* 182 = reserved loadable syscalls */
	0, 0, nosys, LOCK,		/* 183 = reserved loadable syscalls */
	0, 0, nosys, LOCK,		/* 184 = reserved loadable syscalls */
	0, 0, nosys, LOCK,		/* 185 = reserved loadable syscalls */
	0, 0, nosys, LOCK		/* 186 = reserved loadable auditsys */
};

unsigned sysentsize = sizeof (sysent)/ sizeof (struct sysent);

#if 0
/*
 * In lieu of syscalls.c in SunOS...
 */
char *syscallnames[] = {
	"nosys",
	"rexit",
	"fork",
	"read",
	"write",
	"open",
	"close",
	"wait",
	"creat",
	"link",
	"unlink",
	"exec",
	"chdir",
	"gtime",
	"mknod",
	"chmod",
	"chown",
	"brk",
	"stat",
	"lseek",
	"getpid",
	"mount",
	"umount",
	"setuid",
	"getuid",
	"stime",
	"nosys",
	"alarm",
	"fstat",
	"pause",
	"utime",
	"stty",
	"gtty",
	"access",
	"nice",
	"statfs",
	"syssync",
	"kill",
	"fstatfs",
	"setpgrp",
	"nosys",
	"dup",
	"pipe",
	"times",
	"profil",
	"lock_mem",
	"setgid",
	"getgid",
	"ssig",
	"msgsys",
	"nosys",
	"sysacct",
	"shmsys",
	"semsys",
	"ioctl",
	"uadmin",
#ifdef MEGA
	"uexch",
#else
	"nosys",
#endif /* MEGA */
	"utssys",
	"fsync",
	"exece",
	"umask",
	"chroot",
	"fcntl",
	"ulimit",
	"nosys",
	"nosys",
	"nosys",
	"nosys",
	"nosys",
	"nosys",
	"nosys",
	"nosys",
	"nosys",
	"nosys",
	"nosys",
	"nosys",
	"nosys",
	"nosys",
	"rfsys",
	"rmdir",
	"mkdir",
	"getdents",
	"nosys",
	"nosys",
	"sysfs",
	"getmsg",
	"putmsg",
	"poll",
	"lstat",
	"symlink",
	"readlink",
	"setgroups",
	"getgroups",
	"fchmod",
	"fchown",
	"sigprocmask",
	"sigsuspend",
	"sigaltstack",
	"sigaction",
	"sigpending",
	"setcontext",
	"nosys",
	"nosys",
	"statvfs",
	"fstatvfs",
	"nosys",
	"nfssys",
	"waitsys",
	"sigsendsys",
	"nosys",
	"nosys",
	"nosys",
	"priocntlsys",
	"pathconf",
	"mincore",
	"mmap",
	"mprotect",
	"munmap",
	"fpathconf",
	"vfork",
	"fchdir",
	"readv",
	"writev",
	"xstat",
	"lxstat",
	"fxstat",
	"xmknod",
	"nosys",
	"setrlimit",
	"getrlimit",
	"lchown",
	"memcntl",
	"getpmsg",
	"putpmsg",
	"rename",
	"uname",
	"setegid",
	"sysconfig",
	"adjtime",
	"systeminfo",
	"nosys",
	"seteuid",
#ifdef	TRACE
	"vtrace",
#else
	"nosys",
#endif
	"fork1",
	"sigwait",
	"lwp_info",
	"yield",
	"lwp_sema_p",
	"lwp_sema_v",
	"nosys",
	"nosys",
	"nosys",
	"modctl",
	"fchroot",
	"utimes",
	"vhangup",
	"gettimeofday",
	"getitimer",
	"setitimer",
	"syslwp_create",
	"syslwp_exit",
	"syslwp_suspend",
	"syslwp_continue",
	"lwp_kill",
	"lwp_self",
	"lwp_setprivate",
	"lwp_getprivate",
	"lwp_wait",
	"lwp_mutex_unlock",
	"lwp_mutex_lock",
	"lwp_cond_wait",
	"lwp_cond_signal",
	"lwp_cond_broadcast",
	"pread",
	"pwrite",
	"llseek",
	"nosys",
	"nosys",
	"nosys",
	"nosys",
	"nosys",
	"nosys",
	"nosys",
	"nosys",
	"nosys",
	"nosys",
	"auditsys",
};
#else
/*
 * Space allocated and initialized in mod_setup().
 */
char **syscallnames;
#endif
