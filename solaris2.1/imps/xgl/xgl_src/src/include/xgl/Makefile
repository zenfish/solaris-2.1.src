#
# @(#)Makefile 1.12 92/10/23 SMI
#
# XGL src/include/xgl Makefile. 

# SUBDIRS - All directories added at this level must be here.
#           If there are no other directories to add, SUBDIRS
#           must be set to NONE.
SUBDIRS = NONE

# SETUP_DIRS - All directories needed for compilation.  Should be
#              any directories that will not be linked to an
#              SCCS area. If there are no other directories
#              this should be set to NONE.
SETUP_DIRS = NONE

# EXTRACT_FILES - All files to be extracted with make extract. Must
#		  be NONE if no files are to be extracted.
EXTRACT_FILES = xgl.h		xgl_data.h	\
		xgl_ops.h	xgl_compat.h    xgl_errors_di.po

# USR_RELEASE_FILES - All files that will be released to
#                     an XGL API programmer.
USR_RELEASE_FILES = $(EXTRACT_FILES)

# DD_RELEASE_FILES - All files needed to release XGL
#	             for a device driver writer.
DD_RELEASE_FILES = $(USR_RELEASE_FILES)

# SO_RELEASE_FILES - All files needed to release XGL
#		     for a complete source release.
SO_RELEASE_FILES = $(DD_RELEASE_FILES)

# Get common targets
include $(XGLHOME)/inc_include.mk

#
# xgl_errors_di.po is the clear text version of the device-independent
# XGL error messages.
# xgl.mo is the binary encoded version of the file.
# msgfmt creates xgl.mo from xgl_errors.mo.
#
xgl.mo:	xgl_errors_di.po
	msgfmt xgl_errors_di.po
