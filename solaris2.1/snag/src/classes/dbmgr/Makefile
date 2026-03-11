#
#ident	"@(#)Makefile	1.17	92/09/03 SMI"
#
# Copyright (c) 1991 by Sun Microsystems, Inc.
#

# Define the class name
CLASS = 	database
CLASS_VERS=	2.0

# Define the C-program method names as target variables (one per method)
ADMDISPLAY =		admintool.display

# Define the shell script method names to be installed in the class
SCRIPTS =

# Define miscellaneous text files to be installed in the class
HELP =			dbmgr.info  db_item.info  gfm.info $(CLASS).hh
# alternate name for dbmgr.info so it's accessible using class name
HELPLINK =		$(CLASS).info $(CLASS).$(CLASS_VERS).info
TELLABOUT =		.info.text
SMALLICON =		.$(CLASS).$(CLASS_VERS).icon
TXTS =		$(TELLABOUT) $(SMALLICON)

# Define the files that are output from Guide and need further postprocessing
POSTGUIDE =		dbmgr.info

# Define the object files for each C-program to be built
ADMDISPLAY_OBJ =	db_util.o       dbmgr_ui.o      gfm.o  \
                        group.o         dbmgr_stubs.o   doubleclick.o  \
                        gfm_load_dir.o  gfm_ui.o        gio_path.o  \
                        group_data.o    disp_env.o

# Define the set of C-program methods to be made (list of method targets)
METHODS =

PROGS =		$(ADMDISPLAY)

# Define the set of C-program object files created by this Makefile
METHODS_OBJ =

OBJECTS =	$(ADMDISPLAY_OBJ)

# Define the set of C-program source files used by this Makefile
SRCS =		$(OBJECTS:.o=.c)

# Define the set of files to be cleaned up by this Makefile
CLOBBERFILES =	$(PROGS) *%

# Define the exported headers for this class
EXPHDRS =

include ../Makefile.classes

# Following variables define where to find header files
LOCINC =	.
RELINC =	../database ../lib/libadmdb
GENINC =	$(OPENWINHOME)/include
CPPFLAGS =	-DSVR4 $(LOCINC:%=-I%) $(RELINC:%=-I%) $(GENINC:%=-I%) \
		$(CPPFLAGS.master)

LIBADMAPM =     -ladmapm -ladmagt -ladmsec -ladmcom -lrpcsvc
LIBXVIEW =	-L$(OPENWINHOME)/lib -lxview -lolgx -lX11 -lsocket -lnsl -lgen
LIBADMDB =	-L$(ROOTADMINCLASSLIBDIR) -ladmdb -ladmutil

# Definition of full path target definitions (based on Makefile.class)
ROOTUSRINCL =		$(ROOT)/usr/include/admin
ROOTUSRINCLEXP=		$(EXPHDRS:%=$(ROOTUSRINCL)/%)
ROOTADMINCLASSDIR =	$(ROOTADMINCLASS)/$(CLASS).$(CLASS_VERS)
ROOTADMINCLASSPROGS =	$(PROGS:%=$(ROOTADMINCLASSDIR)/%)
ROOTADMINCLASSTXTS =	$(TXTS:%=$(ROOTADMINCLASSDIR)/%)
ROOTADMINCLASSTELLABOUT = $(ADMTELLABOUT:%=$(ROOTADMINCLASSDIR)/%)

ROOTADMINHELPDIR =	$(ROOTADMINCLASS)/locale/C/help
ROOTADMINHELPINFO =	$(HELP:%=$(ROOTADMINHELPDIR)/%)
ROOTADMINHELPLINK = 	$(HELPLINK:%=$(ROOTADMINHELPDIR)/%)

# Following defines protections under which methods should be installed.
$(ROOTUSRINCLEXP) 	:=	FILEMODE = 644
$(ROOTADMINCLASSPROGS) 	:=	FILEMODE = 0711
$(ROOTADMINHELPINFO)	:=	FILEMODE = 0644

$(ROOTADMINCLASSDIR)	:=	DIRMODE = 711

# Conditional redefinition of objects based upon method
$(ADMDISPLAY)		:= OBJS = $(ADMDISPLAY_OBJ)

# Conditional redefinition of libraries based upon method
$(ADMDISPLAY)		:= LIBS = $(LIBXVIEW) $(LIBADMAPM) $(LIBADMDB)

# Conditional redefinition of install procedure for symlinks
$(HELPLINK)	:= INS.file = $(RM) $@; $(SYMLINK) ./dbmgr.info $@
$(ROOTADMINHELPLINK)	:= INS.file = $(RM) $@; $(SYMLINK) ./dbmgr.info $@
$(ROOTADMINCLASSTELLABOUT)	:= INS.file = $(RM) $(ROOTADMINCLASSTELLABOUT); $(SYMLINK) $(ADMTELLABOUT_LINK) $(ROOTADMINCLASSTELLABOUT)

LDLIBS +=	$(LIBS) -lintl

# No changes required below this line for adding new methods
.KEEP_STATE:

all: 		$(PROGS) $(POSTGUIDE) $(TXTS) $(HELPLINK) 

$(PROGS):	$$(OBJS)
		$(LINK.c) -o $@ $(OBJS) $(LDLIBS)
		$(POST_PROCESS)

# Following rule triggers only at build/install time - It takes as input the
# files produced by gxv (devGuide) that have been saved under an alternate
# name, modifies them, and produces as output a new version with the same name
# as the file originally produced by gxv.  It assumes that its input files
# (*.gxv_output) have already been gotten out of sccs.  
$(POSTGUIDE):	$$@.gxv_output $$@.postprocess
		sed -f $@.postprocess < $@.gxv_output > $@

# Following rule triggers only at development time - When it senses that gxv
# (devGuide) has been executed recently, it saves some of the files output by
# gxv under an alternate name.  The rule is not supposed to trigger at build
# time -- but may do so if *.gxv_output was gotten out of sccs after *_ui.h.
# If this happens, the `cp` will fail, `make` will ignore the failure, and no
# harm will be done.  
%.gxv_output:	dbmgr_ui.h
		?-cp $* $@

install:	all $(ROOTADMINCLASSDIR) $(ROOTADMINCLASSPROGS) \
		$(ROOTADMINCLASSSCRIPTS) $(ROOTADMINHELPINFO) \
		$(ROOTADMINHELPLINK) $(ROOTADMINCLASSTXTS) \
		$(ROOTADMINCLASSTELLABOUT)

install_h:	$(ROOTUSRINCLEXP)

$(ROOTUSRINCL)/%: %
	$(INS.file)

$(ROOTADMINCLASS)/$(CLASS).$(CLASS_VERS)/%: %
	$(INS.file)

$(ROOTADMINCLASSDIR):
	$(INS.dir)

$(ROOTADMINHELPDIR)/%: %
	$(INS.file)

$(HELPLINK):
	$(INS.file)

$(ADMTELLABOUT): FRC

lint:		lint_SRCS

clean:
	$(RM) $(OBJECTS)

include ../Makefile.targ
