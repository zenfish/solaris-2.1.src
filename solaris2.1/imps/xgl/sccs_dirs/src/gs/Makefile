#
# @(#)Makefile 1.64 92/10/23 SMI
#
# XGL src/gs Makefile

.KEEP_STATE:

# SUBDIRS - All directories added at this level must be here.
#           If there are no other directories to add set SUBDIRS
#           to NONE.
SUBDIRS = include

# SO_SOURCES - any src files that do not have any global data go here

SO_SOURCE_CORE = 		\
	DpCtxGs.cc		\
	DpCtx2dGs.cc		\
	DpCtx3dGs.cc		\
	DpDevGs.cc              \
	DpLibGs.cc		\
	DpMgrGs.cc		\
	GsBuff.cc		\
	GsDblBuff.cc		\
	GsEvalAttrs.cc		\
	GsEvalGeneral.cc	\
	GsEvalLights.cc		\
	GsEvalMarker.cc		\
	GsEvalStroke.cc		\
	GsEvalSurf.cc		\
	GsEvalView.cc		\
	GsShmem.cc		\
	GsUtil.cc		\
	PixRectGs.cc		

SO_SOURCE_LI1_PRIMATIVES =	\
	Gs2dLi1Mmarker.cc	\
	Gs3dLi1Mmarker.cc	\
	Gs2dLi1Mpline.cc        \
	Gs3dLi1Mpline.cc        \
	Gs2dLi1Pgon.cc		\
	Gs3dLi1Pgon.cc		\
	Gs2dLi1Mspgon.cc	\
	Gs3dLi1Mspgon.cc	\
	Gs2dLi1Newframe.cc      \
	Gs3dLi1Newframe.cc      \
	Gs3dLi1Tstrip.cc	\
	GsLi1CopyBuffer.cc	\
	GsLi1Flush.cc		

SO_SOURCE_LI2_PRIMATIVES =	

SO_SOURCE_LI3_PRIMATIVES =	\
	Gs2dLi3.cc		\
	Gs3dLi3.cc


SO_SOURCE_PRIMATIVES = 		\
	$(SO_SOURCE_LI1_PRIMATIVES)	\
	$(SO_SOURCE_LI2_PRIMATIVES)	\
	$(SO_SOURCE_LI3_PRIMATIVES)

SO_SOURCES = $(SO_SOURCE_CORE) $(SO_SOURCE_PRIMATIVES) 

# In case you want to compile C code, list the C files here.
# A renderer in C *might* be faster. There may be overhead involved
#   with passing error messages and dga to your C renderers.
#   Example:
#      C_SO_SOURCES = Gs3dli1MpolylineC.c
C_SO_SOURCES = GsGpPrint.c

DBG_C_SO_SOURCES = GsGpPrint.c

ASM_SO_SOURCES = GsShmemInline.c


# EXTRACT_FILES - All files to be extracted with make extract
EXTRACT_FILES = $(SO_SOURCES) $(C_SO_SOURCES) \
		$(DBG_C_SO_SOURCES) $(ASM_SO_SOURCES) GsShmemInline.il

# DD_RELEASE_FILES - All files needed to relase XGL
#                    for a device driver writer.
DD_RELEASE_FILES = 

# SO_RELEASE_FILES - All files needed to release XGL
#                    for a complete source release.
SO_RELEASE_FILES =

# LIB_NAME - the name of the library to archive to - the
#           name is assumed to be of the form 
LIB_NAME = xglSUNWcg12

# To include GsGpPrint.c only for debug version
#debug    := C_SO_SOURCES += $(DBG_C_SO_SOURCES)
#debug-cc := C_SO_SOURCES += $(DBG_C_SO_SOURCES)
#debug-ld := C_SO_SOURCES += $(DBG_C_SO_SOURCES)

# Put the object files in the appropriate directory
SA_OBJS = $(SA_SOURCES:%.cc=$(SA_DIR)/%.o)
SO_OBJS = $(C_SO_SOURCES:%.c=$(SA_DIR)-pic/%.o)	\
	  $(SO_SOURCES:%.cc=$(SA_DIR)-pic/%.o)

INC_DIRS = -I$(XGLHOME)/src/include -I./include -I$(OPENWINHOME)/include

# Standard target definitions
include $(XGLHOME)/cc_include.mk

CCFLAGS += $(XGLI_GS_DEBUG_FLAGS)

# The various ways to build XGL

# Do not make loadable libraries - so we can use the debugger
debug-static-cc debug-static-sb-cc profile-static-cc: $$(SA_OBJS)
	-@if [ "$(SUBDIRS)" != "NONE" ]; then			\
		if [ "$(DO_SUBDIRS)" = "YES" ]; then		\
			for i in $(SUBDIRS); do			\
				( cd $$i ;			\
				$(MAKE) $@			\
					"DO_SUBDIRS=YES"	\
					"CCC = $CCC"		\
					"CCFLAGS = $(CCFLAGS)"	\
					"LD=$(LD)"		\
					"LDFLAGS=$(LDFLAGS)"	\
					"LDLIBS=$(LDLIBS)");	\
			done;					\
		fi;						\
	fi

