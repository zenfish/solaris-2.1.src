#
# @(#)Makefile 4.8 92/01/29 SMI
#

.KEEP_STATE:

#
# Interesting targets and descriptions
#
# ui_study	make a filemgr with UI_STUDY routines included
# disk		make a filemgr with diskette and cdrom support included
#

HDRS = fm.h fm.extern.h patchlevel.h ../ce/ce.h ../ce/ce_err.h tree.h

CFILESALL= \
	fm.util.c	\
	fm.file.c	\
	fm.glob.c	\
	fm.main.c	\
	fm.drag.c	\
	fm.font.c	\
	fm.tree.c	\
	fm.cmd.c	\
	fm.info.c	\
	fm.find.c	\
	fm.rcp.c 	\
	fm.regex.c	\
	fm.props.c	\
	fm.bind.c	\
	fm.seln.c	\
	fm.waste.c	\
	fm.print.c 	\
	dragdrop.c	\
	tree.c		\
	fm.editops.c

OBJFILES= $(CFILESALL:.c=.o)

ICONS= \
	all.icon	\
	app_list.icon		app_listI.icon	\
	application.icon	applicationI.icon	\
	broken_list.icon	\
	brokenlink.icon	\
	cd.icon			cd.mask.icon \
	col_pi.icon	\
	copy.cursor	\
	diskette.icon		diskette.mask.icon \
	doc_list.icon		doc_listI.icon	\
	document.icon		documentI.icon	\
	FileMgr.icon		FileMgr_mask.icon	\
	fol_acc_copy.icon       fol_acc_move.icon \
	fol_drag_copy.icon      fol_drag_move.icon \
	fols_acc_copy.icon      fols_acc_move.icon \
	fols_drag_copy.icon     fols_drag_move.icon \
	folder.icon	\
	folderI.icon	\
	folder_list.icon	folder_listI.icon	\
	folderunexpl.icon	folderunexpl.mask.icon	\
	lock.icon	\
	locktree.icon	\
	many_icon.cursor	\
	many_list.cursor	\
	move.cursor	\
	openfolder.icon	\
	openfolderI.icon\
	panning.cursor	\
	row_pi.icon	\
	system.icon		systemI.icon		\
	sys_list.icon		sys_listI.icon		\
	waste-empty.icon	waste-empty_mask.icon	\
	waste-full.icon		waste-full_mask.icon

CMDS     = filemgr
BINARY   = filemgr
INFOFILE = filemgr.info
MANSECT  = 1

# make sure this is above Makefile.master
all ui_study disk: $(CMDS)

PATH_TO_SUBROOT=../..
include $(PATH_TO_SUBROOT)/Makefile.master
include $(PATH_TO_SUBROOT)/Makefile.reorder
#
# For I18N string extraction (look in Makefile.master)
#
TEXTDOMAIN   = fm.error fm.label fm.message

all-reorder: $(RBIN)

#----- conditional macros to setup the variaout targets ------------------

# default optimization level
CFLAGS = -DCE

g		:= CFLAGS = -DCE
ui_study 	:= CFLAGS = -DCE -DUI_STUDY
disk 		:= CFLAGS = -DCE -DCD_SUPPORT -DDISKETTE_SUPPORT

#----- targets -----------------------------------------------------------

.SUFFIXES: .o

$(CMDS) : $(HFILES) $(ICONS) $(OFILES)
	@echo ""; echo "--- Linking $@ ---"; echo ""
	$(ACC) $(CFLAGS) $(CPPFLAGS) -o $@ $(OFILES) $(LDFLAGS)
	@echo
 
# install_bins 		install everything defined in CMDS
# install_fm_mount 	install the filemgr (root) support program
# install_subdir_info 	install the info file

install: install_bins install_man install_subdir_info strings_multi_domain

install-reorder: install_reorder_bins install_man install_subdir_info strings_multi_domain

install_man: filemgr.1
	install -d $(MANDIR)/man$(MANSECT)
	install -m 644 filemgr.1 $(MANDIR)/man$(MANSECT)/filemgr.$(MANSECT)

# This is needed for the XView Makefile.master

install_sources:

clean clean-reorder:
	rm -f $(OFILES) $(BIN)
	rm -f $(ROBJ1) $(ROBJ2) $(BIN).RORD
	rm -rf $(ARCH)-p $(ARCH)-r $(ARCH)-pg $(ARCH)-g $(ARCH)
	rm -f $(RBIN) $(GBIN) $(PGBIN)
	rm -f *.orig *.rej
	rm -f .make* .nse*
	sccs clean
