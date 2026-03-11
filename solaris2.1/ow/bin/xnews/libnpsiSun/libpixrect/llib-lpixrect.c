#ident "@(#)llib-lpixrect.c	1.2 91/07/07 LIBNPSISUN/LIBPIXRECT SMI"
 
/*
 *   ----------------------------------------------------------------- 
 *          Copyright (C) 1986,1991  Sun Microsystems, Inc
 *                      All rights reserved. 
 *            Notice of copyright on this source code 
 *            product does not indicate publication. 
 *   
 *                    RESTRICTED RIGHTS LEGEND: 
 *   Use, duplication, or disclosure by the Government is subject 
 *   to restrictions as set forth in subparagraph (c)(1)(ii) of 
 *   the Rights in Technical Data and Computer Software clause at 
 *   DFARS 52.227-7013 and in similar clauses in the FAR and NASA 
 *   FAR Supplement. 
 *   ----------------------------------------------------------------- 
 */


#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>  

static char *warning = "This library used by OpenWindows in conjunction with the -nosunview option.";

extern nosunview();
int mem_ops;


bw2_make()
		{ nosunview(); }
bw2_destroy()
		{ nosunview(); }

cg2_make()
		{ nosunview(); }
cg2_rop()
		{ nosunview(); }
cg2_stencil()
		{ nosunview(); }
cg2_batchrop()
		{ nosunview(); }
cg2_destroy()
		{ nosunview(); }
cg2_get()
		{ nosunview(); }
cg2_put()
		{ nosunview(); }
cg2_vector()
		{ nosunview(); }
cg2_region()
		{ nosunview(); }
cg2_putcolormap()
		{ nosunview(); }
cg2_getcolormap()
		{ nosunview(); }
cg2_putattributes()
		{ nosunview(); }
cg2_getattributes()
		{ nosunview(); }

cg3_make()
		{ nosunview(); }
cg3_destroy()
		{ nosunview(); }
cg3_region()
		{ nosunview(); }
cg3_putcolormap()
		{ nosunview(); }
cg3_getcolormap()
		{ nosunview(); }

cg4_make()
		{ nosunview(); }
cg4_destroy()
		{ nosunview(); }
cg4_region()
		{ nosunview(); }
cg4_putcolormap()
		{ nosunview(); }
cg4_getcolormap()
		{ nosunview(); }
cg4_putattributes()
		{ nosunview(); }
cg4_getattributes()
		{ nosunview(); }
cg4_ioctl()
		{ nosunview(); }

cg6_make()
		{ nosunview(); }
cg6_rop()
		{ nosunview(); }
cg6_stencil()
		{ nosunview(); }
cg6_batchrop()
		{ nosunview(); }
cg6_destroy()
		{ nosunview(); }
cg6_get()
		{ nosunview(); }
cg6_put()
		{ nosunview(); }
cg6_vector()
		{ nosunview(); }
cg6_region()
		{ nosunview(); }
cg6_putcolormap()
		{ nosunview(); }
cg6_getcolormap()
		{ nosunview(); }
cg6_putattributes()
		{ nosunview(); }
cg6_getattributes()
		{ nosunview(); }

cg8_make()
		{ nosunview(); }
cg8_destroy()
		{ nosunview(); }
cg8_putcolormap()
		{ nosunview(); }
cg8_getcolormap()
		{ nosunview(); }
cg8_putattributes()
		{ nosunview(); }
cg8_getattributes()
		{ nosunview(); }
cg8_region()
		{ nosunview(); }
cg8_rop()
		{ nosunview(); }
cg8_ioctl()
		{ nosunview(); }

cg9_make()
		{ nosunview(); }
cg9_destroy()
		{ nosunview(); }
cg9_putcolormap()
		{ nosunview(); }
cg9_getcolormap()
		{ nosunview(); }
cg9_putattributes()
		{ nosunview(); }
cg9_getattributes()
		{ nosunview(); }
cg9_region()
		{ nosunview(); }
cg9_rop()
		{ nosunview(); }
cg9_ioctl()
		{ nosunview(); }

gp1_make()
		{ nosunview(); }
gp1_rop()
		{ nosunview(); }
gp1_stencil()
		{ nosunview(); }
gp1_batchrop()
		{ nosunview(); }
gp1_destroy()
		{ nosunview(); }
gp1_get()
		{ nosunview(); }
gp1_put()
		{ nosunview(); }
gp1_vector()
		{ nosunview(); }
gp1_region()
		{ nosunview(); }
gp1_putcolormap()
		{ nosunview(); }
gp1_getcolormap()
		{ nosunview(); }
gp1_putattributes()
		{ nosunview(); }
gp1_getattributes()
		{ nosunview(); }
gp1_line()
		{ nosunview(); }
gp1_polygon_2()
		{ nosunview(); }
gp1_polyline()
		{ nosunview(); }
