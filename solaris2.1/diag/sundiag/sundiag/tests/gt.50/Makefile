##
# @(#)Makefile 1.40 92/10/15 SMI
#
#	Makefile to build GT Sundiag
#
#	Usage: make or make all 	* build gttest, this is all that
#					* is required for an OS release.
#
#					* required for new gttest.data build.
#	       make bldhasm		* builds i_*.hasm and extracts 
#					* other *.hasm files
#	       make data		* build new "data" file to replace
#					* gttest.data (do make bldhdl first).
#		
#	       make sun4		* build gttest for sun4
#
#	Note: if changes are require for *.hasm or FE i_*.c
#	      (diag escape microcode) file, make the needed source
#	      file changes and then run the following:
#		% make bldhasm
#		% make data
#
#	      First, make sure that the environment is set correctly,
#	        % setenv VXHOME /usr/hawk2
#    	      and the /usr/hawk2/bin is included in the PATH.
#
#	      To install a new gttest.data into the SCCS database do:
#		% mv gttest.data gttest.data.old
#		% mv data gttest.data
#		% mv SCCS/s.gttest.data SCCS/s.gttest.data.rel.xxx
#		% sccs create gttest.data
#
#	      To generate new *.red, *.green, *.blue files, run the
#	      gttest with the "-write" option on a known good system.
#	      New RGB files will be stored in the /tmp directory.
#	      On the software build system do:
#		% tar xvf gttest.data	# tar files to /tmp
#		% cp /net/<testsystem>/tmp/*.red /tmp
#		% cp /net/<testsystem>/tmp/*.green /tmp
#		% cp /net/<testsystem>/tmp/*.blue /tmp
#		% tar cf data /tmp/*.hdl /tmp/*.red /tmp/*.green /tmp/*.blue
#
#	The following environment variables need to be set before a make 
#	is attempted:
#
#	setenv OPENWINHOME /usr/dist/sun4/openwin,v3.0
#	setenv LD_LIBRARY_PATH $OPENWINHOME/lib:/usr/lib
#

.DEFAULT:
	sccs get -G$@ $@

include ../../include/Makefile.macros

# specify "OS=" if built for 4.x
OS=SVR4

# specify DBX=-O for optimized version
DBX=-g

# for Sundiag installation
DESTDIR =

# Hawk (GT) Assembler
HASM= /usr/shbam2/sim/release/sun4/hasm

# For SVR4
LIBSHAPES_BASE	= ../../../lib/libshape
LIBLOC	= $(LIBSHAPES_BASE)/bin

#
# All include and library directories
#

# Header file for gt registers and ioctl - really different for
# sun4 and svr4.

INC_DIR		= -I. \
		  -I$(LIBSHAPES_BASE)/include \
		  -I$(LIBSHAPES_BASE)/include/graphics \
		  -I$(LIBSHAPES_BASE)/include/graphics/di \
		  -I$(LIBSHAPES_BASE)/bin/xnews/libshapes/include \
		  -I$(LIBSHAPES_BASE)/bin/xnews/libshapes/include/di \
		  -I$(LIBSHAPES_BASE)/bin/xnews/libshapes/dd/gt \
		  -I$(INCDIR) \
		  -I$(ONLINEINC) \
		  -I$(OPENWINHOME)/include

INC_FILES	= hk_public.h hk_comm.h \
		  gttest.h errmsg.h \
		  rasterfile.h gt.h


# Some lib paths maybe bogus for SVR4 build
LIB_DIR		= -L$(LIBLOC) \
		  -L$(OPENWINHOME)/lib

SHAPES	= -lShapes
SHMEM	= -lShMem
SHMEM1	= -lShMem1
SHMEM8	= -lShMem8
SHMEM32	= -lShMem32
SHFB	= -lShFB
SHGT    = -lShGT
PALLOC  = -lpalloc
#SUNOSI  = -lSunOSI
XLIB	= -lX11

# i860 library
# For 4.x version, get from /usr/shbam/kcr/hawk/sim/sun4 or officially
# /usr/shbam2/release/(latest release version).
# For 5.x, get from /usr/shbam/kcr/hawk/sim/svr4
HK_I860LIB= libhcom.a

# NOTE: Don't change Shapes libraries order
# Last lines are system libraries.
LIBS= $(SHAPES) $(SHFB) \
	$(SHGT) \
	$(SHMEM) $(SHMEM1) $(SHMEM8) $(SHMEM32) \
	$(SHAPES) $(SHFB) $(SHMEM) \
	$(PALLOC) $(XLIB) \
	$(SDLIBS) \
	$(HK_I860LIB) \
	-lelf -lm -lnsl


SOURCES	= 		gttest.c\
			shapes_stubs.c\
			raster_test.c\
			desktop.c\
			subtest_list.c\
			chksum.c \
			msg.c\
			getfname.c\
			fb_video_mem_host.c\
			fb_video_mem_i860.c\
			fb_luts_shadow_ram.c\
			rp_ew_si_asics.c\
			fb_output_section.c\
			rp_shared_ram.c\
			fe_local_data_mem.c\
			hdl_aa_pgons.c\
			hdl_aa_triangles.c\
			hdl_aa_vectors.c\
			hdl_animation.c\
			hdl_clip.c\
			hdl_depth_cueing.c\
			hdl_hidden.c\
			hdl_lite_shad.c\
			hdl_markers.c\
			hdl_pgon_edge_hili.c\
			hdl_pgons.c\
			hdl_picking.c\
			hdl_splines.c\
			hdl_surf_fill.c\
			hdl_text.c\
			hdl_triangles.c\
			hdl_uti.c \
			hdl_vectors.c\
			hdl_xsparency.c\
			hdl_stereo.c

