#
# @(#)Makefile	2.5 29 Jun 1992 Copyr 1990 Sun Micro
#

CFILESALL    = ds_server_init.c 
OBJFILES     = ds_server_init.o 
CMDS         = ds_server_init
DATA_FILE    = ds_colors.txt
DATA_DIR     = $(DESTDIR)/share/xnews/client/ds_server_init
MANSECT      = 1 

SRCSALL      = $(CFILESALL) $(DATA_FILE) Makefile

#
# Needed for Makefile.master to work
#
INFOFILE= 

#
# Make sure this is above Makefile.master
#
all: $(CMDS)

PATH_TO_SUBROOT=../..
include $(PATH_TO_SUBROOT)/Makefile.master
#
# For I18N string extraction (see Makefile.master)
#
TEXTDOMAIN = ds_server_init.message

CC = $(ACC)

.KEEP_STATE:

.c.o:	
	$(CC) $(CFLAGS_NOT_ROI_DATA) -c $<

$(CMDS): $(SRCSALL) $(OBJFILES)
	$(CC) $(LDFLAGS) $(CFLAGS_NOT_ROI_DATA) -o $@ \
		$(OBJFILES) $(LIBS)

clean:	
	-rm -f core errs *.o *% *.BAK $(CMDS) *.pg *.orig *.rej .make.state
	-sccs clean 

#
# Defined in Makefile.master:
#
#	install_bins
#	install_subdir_info (requires INFOFILE to be defined)
#
install:: $(CMDS) install_bins install_subdir_info install_color_file install_man strings_single_domain

install_man:: ds_server_init.1
	-install -d $(MANDIR)/man$(MANSECT)
	-install -m 644 ds_server_init.1 $(MANDIR)/man$(MANSECT)/ds_server_init.$(MANSECT)

#
# DESTDIR defined by Makefile.master
#
install_color_file: $(DATA_FILE)
	-install -d $(DATA_DIR)
	-install -m 644 $(DATA_FILE) $(DATA_DIR)

#
# Needed for Makefile.master to work
#
install_sources:
