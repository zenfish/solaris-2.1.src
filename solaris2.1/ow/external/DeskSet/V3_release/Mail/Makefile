#
# @(#)Makefile 1.25 91/06/20 SMI; from S5R2 1.3
#
# mailx -- a modified version of a University of California at Berkeley
#	mail program
#
# for 4.2 Unix
#

.DEFAULT:
	sccs get -G$@ $@

all: Mail

PATH_TO_SUBROOT=../..
include ${PATH_TO_SUBROOT}/Makefile.master
#
#  /bin/cc does not understand -Xa
#
SUNOS_CC=$(ACC) -Xt
JLE_CC=$(ACC)
SVR4_CC=$(ACC) -Xa
CC=$($(TARG_SYS)_CC)

VERSION=	SMI 4.1-OWV3
HDR=	hdr

JLE_USG_FLAG	= -DV7
SUNOS_USG_FLAG	= -DV7
SVR4_USG_FLAG	=
USG_FLAG	= $($(TARG_SYS)_USG_FLAG)
JLE_VMUNIX_FLAG	= -DVMUNIX
SUNOS_VMUNIX_FLAG	= -DVMUNIX
SVR4_VMUNIX_FLAG	= 
VMUNIX_FLAG		= $($(TARG_SYS)_VMUNIX_FLAG)
DEFINES= $(USG_FLAG) $(VMUNIX_FLAG) -DOPTIM
#CFLAGS=	-O -I${HDR} ${DEFINES}
JLE_CFLAGS=	$(TARG_FLAG) -I${HDR} ${DEFINES}
SUNOS_CFLAGS=	-g $(TARG_FLAG) -I${HDR} ${DEFINES}
SVR4_CFLAGS=	-g $(TARG_FLAG) -I${HDR} ${DEFINES}
CFLAGS=$($(TARG_SYS)_CFLAGS)
LINTFLAGS= -I${HDR} ${DEFINES} -hb
LDFLAGS=

#
# Uncomment this to use Tool-Talk for locking
#
#CFLAGS += -I${OPENWINHOME}/include -DTOOLTALK_LOCK
#TTLIB = -L$(OPENWINHOME)/lib -ltt -lX11

XSTR=	/usr/ucb/xstr
RM=-/bin/rm
SIZE=/bin/size
MV=/bin/mv
ECHO=/bin/echo
LINT=/usr/bin/lint
CTAGS=/usr/ucb/ctags -w



SRCS=	aux.c cmd1.c cmd2.c cmd3.c cmd4.c cmdtab.c tooltalk.c tt_handler.c \
	collect.c config.c edit.c fio.c getname.c head.c hostname.c v7.local.c \
	lock.c lex.c list.c main.c names.c optim.c popen.c quit.c send.c \
	stralloc.c temp.c tty.c vars.c lpaths.c extern.c

OBJS=	$(SRCS:%.c=%.o) version.o

HDRS=	${HDR}/rcv.h ${HDR}/configdefs.h ${HDR}/def.h ${HDR}/glob.h \
	${HDR}/v7.local.h ${HDR}/local.h ${HDR}/uparm.h ${HDR}/sigretro.h \
	${HDR}/tooltalk.h ${HDR}/usg.local.h ${HDR}/svr4.local.h

CMDS=	Mail

MISCFILES= misc/Mail.help misc/Mail.help.~ misc/Mail.rc

#
# Special massaging of C files for sharing of strings
#

all:	${CMDS}

${CMDS}:	${HDRS} ${OBJS}
	${CC} ${LDFLAGS} -o ${CMDS} ${OBJS} ${TTLIB}

install:	all install_bins
	${RM} -f ${PRODBINDIR}/mail
	ln ${PRODBINDIR}/${CMDS} ${PRODBINDIR}/mail

version.o:	version.c
	${CC} -c -R version.c
	${RM} -f version.c

version.c: FRC
	${ECHO} \
	"char *version=\"Mail version ${VERSION} `date`\";"\
		> version.c

fmt:	fmt.c head.c
	${RM} -f fhead.c
	cp head.c fhead.c
	${CC} ${CFLAGS} fmt.c fhead.c -o fmt
	${RM} -f fmt.o fhead.o fhead.c
	size fmt

clean:
	${RM} -f *.o
	${RM} -f version.c a.out x.c xs.c core strings errs
	${RM} -f ${CMDS} fmt

#lint:	version.c
#	${LINT} ${LINTFLAGS} ${SRCS} version.c 2>&1 | \
#	    grep -v 'possible pointer alignment problem' | \
#	    grep -v 'arg.*used inconsistently	llib-lc' | \
#	    grep -v 'returns value which is always ignored'
#	${RM} -f version.c

str.o:	strings
	${XSTR}
	${CC} -R -c xs.c
	${MV} xs.o str.o
	${RM} xs.c

cmdtab.o:	cmdtab.c
	${CC} -c -R ${CFLAGS} cmdtab.c

tags:	$(SRCS)
	${CTAGS} $(SRCS);

FRC:
