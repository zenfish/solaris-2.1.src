#ident "@(#)ps_cmseg.c	24.4 90/10/11 LIBNEWS SMI"


/*
 * Copyright (c) 1986-1990 by Sun Microsystems, Inc.
 */


#ifdef OBSOLETE

#include <server/server.h>
#include <portable/portable.h>
#include <NeWS/PostScript.h>
#include <NeWS/visual.h>
#include <X11/X.h>
#include <X11/Xproto.h>
#include <X11server/misc.h>


/*
** Simple case, where we just want an exact color value out of the
** colormap.  it'll either: 1) give us an exact match 2) create an exact
** match if there's room AND the map is dynamic 3) fail if there
** is no more room.
*/


static int
allocate_single (ee, cmap, color, ret)
register struct execution_environment 	*ee;
register COLORMAP       		cmap;
register struct object  		*color;
REF					ret;

{
}


#ifdef notdef

/*
** Sub-case of multiple: planes == 0 means we're allocating
** a contiguous group of cells.
*/

static struct object *
buildarray_colors ()


/*
** Sub-case of multiple: planes != 0 means we're allocating
** a contiguous group of cells with a plane mask.
*/

static struct object *
buildarray_mask ()




/*
** This case actually creates groups of read/write colormap cells.
*/

#define ERROR(code) do { \
	error = (code); \
	return(NULLREF); \
} while (0)

static REF
allocate_multiple (ee, cmap, colors, planes, error)
register struct execution_environment 	*ee;
register COLORMAP       		cmap;
register int				colors, planes;
enum error_type 			*err;

{
        unsigned long *pixels;
        unsigned long *masks;
        unsigned long mask = 0,
                    base,
                    newmask,
                   *list;
        struct object arr,
                   *object;
        REF         ent;

        /* operation cannot be performed on orphan canvas colormap */
        if (!cmap->pScreen) 
		ERROR(invalidaccess);

        /* make some room for the pixel & mask list */
        pixels = (unsigned long *)
            ALLOCATE_LOCAL((colors + planes) * sizeof(unsigned long));

        /* in case we ran out of memory */
        if (pixels == (unsigned long *) 0) {
            DEALLOCATE_LOCAL((char *) pixels); /* toss pixel & masks */
            declare_error(VMerror);
        }

        masks = pixels + colors;

        /* do the real work */
	ret = AllocColorCells(SERVER_ID, cmap, colors, planes, 
			    1, pixels, masks) != Success);

        /* may have run out of room in colormap */
	if (ret == BadAlloc) {
            DEALLOCATE_LOCAL((char *) pixels); 
            declare_error(VMerror);
        }

        /* or tried to do this to a static or full colormap */
        if (ret == BadAccess) {
            DEALLOCATE_LOCAL((char *) pixels); 
            declare_error(invalidaccess);
        }

	

        c = new_composite(current_pool, &arr, array_type,
                colors, (char *) NULL, nulldict);
        if (c == NULL) {
	    (void)FreeColors(cmap, SERVER_ID, pixels, masks);
            DEALLOCATE_LOCAL((char *) pixels); 
            declare_error(VMerror);
        }

        object = c->corpus.array.objects;

        /*
         * if there's no set of planes, then we're just grabbing individual
         * cells.
         */
        if (planes == 0) {

            cedp_ref = pnew(NO_POOL, cmapentry_type, 0);
            if (is_ref_zero(cedp_ref)) {
	        (void)FreeColors(cmap, SERVER_ID, pixels, masks);
        	DEALLOCATE_LOCAL((char *) pixels); 
	        declare_error(VMerror);
	    }

	    cedp = cmapentry_of(cedp_ref);
	    cedp->cmap_id = cmap->mid;
	    cedp->self_created = 1;
	    cedp->npixels = colors;
	    cedp->pixels = (unsigned long *) palloc(NO_POOL, sizeof(unsigned long)
								* colors);
	    if (!cedp->pixels) {	
	        (void)FreeColors(cmap, SERVER_ID, pixels, masks);
        	DEALLOCATE_LOCAL((char *) pixels); 
	        pfree(cedp)
	        declare_error(VMerror);
	    }

            for (i = 0, p = cedp->pixels; i < colors; i++) {
		cedp->pixels
                c->corpus.cmapentry.cmap = cmapref;
                c->corpus.cmapentry.index = pixels[i];
                c->corpus.cmapentry.ncolors = 1;
                c->corpus.cmapentry.colorlist = &(c->corpus.cmapentry.index);
                assign_ref(cmap->slots[pixels[i]].pixel, c);

                /* get it into the returning array */
                set_object_from_ref(objects, ent);
                objects++;

            }
        } else {
            /*
             * if there are planes involved, we have to do extra work to
             * relate each cell to its related cells (all other cells
             * accessible by using the same base and some variation of the
             * masks)
             */
            for (i = 0; i < planes; i++) {
                mask |= masks[i];
            }
            base = 1 << (ffs((int) mask) - 1);
            for (i = 0; i < colors; i++) {
                ent = pnew(current_pool, cmapentry_type, 0);
                if ((c = corpus_of(ent)) == (struct corpus *) 0) {

                    declare_error(VMerror);
                }

                c->corpus.cmapentry.cmap = cmapref;
                c->corpus.cmapentry.index = pixels[i];
                c->corpus.cmapentry.ncolors = (1 << planes);
                /*
                 * the colorlist contains all allocated cells with ther same
                 * base pixel
                 */
                list = c->corpus.cmapentry.colorlist =
                    (unsigned long *) palloc(current_pool,
                    (unsigned long) ((1 << planes) * sizeof(unsigned long)));
                *list++ = pixels[i];
                assign_ref(cmap->slots[pixels[i]].pixel, c);

                /* put this group into the array */
                set_object_from_ref(objects, ent);
                objects++;

                /* incref the colormap */
                incref(cmapref);

                /*
                 * generate all possible mask combinations for the pixel
                 */
                newmask = 0;
                while (1) {
                    register unsigned long pix;

                    GetNextBitsOrBreak(newmask, mask, base);
                    pix = pixels[i] | newmask;
                    *list++ = pix;
                    /* REMIND - possible ref cnt bug */
                    assign_ref(cmap->slots[pix].pixel, c);
                }
            }
        }

        DEALLOCATE_LOCAL((char *) pixels); /* toss the pixel & mask space */

        /* decref the colormap */
        object_decref(colormap);

        *colormap = arr;        /* return the array of cells */
}

#endif notdef

static int
createcolorsegment_prim(ee)
    register struct execution_environment *ee;
{
    REF      		   	cdp_ref;
    REF      		   	cedp_ref;
    register Colormap_datap	cdp;
    register COLORMAP		cmap;
    int         		ret;

    /* cmap color => colormapsegment */
    /* cmap C P => [ colormapsegments ] */

    check_ostackunderflow(1);

    if (ee->ostack_ptr[-1].type == color_type) {
        register struct object 		*color;
	REF				cedp_ref;
        unsigned short 			red, green, blue;
        unsigned long 			pixel;
    	register Cmapentry_datap	cedp;


        check_ostackunderflow(2);

	cdp_ref   = getref(&ee->ostack_ptr[-2]);
        color 	  = ee->ostack_ptr-1;

        if (cdp_ref.type != colormap_type) {
            declare_error(typecheck);
        }
	cdp = colormap_of(cdp_ref);
        if (cdp->type != colormap_type) {
            declare_error(typecheck);
        }

	if (!(cmap = cmap_id_to_cmap(cdp->id))) {
            declare_error(undefined);
	}

        /* operation cannot be performed on orphan canvas colormap */
        if (!cmap->pScreen) {
		declare_error(invalidaccess);
	}

        red   = color_8to16(color->value.color.red);
        green = color_8to16(color->value.color.green);
        blue  = color_8to16(color->value.color.blue);

	if (AllocColor(cmap, &red, &green, &blue, &pixel, SERVER_ID) != Success) {
	        /* REMINDLEMKE - this is BS, but the closest one i can find */
		declare_error(dictfull);
	}

        cedp_ref = pnew(NO_POOL, cmapentry_type, 0);
        if (is_ref_zero(cedp_ref)) {
	    (void)FreeColors(cmap, SERVER_ID, &pixel, 0);
	    declare_error(VMerror);
	}

	cedp = cmapentry_of(cedp_ref);
	cedp->cmap_id = cmap->mid;
	cedp->self_created = 1;
	cedp->pixel = pixel;

	adj_ostack(-2);		/* WARNING: can't declare errors below here */

        set_object_from_ref(&ee->ostack_ptr[-1], cedp_ref);
	
    } else if (ee->ostack_ptr[-1].type == integer_type) {
        declare_error(unimplemented);
#ifdef notdef
        register struct object  *int1;
        register struct object  *int2;
        int         		colors;
        int         		planes;

        check_ostackunderflow(3);

	cdp_ref = getref(&ee->ostack_ptr[-3]);
        int1 	= ee->ostack_ptr-2;
        int2    = ee->ostack_ptr-1;

        if (cdp_ref->type != colormap_type) {
            declare_error(typecheck);
        }
	cdp = colormap_of(cdp_ref);
        if (!(int1->type == integer_type &&
              int2->type == integer_type &&
              cdp->type == colormap_type)) {
            declare_error(typecheck);
        }

        /* pull out the arguments */
	if (!(cmap = cmap_id_to_cmap(cdp->id))) {
            declare_error(typecheck);
	}

	if (!(cedp_ref = allocate_multiple(ee, cmap, int1->value.integer
					   int2->value.integer, &error)) {
	    declare_error(error);
	}

        adj_ostack(-2);
#endif notdef

    } else {
        declare_error(typecheck);
    }

    JUMP_OLD;
}


static int
getcolor_prim(ee)
    register struct execution_environment *ee;
{
    REF			cedp_ref;
    Cmapentry_datap	cedp;
    COLORMAP    	cmap;
    xrgb		rgb;

    /* cmapseg => color */

    check_ostackunderflow(1);

    cedp_ref = getref(&ee->ostack_ptr[-2]);

    if (cedp_ref.type != cmapentry_type) {
        declare_error(typecheck);
    }

    cedp = cmapentry_of(cedp_ref);
    assert(cedp->type == cmapentry_type);

    if (!(cmap = cmap_id_to_cmap(cedp->cmap_id))) {
            declare_error(undefined);
    }

    if (QueryColors(cmap, 1, &cedp->pixel, &rgb) != Success) {
        declare_error(invalidaccess);
    }

    /* put color back on stack */
    clear_object(ee->ostack_ptr);
    set_typed_object(ee->ostack_ptr, color_type);
    ee->ostack_ptr->value.color.red   = color_16to8(rgb.red);
    ee->ostack_ptr->value.color.green = color_16to8(rgb.green);
    ee->ostack_ptr->value.color.blue  = color_16to8(rgb.blue);

    adj_ostack(-1);

    JUMP_OLD;
}

static int
putcolor_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *cmapentry;
    register struct object *slot;
    register struct object *color;
    REF         cmapentref, cmapref;
    CITEM       citem, *citems;
    struct corpus *c;
    int         ret, i;
    COLORMAP    cmap;
    int num, start;
    int had_array = 0;
    struct object       *objects;

    declare_error(unimplemented);
#ifdef notdef
    /* colormapsegment color => - */
    /* colormap start [ colors ] => - */

    check_ostackunderflow(3);

    cmapentry = ee->ostack_ptr-3;
    slot = ee->ostack_ptr-2;
    color = ee->ostack_ptr-1;

    if (cmapentry->type == cmapentry_type &&
            slot->type  == integer_type &&
            color->type == color_type) {
        cmapentref = getref(cmapentry);
        c = corpus_of(cmapentref);

        citem.pixel = c->corpus.cmapentry.index | slot->value.integer;
        cmap = (COLORMAP) (entity_addr(c->corpus.cmapentry.cmap));

        /* be sure this pixel is a legal one for this cmapentry */
        if (!(equal_ref(cmap->slots[citem.pixel].pixel, cmapentref))) {
            declare_error(invalidaccess);
        }

        citem.red = (unsigned short) color->value.color.red << 8;
        citem.green = (unsigned short) color->value.color.green << 8;
        citem.blue = (unsigned short) color->value.color.blue << 8;
        citem.flags = DoRed | DoGreen | DoBlue;
        num = 1;
        citems = &citem;
        cmapref = c->corpus.cmapentry.cmap;

    } else if (cmapentry->type == colormap_type &&
            slot->type == integer_type &&
            color->type == array_type) {

        cmapref = getref(cmapentry);
        start = slot->value.integer;
        c = corpus_of(*color);

        /* REMIND -- can it be packed? */
        if (ispacked_array_corpus(corpus_of(*color))) {
            (void) unpack(corpus_of(*color), false);
         }

        num = color->value.subarray.length;
        if ((start + num) > ((COLORMAP)(entity_addr(cmapref)))->size)   {
            declare_error(rangecheck);
        }

        citems = (CITEM *) ALLOCATE_LOCAL(sizeof(CITEM) * num);
        objects = c->corpus.array.objects + color->value.subarray.start;

        /* build up the color list */
        for (i = 0; i < num; i++)       {

            if (objects->type != color_type)    {
                DEALLOCATE_LOCAL(citems);
                declare_error(typecheck);
            }

            citems[i].pixel = i + start;
            citems[i].red = (unsigned short) objects->value.color.red << 8;
            citems[i].green = (unsigned short) objects->value.color.green << 8;
            citems[i].blue = (unsigned short) objects->value.color.blue << 8;
            citems[i].flags = DoRed | DoGreen | DoBlue;
            objects++;
        }

        had_array = 1;  /* remember to clobber the array later */

    } else {
        declare_error(typecheck);
    }

    /* do the work */
    ret = cs_store_colors(cmapref, num, citems);

    /* clean up */
    if (citems != &citem) {
        DEALLOCATE_LOCAL(citems);
    }

    /* make sure we only do this to read/write cells */
    if (ret != Success) {
        declare_error(invalidaccess);
    }

    /* decref the array */
    if (had_array) {
        object_decref(color);
    }

    /* decref cmp seg/cmap */
    object_decref(cmapentry);

    adj_ostack(-3);

    JUMP_OLD;
#endif notdef
}


void
initialize_ps_cmapseg()
{
    define_operator("createcolorsegment", createcolorsegment_prim); 
    define_operator("getcolor", getcolor_prim);                            
    define_operator("putcolor", putcolor_prim);                            
}

#endif /*OBSOLETE*/
