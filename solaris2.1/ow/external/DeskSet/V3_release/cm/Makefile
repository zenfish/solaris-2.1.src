# @(#)Makefile 1.26 91/01/11 Copyright 1989 Sun Microsystems
#
#       cm, rpc.cmsd, sched_2_cm Makefile
#

# need -lnsl on SVR4 machines
SUNOS_LIB_FORM=
SVR4_LIB_FORM    = -lform
XFP_LIB_FORM    = -lform
LIB_FORM = $($(TARG_SYS)_LIB_FORM)
SUNOS_RCP_PATCH=
SVR4_RCP_PATCH= rpcb_clnt.c
XFP_RCP_PATCH= rpcb_clnt.c
RPC_PATCH = $($(TARG_SYS)_RPC_PATCH)

SVDIR		=	../SunView
XVDIR		=	./
RUNTIME.fixfont = \
	screen.r.7 \
	screen.r.12 \
	screen.b.12
	
RUNTIME.varfont = \
	roman-sans8.v \
	roman-sans10.v \
	roman-bold12.v \
	lucida-bold10.v

RUNTIME.info	= cm.info
RUNTIME.tpl	= calendar.tpl

# Calendar Manager Source
SOURCES.cm.sunview = \
	$(SVDIR)/abi.c \
	$(SVDIR)/agent.c \
	$(SVDIR)/alarm.c \
	$(SVDIR)/alist.c \
	$(SVDIR)/appt.c \
	$(SVDIR)/browser.c \
	$(SVDIR)/cal.c \
	$(SVDIR)/calendarA.c \
	$(SVDIR)/dayglance.c \
	$(SVDIR)/datefield.c \
	$(SVDIR)/editor.c \
	$(SVDIR)/find.c \
	$(SVDIR)/fv_cal.c \
	$(SVDIR)/getdate.c \
	$(SVDIR)/graphics.c \
	$(SVDIR)/mail.c \
	$(SVDIR)/monthglance.c \
	$(SVDIR)/mbeditor.c \
	$(SVDIR)/postup.c \
	$(SVDIR)/props.c \
	$(SVDIR)/ps_graphics.c \
	$(SVDIR)/select.c \
	$(SVDIR)/table.c \
	$(SVDIR)/abbcache.c \
	$(SVDIR)/timeops.c \
	$(SVDIR)/todo.c \
	$(SVDIR)/token.c \
	$(SVDIR)/transient.c \
	$(SVDIR)/tree.c \
	$(SVDIR)/util.c \
	$(SVDIR)/weekglance.c \
	$(SVDIR)/yearglance.c

SOURCES.cm = \
	abi.c \
	agent.c \
	agent_xdr.c \
	alarm.c \
	alist.c \
	appt.c \
	browser.c \
	cal.c \
	calendarA.c \
	convert3-2.c \
	convert2-3.c \
	dayglance.c \
	datefield.c \
	editor.c \
	find.c \
	fv_cal.c \
	getdate.c \
	graphics.c \
	mail.c \
	monthglance.c \
	mbeditor.c \
	postup.c \
	props.c \
	ps_graphics.c \
	rtable2_clnt.c \
	rtable3_clnt.c \
	rtable2_xdr.c \
	rtable3_xdr.c \
	select.c \
	table.c \
	abbcache.c \
	timeops.c \
	todo.c \
	token.c \
	transient.c \
	util.c \
	weekglance.c \
	yearglance.c \
	cm_i18n.c \
	format.c \
	dragdrop.c

OBJECTS.cm = $(SOURCES.cm:.c=.o)

# Calendar Manager Service Source
SOURCES.cms = \
	agent_xdr.c \
	appt.c \
	convert2-3.c \
	convert3-2.c \
	debug.c \
	garbage.c \
	getdate.c \
	holiday.c \
	lexer.c \
	parser.c \
	log.c \
	rtable2.c \
	rtable3.c \
	rtable_main.c \
	rtable3_xdr.c \
	rtable2_xdr.c \
	timeops.c \
	token.c \
	transient.c \
	tree.c \
	list.c \
	util.c \
	programtable.c \
	$(RPC_PATCH)

OBJECTS.cms = $(SOURCES.cms:.c=.o)

SOURCES.libcm = \
	agent.c \
	agent_xdr.c \
	appt.c \
	convert2-3.c \
	convert3-2.c \
	rtable2_xdr.c \
	rtable3_xdr.c \
	timeops.c \
	token.c \
	table.c \
	abbcache.c \
	getdate.c \
	rtable2_clnt.c \
	rtable3_clnt.c \
	transient.c \
	util.c
 