# Compile only - do not link
debug-cc debug-sb-cc opt-cc opt-sb-cc profile-cc tcov-cc: $$(SO_OBJS)
	-@if [ "$SUBDIRS)" != "NONE" ]; then			\
		if [ "$(DO_SUBDIRS)" = "YES" ]; then		\
			for i in $(SUBDIRS); do			\
				( cd $$i ;			\
				$(MAKE) $@			\
					"DO_SUBDIRS=YES"	\
					"CCC = $CCC"		\
					"CCFLAGS = $(CCFLAGS)"	\
					"LD=$(LD)"		\
					"LDFLAGS=$(LDFLAGS)"	\
					"LDLIBS=$(LDLIBS)");	\
			done;					\
		fi;						\
	fi

# Link only - do not compile 
debug-ld debug-sb-ld opt-ld opt-sb-ld profile-ld tcov-ld:
	-@if [ "$(SUBDIRS)" != "NONE" ]; then			\
		if [ "$(DO_SUBDIRS)" = "YES" ]; then		\
			for i in $(SUBDIRS); do			\
				( cd $$i ;			\
				$(MAKE) $@ "DO_SUBDIRS = YES"); \
			done;					\
		fi;						\
	fi

	-@echo " ";
	-@echo "    Linking: $(LIB_NAME)$(LIB_EXT).so.$(VERSION)";
	-@echo "    -----------------------------";
	-@if [ "$(OSVER)" = "5" ]; then					\
	    rm -f $(XGLHOME)/lib/pipelines/$(LIB_NAME)$(LIB_EXT).so;    \
	    ln -s $(LIB_NAME)$(LIB_EXT).so.$(VERSION) $(XGLHOME)/lib/pipelines/$(LIB_NAME)$(LIB_EXT).so;\
	    $(LD) $(SO_OBJS) $(LDFLAGS)					\
	      -o $(XGLHOME)/lib/pipelines/$(LIB_NAME)$(LIB_EXT).so.$(VERSION) \
	      -lxgl$(LIB_EXT) $(LDLIBS) -lc;                            \
	else								\
	    $(LD) $(SO_OBJS) $(LDFLAGS)					\
	      -o $(XGLHOME)/lib/pipelines/$(LIB_NAME)$(LIB_EXT).so.$(VERSION) \
	      $(LDLIBS) ;						\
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
debug-static-ld:
	-@ar $(ARFLAGS) $(XGLHOME)/lib/libxgl-db.a $(SA_OBJS) ; \
		ranlib $(XGLHOME)/lib/libxgl-db.a

debug-static-sb-ld:
	-@ar $(ARFLAGS) $(XGLHOME)/lib/libxgl-sb-db.a $(SA_OBJS) ; \
		ranlib $(XGLHOME)/lib/libxgl-sb-db.a

profile-static-ld:
	-@ar $(ARFLAGS) $(XGLHOME)/lib/libxgl-pg.a $(SA_OBJS) ; \
		ranlib $(XGLHOME)/lib/libxgl-pg.a


#
# Special case for GsShmem.o because it depends on a .il file.
#
# Compiler complains if file is .i, so it is move to a .il file.
objs/opt-pic/GsShmem.o \
objs/debug-pic/GsShmem.o: GsShmemInline.il
	$(CCC) -c GsShmem.cc GsShmemInline.il $(CFLAGS) -PIC -o $@

# cc -P file.c is equivalent to: cpp file.c
# ANSII compilers want filename to end in .c
###
### Not used because of bug in ansi cc, result shown in GsShmemInline.il:
###     sethi   %hi( ( 2000 * 1000 ) * 8 ) , % o2  <-- bad
###     sethi   %hi( ( 2000 * 1000 ) * 8 ) , %o2   <-- good
###GsShmemInline.il: GsShmemInline.c
###	$(CC) -P GsShmemInline.c $(CFLAGS)
###	mv GsShmemInline.i $@


# Rules for .cc's on this level (C++)
$$(SA_DIR)/%.o: %.cc
	$(COMPILE.cc) $< -o $@

$$(SA_DIR)/%.o: %.c
	$(COMPILE.c)  $< -o $@

# Rules for .c's on this level (C)
$$(SA_DIR)-pic/%.o: %.cc
	$(COMPILE.cc) -PIC $< -o $@

$$(SA_DIR)-pic/%.o: %.c
	$(COMPILE.c)  -PIC $< -o $@

