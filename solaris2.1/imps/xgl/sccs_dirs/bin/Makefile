#
# @(#)Makefile 1.15 92/11/03 SMI
#
# Makefile for the bin directory
#
# None of the files in this directory are to be released.
# This is for development only.
#

# Check for problem when library resides in /usr
XGLHOMELIB:sh = if [ ! ${XGLHOME:=/usr} = "/usr" ];		\
	then echo "$XGLHOME/lib" ; fi
OPENWINHOMELIB:sh = if [ ! ${OPENWINHOME:=/usr} = "/usr" ] ;	\
	then echo "$OPENWINHOME/lib" ; fi

# Compile and link flags
SYS_LIBS = -lxview -lolgx -lX11 -lm
XGL_LIBS = -lxglut
CPPFLAGS = -I$(OPENWINHOME)/include -I$(XGLHOME)/include
CFLAGS = -g
LINK_DIRS = -L. -L$(OPENWINHOMELIB) -L$(XGLHOMELIB)

# SCCS_IT - Need to extract this file without expanding those %?% things
SCCS_IT = sccs_it

# SCRIPTS - Any script files to be used.
SCRIPTS = reconnect grep-xgl man-xgl sccs_it

# EXTRACT_FILES - All files to be extracted with make extract.  Must
#                 be NONE if no files are to be extracted.
EXTRACT_FILES = $(SCRIPTS)

# DD_RELEASE_FILES - All files needed to release XGL
#                    for a device driver writer.
DD_RELEASE_FILES = $(EXTRACT_FILES) $(SCCS_IT)

# SO_RELEASE_FILES - All files needed to release XGL
#                    for a complete source release.
SO_RELEASE_FILES = $(EXTRACT_FILES)

# Make list of .o files for the various targets
#
XGLUT_OBJS = $(XGLUT_FILES:%.c=%.o)

# These targets are not used in this directory
setup:

# Removes .o's .nse stuff and .make_state
clean:
	-@rm -f *.o .nse* .make_state

# See who has what checked out
info:
	-@sccs info
	-@echo " "

libxglut.a: libxglut.a($(XGLUT_OBJS))
	ar ruvl ar rv $@ $?
	ranlib $@

libxglut.a(%.o): %.o
	@true

extract: $(EXTRACT_FILES)
	-@sccs get -k $(SCCS_IT)
	-@chmod 555 $(SCCS_IT)

	-@for i in $(SCRIPTS); do				\
		chmod +x $$i;					\
	done;

	-@rm -f disconnect
	-@ln -s reconnect disconnect
