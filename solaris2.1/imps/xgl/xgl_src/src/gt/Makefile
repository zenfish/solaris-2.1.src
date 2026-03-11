#
# @(#)Makefile 1.22 92/10/23 SMI
#
# XGL Makefile for src/gt

.KEEP_STATE:

# SUBDIRS - All directories added at this level must be here.
#           If there are no other directories to add set SUBDIRS
#           to NONE.
SUBDIRS = include

# SO_SOURCES - any src files that do not have any global data go here
SO_SOURCES = \
DpLibGt.cc \
DpMgrGt.cc \
DpDevGt.cc \
DpCtxShareGt.cc \
DpCtx2dGt.cc \
DpCtx3dGt.cc \
DpCtx3dAttrGt.cc \
DpCtxPostGt.cc \
GtLi1Raster.cc \
GtLi3.cc \
GtNewFrame.cc \
GtUtils.cc \

#Gt2dLi1Rend.cc \
#Gt2dLi1Mpl.cc \
#Gt3dLi1Mpl.cc \
#Gt3dLi1Msp.cc \
#Gt2dLi1ATxt.cc \
#Gt2dLi1STxt.cc \

# EXTRACT_FILES - All files to be extracted with make extract
EXTRACT_FILES = $(SO_SOURCES)

# DD_RELEASE_FILES - All files needed to relase XGL
#                    for a device driver writer.
DD_RELEASE_FILES = 

# SO_RELEASE_FILES - All files needed to release XGL
#                    for a complete source release.
SO_RELEASE_FILES =

# LIB_NAME - the name of the library to archive to - the
#           name is assumed to be of the form 
LIB_NAME = xglSUNWgt

# Put the object files in the appropriate directory - SA_OBJS is for
#  .o's compiled without -PIC
SA_OBJS = $(SA_SOURCES:%.cc=$(SA_DIR)/%.o)
SO_OBJS = $(SO_SOURCES:%.cc=$(SA_DIR)-pic/%.o)

INC_DIRS = -I$(XGLHOME)/src/include -I./include -I$(OPENWINHOME)/include -I/opt/SUNWgt/include

# Standard target definitions
include $(XGLHOME)/cc_include.mk 

# The various ways to build XGL

# Do not make loadable libraries - so we can use the debugger
debug-static-cc debug-static-sb-cc profile-static-cc: $$(SA_OBJS)
	-@if [ "$(SUBDIRS)" != "NONE" ]; then                   \
		if [ "$(DO_SUBDIRS)" = "YES" ]; then            \
			for i in $(SUBDIRS); do                 \
				( cd $$i ;                      \
				$(MAKE) $@                      \
					"DO_SUBDIRS=YES"        \
					"CCC = $(CCC)"          \
					"CCFLAGS = $(CCFLAGS) -I/opt/SUNWgt/include"  \
					"LD=$(LD)"		\
					"LDFLAGS=$(LDFLAGS)");  \
			done;                                   \
		fi;                                             \
	fi
 
# Compile only - do not link
debug-cc debug-sb-cc opt-cc opt-sb-cc profile-cc tcov-cc: $$(SO_OBJS)
	-@if [ "$(SUBDIRS)" != "NONE" ]; then                   \
		if [ "$(DO_SUBDIRS)" = "YES" ]; then            \
			for i in $(SUBDIRS); do                 \
				( cd $$i ;                      \
				$(MAKE) $@                      \
					"DO_SUBDIRS=YES"	\
					"CCC = $(CCC)"          \
					"CCFLAGS = $(CCFLAGS) -I/opt/SUNWgt/include"  \
					"LD=$(LD)"		\
					"LDFLAGS=$(LDFLAGS)");  \
			done;                                   \
		fi;                                             \
	fi

