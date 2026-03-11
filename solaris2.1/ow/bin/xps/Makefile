#
# @(#)Makefile 1.7 91/01/11
#
CFILES.xps	= xps.c

CFILES.basic	= lines.c \
		  simple.c \
		  spiral.c

CFILES.Hello2	= Hello2.c \
		  Hello2_ui.c

CFILES.sausage	= sausage.c \
		  sausage_ui.c

CPSFILES.xps	= xps.cps

CPSFILES.basic  = lines.cps \
		  simple.cps

CPSFILES.Hello 	= Hello.cps

HDRS.xps	= xps.h

HDRS.basic	= lines.h \
		  simple.h

HDRS.Hello	= Hello.h

HDRS.Hello2	= Hello2_ui.h

HDRS.sausage	= sausage_ui.h

MKFILE		= Makefile.customer

CMDS		= lines \
		  simple \
		  spiral \
		  xps

CMDS.spc	= Hello2 \
		  sausage

CFILESALL	= ${CFILES.xps} ${CFILES.basic} \
		  ${CFILES.Hello2} ${CFILES.sausage}
CPSFILESALL	= ${CPSFILES.xps} ${CPSFILES.basic} \
		  $(CPSFILES.Hello)
HDRS_CPS	= ${HDRS.xps} ${HDRS.basic} \
		  $(HDRS.Hello)
HDRSALL		= ${HDRS.xps} ${HDRS.basic} \
		  $(HDRS.Hello) $(HDRS.Hello2) $(HDRS.sausage)
SRCSALL		= $(CFILESALL) $(CPSFILESALL) $(MKFILE)
SRCINSTALL	= ${CFILESALL} ${CPSFILESALL} \
		  $(HDRS.Hello2) $(HDRS.sausage) README
SRCDIR		= /usr/share/src/sun/xview
SRCINSTDIR	= ${DESTDIR}${SRCDIR}/demos/xvps
INFOFILE	=
MANSECT		= n

.KEEP_STATE:

all::   ${HDRSALL} ${CMDS} $(CMDS.spc)

include Makefile.master

.c.o:
	${CC} $(CFLAGS_NOT_ROI_DATA) -c $<

.cps.h:
	${OPENWINHOME}/bin/cps $<

${CMDS}:  $$@.c
	${CC} ${LDFLAGS} ${CFLAGS_NOT_ROI_DATA} -DSTANDALONE $@.c -o $@ \
	${SUNVIEW_LIBDIR} ${X_LIBDIR} ${C_LIBDIR} \
	${BUILD_STATIC} -lxvps ${NODESKSET_LIBS} -lcps

$(CMDS.spc):  $$@_ui.o $$@.c $(HDRS.$$@)
	${CC} ${LDFLAGS} ${CFLAGS_NOT_ROI_DATA} -DMAIN $@.c -o $@ \
	$@_ui.o ${SUNVIEW_LIBDIR} ${X_LIBDIR} ${C_LIBDIR} \
	${BUILD_STATIC} -lxvps ${NODESKSET_LIBS} -lcps

#gprof::
#
lint:: 
	${MAKE} ${MFLAGS} ${COMMONFLAGS} lint

fast_install: install_demos 

install:: install_demos install_sources install_subdir_info install_man 

install_demos::
	-@if [ ! -d ${DESTDIR}/usr/demo/xview ]; \
		then mkdir -p ${DESTDIR}/usr/demo/xview; fi
	-@for i in ${CMDS} $(CMDS.spc); do \
		if [ -f ${DESTDIR}/usr/demo/xview/$$i ]; then \
			rm ${DESTDIR}/usr/demo/xview/$$i; \
		fi; \
		install -m 755 $$i ${DESTDIR}/usr/demo/xview/$$i; \
	done

install_sources:: ${MKFILE} ${SRCINSTALL}
	-@if [ ! -d ${SRCINSTDIR} ]; then mkdir -p ${SRCINSTDIR}; fi
	-@install  -m 644 ${MKFILE} ${SRCINSTDIR}/Makefile
	-@for i in ${SRCINSTALL}  ; do \
		if [ -f ${SRCINSTDIR}/$$i ]; then \
			rm -f ${SRCINSTDIR}/$$i; \
		fi; \
		install -m 644 $$i ${SRCINSTDIR}; \
	done

install_man::

clean::
	rm -f $(CMDS) $(CMDS.spc) $(HDRS_CPS) *.o *% core *.BAK

tags::	$(CFILESALL)
	${CTAGS} $(CFILESALL);

print:	$(SRCSALL)
	lpr -p -Pimagen $(SRCSALL)

tar:
	echo You will want to have an empty directory that you are taring to!
	tar fc - . | rsh ${DESTMACH} \
		"cd ${DESTDIR}${SRCDIR};tar xpBf -"

Hello2: Hello.h
lines: lines.h
simple:	simple.h
spiral: lines.h
