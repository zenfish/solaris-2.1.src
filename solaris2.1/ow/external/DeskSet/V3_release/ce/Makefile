#
# @(#)Makefile	1.21 26 Aug 1991
#
# Macro Prefix meanings:
#	LIB	macros only having to do with libce.a
#	BUILD	macros only having to do with the ASCII <-> CE database conversion util
#		ce_db_build
#	*SO	Macros only having to do with Name Space Mgr shared libs
#	ALL	macros shared by all
#	_	Non-SVR4 variables and targets
#	SVR4_	An SVR4 variable or target
#
# IMPORTANT
# 	In order to make under SVR4, set $SVR4 = SVR4
#
# set an environment variable "BROWSER" to "-sb" to turn on the source browser
#

ARFLAGS		= 	ru
JLE_LDOPTS	=	-assert pure-text
SUNOS_LDOPTS	=	-assert pure-text
SVR4_LDOPTS	=	-z text
_LDOPTS		=	$(SUNOS_LDOPS)
LDOPTS		=	$($(TARG_SYS)_LDOPTS)
MANSECT		=	1

YFLAGS		=	-dv
LFLAGS		=

XDR.h		=	ce_defns.h
XDR.c		=	ce_defns_xdr.c
XDR		=	$(XDR.h) $(XDR.c)

YFILES		=	ce_yacc.y
LFILES		=	ce_lex.l

ALLHDRS		=	ce.h $(XDR.h) ce_err.h fns.h ce_int.h

ALL_CFILES	=	$(XDR.c) ce_db_rw.c ce_search.c ce_utils.c
DB_CFILES	=	$(YFILES:%.y=%.c) $(LFILES:%.l=%.c) parse_ascii.c
LIB_CFILES	=	ce_main.c ce_update_api.c ce_allocate.c master_db.c
BUILD_CFILES	=	$(DB_CFILES) ce_db_build.c
MERGE_CFILES	=	ce_merge.c $(LFILES:%.l=%.c) merge_ascii.c ce_db_merge.c ce_utils.c
LOCALIZED_FILES =	ce_db_build.c ce_db_merge.c

TNS_CFILES	= 	type_lookup.c
FNS_CFILES	=	fns_lookup.c

#
# For I18N string extraction (see DeskSet's Makefile.master)
#
TEXTDOMAIN   	  = ce-msg
CFILESALL	=	${LOCALIZED_FILES}

# set -DSVR4 as appropriate
JLE_MYCFLAGS 	=
SUNOS_MYCFLAGS 	=
SVR4_MYCFLAGS 	=	-DSVR4
_MYCFLAGS	=	$(SUNOS_MYCFLAGS)
MYCFLAGS	=	$($(TARG_SYS)_MYCFLAGS)

# Variable macro settings depending on targets

TNS_OBJS	= $(TNS_CFILES:%.c=pic-$(ARCH)/%.o)
FNS_OBJS	= $(FNS_CFILES:%.c=pic-$(ARCH)/%.o)
LIB_OBJS	= $(ALL_CFILES:%.c=$(ARCH)/%.o) $(LIB_CFILES:%.c=$(ARCH)/%.o)
# LIB_SO		= $(LIB_OBJS:$(ARCH)/=pic-$(ARCH))
LIB_SO_OBJS	= $(ALL_CFILES:%.c=pic-$(ARCH)/%.o) $(LIB_CFILES:%.c=pic-$(ARCH)/%.o)
BUILD_OBJS	= $(ALL_CFILES:%.c=$(ARCH)/%.o) $(BUILD_CFILES:%.c=$(ARCH)/%.o)
MERGE_OBJS	= $(MERGE_CFILES:%.c=$(ARCH)/%.o)

JLE_PIC	= -pic
SUNOS_PIC	= -pic
SVR4_PIC	= -K pic
_PIC		= $(SUNOS_PIC)
PICFLAG		= $($(TARG_SYS)_PIC)

JLE_MYLIBS	= -ldl 
SUNOS_MYLIBS	= -ldl 
SVR4_MYLIBS	= -ldl -lnsl
_MYLIBS		= $(SUNOS_MYLIBS)
MYLIBS		= $($(TARG_SYS)_MYLIBS)

JLE_SO_FLAG	= $(LDOPTS)
SUNOS_SO_FLAG	= $(LDOPTS)
SVR4_SO_FLAG	= -G $(LDOPTS)
_SO_FLAG	= $(SUNOS_SO_FLAG)
SO_FLAG		= $($(TARG_SYS)_SO_FLAG)

JLE_I18N_LIBS	=	-lI18N
SUNOS_I18N_LIBS	=	-lI18N
SVR4_I18N_LIBS	=	-lintl
I18N_LIBS	=	$($(TARG_SYS)_I18N_LIBS)

JLE_LIBS_PATHS	= -L${DESTDIR}/lib -L${SUNDAEHOME}/lib
SUNOS_LIBS_PATHS= -L${OPENWINHOME}/lib
SVR4_LIBS_PATHS	= -L${OPENWINHOME}/lib	
_LIBS_PATHS	= $(SUNOS_LIBS_PATHS)
LIBS_PATHS	= $($(TARG_SYS)_LIBS_PATHS)

all:
PATH_TO_SUBROOT=../..
include ${PATH_TO_SUBROOT}/Makefile.master


JLE_SO_VERSION		=	0.0
SUNOS_SO_VERSION	=	0.0
SVR4_SO_VERSION		=	0
_SO_VERSION		= 	$(SUNOS_SO_VERSION)
SO_VERSION	=	$($(TARG_SYS)_SO_VERSION)
CMDS		=	ce_db_merge ce_db_build
LIB_LIBS	=	libce.a libce.so.$(SO_VERSION)
LIB_UTILS	=	tns_mgr.so fns_mgr.so cetables
MSG_FILE	=	ce-msg.po
UTIL_DIR	=	$(PRODLIBDIR)/cetables
INCLUDE_DIR	=	${DESTDIR}/include/desktop
PUBLIC_INCLUDE	=	ce.h ce_err.h