# Link only - do not compile
debug-ld debug-sb-ld opt-ld opt-sb-ld profile-ld tcov-ld:
	-@if [ "$(SUBDIRS)" != "NONE" ]; then                   \
		if [ "$(DO_SUBDIRS)" = "YES" ]; then            \
			for i in $(SUBDIRS); do                 \
				( cd $$i ;                      \
				$(MAKE) $@ "DO_SUBDIRS = YES"); \
			done;                                   \
		fi;                                             \
	fi

	-@echo " ";
	-@echo "    Linking: $(LIB_NAME)$(LIB_EXT).so.$(VERSION)";
	-@echo "    -----------------------------";
	-@if [ "$(OSVER)" = "5" ]; then                                 \
	    rm -f $(XGLHOME)/lib/pipelines/$(LIB_NAME)$(LIB_EXT).so;    \
	    ln -s $(LIB_NAME)$(LIB_EXT).so.$(VERSION) $(XGLHOME)/lib/pipelines/$(LIB_NAME)$(LIB_EXT).so;\
	    $(LD) $(SO_OBJS) $(LDFLAGS)                                 \
	      -o $(XGLHOME)/lib/pipelines/$(LIB_NAME)$(LIB_EXT).so.$(VERSION) \
	      -lxgl$(LIB_EXT) $(LDLIBS) -lc;                            \
	else                                                            \
	    $(LD) $(SO_OBJS) $(LDFLAGS)                                 \
	      -o $(XGLHOME)/lib/pipelines/$(LIB_NAME)$(LIB_EXT).so.$(VERSION) \
	      $(LDLIBS) ;                                               \
	fi;
	-@echo "    Done";
 
 
# Compile and Link - target dependencies
debug: $(XGLHOME)/lib/pipelines/$(LIB_NAME)-db.so.$(VERSION)

debug-sb: $(XGLHOME)/lib/pipelines/$(LIB_NAME)-sb-db.so.$(VERSION)

debug-static: $(XGLHOME)/lib/pipelines/$(LIB_NAME)-db.sa.$(VERSION)

opt: $(XGLHOME)/lib/pipelines/$(LIB_NAME).so.$(VERSION)

opt-sb: $(XGLHOME)/lib/pipelines/$(LIB_NAME)-sb.so.$(VERSION)
 
profile: $(XGLHOME)/lib/pipelines/$(LIB_NAME)-pg.so.$(VERSION)
 
profile-static: $(XGLHOME)/lib/pipelines/$(LIB_NAME)-pg.sa.$(VERSION)
 
tcov: $(XGLHOME)/lib/pipelines/$(LIB_NAME)-tcov.so.$(VERSION)
 
# Compile and Link - library dependencies
$(XGLHOME)/lib/pipelines/$(LIB_NAME)-db.so.$(VERSION): $$(SO_OBJS)
	@$(MAKE) debug-ld

$(XGLHOME)/lib/pipelines/$(LIB_NAME)-sb-db.so.$(VERSION): $$(SO_OBJS)
	@$(MAKE) debug-sb-ld

$(XGLHOME)/lib/pipelines/$(LIB_NAME)-db.sa.$(VERSION): $$(SA_OBJS)
	@$(MAKE) debug-static-ld

$(XGLHOME)/lib/pipelines/$(LIB_NAME).so.$(VERSION): $$(SO_OBJS)
	@$(MAKE) opt-ld

$(XGLHOME)/lib/pipelines/$(LIB_NAME)-sb.so.$(VERSION): $$(SO_OBJS)
	@$(MAKE) opt-sb-ld

$(XGLHOME)/lib/pipelines/$(LIB_NAME)-pg.so.$(VERSION): $$(SO_OBJS)
	@$(MAKE) profile-ld

$(XGLHOME)/lib/pipelines/$(LIB_NAME)-pg.sa.$(VERSION): $$(SA_OBJS)
	@$(MAKE) profile-static-ld

$(XGLHOME)/lib/pipelines/$(LIB_NAME)-tcov.so.$(VERSION): $$(SO_OBJS)
	@$(MAKE) tcov-ld

 
# Static Libs
debug-static-ld debug-static-sb-ld:
	-@ar rv $(XGLHOME)/lib/$(LIB_NAME)$(LIB_EXT).a $(SA_OBJS) ; \
	ranlib $(XGLHOME)/lib/$(LIB_NAME)$(LIB_EXT).a
 
profile-static-ld:
	-@ar rv $(XGLHOME)/lib/$(LIB_NAME)$(LIB_EXT).a $(SA_OBJS) ; \
	ranlib $(XGLHOME)/lib/$(LIB_NAME)$(LIB_EXT).a

# Rules for .cc's on this level
$$(SA_DIR)/%.o: %.cc
	$(COMPILE.cc) -I/opt/SUNWgt/include $< -o $@

$$(SA_DIR)-pic/%.o: %.cc
	$(COMPILE.cc) -PIC -I/opt/SUNWgt/include $< -o $@