OBJECTS.libcm = $(SOURCES.libcm:.c=.o)

# sched_2_calendar Source
SOURCES.convert = \
	appt.c \
	convmain.c \
	garbage.c \
	getdate.c \
	holiday.c \
	lexer.c \
	list.c \
	log.c \
	parser.c \
	rc.c \
	rtable3.c \
	rtable3_xdr.c \
	schedappts.c \
	timeops.c \
	token.c \
	tree.c \
	util.c

OBJECTS.convert = $(SOURCES.convert:.c=.o)

# Calendar Manager TTY "lookup" Source
SOURCES.cm_lookup = \
	cm_lookup.c \
	cm_tty.c \
	appt.c \
	getdate.c \
	convert3-2.c \
	convert2-3.c \
	rtable2_clnt.c \
	rtable2_xdr.c \
	rtable3_clnt.c\
	rtable3_xdr.c \
	table.c \
	abbcache.c \
	timeops.c \
	transient.c \
	token.c \
	util.c

OBJECTS.cm_lookup = $(SOURCES.cm_lookup:.c=.o)

# Calendar Manager TTY "insert" Source
SOURCES.cm_insert = \
	cm_insert.c \
	cm_tty.c \
	appt.c \
	getdate.c \
	convert3-2.c \
	convert2-3.c \
	rtable2_clnt.c \
	rtable2_xdr.c \
	rtable3_clnt.c\
	rtable3_xdr.c \
	table.c \
	abbcache.c \
	timeops.c \
	transient.c \
	token.c \
	util.c

OBJECTS.cm_insert = $(SOURCES.cm_insert:.c=.o)

SOURCES.cm_tty = \
	cm_tty.c

OBJECTS.cm_tty = $(SOURCES.cm_tty:.c=.o) 

# Calendar Manager TTY "delete" Source
SOURCES.cm_delete = \
	cm_delete.c \
	cm_tty.c \
	appt.c \
	getdate.c \
	convert3-2.c \
	convert2-3.c \
	rtable2_clnt.c \
	rtable2_xdr.c \
	rtable3_clnt.c\
	rtable3_xdr.c \
	table.c \
	abbcache.c \
	timeops.c \
	transient.c \
	token.c \
	util.c

OBJECTS.cm_delete = $(SOURCES.cm_delete:.c=.o)

# needed to work with Makefile.include
SOURCES.c = \
	$(SOURCES.cm)
#	$(SOURCES.cms) \
#	$(SOURCES.convert)

SOURCES.h = \
	appt.h \
	iappt.h \
	convert2-3.h \
	convert3-2.h \
	lexer.h \
	util.h \
	tree.h \
	list.h \
	timeops.h \
	log.h \
	agent.h \
	select.h \
	graphics.h \
	editor.h \
	mbeditor.h \
	mail.h \
	alarm.h \
	garbage.h \
	debug.h \
	props.h \
	dayglance.h \
	datefield.h \
	weekglance.h \
	yearglance.h \
	browser.h \
	token.h \
	alist.h \
	todo.h \
	calendar.h \
	find.h \
	rpcextras.h \
	rtable3.h \
	rtable2.h \
	postup.h \
	sched.h \
	table.h \
	abbcache.h \
	gettext.h \
	cm_i18n.h \
	format.h \
	backbutton_8bit.icon \
	backbutton_inv_8bit.icon \
	backbutton_busy_8bit.icon \
	forwardbutton_8bit.icon \
	forwardbutton_inv_8bit.icon \
	forwardbutton_busy_8bit.icon \
	square_8bit.icon \
	square_inv_8bit.icon \
	square_busy_8bit.icon \
	backbutton.icon \
	backbutton_inv.icon \
	backbutton_busy.icon \
	forwardbutton.icon \
	forwardbutton_inv.icon \
	forwardbutton_busy.icon \
	postup.icon \
	square.icon \
	square_inv.icon \
	square_busy.icon \
	mbrowse.icon \
	mbrowse.mask.icon \
	check.icon \
	compose.icon \
	compose.mask.icon \
	cmgr.icon \
	cmgrmask.icon \
	ps_graphics.h 

NEWLIBS	= -L. -lcm

PROGRAM 	= cm
RUNTIME.dyn 	= cm

PROGRAM.local = rpc.cmsd cm_tty cm_lookup cm_insert cm_delete
RUNTIME.exe   = rpc.cmsd cm_tty cm_lookup cm_insert cm_delete

