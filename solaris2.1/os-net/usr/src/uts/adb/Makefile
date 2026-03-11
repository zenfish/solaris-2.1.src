#
#ident	"@(#)Makefile	1.34	92/07/21 SMI"
#
# Copyright (c) 1990-91 by Sun Microsystems, Inc.
#
# uts/adb/Makefile
#
# to add a new script add its .adb name to SRCS and rebuild
# NOTE: line breaks at new letters make sense.
#
# to check whether SCRIPTS is up to date run 'make check'
#
# to add a kernel-architecture:
#	add a SCRIPTS macro, e.g., SCRIPTS-sun4m
#	add an all target, e.g., all-sun4m
#	add to the list of subdirectories created and used, e.g., sun4m
#	add a clean target, e.g., clean-sun4m
#	extend the clobber work with the new SCRIPTS macro
#	add a maclist target, e.g., maclist-sun4m
#	extend the pattern-matching build rules and explict dependencies
#	  at the end of this makefile.
#
# NOTE: The following have been at least temporarily removed:
#	dir.adb
#	dir.nxt.adb
#	fpu.adb
#	mount.adb
#	pme.adb
#	stat.adb
#

include ../Makefile.uts

SRCS= \
as.adb                  bootobj.adb             calltrace.adb \
buf			callout			callout.nxt \
calltrace.nxt.adb       cpu.adb                 cred.adb \
ctx.adb                 dblk.adb                devinfo.adb \
dino.adb \
direct.adb              dispq.adb               dispq.nxt.adb \
dispqtrace.adb          dispqtrace.list.adb     dispqtrace.nxt.adb \
dumphdr.adb             exdata.adb              file.adb \
filsys.adb              hashtolock.adb          hashtolock.nxt.adb \
hat.adb			hme.sizeof \
hmelist			hmelist.nxt		hmetoptbl \
heldlocks.adb           heldlocks.list.adb      heldlocks.list.nxt.adb \
hme.adb                 hmetopmgrp.adb          inode.adb \
ifnet			iocblk \
iovec.adb               itimerval.adb           kosyminfo.adb \
ksiginfo.adb            lockinfo.adb            lockinfo.null.adb \
lwp.adb                 mblk.adb                memlist.adb \
msgbuf.wrap		msgbuf			mblk.nxt \
memseg.adb		mntinfo.adb             modctl.adb \
modules.adb		modules.nxt.adb		modctl_list.adb \
modinfo.adb             modlinkage.adb          module.adb \
mutex.adb               netbuf.adb              ownedlocks.adb \
ownedlocks.list.adb     ownedlocks.list.nxt.adb page.adb \
page2hme.adb            page2hme.nxt.adb        pathname.adb \
pcb.adb                 pid.adb                 pid.print.adb \
pid2proc.adb \
pid2proc.chain.adb      pmgrp.adb               pollhead.adb \
prgregset.adb           proc.adb                proc2u.adb \
procthreads.adb         procthreads.list.adb    putbuf.adb \
pmgseg			ptbltopte		ptetoptbl \
ptbltohme		qinit \
putbuf.wrap.adb         qproc.info.adb \
qthread.info.adb        queue.adb               regs.adb \
rlimit.adb \
rt_callout		rt_callout.nxt \
rnode.adb               rpctimer.adb            rusage.adb \
rwindow.adb             rwlock.adb              seg.adb \
segdev.adb              segmap.adb              segvn.adb \
seglist			seglist.nxt		strtab \
session.adb             setproc.adb             setproc.done.adb \
setproc.nop.adb         setproc.nxt.adb         sigaltstack.adb \
sleepq.adb              sleepq.nxt.adb          slpqtrace.adb \
slpqtrace.list.adb      slpqtrace.nxt.adb       smap.adb \
snode.adb               stack.adb \
stackregs.adb           stacktrace.adb          stacktrace.nxt.adb \
stat			stdata.adb \
svcfh.adb               sysinfo.adb             thread.adb \
thread.trace.adb        threadlist.adb          threadlist.nxt.adb \
traceall.nxt.adb        tsdpent.adb             tsproc.adb \
tmpnode			tmount			tcpip tcpcb \
tune.adb                u.adb                   u.sizeof.adb \
ucalltrace.adb          ucalltrace.nxt.adb \
ufchunk.adb             uio.adb                 ustack.adb \
utsname.adb             v.adb \
v_call.adb              v_proc.adb              vattr.adb \
vfs.adb                 vnode.adb

