
            SHELL = /bin/sh

              TOP = ../
      CURRENT_DIR = ./src

               AR = ar clq
  BOOTSTRAPCFLAGS =
               AS = as

         COMPRESS = compress
              CPP = /lib/cpp $(STD_CPP_DEFINES)
    PREPROCESSCMD = cc -E $(STD_CPP_DEFINES)
               LD = ld
             LINT = lint
      LINTLIBFLAG = -C
         LINTOPTS = -axz
               LN = ln -s
             MAKE = make
               MV = mv
               CP = cp
        MKDIRHIER = mkdir

           RANLIB = ranlib
  RANLIBINSTFLAGS =

               RM = rm -f
            TROFF = psroff
         MSMACROS = -ms
              TBL = tbl
              EQN = eqn
     STD_INCLUDES =
  STD_CPP_DEFINES =
      STD_DEFINES =
 EXTRA_LOAD_FLAGS =
  EXTRA_LIBRARIES =
             TAGS = ctags

    SHAREDCODEDEF = -DSHAREDCODE
         SHLIBDEF = -DSUNSHLIB

    PROTO_DEFINES =

      PROJECTROOT = $(TOP)

     TOP_INCLUDES = -I$(TOP)

      CDEBUGFLAGS = -O
        CCOPTIONS = -pipe

      ALLINCLUDES = $(INCLUDES) $(EXTRA_INCLUDES) $(TOP_INCLUDES) $(STD_INCLUDES)
       ALLDEFINES = $(ALLINCLUDES) $(STD_DEFINES) $(EXTRA_DEFINES) $(PROTO_DEFINES) $(DEFINES)
           CFLAGS = $(CDEBUGFLAGS) $(CCOPTIONS) $(ALLDEFINES) $(PICFLAGS)
        LINTFLAGS = $(LINTOPTS) -DLINT $(ALLDEFINES)

           LDLIBS = -L$(USRLIBDIR) $(SYS_LIBRARIES) $(EXTRA_LIBRARIES)

        LDOPTIONS = $(CDEBUGFLAGS) $(CCOPTIONS) $(LOCAL_LDFLAGS)

   LDCOMBINEFLAGS = -X -r
      DEPENDFLAGS =

        MACROFILE = sun.cf
           RM_CMD = $(RM) *.CKP *.ln *.BAK *.bak *.o core errs ,* *~ *.a .emacs_* tags TAGS make.log MakeOut

# -------------------------------------------------------------------------
# X Window System Build Parameters
# $XConsortium: Project.tmpl,v 1.137 91/07/30 22:57:01 rws Exp $

# -------------------------------------------------------------------------
# X Window System make variables; this need to be coordinated with rules

          PATHSEP = /
        USRLIBDIR = /lib
           BINDIR = /bin
          INCROOT = /include
           INCDIR = /include/X11


#  SVR4_LANG = $(BUILDTOOL)/SC2.0.1
       CC_4 = cc
       CC_5 = $(SVR4_LANG)/cc
         CC = $(CC_$(WHICH_OS))
  CCOPTIONS = 
STD_DEFINES =
CDEBUGFLAGS = -O

    DESTDIR = $(PEXLIBHOME)

HEADERS = PEXlib.h \
	  PEXlibint.h \
	  PEX.h \
	  PEXproto.h \
	  PEXprotost.h \
	  pl_global_def.h \
	  pl_oc_util.h \
	  pl_util.h

INSTALL_HEADERS = PEX.h \
                  PEXlib.h

SRCS =  pl_escape.c \
	pl_font.c \
	pl_free.c\
	pl_lut.c \
	pl_nameset.c \
        pl_oc_attr.c \
        pl_oc_enc.c \
        pl_oc_dec.c \
	pl_oc_prim.c \
	pl_oc_struct.c \
	pl_oc_util.c \
	pl_pc.c\
	pl_pick.c \
        pl_rdr.c \
	pl_sc.c \
	pl_startup.c \
	pl_struct.c \
	pl_wks.c \
	pl_util.c \
	x5.c


OBJS =  $(SRCS:.c=.o)

INCLUDES = -I../include -I. -I$(OPENWINHOME)/include

WHICH_OS:sh=/usr/bin/uname -r | /usr/bin/cut -f1 -d.

