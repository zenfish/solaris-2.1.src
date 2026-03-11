#
#ident	"@(#)Makefile	1.22	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#
#
# head/Makefile
#
# include global definitions
include ../Makefile.master

HDRS=	\
alloca.h     ar.h         archives.h   assert.h     cpio.h       \
crypt.h      ctype.h      deflt.h      devmgmt.h    dial.h       dirent.h     \
dlfcn.h      elf.h        errno.h      euc.h        fatal.h      fcntl.h      \
float.h      fmtmsg.h     ftw.h        getwidth.h   grp.h        ieeefp.h     \
langinfo.h   lastlog.h    libelf.h     libgenIO.h   limits.h     linenum.h    \
link.h       listen.h     locale.h     macros.h     malloc.h     memory.h     \
mon.h        mp.h         nan.h        ndbm.h       netconfig.h  netdb.h      \
netdir.h     nl_types.h   nlist.h      nsaddr.h     nserve.h     nsswitch.h   \
pkgdev.h     \
pkginfo.h    pkglocs.h    pkgstrct.h   pkgtrans.h   pn.h         poll.h       \
prof.h       pw.h         pwd.h        regexp.h     resolv.h     rje.h        \
sac.h        search.h     setjmp.h     sgtty.h      shadow.h     siginfo.h    \
signal.h     std.h        stdarg.h     stddef.h     stdio.h      \
stdlib.h     storclass.h  string.h     stropts.h    sum.h        syslog.h     \
syms.h       table.h      \
tar.h        termio.h     termios.h    time.h       tiuser.h     tzfile.h     \
ucontext.h   ulimit.h     unistd.h     userdefs.h   ustat.h      utime.h      \
utmp.h       utmpx.h      valtools.h   values.h     varargs.h    wait.h       \
wctype.h     widec.h

ARPAHDRS= ftp.h	 inet.h		nameser.h	telnet.h	tftp.h

RPCSVCHDRS=  \
dbm.h        rstat.h      rwall.h      yp_prot.h  ypupd.h      mount.h    \
rusers.h     spray.h      ypclnt.h   nis_tags.h   nis_callback.h nis.h  \
nislib.h     nis_cache.h  nis_db.h   nfs_prot.h   rquota.h \
nlm_prot.h   klm_prot.h   rex.h      sm_inter.h   \
bootparam.h  bootparam_prot.h


# XXX note: yp_prot.h cannot be derived from yp.x

RPCSVCPROTS= \
nis.x        nis_object.x  nis_callback.x nis_cache.x nfs_prot.x \
mount.x      rquota.x      rusers.x       nlm_prot.x  klm_prot.x \
rwall.x      spray.x	   rex.x          sm_inter.x  bootparam_prot.x \
rstat.x      yp.x

PROTOHDRS=   dumprestore.h routed.h rwhod.h timed.h

ROOTHDRS= $(HDRS:%=$(ROOT)/usr/include/%)  \
	$(ARPAHDRS:%=$(ROOT)/usr/include/arpa/%)  \
	$(RPCSVCHDRS:%=$(ROOT)/usr/include/rpcsvc/%)  \
	$(RPCSVCPROTS:%=$(ROOT)/usr/include/rpcsvc/%)  \
	$(PROTOHDRS:%=$(ROOT)/usr/include/protocols/%)

DIRS= arpa rpcsvc protocols
ROOTDIRS= $(DIRS:%=$(ROOT)/usr/include/%)

# install rules

$(ROOT)/usr/include/protocols/%: protocols/%
	$(INS.file)

$(ROOT)/usr/include/rpcsvc/%: rpcsvc/%
	$(INS.file)

$(ROOT)/usr/include/arpa/%: arpa/%
	$(INS.file)

$(ROOT)/usr/include/%: %
	$(INS.file)

.KEEP_STATE:

install_h: $(ROOTDIRS) $(ROOTHDRS)

$(ROOTDIRS):
	$(INS.dir)

# rare explicit dependency required by the NSE

$(ROOT)/usr/include/rpcsvc/nis.h: rpcsvc/nis.x
	$(RM) $@
	$(RPCGEN) -C -h rpcsvc/nis.x |\
	sed -e '/EDIT_START/,$$ d' > $@
	$(CH)chmod $(FILEMODE) $@
	$(CH)$(CHGRP) $(GROUP) $@
	$(CH)$(CHOWN) $(OWNER) $@

$(ROOT)/usr/include/rpcsvc/nis_callback.h: rpcsvc/nis_callback.x
	$(RM) $@
	$(RPCGEN) -C -h rpcsvc/nis_callback.x -o $@
	$(CH)chmod $(FILEMODE) $@
	$(CH)$(CHGRP) $(GROUP) $@
	$(CH)$(CHOWN) $(OWNER) $@

