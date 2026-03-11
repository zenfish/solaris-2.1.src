#
# @(#)Makefile 1.2 92/04/20 SMI
#
# Copyright (C) 1992 by Sun Microsystems, Inc.
#
SRCDIR		= ../src
INCDIR		= ../inc
INCDIR2		= $(SRCDIR)/C

CGDIR		= cg89
OBJDIR		= $(CGDIR)
WORKDIR		= $(CGDIR)/tmp
LINTDIR		= .

DESTDIR		= .
INSTDIR		= $(DESTDIR)/usr/ccs/lib
HDRDIR		= $(DESTDIR)/usr/include

AR		= /usr/ccs/bin/ar
CHOWN		= chown
CP		= cp
GREP		= /bin/grep
INSTALL		= /usr/sbin/install
LORDER		= /usr/ccs/bin/lorder
M4		= /usr/ccs/bin/m4
MV		= /bin/mv
OLDLS		= /usr/ucb/ls
RANLIB		= :
RM		= /bin/rm
TSORT		= /usr/ccs/bin/tsort

CPP		= /usr/ccs/lib/cpp
CC		= cc
LINT		= lint
SCC		= $(CC)
SPP		= $(CC) -Xs

FPDEF		= -DCG89
DEFINES		= -DSUNSOFT -DELFOBJ
INCLUDE		= -I$(INCDIR) -I$(INCDIR2)

CPPFLAGS	= $(DEFINES) $(INCLUDE)

CFLAGS		= -Xa -xO4 $(CPPFLAGS)
LINTFLAGS	= $(CPPFLAGS)
M4FLAGS		= -D__STDC__ $(DEFINES)
SCCFLAGS	= $(INCLUDE)
SPPFLAGS	= -D__STDC__ $(CPPFLAGS)

CPP.S		= $(SPP) $(SPPFLAGS) -D_ASM $(FPDEF) -E
CPPP.S		= $(CPP.S) -DPROF
COMPILE.S	= $(SCC) $(SCCFLAGS) -c
COMPILP.S	= $(COMPILE.S) -DPROF
COMPILE.c	= $(CC) $(CFLAGS) -DIEEE $(IL) -c $(FPDEF)
COMPILP.c	= $(COMPILE.c) -p

IL		= $(CGDIR)/misc/locallibm.il
LLIBSRC		= llib-lm
LLIB.LN		= $(CGDIR)/misc/llib-lm.ln

#
# include files setup before running make
#
HDRINC		= math.h floatingpoint.h sys/ieeefp.h
ASMINC		= $(INCDIR2)/libm.h $(INCDIR2)/libm_synonyms.h
ALLINC		= $(HDRINC:%=$(INCDIR)/%) $(ASMINC) \
	  	  $(INCDIR2)/libm_cdefs.h $(INCDIR2)/libm_protos.h 

.INIT:		$(ALLINC)

LIBM		= libm.a
LIBS		= $(OBJDIR)/libs/$(LIBM)
LIBP		= $(OBJDIR)/libp/$(LIBM)

.PRECIOUS:	$(LIBS) $(LIBP)

INSTALLFILES	= libm.a
INSTALLPROFS    = libp/libm.a
INSTALLLINTS	= llib-lm.ln

INSTALLDESTF	= $(INSTALLFILES:%=$(INSTDIR)/%) \
		  $(INSTALLPROFS:%=$(INSTDIR)/%) \
		  $(INSTALLLINTS:%=$(INSTDIR)/%) \
		  $(HDRINC:%=$(HDRDIR)/%)

COBJS	= \
	_SVID_error.o \
	_TBL_atan.o \
	_TBL_cos.o \
	_TBL_exp2.o \
	_TBL_ipio2.o \
	_TBL_log.o \
	_TBL_log2.o \
	_TBL_sin.o \
	_TBL_tan.o \
	__rem_pio2m.o \
	acos.o \
	acosh.o \
	asin.o \
	asinh.o \
	atan2.o \
	atanh.o \
	cbrt.o \
	cosh.o \
	erf.o \
	expm1.o \
	fp_class.o \
	hypot.o \
	ieee_vals.o \
	j0.o \
	j1.o \
	jn.o \
	lgamma.o \
	log10.o \
	log1p.o \
	logb.o \
	matherr.o \
	pow.o \
	scalb.o \
	sigfpe.o \
	significand.o \
	sinh.o \
	sinpi.o \
	tanh.o

SOBJS	= \
	__cos.o \
	__rem_pio2.o \
	__sin.o \
	__swapFLAGS.o \
	__tan.o \
	atan.o \
	cos.o \
	exp.o \
	fabs.o \
	finite.o \
	floor.o \
	fmod.o \
	ieee_func.o \
	isnan.o \
	log.o \
	nextafter.o \
	remainder.o \
	rint.o \
	rndint.o \
	sin.o \
	sqrt.o \
	tan.o