VERSION_LEVEL_4 = 1.0
VERSION_LEVEL_5 = 1
  VERSION_LEVEL = $(VERSION_LEVEL_$(WHICH_OS))

      AR_4 = ar clvq
      AR_5 = ar cvq
        AR = $(AR_$(WHICH_OS))

  RANLIB_4 = ranlib
  RANLIB_5 = echo
    RANLIB = $(RANLIB_$(WHICH_OS))

 LDFLAGS_4 = -assert pure-text
 LDFLAGS_5 = -G -z nodefs -h libPEX5.so.$(VERSION_LEVEL)
   LDFLAGS = $(LDFLAGS_$(WHICH_OS))

PICFLAGS_4 = -pic
PICFLAGS_5 = -K pic
  PICFLAGS = $(PICFLAGS_$(WHICH_OS))

CCOPTIONS_4 =
CCOPTIONS_5 = -D__SVR4__ -DSYSV 
  CCOPTIONS = $(CCOPTIONS_$(WHICH_OS))

  INSTALL_4 = install -c
  INSTALL_5 = cp
    INSTALL = $(INSTALL_$(WHICH_OS))

     INSTPGMFLAGS_4 =
     INSTBINFLAGS_4 = -m 0755
     INSTUIDFLAGS_4 = -m 4755
     INSTLIBFLAGS_4 = -m 0644
     INSTINCFLAGS_4 = -m 0444
     INSTMANFLAGS_4 = -m 0444
     INSTDATFLAGS_4 = -m 0444
    INSTKMEMFLAGS_4 = -m 4755

     INSTPGMFLAGS_5 = -p
     INSTBINFLAGS_5 = -p
     INSTUIDFLAGS_5 = -p
     INSTLIBFLAGS_5 = -p
     INSTINCFLAGS_5 = -p
     INSTMANFLAGS_5 = -p
     INSTDATFLAGS_5 = -p
    INSTKMEMFLAGS_5 = -p

       INSTPGMFLAGS = $(INSTPGMFLAGS_$(WHICH_OS))
       INSTBINFLAGS = $(INSTBINFLAGS_$(WHICH_OS))
       INSTUIDFLAGS = $(INSTUIDFLAGS_$(WHICH_OS))
       INSTLIBFLAGS = $(INSTLIBFLAGS_$(WHICH_OS))
       INSTINCFLAGS = $(INSTINCFLAGS_$(WHICH_OS))
       INSTMANFLAGS = $(INSTMANFLAGS_$(WHICH_OS))
       INSTDATFLAGS = $(INSTDATFLAGS_$(WHICH_OS))
       INSTMEMFLAGS = $(INSTMEMFLAGS_$(WHICH_OS))
 
 


all::
	$(_NULLCMD_)
	$(_NULLCMD_)
	$(_NULLCMD_)

.c.o:
	$(_NULLCMD_)
	$(_NULLCMD_)
	$(_NULLCMD_)
	$(RM) $@
	$(CC) -c $(CFLAGS) $(_NOOP_) $*.c

clean::
	$(_NULLCMD_)
	$(_NULLCMD_)
	$(_NULLCMD_)

all:: libPEX5.a

libPEX5.a: $(OBJS)
	$(RM) $@
	$(AR) $@ $(OBJS)
	$(RANLIB) $@
	$(LD) -o $(@:.a=.so.$(VERSION_LEVEL)) \
		$(LDFLAGS) $(OBJS)
	@if [ $(WHICH_OS) = "5" ]; then \
	    $(RM) $(@:.a=.so);	\
	    ln -s $(@:.a=.so.$(VERSION_LEVEL)) $(@:.a=.so);	\
	fi
	

install:: libPEX5.a
	@if [ -d $(DESTDIR)$(USRLIBDIR) ]; then set +x; \
	else (set -x; $(MKDIRHIER) $(DESTDIR)$(USRLIBDIR)); fi
	$(INSTALL) $(INSTLIBFLAGS) libPEX5.a $(DESTDIR)$(USRLIBDIR)
	$(INSTALL) $(INSTLIBFLAGS) libPEX5.so.$(VERSION_LEVEL) \
		$(DESTDIR)$(USRLIBDIR)/libPEX5.so.$(VERSION_LEVEL)
	$(RANLIB) $(RANLIBINSTFLAGS) $(DESTDIR)$(USRLIBDIR)/libPEX5.a
	@if [ $(WHICH_OS) = "5" ]; then \
	    (cd $(DESTDIR)$(USRLIBDIR); \
	    $(RM) libPEX5.so ;	\
	    ln -s libPEX5.so.$(VERSION_LEVEL) libPEX5.so);	\
	fi

lintlib:: llib-lPEX5.ln