$(ROOT)/usr/include/rpcsvc/nis_cache.h: rpcsvc/nis_cache.x
	$(RM) $@
	$(RPCGEN) -C -h rpcsvc/nis_cache.x -o $@
	$(CH)chmod $(FILEMODE) $@
	$(CH)$(CHGRP) $(GROUP) $@
	$(CH)$(CHOWN) $(OWNER) $@

$(ROOT)/usr/include/rpcsvc/nfs_prot.h: rpcsvc/nfs_prot.x
	$(RM) $@
	$(RPCGEN) -C -h rpcsvc/nfs_prot.x -o $@
	$(CH)chmod $(FILEMODE) $@
	$(CH)$(CHGRP) $(GROUP) $@
	$(CH)$(CHOWN) $(OWNER) $@
#
# XXX Should eventually derive mount.h from the .x file.
#     Need to check some dependencies first
#
#$(ROOT)/usr/include/rpcsvc/mount.h: rpcsvc/mount.x
#	$(RM) $@
#	$(RPCGEN) -C -h rpcsvc/mount.x -o $@
#	$(CH)chmod $(FILEMODE) $@
#	$(CH)$(CHGRP) $(GROUP) $@
#	$(CH)$(CHOWN) $(OWNER) $@

$(ROOT)/usr/include/rpcsvc/rquota.h: rpcsvc/rquota.x
	$(RM) $@
	$(RPCGEN) -C -h rpcsvc/rquota.x -o $@
	$(CH)chmod $(FILEMODE) $@
	$(CH)$(CHGRP) $(GROUP) $@
	$(CH)$(CHOWN) $(OWNER) $@

$(ROOT)/usr/include/rpcsvc/rusers.h: rpcsvc/rusers.x
	$(RM) $@
	$(RPCGEN) -C -h rpcsvc/rusers.x -o $@
	$(CH)chmod $(FILEMODE) $@
	$(CH)$(CHGRP) $(GROUP) $@
	$(CH)$(CHOWN) $(OWNER) $@

$(ROOT)/usr/include/rpcsvc/rwall.h: rpcsvc/rwall.x
	$(RM) $@
	$(RPCGEN) -C -h rpcsvc/rwall.x -o $@
	$(CH)chmod $(FILEMODE) $@
	$(CH)$(CHGRP) $(GROUP) $@
	$(CH)$(CHOWN) $(OWNER) $@

$(ROOT)/usr/include/rpcsvc/rstat.h: rpcsvc/rstat.x
	$(RM) $@
	$(RPCGEN) -C -h rpcsvc/rstat.x -o $@
	$(CH)chmod $(FILEMODE) $@
	$(CH)$(CHGRP) $(GROUP) $@
	$(CH)$(CHOWN) $(OWNER) $@

$(ROOT)/usr/include/rpcsvc/spray.h: rpcsvc/spray.x
	$(RM) $@
	$(RPCGEN) -C -h rpcsvc/spray.x -o $@
	$(CH)chmod $(FILEMODE) $@
	$(CH)$(CHGRP) $(GROUP) $@
	$(CH)$(CHOWN) $(OWNER) $@

$(ROOT)/usr/include/rpcsvc/nlm_prot.h: rpcsvc/nlm_prot.x
	$(RM) $@
	$(RPCGEN) -C -h rpcsvc/nlm_prot.x -o $@
	$(CH)chmod $(FILEMODE) $@
	$(CH)$(CHGRP) $(GROUP) $@
	$(CH)$(CHOWN) $(OWNER) $@

$(ROOT)/usr/include/rpcsvc/klm_prot.h: rpcsvc/klm_prot.x
	$(RM) $@
	$(RPCGEN) -C -h rpcsvc/klm_prot.x -o $@
	$(CH)chmod $(FILEMODE) $@
	$(CH)$(CHGRP) $(GROUP) $@
	$(CH)$(CHOWN) $(OWNER) $@

$(ROOT)/usr/include/rpcsvc/sm_inter.h: rpcsvc/sm_inter.x
	$(RM) $@
	$(RPCGEN) -C -h rpcsvc/sm_inter.x -o $@
	$(CH)chmod $(FILEMODE) $@
	$(CH)$(CHGRP) $(GROUP) $@
	$(CH)$(CHOWN) $(OWNER) $@

$(ROOT)/usr/include/rpcsvc/bootparam_prot.h: rpcsvc/bootparam_prot.x
	$(RM) $@
	$(RPCGEN) -C -h rpcsvc/bootparam_prot.x -o $@
	$(CH)chmod $(FILEMODE) $@
	$(CH)$(CHGRP) $(GROUP) $@
	$(CH)$(CHOWN) $(OWNER) $@

$(ROOT)/usr/include/rpcsvc/rex.h: rpcsvc/rex.x
	$(RM) $@
	$(RPCGEN) -C -h rpcsvc/rex.x -o $@
	$(CH)chmod $(FILEMODE) $@
	$(CH)$(CHGRP) $(GROUP) $@
	$(CH)$(CHOWN) $(OWNER) $@
