#
#ident	"@(#)Makefile	1.51	92/07/23 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#
# cmd/Makefile
#
# include global definitions
include ../Makefile.master

#
#	The following command have been completely disabled inorder to
#	disable the sysadm build:
#	    bnu.admin   cfgintf     cfgmgmt     devintf     lp.admin
#	    nadmin.dfs  nadmin.nfs  nadmin.rfs   netsel.adm  oamintf
#	    portmgmt
#	Also note that parts of the following commands were disabled:
#	    face        oamuser
#
SUBDIRS= \
Adm         adb         adv \
acct        aset        autopush    awk         banner      basename \
bc          bdiff       bfs         bnu         cal         calendar \
cat         checkeq     checknr     chgrp       chmod       chown \
chroot      clear       cmd-inet    cmp         col \
comm        compress    cpio        crash       cron        crypt \
csh         csplit      cut         date        dc          dd \
deroff      devinfo     devlinks    devmgmt     dfs.cmds \
dname       diff        diff3       diffmk      dircmp \
dirname     dispadmin   dmesg       dsconfig    du          echo \
ed          eeprom	egrep       eject       env         eqn \
expand      expr        exstr       factor      face        false \
fdetach     fdformat    fgrep       file        find        fmli \
fmt         fmthard     fmtmsg      fold        format      fs.d \
fstyp       fumount     fusage      fuser       gcore       gencat \
getopt      gettext     gettxt      getent      getmajor \
graph       grep        groups      grpck       halt        head \
iconv       id          idload      init        initpkg     install.d \
iostat      ipc         join        kbd         kerbd       keyserv \
kgmon       kill        killall     ksh         last        lastcomm \
line        link        listen      lnttys      loadkeys    localedef \
login       logins      logname     look        lp          ls \
mach        mail        mailx       makekey     man \
mesg        mkdir       mkfile      mkfifo      mkmsgs      mknod  \
modload     more        mt          mv          mvdir       netadm \
netfiles    newform     newgrp      news        nice        nl \
nlsadmin    nohup       nsadmin     nsadmin3b2  nserve      nsquery \
oampkg      oamuser     oawk        od          osadmin     pack \
passmgmt    passwd      paste       pg          pr          printf \
priocntl    prtconf     prtvtoc     ps          pt_chmod    pwck \
pwconv      pwd         reboot      refer       regcmp      rexd  rfadmin \
rfpasswd    rfsetup     rfstart     rfstop      rfuadmin    rfudaemon \
rm          rmdir       rmntstat    rmount      rmt         rpcbind \
rpcgen      rpcinfo     rpcsvc      sa          saf         savecore \
script      sdiff       sendmail    sed         setmnt      setpgrp \
setuname    sgs         sh          sleep       soelim \
sort        spell       spline      split       srchtxt     streams \
strings     su          sulogin     sum         sunpc       swap \
sync        sysdef      syslogd     tabs        tail        tar \
tbl         tcopy       tee         terminfo    time        tip \
touch       tplot       tr          troff       true        truss       tty \
ttymon      uadmin      ul          unadv       uname       uniq \
units       unlink      unpack      users       valtools    vgrind \
vi          vmstat      w \
wall        wc          which       who         whodo \
write       xargs       xstr        ypcmd       zdump       zic

# commands not owned by the systems group
BWOSDIRS= 

all:=		TARGET= all
install:=	TARGET= install
install_h:=	TARGET= install_h
clean:=		TARGET= clean
clobber:=	TARGET= clobber
lint:=		TARGET= lint

.KEEP_STATE:

all install clean clobber lint: $(SUBDIRS)

# those commands which install headers possibly needed by other commands.
install_h:
	@cd mail; pwd; $(MAKE) $@

bwos: $(BWOSDIRS) $(SUBDIRS)

$(BWOSDIRS) $(SUBDIRS): FRC
	@cd $@; pwd; $(MAKE) $(TARGET)

FRC:
