#ident @(#)Makefile	23.24 91/12/08 LIBSHAPES SMI

#  ----------------------------------------------------------------- 
#         Copyright (C) 1986,1991  Sun Microsystems, Inc
#                     All rights reserved. 
#           Notice of copyright on this source code 
#           product does not indicate publication. 
#  
#                   RESTRICTED RIGHTS LEGEND: 
#  Use, duplication, or disclosure by the Government is subject 
#  to restrictions as set forth in subparagraph (c)(1)(ii) of 
#  the Rights in Technical Data and Computer Software clause at 
#  DFARS 52.227-7013 and in similar clauses in the FAR and NASA 
#  FAR Supplement. 
#  ----------------------------------------------------------------- 

DOT	= ../

include ../Makefile.cfg

SRC = ace_rules.h sh_access.h  config.h graphics.h recording.h rec_typ.h shapes.h \
sh_CMAP.ah sh_CMAP.h sh_CTX.ah sh_CTX.h \
sh_CURSOR.ah sh_CURSOR.h \
sh_PAT.ah sh_PAT.h sh_PATH.ah sh_PATH.h \
sh_RAS.ah sh_RAS.h sh_TRANS.ah sh_TRANS.h sh_HALFTN.h \
sh_SHAPE.h sh_SHAPE.ah \
sh_class.h sh_clrlst.h sh_color.h sh_draw.h \
sh_error.h sh_fract.h sh_glyph.h sh_main.h \
sh_point.h sh_scr_dev.h sh_win_grab.h sh_cmap_grab.h \
sh_pr_impl.h sh_mpg.h sh_CT.h sh_CT.ah sh_GLOBAL.h \
sh_palloc.h sh_memaccount.h \
${FRACT_LIST}

all:: $(SRC)
	@ echo "Initializing include"
	@ for directory in $(INC_DIRS) ; do \
	 ( echo ">>> include/$$directory"; \
	   cd $$directory; $(MAKE) all; \
	   echo "<<< include/$$directory" ) \
	done

populate:: all
depopulate:: clean

installtool tool deliverable :: all

clobber:: clean

clean::
	@ echo "Cleaning include"
	@ for directory in $(INC_DIRS) ; do \
	 ( echo ">>> include/$$directory"; \
	   cd $$directory; $(MAKE) clean; \
	   echo "<<< include/$$directory" ) \
	done

install:: all
#	@ echo "Installing include into ${INSTALL_GRAPHICS}"
#	@ for headers in $(SRC) ; do \
#	 ( echo "--- $$headers"; \
#	   $(INSTALL) $(INSTALLOPT) $$headers ${INSTALL_GRAPHICS} ) \
#	done
	@ echo "Shapes include files are not installed into ${INSTALL_GRAPHICS}"

 
INSTALL_SRC=	${DESTDIR}/include/graphics
srcinstall:: all ${INSTALL_SRC}
#	@ echo "Installing include into ${INSTALL_SRC}"
#	@ for headers in $(SRC) ; do \
#	 ( echo "--- $$headers"; \
#	   $(INSTALL) $(INSTALLOPT) $$headers ${INSTALL_SRC} ) \
#	done
	@ echo "Shapes source files are not installed into ${INSTALL_SRC}"

${INSTALL_SRC}::
#	-mkdir -p $@
	@ echo "Shapes source installation directory ${INSTALL_SRC} not created"

checkinstall:: all
#	@ echo "Installing include into ${INSTALL_GRAPHICS}"
#	@ for headers in $(SRC) ; do \
#	if $(CMP) $$headers ${INSTALL_GRAPHICS}/$$headers ; \
#	    then true ; \
#	    else echo "--- $$headers is being installed" ; \
#		 $(INSTALL) $(INSTALLOPT) $$headers ${INSTALL_GRAPHICS} ; \
#	 fi \
#	done
	@ echo "Shapes include files are not installed into ${INSTALL_GRAPHICS}"

optimized:: all
opt::	all
debug::	all
gprof::	all
lint::	all
collapseinstall:: checkinstall