CSRCS		= $(COBJS:%.o=$(SRCDIR)/C/%.c)

NDPOBJS		= $(COBJS)
DEPOBJS		= $(SOBJS)

LIBSNDPOBJS	= $(NDPOBJS:%=$(OBJDIR)/libs/indep/%)
LIBPNDPOBJS	= $(NDPOBJS:%=$(OBJDIR)/libp/indep/%)
LIBSDEPOBJS	= $(DEPOBJS:%=$(OBJDIR)/libs/dep/%)
LIBPDEPOBJS	= $(DEPOBJS:%=$(OBJDIR)/libp/dep/%)

LIBSOBJS	= $(LIBSNDPOBJS) $(LIBSDEPOBJS)
LIBPOBJS	= $(LIBPNDPOBJS) $(LIBPDEPOBJS)

all: setup $(IL) $(LIBSOBJS) $(LIBPOBJS) $(LIBS) $(LIBP) $(LLIB.LN) roundup

#
# libm build rules
#
$(OBJDIR)/libs/indep/%.o: $(SRCDIR)/C/%.c $(ALLINC) $(IL)
	$(COMPILE.c) -o $@ $<

$(OBJDIR)/libs/dep/%.o: $(SRCDIR)/sparc/common/%.S $(ASMINC)
	cp $< $(WORKDIR)/tmp.c
	@chmod 666 $(WORKDIR)/tmp.c
	$(CPP.S) $(WORKDIR)/tmp.c > $(WORKDIR)/tmp.s
	$(COMPILE.S) -o $@ $(WORKDIR)/tmp.s

$(OBJDIR)/libp/indep/%.o: $(SRCDIR)/C/%.c $(ALLINC) $(IL)
	$(COMPILP.c) -o $@ $<

$(OBJDIR)/libp/dep/%.o: $(SRCDIR)/sparc/common/%.S $(ASMINC)
	cp $< $(WORKDIR)/tmp.c
	@chmod 666 $(WORKDIR)/tmp.c
	$(CPPP.S) $(WORKDIR)/tmp.c > $(WORKDIR)/tmp.s
	$(COMPILP.S) -o $@ $(WORKDIR)/tmp.s

$(LIBS): $(LIBSOBJS)
	$(AR) cru $(LIBS) $(LIBSOBJS)

$(LIBP): $(LIBPOBJS)
	$(AR) cru $(LIBP) $(LIBPOBJS)

$(LIBS)(%.o): %.o
	@true

$(LIBP)(%.o): %.o
	@true

setup: FRC
	@if test `umask` -ne 2; then \
		echo umask `umask` not permitted - terminate; \
		exit 5; \
	fi
	@if test ! -d $(OBJDIR)/misc; then mkdir -p $(OBJDIR)/misc; fi
	@if test ! -d $(OBJDIR)/libs/dep; then mkdir -p $(OBJDIR)/libs/dep; fi
	@if test ! -d $(OBJDIR)/libs/indep; then mkdir -p $(OBJDIR)/libs/indep; fi
	@if test ! -d $(OBJDIR)/libp/dep; then mkdir -p $(OBJDIR)/libp/dep; fi
	@if test ! -d $(OBJDIR)/libp/indep; then mkdir -p $(OBJDIR)/libp/indep; fi
	@if test ! -d $(WORKDIR); then mkdir -p $(WORKDIR); fi

$(IL): $(SRCDIR)/sparc/$(CGDIR)/dependent.m4 $(SRCDIR)/sparc/common/libm.m4
	@$(M4) $(FPDEF) $(M4FLAGS) -D_ASM \
		$(SRCDIR)/sparc/$(CGDIR)/dependent.m4 \
		$(SRCDIR)/sparc/common/libm.m4 > $(WORKDIR)/tmp.cpp1
	@cat $(INCDIR2)/libm_synonyms.h \
		$(WORKDIR)/tmp.cpp1 > $(WORKDIR)/tmp.cpp2
	@$(CPP) $(CPPFLAGS) $(WORKDIR)/tmp.cpp2 > $@
	@$(RM) $(WORKDIR)/tmp.cpp1 $(WORKDIR)/tmp.cpp2
	@echo $@ created with `wc -w < $@` words

$(LLIB.LN): $(LLIBSRC)
	$(LINT) -nvxc -om $(LLIBSRC)
	$(MV) llib-lm.ln $(LLIB.LN)

