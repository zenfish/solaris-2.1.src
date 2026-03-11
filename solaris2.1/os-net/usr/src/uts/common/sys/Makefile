#
# Copyright (c) 1992 by Sun Microsystems, Inc.
#
#pragma	ident	"@(#)Makefile	1.41	92/08/20 SMI"
#
# uts/common/sys/Makefile
#
# include global definitions
include ../../../Makefile.master

HDRS=	\
acct.h        auxv.h        bitmap.h      bitmasks.h    buf.h		\
bufmod.h      byteorder.h   callo.h       cdump.h       class.h		\
cmn_err.h     conf.h        core.h        cpuvar.h      cred.h		\
crtctl.h      ddi.h         debug.h       des.h         dirent.h	\
disp.h        dki_lock.h    dki_lkinfo.h				\
dl.h          dlpi.h        dnlc.h        elf.h				\
elf_386.h     elf_M32.h     elf_SPARC.h   elftypes.h    elog.h		\
erec.h        err.h         errno.h       ertyp.h       ethernet.h	\
euc.h         eucioctl.h    exec.h        exechdr.h     fault.h		\
fbuf.h        fcntl.h       file.h        filio.h       flock.h		\
fsid.h        fstyp.h       gprof.h       hetero.h			\
idtab.h       iobuf.h       ioccom.h      ioctl.h       ipc.h		\
ioreq.h       jioctl.h      kmacct.h      kmem.h			\
kstat.h       ksynch.h      ldterm.h					\
lihdr.h       list.h        lock.h        lockfs.h	locking.h	\
log.h         lwp.h							\
map.h         mkdev.h       mman.h        mntent.h			\
mnttab.h      mode.h        mount.h       msacct.h      msg.h		\
mtio.h        netconfig.h   nserve.h	  open.h        param.h         \
pathconf.h    pathname.h    pfmod.h       pirec.h			\
poll.h        priocntl.h    prioinherit.h				\
proc.h        procset.h     proctl.h      protosw.h			\
prsystm.h     ptem.h        ptms.h        ptyvar.h      reboot.h	\
resource.h    rf_adv.h      rf_cirmgr.h   rf_comm.h			\
rf_debug.h    rf_messg.h    rf_sys.h      rt.h          rtpriocntl.h	\
rusage.h      sad.h         sd.h          select.h			\
sem.h         session.h     shm.h         siginfo.h     signal.h	\
sleepq.h      socket.h      socketvar.h   sockio.h			\
sockmod.h     stat.h        statfs.h      statvfs.h			\
stermio.h     stream.h      strlog.h      strmdep.h     stropts.h	\
strstat.h     strsubr.h     strtty.h      swap.h			\
syscall.h     sysconfig.h   sysinfo.h     sysmacros.h			\
systeminfo.h  systm.h       t_kuser.h     termio.h			\
termios.h     termiox.h     ticlts.h      ticots.h      ticotsord.h	\
tihdr.h       time.h        timeb.h       times.h       timod.h		\
tirdwr.h      tiuser.h      thread.h      ts.h				\
tspriocntl.h  ttcompat.h    ttold.h       tty.h         ttychars.h	\
ttydev.h      tuneable.h    turnstile.h   types.h       t_lock.h	\
uadmin.h      ucontext.h    uio.h         ulimit.h			\
un.h          unistd.h      user.h        ustat.h       utime.h		\
utsname.h     utssys.h      var.h         vfs.h				\
vfstab.h      vm.h          vmmac.h       vmmeter.h     vmparam.h	\
vmsystm.h     vnode.h       vtrace.h      wait.h

FSHDRS=	\
fifonode.h      hsfs_isospec.h  hsfs_node.h     hsfs_rrip.h	\
hsfs_spec.h     hsfs_susp.h     lofs_info.h     lofs_node.h	\
namenode.h      pc_dir.h					\
pc_fs.h         pc_label.h      pc_node.h       rf_acct.h	\
rf_vfs.h        snode.h         swapnode.h      tmp.h		\
tmpnode.h       ufs_fs.h        ufs_fsdir.h     ufs_inode.h	\
ufs_mount.h     ufs_quota.h     ufs_lockfs.h    ufs_filio.h	\
xnamnode.h

ROOTDIR=	$(ROOT)/usr/include/sys
ROOTDIRS=	$(ROOTDIR) $(ROOTDIR)/fs

ROOTHDRS= $(HDRS:%=$(ROOTDIR)/%)
ROOTFSHDRS= $(FSHDRS:%=$(ROOTDIR)/fs/%)

# install rules
$(ROOTDIR)/%: %
	$(INS.file)

$(ROOTDIR)/fs/%: fs/%
	$(INS.file)

.KEEP_STATE:

install_h: $(ROOTDIRS) $(ROOTHDRS) $(ROOTFSHDRS)

$(ROOTDIRS):
	$(INS.dir)
