#
# @(#)Makefile 1.19 92/10/23 SMI
#
# XGl src/swp/include Makefile. 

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
EXTRACT_FILES =  \
		Swp2dLRend.h		\
		Swp3dLi2PgonRend.h	\
		SwpClipUtils.h		\
		SwpCtx2dDef.h 		\
		SwpCtx3dDef.h 		\
		SwpCtx3dDefInline.h 	\
		SwpLibDef.h		\
		SwpTriUtils.h		\
		SwpUtils.h

# USR_RELEASE_FILES - All files that will be released to
#                     an XGL API programmer.
USR_RELEASE_FILES = NONE

# DD_RELEASE_FILES - All files needed to release XGL
#	             for a device driver writer.
DD_RELEASE_FILES = $(USR_RELEASE_FILES)

# SO_RELEASE_FILES - All files needed to release XGL
#		     for a complete source release.
SO_RELEASE_FILES = $(DD_RELEASE_FILES)

# get common targets
include $(XGLHOME)/inc_include.mk

