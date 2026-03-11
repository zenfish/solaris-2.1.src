#
# @(#)Makefile	1.33 - 91/01/27
#
# Macro Prefix meanings:
#	LIB	macros only having to do with libce.a
#	BUILD	macros only having to do with the ASCII <-> CE database conversion util
#		ce_db_build
#	*SO	Macros only having to do with Name Space Mgr shared libs
#	ALL	macros shared by all

# set an environment variable "BROWSER" to "-sb" to turn on the source browser
ARFLAGS		= 	ru
LDFLAGS		=	-assert pure-text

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
MERGE_CFILES	=	ce_merge.c $(LFILES:%.l=%.c) merge_ascii.c ce_db_merge.c

TNS_CFILES	= 	type_lookup.c
FNS_CFILES	=	fns_lookup.c

MYCFLAGS =

# Variable macro settings depending on targets

TNS_OBJS	= $(TNS_CFILES:%.c=pic-$(ARCH)/%.o)
FNS_OBJS	= $(FNS_CFILES:%.c=pic-$(ARCH)/%.o)
LIB_OBJS	= $(ALL_CFILES:%.c=$(ARCH)/%.o) $(LIB_CFILES:%.c=$(ARCH)/%.o)
# LIB_SO		= $(LIB_OBJS:$(ARCH)/=pic-$(ARCH))
LIB_SO_OBJS	= $(ALL_CFILES:%.c=pic-$(ARCH)/%.o) $(LIB_CFILES:%.c=pic-$(ARCH)/%.o)
BUILD_OBJS	= $(ALL_CFILES:%.c=$(ARCH)/%.o) $(BUILD_CFILES:%.c=$(ARCH)/%.o)
MERGE_OBJS	= $(MERGE_CFILES:%.c=$(ARCH)/%.o)


SO_VERSION	=	0.0
CMDS		=	ce_db_build ce_db_merge
LIB_LIBS	=	libce.a 
MSG_FILE	=	ce-msg.po
LIB_UTILS	=	tns_mgr.so fns_mgr.so cetables
UTIL_DIR	=	$(PRODLIBDIR)/cetables
INCLUDE_DIR	=	${DESTDIR}/include/desktop
PUBLIC_INCLUDE	=	ce.h ce_err.h

all:		${LIB_LIBS} ${LIB_UTILS} ${CMDS} ${MSG_FILE}

#
# Tell make to keep track of dependencies automatically
#
.KEEP_STATE:
.INIT: ${ALLHDRS}
ARCH:sh = arch
pic-$(ARCH) $(ARCH):; ?mkdir $@


libce.so: libce.so.$(SO_VERSION)
install:: install_libs install_bins install_lib_utils install_include

PATH_TO_SUBROOT=../..
include ${PATH_TO_SUBROOT}/Makefile.master

$(ARCH)/%.o: %.c $(ARCH)
	$(CC) $(MYCFLAGS) $(CFLAGS_NOT_ROI_DATA) -c $< -o $@
pic-$(ARCH)/%.o: %.c pic-$(ARCH)
	$(CC) $(MYCFLAGS) $(CFLAGS_NOT_ROI_DATA) -pic -c $< -o $@

install_bins:: ${CMDS}
install_libs:: $(LIB_LIBS)
	cd ${PRODLIBDIR} ; rm -f ${LIB_LIBS}
	install -m 644 ${LIB_LIBS} ${PRODLIBDIR}
	ranlib ${PRODLIBDIR}/libce.a

install_lib_utils:: $(LIB_UTILS)
	install -d -m 755 ${UTIL_DIR}
	cd ${UTIL_DIR} ; rm -f ${LIB_UTILS}
	install -m 644 ${LIB_UTILS} ${UTIL_DIR}

install_include:: $(PUBLIC_INCLUDE)
	install -d -m 755 ${INCLUDE_DIR}
	cd ${INCLUDE_DIR} ; rm -f ${PUBLIC_INCLUDE}
	install -m 644 ${PUBLIC_INCLUDE} ${INCLUDE_DIR}

ce-msg.po:	$(ALL_CFILES) $(DB_CFILES) $(BUILD_CFILES) $(MERGE_CFILES) $(LIB_CFILES) ce-msg
	sh -x ce-msg

cetables: cetables.ascii ce_db_build
	rm -f $@ $@.lck
	./ce_db_build network -from_ascii cetables.ascii -db_file $@

ce_test:	libce.so.$(SO_VERSION) $(ARCH)/ce_test.o
		$(CC) $(MYCFLAGS) $(CFLAGS) -o ce_test $(ARCH)/ce_test.o -lce -ldl 

# to make the library
libce.a:	$(LIB_OBJS) 
		$(AR) $(ARFLAGS) $@ $?
		ranlib $@

libce.so.$(SO_VERSION):	$(LIB_SO_OBJS)
		ld -o $@ -assert pure-text $(LIB_SO_OBJS)

# to make the ASCII <-> CE database program
ce_db_build:	$(BUILD_OBJS) libce.a
		$(CC) $(MYCFLAGS) $(CFLAGS) $(LIBS) -o $@ $(BUILD_OBJS) -ll -lI18N
ce_db_merge:	$(MERGE_OBJS) libce.a
		$(CC) $(MYCFLAGS) $(CFLAGS) $(LIBS) -o $@ $(MERGE_OBJS) \
			-L. -ll -lce -ldl -lI18N

# to make the type name space manager
tns_mgr.so:	$(TNS_OBJS)
		ld -o $@ $(TNS_OBJS) 

#to make the file name space manager
fns_mgr.so:	$(FNS_OBJS)
		ld -o $@ $(FNS_OBJS) 

# make sure the hfiles exist before we try and compile

y.tab.h:	ce_yacc.y
ce_lex.o parse_ascii.o: y.tab.h


# don't delete -- needed by xview...
install_sources:

clean:
		-rm -f *.o core *% *~ *.out *.orig *.rej .make.state .nse*
		-rm -f ce_lex.c ce_yacc.c ce_merge.c y.output y.tab.h $(CMDS) \
			cetest
		-rm -f $(XDR) $(LIB_LIBS) $(LIB_UTILS)
		-rm -rf $(ARCH) pic-$(ARCH) 


test_db:	$(DBOBJS) $(XDR.c) $(XDR.h)
		$(CC) $(CFLAGS) -o test_db $(DBOBJS) -ll

$(XDR):	ce_defns.x
	-rm -f ce_defns.h ce_defns_xdr.c
	rpcgen	ce_defns.x