all:		${LIB_LIBS} ${LIB_UTILS} ${CMDS} ${MSG_FILE}

#
# Tell make to keep track of dependencies automatically
#
.KEEP_STATE:
.INIT: ${ALLHDRS}

$(ARCH) pic-$(ARCH):; ?mkdir $@


install:: install_libs install_bins install_utils install_include install_man strings_single_domain

$(ARCH)/%.o: %.c $(ARCH)
	$(CC) $(MYCFLAGS) $(CFLAGS_NOT_ROI_DATA) -c $< -o $@
pic-$(ARCH)/%.o: %.c pic-$(ARCH)
	$(CC) $(MYCFLAGS) $(CFLAGS_NOT_ROI_DATA) $(PICFLAG) -c $< -o $@

install_bins:: ${CMDS}
install_libs:: $(LIB_LIBS)
	cd ${PRODLIBDIR} ; rm -f ${LIB_LIBS}
	install -m 644 ${LIB_LIBS} ${PRODLIBDIR}
	rm -f ${PRODLIBDIR}/libce.so
	ln -s libce.so.$(SO_VERSION) ${PRODLIBDIR}/libce.so
	${RANLIB} ${PRODLIBDIR}/libce.a

install_utils:: $(LIB_UTILS)
	install -d -m 755 ${UTIL_DIR}
	cd ${UTIL_DIR} ; rm -f ${LIB_UTILS}
	install -m 644 ${LIB_UTILS} ${UTIL_DIR}

install_include:: $(PUBLIC_INCLUDE)
	install -d -m 755 ${INCLUDE_DIR}
	cd ${INCLUDE_DIR} ; rm -f ${PUBLIC_INCLUDE}
	install -m 644 ${PUBLIC_INCLUDE} ${INCLUDE_DIR}

install_man:: ce_db_build.1 ce_db_merge.1
	if [ ! -d ${MANDIR}/man${MANSECT} ]; then \
		mkdir -p ${MANDIR}/man${MANSECT}; \
	fi
	install -m 644 ce_db_build.1 ${MANDIR}/man${MANSECT}/ce_db_build.${MANSECT}
	install -m 644 ce_db_merge.1 ${MANDIR}/man${MANSECT}/ce_db_merge.${MANSECT}

ce-msg.po:	$(ALL_CFILES) $(DB_CFILES) $(BUILD_CFILES) $(MERGE_CFILES) $(LIB_CFILES) ce-msg
	sh -x ce-msg

cetables.tmp: cetables.ascii
	$(CC) -D$(TARG_SYS) -Xs -C -undef -E cetables.ascii | egrep -v "^#" | egrep -v "^//" >cetables.tmp

cetables: cetables.tmp ce_db_build
	rm -f $@ $@.lck
	./ce_db_build network -from_ascii cetables.tmp -db_file $@

ce_test:	libce.a $(ARCH)/ce_test.o
		$(CC) $(MYCFLAGS) $(CFLAGS) -L. -o ce_test $(ARCH)/ce_test.o -lce $(MYLIBS)

# to make a stub object file for statically compiled tools
ce_stub:	ce_stub.c
		$(CC) -pg -I$(OPENWINHOME)/include -target $(ARCH) -c ce_stub.c

# to make the library
libce.a:	$(LIB_OBJS) 
		$(AR) $(ARFLAGS) $@ $?
		${RANLIB} $@

libce.so.$(SO_VERSION):	$(LIB_SO_OBJS)
		ld -o $@ $(SO_FLAG) $(LIB_SO_OBJS)

# to make the ASCII <-> CE database program
ce_db_build:	$(BUILD_OBJS) libce.a
		$(CC) $(MYCFLAGS) $(CFLAGS) -o $@ $(BUILD_OBJS) \
			${LIBS_PATHS} -ll $(I18N_LIBS) $(MYLIBS)
ce_db_merge:	$(MERGE_OBJS) libce.a
		$(CC) $(MYCFLAGS) $(CFLAGS) -o $@ $(MERGE_OBJS) \
			-L. ${LIBS_PATHS} -ll -lce $(MYLIBS) $(I18N_LIBS)

# to make the type name space manager
tns_mgr.so:	$(TNS_OBJS)
		ld -o $@ $(SO_FLAG) $(TNS_OBJS) 

#to make the file name space manager
fns_mgr.so:	$(FNS_OBJS)
		ld -o $@ $(SO_FLAG) $(FNS_OBJS) 

# make sure the hfiles exist before we try and compile

y.tab.h:	ce_yacc.y
ce_lex.o parse_ascii.o: y.tab.h


# don't delete -- needed by xview...
install_sources:

clean:
		-rm -f *.o core *% *~ *.out *.orig *.rej .make.state .nse*
		-rm -f ce_lex.c ce_yacc.c ce_merge.c y.output y.tab.h $(CMDS) \
			cetest cetables.tmp cetables cetables.ascii $(MSG_FILE)
		-rm -f  $(LIB_LIBS) $(LIB_UTILS) 
		-rm -rf $(ARCH) pic-$(ARCH) 


test_db:	$(DBOBJS) $(XDR.c) $(XDR.h)
		$(CC) $(CFLAGS) -o test_db $(DBOBJS) -ll
# Handcoding the xdr routines . 
# $(XDR):	ce_defns.x
#	-rm -f ce_defns.h ce_defns_xdr.c
#	rpcgen	ce_defns.x