llib-lPEX5.ln: $(SRCS)
	$(RM) $@
	$(LINT) $(LINTLIBFLAG)PEX5 $(LINTFLAGS) $(SRCS)

install.ln:: llib-lPEX5.ln
	@if [ -d $(DESTDIR)$(LINTLIBDIR) ]; then set +x; \
	else (set -x; $(MKDIRHIER) $(DESTDIR)$(LINTLIBDIR)); fi
	$(INSTALL) -c $(INSTLIBFLAGS) llib-lPEX5.ln $(DESTDIR)$(LINTLIBDIR)

includes::
	@if [ -d $(DESTDIR)$(INCROOT) ]; then set +x; \
	else (set -x; $(MKDIRHIER) $(DESTDIR)$(INCROOT)); fi
	@if [ -d $(DESTDIR)$(INCDIR) ]; then set +x; \
	else (set -x; $(MKDIRHIER) $(DESTDIR)$(INCDIR)); fi
	@if [ -d $(DESTDIR)$(INCDIR)/PEX5 ]; then set +x; \
	else (set -x; $(MKDIRHIER) $(DESTDIR)$(INCDIR)/PEX5); fi
	@(set -x; cd $(DESTDIR)$(INCDIR)/PEX5; for i in $(INSTALL_HEADERS); do \
	$(RM) $$i; \
	$(LN) $(BUILDINCTOP)/../$(CURRENT_DIR)/$$i .; \
	done)

install:: $(INSTALL_HEADERS)
	@if [ -d $(DESTDIR)$(INCROOT) ]; then set +x; \
	else (set -x; $(MKDIRHIER) $(DESTDIR)$(INCROOT)); fi
	@if [ -d $(DESTDIR)$(INCDIR) ]; then set +x; \
	else (set -x; $(MKDIRHIER) $(DESTDIR)$(INCDIR)); fi
	@if [ -d $(DESTDIR)$(INCDIR)/PEX5 ]; then set +x; \
	else (set -x; $(MKDIRHIER) $(DESTDIR)$(INCDIR)/PEX5); fi
	@case '${MFLAGS}' in *[i]*) set +e;; esac; \
	for i in $(INSTALL_HEADERS); do \
	(set -x; $(INSTALL) $(INSTINCFLAGS) $$i $(DESTDIR)$(INCDIR)/PEX5); \
	done

extract::
	sccs get $(SRCS)
	sccs get $(HEADERS)

depend:: $(DEPEND)

$(DEPEND):
	@echo "checking $@ over in $(DEPENDSRC) first..."; \
	cd $(DEPENDSRC); $(MAKE); \
	echo "okay, continuing in $(CURRENT_DIR)"

depend::
	$(DEPEND) $(DEPENDFLAGS) -s "# DO NOT DELETE" -- $(ALLDEFINES) -- $(SRCS)

lint:
	$(LINT) $(LINTFLAGS) $(SRCS) $(LINTLIBS)
lint1:
	$(LINT) $(LINTFLAGS) $(FILE) $(LINTLIBS)

# -------------------------------------------------------------------------
# common rules for all Makefiles - do not edit

emptyrule::

clean::
	$(RM_CMD) "#"*

Makefile:: $(IMAKE)

$(IMAKE):
	@(cd $(IMAKESRC); if [ -f Makefile ]; then \
	echo "checking $@ in $(IMAKESRC) first..."; $(MAKE) all; else \
	echo "bootstrapping $@ from Makefile.ini in $(IMAKESRC) first..."; \
	$(MAKE) -f Makefile.ini BOOTSTRAPCFLAGS="$(BOOTSTRAPCFLAGS)"; fi; \
	echo "okay, continuing in $(CURRENT_DIR)")

Makefile::
	-@if [ -f Makefile ]; then set -x; \
	$(RM) Makefile.bak; $(MV) Makefile Makefile.bak; \
	else exit 0; fi
	$(IMAKE_CMD) -DTOPDIR=$(TOP) -DCURDIR=$(CURRENT_DIR)

tags::
	$(TAGS) -w *.[ch]
	$(TAGS) -xw *.[ch] > TAGS

saber:
	# load $(ALLDEFINES) $(SRCS)

osaber:
	# load $(ALLDEFINES) $(OBJS)

# -------------------------------------------------------------------------
# empty rules for directories that do not have SUBDIRS - do not edit

install::
	@echo "install in $(CURRENT_DIR) done"

install.man::
	@echo "install.man in $(CURRENT_DIR) done"

Makefiles::

includes::

# -------------------------------------------------------------------------
# dependencies generated by makedepend



