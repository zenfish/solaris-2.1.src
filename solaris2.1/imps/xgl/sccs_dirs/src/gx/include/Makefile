#
# @(#)Makefile 1.21 92/10/23 SMI
#
# XGL src/gx/include Makefile. 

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
EXTRACT_FILES = DpDevGx.h DpCtxGx.h DpCtx2dGx.h DpCtx3dGx.h \
		DpMgrGx.h GxCachedData.h GxRegs.h GxAddrs.h \
		GxMac.h DpLibGx.h xgl_errors_gx.po DpCtx2dGx.h \
		GxUtil.h GxLi1MplRdrs.cc


# USR_RELEASE_FILES - All files that will be released to
#                     an XGL API programmer.
USR_RELEASE_FILES = NONE

# DD_RELEASE_FILES - All files needed to release XGL
#	             for a device driver writer.
DD_RELEASE_FILES = $(USR_RELEASE_FILES)

# SO_RELEASE_FILES - All files needed to release XGL
#		     for a complete source release.
SO_RELEASE_FILES = $(DD_RELEASE_FILES)

# Load in common targets
include $(XGLHOME)/inc_include.mk

#
# xgl_errors_gx.po is the clear text version of the GX-specific
# XGL error messages.
# xglgx.mo is the binary encoded version of the file.
# msgfmt creates xglgx.mo from xgl_errors_gx.mo.
#
xglgx.mo: xgl_errors_gx.po
	msgfmt xgl_errors_gx.po