SCRIPTS 	= upgrade_cm
LIBRARY.cm 	= libcm
INFOFILE	= $(RUNTIME.info)
MANSECT		= 1
HDRSALL		= $(SOURCES.h)
SRCSALL		= $(SOURCES.cm) $(SOURCES.cms) $(SOURCES.convert) \
			$(SOURCES.cm_lookup) $(SOURCES.cm_insert) \
			$(SOURCES.cm_delete) Makefile
#CMDS 		= cm rpc.cmsd sched_2_cm ${SCRIPTS}
#CMDS 		= cm rpc.cmsd ${SCRIPTS} \
			cm_tty cm_lookup cm_insert cm_delete
REORDER		= cm-reorder
CMDS 		= rpc.cmsd ${SCRIPTS} \
			cm_lookup cm_insert cm_delete
BINARY		= cm
GPROFLIST	= gprof.list
CFILESALL	= $(SOURCES.cm)
HDRS		= $(SOURCES.h)

LIBDIR 		= ../libdeskset

#
# DESTDIR is defined in XView's Makefile.master
#
TEMPLATES_DIR	= $(DESTDIR)/share/xnews/client/templates

#CPPFLAGS 	+= -DRELEASE -DSTANDALONE
CFLAGS_NOT_ROI_DATA += -DSTANDALONE

.KEEP_STATE:

cm-reorder: $(GPROFLIST)

#all: ${HDRSALL} ${OBJECTS.cms} ${OBJECTS.cm} ${CMDS}
all: $(HDRSALL) $(OBJECTS.cms) $(OBJECTS.cm) $(BINARY) $(CMDS)
all-reorder: $(CMDS) $(REORDER)

PROJECTDIR 	= ../..
include $(PROJECTDIR)/Makefile.master
include $(PROJECTDIR)/Makefile.reorder
#
# For I18N string extraction (see Makefile.master)
#
TEXTDOMAIN   = cm.err_msgs cm.labels cm.messages

.c.o:
	${CC} ${CFLAGS_NOT_ROI_DATA} -c $<


# These are special targets needed for cm, etc.

libcm: $(SOURCES.h) $(OBJECTS.libcm)
	ar rv libcm.a $(OBJECTS.libcm)
	ranlib libcm.a

local_cm : $(SOURCES.h) $(OBJECTS.cm)
	$(CC) -o cm $(OBJECTS.cm) /usr/lib/debug/malloc.o $(LIBS)
	@echo " "
	size cm
	@echo " "

rpc.cmsd : $(SOURCES.h) $(OBJECTS.cms)
	$(CC) -o $@ $(OBJECTS.cms) ${LIB_SOCKET} ${LIB_NSL} ${LIB_FORM}
	@echo " "
	size rpc.cmsd
	@echo " "

cm_tty : $(SOURCES.h) $(OBJECT.cm_tty) $(LIBRARY.cm)
	$(CC) -o cm_tty $(OBJECTS.cm_tty) $(NEWLIBS) ${LIB_SOCKET} ${LIB_NSL}

cm_lookup : $(SOURCES.h) $(OBJECTS.cm_lookup)
	$(CC) -o cm_lookup $(OBJECTS.cm_lookup) ${LIB_SOCKET} ${LIB_NSL}
	@echo " "
	size cm_lookup
	@echo " "

cm_insert : $(SOURCES.h) $(OBJECTS.cm_insert)
	$(CC) -o cm_insert $(OBJECTS.cm_insert) ${LIB_SOCKET} ${LIB_NSL}
	@echo " "
	size cm_insert
	@echo " "

cm_delete : $(SOURCES.h) $(OBJECTS.cm_delete)
	$(CC) -o cm_delete $(OBJECTS.cm_delete) ${LIB_SOCKET} ${LIB_NSL}
	@echo " "
	size cm_delete
	@echo " "

#sched_2_cm : $(SOURCES.h) $(OBJECTS.convert)
#	$(CC) -o sched_2_cm $(OBJECTS.convert)
#	@echo " "
#	size sched_2_cm
#	@echo " "

cm : $(SOURCES.h) $(OBJECTS.cm)
	$(CC) -o cm $(OBJECTS.cm) ${LIBS} 
	
SOURCES.cm.xview = 	$(SOURCES.cm.sunview:$(SVDIR)/%.c=$(XVDIR)/%.c)

xview	:	$(SOURCES.cm.xview)

$(XVDIR)/%.c	:	$(SVDIR)/%.c
		convert_to_xview	$<
		mv $(SVDIR)/$*.c.converted_to_xview $*.c

agent.h : agent.x
	rpcgen -h agent.x -o agent.h