gp1_replrop()
		{ nosunview(); }
gp1_ioctl()
		{ nosunview(); }
gp1_alloc()
		{ nosunview(); }
gp1_post()
		{ nosunview(); }
gp1_sync()
		{ nosunview(); }

mem_rop()
		{ nosunview(); }
mem_stencil()
		{ nosunview(); }
mem_batchrop()
		{ nosunview(); }
mem_destroy()
		{ nosunview(); }
mem_get()
		{ nosunview(); }
mem_put()
		{ nosunview(); }
mem_vector()
		{ nosunview(); }
mem_region()
		{ nosunview(); }
mem_putcolormap()
		{ nosunview(); }
mem_getcolormap()
		{ nosunview(); }
mem_putattributes()
		{ nosunview(); }
mem_getattributes()
		{ nosunview(); }
mem_create()
		{ nosunview(); }
mem_point()
		{ nosunview(); }
_mprs_addr()
		{ nosunview(); }
_mprs8_addr()
		{ nosunview(); }
_mprs_skew()
		{ nosunview(); }

pr_open()
		{ nosunview(); }
pr_rop()
		{ nosunview(); }
pr_stencil()
		{ nosunview(); }
pr_batchrop()
		{ nosunview(); }
pr_destroy()
		{ nosunview(); }
pr_close()
		{ nosunview(); }
pr_get()
		{ nosunview(); }
pr_put()
		{ nosunview(); }
pr_vector()
		{ nosunview(); }
pr_region()
		{ nosunview(); }
pr_putcolormap()
		{ nosunview(); }
pr_getcolormap()
		{ nosunview(); }
pr_putattributes()
		{ nosunview(); }
pr_getattributes()
		{ nosunview(); }

prs_rop()
		{ nosunview(); }
prs_stencil()
		{ nosunview(); }
prs_batchrop()
		{ nosunview(); }
prs_destroy()
		{ nosunview(); }
prs_get()
		{ nosunview(); }
prs_put()
		{ nosunview(); }
prs_vector()
		{ nosunview(); }
prs_region()
		{ nosunview(); }
prs_putcolormap()
		{ nosunview(); }
prs_getcolormap()
		{ nosunview(); }
prs_putattributes()
		{ nosunview(); }
prs_getattributes()
		{ nosunview(); }

pr_line()
		{ nosunview(); }
pr_polygon_2()
		{ nosunview(); }
pr_polyline()
		{ nosunview(); }
pr_polypoint()
		{ nosunview(); }
pr_replrop()
		{ nosunview(); }
prs_replrop()
		{ nosunview(); }
pr_texvec()
		{ nosunview(); }
pr_traprop()
		{ nosunview(); }
pr_getfbtype_from_fd()
		{ nosunview(); }
pr_gen_batchrop()
		{ nosunview(); }
pr_blackonwhite()
		{ nosunview(); }
pr_whiteonblack()
		{ nosunview(); }
pr_reversevideo()
		{ nosunview(); }
pr_available_plane_groups()
		{ nosunview(); }
pr_get_plane_group()
		{ nosunview(); }
pr_set_plane_group()
		{ nosunview(); }
pr_set_planes()
		{ nosunview(); }
pr_dbl_get()
		{ nosunview(); }
pd_dbl_set()
		{ nosunview(); }
pr_dump()
		{ nosunview(); }
pr_dump_header()
		{ nosunview(); }
pr_dump_image()
		{ nosunview(); }
pr_dump_init()
		{ nosunview(); }
pr_load()
		{ nosunview(); }
pr_load_colormap()
		{ nosunview(); }
pr_load_header()
		{ nosunview(); }
pr_load_image()
		{ nosunview(); }
pr_load_std_image()
		{ nosunview(); }
pf_open()
		{ nosunview(); }
pf_open_private()
		{ nosunview(); }
pf_default()
		{ nosunview(); }
pf_close()
		{ nosunview(); }
pf_text()
		{ nosunview(); }
pf_ttext()
		{ nosunview(); }
pf_textbatch()
		{ nosunview(); }
pf_textbound()
		{ nosunview(); }
pf_textwidth()
		{ nosunview(); }
pr_text()
		{ nosunview(); }
pr_ttext()
		{ nosunview(); }
prs_text()
		{ nosunview(); }
prs_ttext()
		{ nosunview(); }
pr_clip()
		{ nosunview(); }
pr_makefromfd()
		{ nosunview(); }
pr_unmakefromfd()
		{ nosunview(); }

tv1_make()
		{ nosunview(); }
tv1_destroy()
		{ nosunview(); }
tv1_region()
		{ nosunview(); }
tv1_putcolormap()
		{ nosunview(); }
tv1_getcolormap()
		{ nosunview(); }
tv1_putattributes()
		{ nosunview(); }
tv1_getattributes()
		{ nosunview(); }
