#
# @(#)Makefile 2.23 92/02/26 SMI
#

#
# Interesting targets and descriptions
#
# ce		makes a printtool using the CE (classing engine) routines
#

SUNOS_HDRS= patchlevel.h printtool.h debug.h ../ce/ce.h ../ce/ce_err.h
JLE_HDRS= patchlevel.h printtool.h debug.h ../ce/ce.h ../ce/ce_err.h
SVR4_HDRS= patchlevel.h printtool.h debug.h ../ce/ce.h ../ce/ce_err.h
XFP_HDRS= patchlevel.h printtool.h debug.h ../ce/ce.h ../ce/ce_err.h
HDRS = $($(TARG_SYS)_HDRS)

SUNOS_CFILESALL=  printtool.c dragdrop.c
JLE_CFILESALL=  printtool.c dragdrop.c
SVR4_CFILESALL=  printtool.c dragdrop.c
XFP_CFILESALL=  printtool.c dragdrop.c
CFILESALL = $($(TARG_SYS)_CFILESALL)

SUNOS_OBJFILES=printtool.o dragdrop.o
JLE_OBJFILES=printtool.o dragdrop.o
SVR4_OBJFILES=printtool.o dragdrop.o
XFP_OBJFILES=printtool.o dragdrop.o
OBJFILES = $($(TARG_SYS)_OBJFILES)

SUNOS_NO_MAIN_OBJS=printtool.o dragdrop.o
JLE_NO_MAIN_OBJS=printtool.o dragdrop.o
SVR4_NO_MAIN_OBJS=printtool.o dragdrop.o
XFP_NO_MAIN_OBJS=printtool.o dragdrop.o
NO_MAIN_OBJS = $($(TARG_SYS)_NO_MAIN_OBJS)

ICONS= print.icon print_mask.icon source.icon busy.source.icon
OTHERS= CHANGES
MANSECT=1

CMDS=	printtool

ACC = /usr/local/lang/acc
INFOFILE= printtool.info
HDRSALL=$(HDRS)
SRCSALL=$(CFILESALL) $(HDRSALL) ${ICONS} Makefile
USE_IMAGES=
MYLIBS=

# 	make sure this is above the include for Makefile.master
all:   ${CMDS}


PATH_TO_SUBROOT=../..
include ${PATH_TO_SUBROOT}/Makefile.master
#
# For I18N string extraction (see Makefile.master)
#
TEXTDOMAIN   = printtool.message

SUNOS_MYLIBS += -L../ce -lce -ldl 
JLE_MYLIBS += -L../ce -lce -ldl 
SVR4_MYLIBS += -L../ce -lce -ldl -lgen
XFP_MYLIBS += -L../ce -lce -ldl -lgen
MYLIBS += $($(TARG_SYS)_MYLIBS)

$(CMDS) : $(HDRS) $(ICONS) $(OBJFILES)
	$(CC) $(CFLAGS) $(CPPFLAGS) -o $@ $(OBJFILES) $(LDFLAGS) $(MYLIBS) $(LIBS)
	@echo

.KEEP_STATE:

install:: install_bins install_subdir_info install_man strings_single_domain

install_h:	

install_sources:


tags:   ${CFILESALL}
	ctags -w ${CFILESALL}

FRC:
# non-existent so always younger

depend:
	make_depend -I${INCLUDE} ${CFILESALL}

install_man:: printtool.1
	if [ ! -d ${MANDIR}/man${MANSECT} ]; then \
		mkdir -p ${MANDIR}/man${MANSECT}; \
	fi
	install -m 644 printtool.1 ${MANDIR}/man${MANSECT}/printtool.${MANSECT}