OBJECTS	=		$(SOURCES:.c=.o)

ESC_DIAG_HASM=		i_wcs_mem_test.hasm\
			i_rp_shared_ram.hasm\
			i_rendering_pipeline.hasm\
			i_video_mem_i860_image_a.hasm\
			i_video_mem_i860_image_b.hasm\
			i_video_mem_i860_depth.hasm\
			i_video_mem_i860_wid.hasm\
			i_video_mem_i860_cursor.hasm\
			i_video_mem_i860_fcs_a.hasm\
			i_video_mem_i860_fcs_b.hasm\
			i_wlut.hasm\
			i_clut.hasm\
			i_fb_output_section.hasm

INTEGRATION_HASM=	rendering_pipeline.hasm\
			vectors.hasm\
			aa_vectors.hasm\
			wide_vectors.hasm\
			textured_vectors.hasm\
			triangles.hasm\
			aa_triangles.hasm\
			flat_triangles.hasm\
			gouraud_triangles.hasm\
			spline_curves.hasm\
			clipping.hasm\
			hidden_surface_removal.hasm\
			polygon_edge_hilite.hasm\
			transparency.hasm\
			depth_cueing.hasm\
			lighting_shading.hasm\
			lighted_sun_logo.hasm\
			molec1.hasm\
			blender_c.hasm\
			text.hasm\
			pick_detect.hasm\
			picking.hasm\
			arbitration_db.hasm\
			save_fb_mode.hasm\
			restore_fb_mode.hasm\
			stereo.hasm

HDL_FILES=		$(ESC_DIAG_HASM:.hasm=.hdl)\
			$(INTEGRATION_HASM:.hasm=.hdl)

TEST_IMAGES=		$(INTEGRATION_HASM:.hasm=.red)\
			$(INTEGRATION_HASM:.hasm=.green)\
			$(INTEGRATION_HASM:.hasm=.blue)

TEST_DATA= gttest.data
TEST_PROGRAM= gttest
TARGETS= $(TEST_PROGRAM) $(TEST_DATA)

DFLAGS		= -D$(OS) -DSH_USER -DWINDOWGRABBER -DADD_OOM_CHECKS \
		  -DSH_NO_CG5 -DOWGX -DCMAPGRAB

CFLAGS		= $(INC_DIR) $(DBX) $(DFLAGS)

CPPFLAGS	= $(PROGCPP)


.KEEP_STATE:

##### beginning of dependency lines #####

all:	$(INC_FILES) $(TEST_PROGRAM) $(TEST_DATA)

$(TEST_PROGRAM): $(OBJECTS) $(HK_I860LIB)
	$(CC) $(LDFLAGS) $(OBJECTS) -o $@ $(LIB_DIR) $(LIBS)

sun4:
	sccs get $(HK_I860LIB).sun4
	sccs get $(GTREG).sun4
	mv $(HK_I860LIB).sun4 $(HK_I860LIB)
	mv $(GTREG).sun4 $(GTREG)
	make -f make.sun4

bldhasm:
	make -f make-hasm
	sccs get $(INTEGRATION_HASM)

# make these only in the development environment:
data:	$(HDL_FILES) gttest.data
	tar xvf gttest.data
	cp $(HDL_FILES) /tmp
	tar cf $@ /tmp/*.hdl /tmp/*.red /tmp/*.green /tmp/*.blue
	rm /tmp/*.hdl /tmp/*.red /tmp/*.green /tmp/*.blue

install: all FRC
	@if [ $(DESTDIR) ]; then \
	    set -x; \
            install -s $(TEST_PROGRAM) $(DESTDIR); \
            install $(TEST_DATA) $(DESTDIR); \
        else \
            set -x; \
            install $(TARGETS) ../../bin; \
        fi

clean:
	rm $(TARGETS) $(OBJECTS) core

cleanhasm:
	rm *.out *.lst *.hdl i_*.hasm *.s i_*.o

info:
	sccs info

%.hdl:	%.hasm $(HASM)
	$(HASM) < $< > $@

$(HDL_FILES): ewsi_cmds.h

FRC:

depend: $(SOURCES)
	$(RM) makedep eddep
	for i in $(SOURCES) ; do \
	    ( $(CPP) -M $(CPPFLAGS) $$i >> makedep ); \
	    echo `basename $$i .c`.h: $$i >> makedep ; \
	done
	echo '/^# DO NOT DELETE THIS LINE/+2,$$d' >eddep
	echo '$$r makedep' >>eddep
	echo 'w' >>eddep
	$(CP) Makefile Makefile.bak
	$(ED) - Makefile < eddep
	echo '# DEPENDENCIES MUST END AT END OF FILE' >> Makefile
	echo '# IF YOU PUT STUFF HERE IT WILL GO AWAY' >> Makefile
	echo '# see make depend above' >> Makefile
	$(RM) eddep makedep

include ../../include/Makefile.end
	
# DO NOT DELETE THIS LINE -- make depend uses it
# DEPENDENCIES MUST END AT END OF FILE

