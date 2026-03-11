#
# @(#)ex.mk 1.41 92/10/16 SMI
#
#
# Makefile to build XGL example programs. You must define the environment
# variables OPENWINHOME and XGLHOME before making the programs.
#
# Use WHICH_OS as a tag to any OS dependent macros
WHICH_OS:sh=/usr/bin/uname -r | /usr/bin/cut -f1 -d.

INCFLAGS = -I$(OPENWINHOME)/include -I$(XGLHOME)/include

CPPFLAGS_4 = $(INCFLAGS)
CPPFLAGS_5 = -DSYSV_WAIT -D__SVR4__ $(INCFLAGS)
CPPFLAGS = $(CPPFLAGS_$(WHICH_OS))
CC_4 = /usr/dist/local/sun4/newlang/SC2.0.1/acc
CC_5 = /net/ufo/export/mars/sunpro/2.0.1/SUNWspro/SC2.0.1/acc 
CC = $(CC_$(WHICH_OS))

CFLAGS = -g

OW_LIBS = -lxview -lolgx -lX11 -ldga -ldl

XGL_LIB = -lxgl

OS_LIBS_4 =
OS_LIBS_5 = -lintl -lnsl -lsocket
OS_LIBS = $(OS_LIBS_$(WHICH_OS))

LIBS = -L$(OPENWINHOME)/lib -L$(XGLHOME)/lib \
        $(XGL_LIB) $(DBG_LIBS) $(OW_LIBS) $(OS_LIBS) -lm

.KEEP_STATE:

default:
	@echo "XGL example programs"
	@echo "make one of:"
	@echo "	$(PROGS) $(PROGS_1) $(EX_PROGS)"
	@echo "or all"

clean:
	rm *.o ow_olit ow_xview ow_xlib ow_memras_xlib hello_world \
		stroke_text inq \
		prims_2d tran light dcue view color nurbs lpat pick_2d \
		gspixel copy_raster gcache color_ccube


#
# Progams using the example utility package
#

EX_PROGS = prims_2d tran light dcue view color nurbs lpat pick_2d gspixel 
EX_PROGS += copy_raster gcache color_ccube

#
# EX_FILES gets set depending on which program is being made
#
EX_FILES = 

prims_2d := EX_FILES = prims_2d_main.c  prims_2d_pgon.c  \
		       prims_2d_marker.c prims_2d_umarker.c \
		       prims_2d_circle.c prims_2d_rect.c

tran := EX_FILES = tran_main.c tran_2d_orig.c tran_2d_transl.c \
			tran_2d_rot.c tran_2d_scale.c tran_3d.c

light := EX_FILES = light_main.c light_facet.c light_vertex.c

dcue := EX_FILES = dcue_main.c dcue_linear.c dcue_scaled.c color_show.c

view := EX_FILES = view_main.c view_perspect.c

color := EX_FILES = color_main.c color_simple.c color_ramp.c \
			color_dbuf.c color_show.c

nurbs := EX_FILES = nurbs_main.c \
                    nurbs_circle.c nurbs_bezier.c \
                    nurbs_sphere.c

lpat := EX_FILES = lpat_main.c lpat_lines.c lpat_pgon_edges.c

pick_2d := EX_FILES = pick_2d_main.c pick_2d_prims.c

gspixel := EX_FILES = gspixel_main.c gspixel.c

copy_raster := EX_FILES = copy_raster_main.c copy_raster.c

gcache := EX_FILES = gcache_main.c gcache_nsi_pgon.c gcache_complex_pgon.c

color_ccube := EX_FILES = color_ccube_main.c color_ccube.c

$(EX_PROGS):	$$(EX_FILES:%.c=%.o) ex_utils.o
	$(LINK.c) $(EX_FILES:%.c=%.o) ex_utils.o $(LIBS) -o $@

#
# Example programs that do not use the ex_utils package
#
PROGS   = ow_xview ow_xlib ow_memras_xlib hello_world stroke_text inq
PROGS_1 = ow_olit	# separate this because it uses other libraries

$(PROGS): $$@.o
	$(LINK.c) $@.o $(LIBS) -o $@

$(PROGS_1): $$@.o
	$(LINK.c) $@.o $(LIBS) -lXol -lXt -o $@


#
# Generic targets
#
all:	$(PROGS) $(PROGS_1) $(EX_PROGS)



echo_all:
	@echo $(PROGS) $(PROGS_1) $(EX_PROGS)