agent_xdr.c : agent.x rtable3.x
	rpcgen -c agent.x -o agent_xdr.tmp
	cat agent_xdr.tmp | awk '{ print }  /rpc\.h/ { printf ("#include \"rtable3.h\"\n"); }' > agent_xdr.c
	rm agent_xdr.tmp

agent_xdr.o : agent_xdr.c rtable3.x
	$(COMPILE.c) agent_xdr.c

appt.h : rtable3.x
	rpcgen -h rtable3.x -o appt.h

rtable2_tbl.i: rtable2.x
	rpcgen -t rtable2.x -o rtable2_tbl.i
 
rtable2.h: rtable2.x
	rpcgen -h rtable2.x -o rtable2.h
 
rtable2_xdr.c : rtable2.x
	rpcgen -c rtable2.x -o rtable2_xdr.c
 
rtable3_tbl.i: rtable3.x
	rpcgen -t rtable3.x -o rtable3_tbl.i

rtable3.h : rtable3.x
	rpcgen -h rtable3.x -o rtable3.h

rtable3_xdr.c : rtable3.x
	rpcgen -c rtable3.x -o rtable3_xdr.c

rtable3_xdr.o : rtable3_xdr.c
	$(COMPILE.c) rtable3_xdr.c

rtable2_clnt.c : rtable2.x
	rpcgen -l rtable2.x -o rtable2_clnt.c

rtable3_clnt.c : rtable3.x
	rpcgen -l rtable3.x -o rtable3_clnt.c

rtable2_clnt.o : rtable2_clnt.c
	$(COMPILE.c) rtable2_clnt.c

rtable3_clnt.o : rtable3_clnt.c
	$(COMPILE.c) rtable3_clnt.c

#rtable.o : rtable.h
#	$(COMPILE.c) rtable.c

rtable2.o : rtable3.h rtable2.h rtable2_tbl.i
	$(COMPILE.c) rtable2.c
 
rtable3.o : rtable3.h rtable3_tbl.i
	$(COMPILE.c) rtable3.c

rtable_main.o : rtable3.h
	$(COMPILE.c) rtable_main.c

parser.c : parser.y appt.h lexer.h
	yacc parser.y
	sed s/yy/yyy/g y.tab.c > parser.c
	rm y.tab.c

parser.h : parser.y
	yacc -d parser.y
	sed s/yy/yyy/g y.tab.h > parser.h
	rm y.tab.h y.tab.c

lexer.c: lexer.l lexer.h parser.h
	lex lexer.l
	sed s/yy/yyy/g lex.yy.c > lexer.c
	rm lex.yy.c

clean::
	rm -f core errs *.o *% *.BAK getdate.c ${CMDS} *.pg  *_xdr* *_clnt* \
	agent.h rtable2.h rtable3.h appt.h rtable2_tbl.i rtable3_tbl.i  \
	parser.h parser.c lexer.c *.r1 *.r2 $(REORDER)

clean-reorder: subdir_clean
	rm -f *.o core $(CMDS) *.orig *.rej *.r1 *.r2 $(REORDER)

fast_install: install_bins

install: install_normal_bins install_common
install_common: ${SCRIPTS} install_bins install_sources install_subdir_info install_man install_templates strings_multi_domain

install_man:: cm.1 rpc.cmsd.1 cm_insert.1 cm_delete.1 cm_lookup.1 upgrade_cm.1
	-@if [ ! -d ${MANDIR}/man${MANSECT} ]; then \
		mkdir -p ${MANDIR}/man${MANSECT}; \
	fi
	-@install -m 644 cm.1 ${MANDIR}/man${MANSECT}/cm.${MANSECT}
	-@install -m 644 rpc.cmsd.1 ${MANDIR}/man${MANSECT}/rpc.cmsd.${MANSECT}
	-@install -m 644 cm_insert.1 ${MANDIR}/man${MANSECT}/cm_insert.${MANSECT}
	-@install -m 644 cm_delete.1 ${MANDIR}/man${MANSECT}/cm_delete.${MANSECT}
	-@install -m 644 cm_lookup.1 ${MANDIR}/man${MANSECT}/cm_lookup.${MANSECT}
	-@install -m 644 upgrade_cm.1 ${MANDIR}/man${MANSECT}/upgrade_cm.${MANSECT}

# needed for the XView Makefile.master install
install_sources:

install_templates: $(RUNTIME.tpl)
	-install -d $(TEMPLATES_DIR)
	-install -m 644 $(RUNTIME.tpl) $(TEMPLATES_DIR)

install-reorder:: install_reorder_bins install_common