roundup: FRC
	@if test -x $(OLDLS); then \
		$(OLDLS) -ilgsLF $(LIBS) $(LIBP) > $(OBJDIR)/new.stamp; \
	else \
		ls -ilgsLF $(LIBS) $(LIBP) > $(OBJDIR)/new.stamp; \
	fi
	@if cmp -s $(OBJDIR)/good.stamp $(OBJDIR)/new.stamp; then \
		echo $(LIBS) $(LIBP) have not changed: skip lorder/tsort; \
	else \
		(echo $(LIBS) has changed - start lorder/tsort/ar;\
		echo rm -rf $(WORKDIR); \
		/bin/rm -rf $(WORKDIR); \
		echo mkdir $(WORKDIR); \
		mkdir $(WORKDIR); \
		echo $(CP) indep $(WORKDIR); \
		$(CP) $(LIBSNDPOBJS) $(WORKDIR); \
		echo $(CP) dep $(WORKDIR); \
		$(CP) $(LIBSDEPOBJS) $(WORKDIR); \
		(cd $(WORKDIR); \
		echo ar cr lib.a lorder tsort; \
		$(AR) cr lib.a `$(LORDER) *.o | $(TSORT)`; \
		$(RANLIB) lib.a); \
		echo mv $(WORKDIR)/lib.a $(LIBS); \
		mv $(WORKDIR)/lib.a $(LIBS); \
		echo $(LIBP) has changed - start lorder/tsort/ar; \
		/bin/rm -rf $(WORKDIR)/*; \
		echo $(CP) indep $(WORKDIR); \
		$(CP) $(LIBPNDPOBJS) $(WORKDIR); \
		echo $(CP) dep $(WORKDIR); \
		$(CP) $(LIBPDEPOBJS) $(WORKDIR); \
		(cd $(WORKDIR); \
		echo ar cr lib.a lorder tsort; \
		$(AR) cr lib.a `$(LORDER) *.o | $(TSORT)`; \
		$(RANLIB) lib.a); \
		echo mv $(WORKDIR)/lib.a $(LIBP); \
		mv $(WORKDIR)/lib.a $(LIBP); \
		echo rm -rf $(WORKDIR); \
		/bin/rm -rf $(WORKDIR); \
		(if test -x $(OLDLS); then \
			$(OLDLS) -ilgsLF $(LIBS) $(LIBP) > $(OBJDIR)/good.stamp; \
		else \
			ls -ilgsLF $(LIBS) $(LIBP) > $(OBJDIR)/good.stamp; \
		fi); \
		echo $(LIBS) $(LIBP) done with lorder/tsort/ar); \
	fi

install install_bundled: all $(INSTDIR) $(INSTALLDESTF)
	@echo done installation 

clobber clean: FRC
	rm -rf $(CGDIR) a.out core errs *.o

lint: $(CSRCS)
	$(LINT) $(LINTFLAGS) $(CSRCS) \
		1>$(LINTDIR)/lint.output 2>$(LINTDIR)/lint.error 
	@echo $(LINT) created $(LINTDIR)/lint.output $(LINTDIR)/lint.error

$(INSTDIR): FRC
	@if test ! -d $(INSTDIR)/libp; then \
		mkdir -p $(INSTDIR)/libp; \
		if $(CHOWN) bin $(INSTDIR) $(INSTDIR)/libp; then \
			echo OK $(CHOWN) bin $(INSTDIR) $(INSTDIR)/libp; \
		else \
			echo FAIL $(CHOWN) bin $(INSTDIR) $(INSTDIR)/libp; \
		fi; \
	fi
	@if test ! -d $(HDRDIR)/sys; then \
		mkdir -p $(HDRDIR)/sys; \
		if $(CHOWN) bin $(HDRDIR) $(HDRDIR)/sys; then \
			echo OK $(CHOWN) bin $(HDRDIR) $(HDRDIR)/sys; \
		else \
			echo FAIL $(CHOWN) bin $(HDRDIR) $(HDRDIR)/sys; \
		fi; \
	fi

$(INSTDIR)/libm.a: $(LIBS)
	$(INSTALL) -f $(INSTDIR) $(LIBS)
 
$(INSTDIR)/libp/libm.a: $(LIBP)
	$(INSTALL) -f $(INSTDIR)/libp $(LIBP)

$(INSTDIR)/llib-lm.ln: $(LLIB.LN)
	$(INSTALL) -f $(INSTDIR) $(LLIB.LN)

$(HDRDIR)/sys/%.h: $(INCDIR)/sys/%.h
	$(INSTALL) -f $(HDRDIR)/sys $<

$(HDRDIR)/%.h: $(INCDIR)/%.h
	$(INSTALL) -f $(HDRDIR) $<

FRC:
