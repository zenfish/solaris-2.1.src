#
# @(#)Makefile 2.25 91/12/17 SMI
#
# CFILES_USER are C files distributed to the user
# CFILES_NO_DISTRIBUTE are non-distributed C files
#

CMDS=	textedit
BINARY=	textedit

CFILES_USER = textedit.c dragdrop.c tooltalk.c
CFILES_NO_DISTRIBUTE = 

HDRS  = textedit.h
INFOFILE = textedit.info

ICONS = \
	textedit.icon 		textedit.mask.icon 	\
	dupedoc_drag.icon	dupedoc_drop.icon


TEXTEDIT_CFLAGS =

SRCSALL   = $(CFILESALL) $(ICONS) $(HDRS) Makefile
CFILESALL = $(CFILES_USER) $(CFILES_NO_DISTRIBUTE)
MANSECT   = 1
CEDIR     = ${DESTDIR}/lib/cetables
TT_TYPE_COMP = ../tooltalk/src/type_comp/tt_type_comp
CE_DB_MERGE  = ../ce/ce_db_merge

#
# Uncomment these lines to get Tool Talk
#
LIB_TOOL += -ltt

#
# Make sure this is above the Makefile.master include
#
all: $(CMDS)

PATH_TO_SUBROOT=../..
include $(PATH_TO_SUBROOT)/Makefile.master
include $(PATH_TO_SUBROOT)/Makefile.reorder
#
# For I18N string extraction (see Makefile.master)
#
TEXTDOMAIN   = textedit.message 

CPPFLAGS += -DTOOLTALK

all-reorder: $(RBIN)

.KEEP_STATE:

$(CMDS):  $(ICONS) $(HDRS) $(OFILES)
	$(ACC) $(CFLAGS_NOT_ROI_DATA) $(OFILES) -o $@ $(LDFLAGS) $(LIB_TOOL) \
	       $(LIBS) 

fast_install: install_bins

install: install_normal_bins install_common strings_single_domain
install-reorder: install_reorder_bins install_common strings_single_domain
install_common: install_subdir_info install_man textedit.types.ce
	CEPATH=${CEDIR}; export CEPATH; \
	   ${CE_DB_MERGE} network -from_ascii textedit.types.ce

install_man: textedit.1
	install -d $(MANDIR)/man$(MANSECT)
	install -m 644 textedit.1 $(MANDIR)/man$(MANSECT)/textedit.$(MANSECT)

#
# Merge the textedit tooltalk types file into the CE database.  This assumes
# that tooltalk and ce have been built first.
#
textedit.types.ce:  textedit.types
	${TT_TYPE_COMP} textedit.types

# 
# This is needed for the XView Makefile.master
# 
install_sources:

clean clean-reorder: subdir_clean
	rm -f *.o *.pg core $(CMDS) *.orig *.rej *.ce
	fm -f $(BIN) $(RBIN) $(GBIN) $(PGBIN)

# 
# Tag files for vi and emacs
#

ctags:	tags

tags:   ${CFILESALL}
	ctags -w ${CFILESALL}

etags:  ${CFILESALL}
	etags -w ${CFILESALL}

# Sabre C make line

saber_src:	$(CFILESALL)
	#load $(CFLAGS_NOT_ROI_DATA) $(CFILESALL)

saber_obj:	$(OBJFILES)
	#load $(OBJFILES)