SYSDIR=	..

INCLUDES=	-I${SYSDIR}/${ARCH} -I${SYSDIR}/${MMU} \
		-I${SYSDIR}/sparc -I${SYSDIR}/sun

INCDIR=	${SYSDIR}/common

SCRIPTS = 	$(SRCS:.adb=)
# add a SCRIPTS macro for each kernel-architecture
SCRIPTS-sun4 =	$(SCRIPTS:%=sun4/%)
SCRIPTS-sun4c =	$(SCRIPTS:%=sun4c/%)
SCRIPTS-sun4e =	$(SCRIPTS:%=sun4e/%)
SCRIPTS-sun4m =	$(SCRIPTS:%=sun4m/%)
SCRIPTS-sun4d =	$(SCRIPTS:%=sun4d/%)

PROGS	= adbgen1 adbgen3 adbgen4

OBJS	= adbsub.o

NATIVEDIR = native

NATIVEPROGS = $(PROGS:%=$(NATIVEDIR)/%)

NATIVEOBJS  = $(OBJS:%=$(NATIVEDIR)/%)

NATIVEDEFS = -Dsparc -D_KERNEL -D${ARCH}

ROOTDIR = $(ROOT)/usr/lib/adb

ROOTSCRIPTS= $(SCRIPTS:%=$(ROOTDIR)/%)

ROOTPROGS = $(PROGS:%=$(ROOTDIR)/%)

ROOTOBJS  = $(OBJS:%=$(ROOTDIR)/%)

$(ROOTPROGS) :=	INS += -s

# infer the value of ARCH from the target name
sun4/%  :=  ARCH= sun4
sun4c/% :=  ARCH= sun4c
sun4e/% :=  ARCH= sun4e
sun4m/% :=  ARCH= sun4m
sun4d/% :=  ARCH= sun4d

# XXX	shouldn't we be doing the same with 'MMU' too?

# install rules
#
# install sun4c and sun4e version of scripts until a kvm area has been chosen
#
$(ROOTDIR)/%: sun4c/%
	$(INS.file)

$(ROOTDIR)/%: sun4e/%
	$(INS.file)

$(ROOTDIR)/%: %
	$(INS.file)

.KEEP_STATE:

all: adbgen all-sun4 all-sun4c all-sun4m all-sun4d all-sun4e

all-sun4: sun4 $(NATIVEPROGS) $(NATIVEOBJS) $(SCRIPTS-sun4)

all-sun4c: sun4c $(NATIVEPROGS) $(NATIVEOBJS) $(SCRIPTS-sun4c)

all-sun4e: sun4e $(NATIVEPROGS) $(NATIVEOBJS) $(SCRIPTS-sun4e)

all-sun4m: sun4m $(NATIVEPROGS) $(NATIVEOBJS) $(SCRIPTS-sun4m)

all-sun4d: sun4d $(NATIVEPROGS) $(NATIVEOBJS) $(SCRIPTS-sun4d)

# adbgen.sh is installed but no longer used for the build.  Its actions
# have been placed in the makefile for NSE compatibility.
# the old target:
#$(SCRIPTS): adbgen.sh $$(@F).adb $(PROGS)
#	(export ARCH ARCHOPTS; sh  adbgen.sh -w $@.adb)

# targets for NATIVEPROGS and NATIVEOBJS
#
$(NATIVEDIR)/adbgen1:	adbgen1.c $(NATIVEDIR)
	(unset LD_LIBRARY_PATH; \
	$(NATIVECC) -O -o $@ adbgen1.c)

$(NATIVEDIR)/adbsub.o:	adbsub.c $(NATIVEDIR)
	$(NATIVECC) -O -c -o $@ adbsub.c

$(NATIVEDIR)/adbgen3:	adbgen3.c $(NATIVEDIR)
	(unset LD_LIBRARY_PATH; \
	$(NATIVECC) -O -o $@ adbgen3.c)

$(NATIVEDIR)/adbgen4:	adbgen4.c $(NATIVEDIR)
	(unset LD_LIBRARY_PATH; \
	$(NATIVECC) -O -o $@ adbgen4.c)

# targets for ROOTPROGS and ROOTOBJS
#
$(ROOTDIR)/adbgen1:	adbgen1.c
	(unset LD_LIBRARY_PATH; \
	$(CC) -O -o $@ adbgen1.c)

$(ROOTDIR)/adbsub.o:	adbsub.c
	(unset LD_LIBRARY_PATH; \
	$(CC) -O -o $@ adbsub.c)

$(ROOTDIR)/adbgen3:	adbgen3.c
	(unset LD_LIBRARY_PATH; \
	$(CC) -O -o $@ adbgen3.c)

$(ROOTDIR)/adbgen4:	adbgen4.c
	(unset LD_LIBRARY_PATH; \
	$(CC) -O -o $@ adbgen4.c)

# install sun4c and sun4e version of scripts until a kvm area is chosen
#
install: all-sun4c $(ROOTDIR) $(ROOTSCRIPTS) \
	$(ROOTDIR)/adbgen $(ROOTPROGS) $(ROOTOBJS)

install: all-sun4e $(ROOTDIR) $(ROOTSCRIPTS) \
	$(ROOTDIR)/adbgen $(ROOTPROGS) $(ROOTOBJS)

install: all-sun4m $(ROOTDIR) $(ROOTSCRIPTS) \
	$(ROOTDIR)/adbgen $(ROOTPROGS) $(ROOTOBJS)

$(NATIVEDIR) sun4 sun4c sun4m sun4d sun4e:
	-@mkdir $@

$(ROOTDIR):
	$(INS.dir)

clobber:	clean
	-$(RM) adbgen $(NATIVEPROGS) $(NATIVEOBJS)
	-$(RM) $(SCRIPTS-sun4) $(SCRIPTS-sun4c) $(SCRIPTS-sun4m) \
	$(SCRIPTS-sun4d) $(SCRIPTS-sun4e)

clean:  clean-sun4 clean-sun4c clean-sun4m clean-sun4d clean-sun4e

clean-sun4:
	-$(RM) $(SCRIPTS-sun4:=.adb.c) $(SCRIPTS-sun4:=.run)

clean-sun4c:
	-$(RM) $(SCRIPTS-sun4c:=.adb.c) $(SCRIPTS-sun4c:=.run)

clean-sun4e:
	-$(RM) $(SCRIPTS-sun4e:=.adb.c) $(SCRIPTS-sun4e:=.run)

clean-sun4m:
	-$(RM) $(SCRIPTS-sun4m:=.adb.c) $(SCRIPTS-sun4m:=.run)

clean-sun4d:
	-$(RM) $(SCRIPTS-sun4d:=.adb.c) $(SCRIPTS-sun4d:=.run)

check:
	echo $(SCRIPTS) | tr ' ' '\012' | sed 's/$$/&.adb/' > script.files
	ls *.adb > actual.files
	diff script.files actual.files
	-$(RM) script.files actual.files

# the macro list is not kernel-architecture specific, per target name
maclist-sun4 maclist-sun4c maclist-sun4m maclist-sun4d maclist-sun4e:
	@dir=`pwd`; for i in $(SCRIPTS$(@F:maclist%=%)); do\
		echo $$dir/$$i; done

# the following section replaces the actions of adbgen.sh.
#
# there are two reuseable build macros, pattern-matching rules for kernel
# architectures, and required explicit dependencies.

BUILD.run= (unset LD_LIBRARY_PATH; \
	$(NATIVECC) ${ARCHOPTS} $(NATIVEDEFS) ${INCLUDES} \
	$(CCYFLAG)${INCDIR} -o $@.run $@.adb.c $(NATIVEDIR)/adbsub.o)

BUILD.adb= $@.run | $(NATIVEDIR)/adbgen3 | $(NATIVEDIR)/adbgen4 > $@

sun4/% \
sun4c/% \
sun4e/% \
sun4m/% \
sun4d/% : %.adb
	$(NATIVEDIR)/adbgen1 < $< > $@.adb.c
	$(BUILD.run)
	$(BUILD.adb)
	-$(RM) $@.adb.c $@.run

# dependencies made explicit
$(SCRIPTS-sun4) : $$(@:sun4/%=%.adb)

$(SCRIPTS-sun4c) : $$(@:sun4c/%=%.adb)

$(SCRIPTS-sun4e) : $$(@:sun4e/%=%.adb)

$(SCRIPTS-sun4m) : $$(@:sun4m/%=%.adb)

$(SCRIPTS-sun4d) : $$(@:sun4d/%=%.adb)
