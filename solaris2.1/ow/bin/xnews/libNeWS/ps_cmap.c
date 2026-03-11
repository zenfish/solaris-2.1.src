#ident "@(#)ps_cmap.c	24.36 91/11/15 LIBNEWS SMI"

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


/*
** NOTE:
**
** The following colormap and color cube operations are performed on behalf of the 
** server client.  Because of this, any color cell allocations performed will 
** not be automatically freed; they must be explicitly freed using 'freecolors'.
**
** The color cube code has been purposefully written to have all color cubes
** owned by the server client, regardless of what colormap they reside in
** or which NeWS process they were allocated by.    This ensures consistency of the
** changecube operator, which may adjust several cubes in several different
** colormaps.   
*/


#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>  

#include <NeWS/PostScript.h>
#include <NeWS/visual.h>
#include <X11/X.h>
#include <X11/Xproto.h>
#include <X11server/resource.h>

extern void cs_reload_cmap();
extern SCREENINFO cs_get_screen_from_myNum();

static struct object 	allocnone_keyword, 
			allocall_keyword,
		        color_keyword,
			dored_keyword,
			dogreen_keyword,
			doblue_keyword,
			topadjust_keyword,
			redsamples_keyword,
			greensamples_keyword,
			bluesamples_keyword,
			extragrays_keyword,
			totalgrays_keyword,
			basepixel_keyword,
			cubesize_keyword,
			whitepixel_keyword,
			blackpixel_keyword,
			rotationcount_keyword;

/*
** Performs the given internal X11 operation and generates an
** appropriate NeWS error if the operation did not succeed.
*/
#define CHKERROR(op) {\
    int status; \
    status = op ; \
    if (status != Success) { \
	switch (status) { \
	case BadMatch:  \
	    declare_error(typecheck); \
	case BadAlloc:  \
	    declare_error(VMerror); \
	case BadAccess:  \
	    declare_error(invalidaccess); \
	case BadValue:  \
	    declare_error(rangecheck); \
	default: \
	    declare_error(unregistered); \
	}	 \
    } \
}


/*
** Performs the given internal X11 operation and generates an
** appropriate NeWS error if the operation did not succeed.
**
** If the operation did not succeed, the free operations are
** executed to perform memory deallocation before control
** is lost to the error processing.
*/
#define CHKERROR_FREE(op, freeops) {\
    int status; \
    status = op ; \
    if (status != Success) { \
        freeops ; \
	switch (status) { \
	case BadMatch:  \
	    declare_error(typecheck); \
	case BadAlloc:  \
	    declare_error(VMerror); \
	case BadAccess:  \
	    declare_error(invalidaccess); \
	case BadValue:  \
	    declare_error(rangecheck); \
	default: \
	    declare_error(unregistered); \
	}	 \
    } \
}


/* 
** Extracts a colormap type from the given ostack offset and validates
** that it is a colormap and is still alive.
*/

static COLORMAP
get_cmap(cmapobj)
    register struct object *cmapobj;
{
    COLORMAP cmap;

    if (cmapobj->type != colormap_type)
        return NULL;

    cmap = cmap_ref(getref(cmapobj));
    assert(cmap != NULL);

    if (cmap->type != colormap_type)
        return NULL;

    if (CMAP_IS_ZOMBIE(cmap))
        return NULL;

    return cmap;
}


/*
** Create a colormap from the given visual.
*/

static int
createcolormap_prim(ee) /* visual alloc => cmap */
    register struct execution_environment *ee;
{
    register SCREENINFO  	pScreen;
    register Visual_datap	vdp;
    COLORMAP			cmap;
    REF				visref;
    int				alloc;
    struct object		*allocarg;

    check_ostackunderflow(2);

    visref = getref(&ee->ostack_ptr[-2]);
    vdp = visual_of(visref);
    if (!vdp || vdp->type != visual_type) {
         declare_error(typecheck);
    }
    assert(vdp->pVisual);
    
    allocarg = &ee->ostack_ptr[-1];
    if (allocarg->type != name_type) {
        declare_error(typecheck);
    }
    
    if      (equal_object(allocarg, &allocnone_keyword))
            alloc = AllocNone;
    else if (equal_object(allocarg, &allocall_keyword)) {
            alloc = AllocAll;

            /* cannot use AllocAll on a static visual */
	    if (static_visual(vdp->pVisual)) {
         	declare_error(typecheck);
            }                
    } else {
         declare_error(typecheck);
    }
    
    if (!(pScreen = cs_get_screen_from_myNum(vdp->pVisual->screen))) {
        declare_error(invalidaccess);
    }

    CHKERROR(CreateColormap(FakeClientID(SERVER_ID), pScreen, vdp->pVisual, 
			    &cmap, alloc, SERVER_ID));

    object_decref(ee->ostack_ptr-2);	/* decref visual */
    adj_ostack(-1);	

    /* 
    ** The X resource database ref to a NeWS-created colormap is not counted.
    ** This permits a colormap which has been totally dereferenced by NeWS
    ** to be garbage collected immediately, without waiting for an explicit
    ** FreeColormap.
    **
    ** Also, there is no need to incref because we're putting the colormap
    ** on the stack: we simply reuse the ref increment that was done when
    ** CreateColormap created the object, and treat that as the stack reference.
    */    
    cmap->xrdb_counts_ref = 0;

    set_typed_entity_object(&ee->ostack_ptr[-1], cmap->type, cmap);

    JUMP_OLD;
}


/*
** Deallocated colormap.
*/

static int
freecolormap_prim(ee) /* cmap => - */
    register struct execution_environment *ee;

{
    COLORMAP	cmap;

    check_ostackunderflow(1);

    if (!(cmap = get_cmap(ee->ostack_ptr-1))) {
        declare_error(typecheck);
    }

    /* Freeing a pre-defined, server-created colormap is a no-op */
    if (!(cmap->flags & PredefinedColormap))
        FreeResource(cmap->mid, RT_NONE);

    object_decref(ee->ostack_ptr-1);	/* decref cmap arg */

    adj_ostack(-1);		

    JUMP_OLD;
}


/*
** Install a colormap into the hardware.
*/

static int
installcolormap_prim(ee) /* cmap => - */
    register struct execution_environment *ee;

{
    COLORMAP	cmap;

    check_ostackunderflow(1);

    if (!(cmap = get_cmap(ee->ostack_ptr-1))) {
        declare_error(typecheck);
    }

    (*(cmap->pScreen->InstallColormap))(cmap);

    object_decref(ee->ostack_ptr-1);

    adj_ostack(-1);		

    JUMP_OLD;
}


/*
** Uninstall a colormap from the hardware.  This may result
** in the implicit installation of other colormaps into
** the hardware LUT this colormap used to occupy.
*/

static int
uninstallcolormap_prim(ee) /* cmap => - */
    register struct execution_environment *ee;

{
    COLORMAP	cmap;

    check_ostackunderflow(1);

    if (!(cmap = get_cmap(ee->ostack_ptr-1))) {
        declare_error(typecheck);
    }

    (*(cmap->pScreen->UninstallColormap))(cmap);

    object_decref(ee->ostack_ptr-1);

    adj_ostack(-1);		

    JUMP_OLD;
}


/*
** Return an array of installed colormaps for the screen of currentcanvas.
** Returns null if there are no colormaps installed.
*/

static int
listinstalledcolormaps_prim(ee)	/* - => [ cmap ... ] */
    register struct execution_environment *ee;

{
    struct object *obj;
    struct corpus *retcorp;
    SCREENINFO  pScreen;
    COLORMAP   *cmap_list,
               *ppmap;
    int         ncmaps,
                i;

    check_ostackoverflow(1);

    /* get current screen from graphics state */
    {
	REF         currentcv;

	currentcv = cs_currentcanvas(ee->gontext);
	pScreen = cs_screeninfo(currentcv);

    }
    if (!pScreen->display) {
	clear_object(ee->ostack_ptr);
    } else {

	/* create block of memory large enough to hold the return values */
	if (!(cmap_list = (COLORMAP *) ALLOCATE_LOCAL(pScreen->maxInstalledCmaps *
						      sizeof(COLORMAP)))) {
	    declare_error(VMerror);
	}
	/* get the list of colormaps */
	(void) cs_cmap_find_installed(pScreen, &ncmaps, cmap_list);

	if (!ncmaps)
	    clear_object(ee->ostack_ptr);
	else {
	    struct object aobj;

	    /* create return array */
	    if (!(retcorp = new_composite(current_pool, &aobj, array_type,
					  ncmaps, (char *) NULL))) {
		DEALLOCATE_LOCAL((char *) cmap_list);
		declare_error(VMerror);
	    }
	    /* fill return array */
	    obj = retcorp->corpus.array.objects;
	    for (i = 0, ppmap = cmap_list; i < ncmaps; i++, ppmap++, obj++) {
		set_typed_entity_object(obj, (*ppmap)->type, *ppmap);
		object_incref(obj);
	    }
	    *ee->ostack_ptr = aobj;
	}

	DEALLOCATE_LOCAL((char *) cmap_list);

    }

    adj_ostack(1);

    JUMP_OLD;
}


/*
** Allocate a read-only, sharable color cell from a colormap.
*/

static int
alloccolor_prim(ee) /* cmap color => pixel */
    register struct execution_environment *ee;

{
    struct object 	*color;
    COLORMAP		cmap;
    unsigned short	red, green, blue;
    Pixel 		pixel;

    check_ostackunderflow(2);

    if (!(cmap = get_cmap(ee->ostack_ptr-2))) {
        declare_error(typecheck);
    }

    color = ee->ostack_ptr-1;
    if (color->type != color_type || color->value.color.pcolor.type != 0) {
        declare_error(typecheck);
    }

    red   = color_8to16(color->value.color.pcolor.red);
    green = color_8to16(color->value.color.pcolor.green);
    blue  = color_8to16(color->value.color.pcolor.blue);
    pixel = 0;

    CHKERROR(AllocColor(cmap, &red, &green, &blue, &pixel, SERVER_ID));

    object_decref(ee->ostack_ptr-2);

    adj_ostack(-1);		

    set_integer_object(ee->ostack_ptr-1, pixel);

    JUMP_OLD;
}


/*
** Allocate a group of read-write, private color cells.
*/

static int
alloccolorcells_prim(ee) /* cmap C P bool => [ pixel ... ] [ mask ... ] */
    register struct execution_environment *ee;

{
    COLORMAP		cmap;
    int			ncolors, nplanes;
    Bool		contig;
    Pixel 		*ppixels;
    Pixel		*pmasks;
    int			length, i;
    struct corpus	*pixcorp, *maskcorp;
    struct object	*obj;
    struct object 	pobj, mobj;
    Pixel		*ppix;
    Pixel		*pmsk;

    check_ostackunderflow(4);

    if (!(cmap = get_cmap(ee->ostack_ptr-4))) {
        declare_error(typecheck);
    }

    obj = ee->ostack_ptr-3;
    if (obj->type != integer_type) {
        declare_error(typecheck);
    }
    ncolors = obj->value.integer;

    obj = ee->ostack_ptr-2;
    if (obj->type != integer_type) {
        declare_error(typecheck);
    }
    nplanes = obj->value.integer;

    obj = ee->ostack_ptr-1;
    if (obj->type != boolean_type) {
        declare_error(typecheck);
    }
    contig = obj->value.boolean;

    /* allocate temporary memory to hold result of allocation */
    length = ((long) ncolors + (long)nplanes) * sizeof(Pixel);
    if (!(ppixels = (Pixel *) ALLOCATE_LOCAL(length))) {
        declare_error(VMerror);
    }
    pmasks = ppixels + ncolors;

    /* create return arrays */
    if (!(pixcorp = new_composite(current_pool, &pobj, array_type, 
				  ncolors, (char *) NULL))) {
        DEALLOCATE_LOCAL((char *) ppixels); 
        declare_error(VMerror);
    }
    if (!(maskcorp = new_composite(current_pool, &mobj, array_type, 
				   nplanes, (char *) NULL))) {
        DEALLOCATE_LOCAL((char *) ppixels); 
        object_decref(&pobj);
        declare_error(VMerror);
    }

    /* invoke allocation function and check for error */
    CHKERROR_FREE(AllocColorCells(SERVER_ID, cmap, ncolors, nplanes, 
			          contig, ppixels, pmasks),
		  DEALLOCATE_LOCAL((char *) ppixels);
		  object_decref(&pobj);
		  object_decref(&mobj);
		  );

    object_decref(ee->ostack_ptr-4);

    adj_ostack(-2);		

    /* fill return arrays */
    obj = pixcorp->corpus.array.objects;
    for (i = 0, ppix = ppixels; i < ncolors; i++, ppix++, obj++) 
	set_integer_object(obj, *ppix);
    *(ee->ostack_ptr-2) = pobj;
    obj = maskcorp->corpus.array.objects;
    for (i = 0, pmsk = pmasks; i < nplanes; i++, pmsk++, obj++) 
	set_integer_object(obj, *pmsk);
    *(ee->ostack_ptr-1) = mobj;

    /* done with temporary memory */
    DEALLOCATE_LOCAL(ppixels);

    JUMP_OLD;
}

/*
** Allocate a group of read-write, private color cells based on
** per-channel masks.
*/

static int
alloccolorplanes_prim(ee) /* cmap C R G B bool => [ pixel ... ] rmask gmask bmask */
    register struct execution_environment *ee;

{
    COLORMAP		cmap;
    int			ncolors, nr, ng, nb, i;
    Bool		contig;
    Pixel 		*ppixels;
    Pixel		rmask, gmask, bmask;
    struct corpus	*pixcorp;
    struct object	*obj;
    struct object 	pobj;
    Pixel		*ppix;

    check_ostackunderflow(6);

    /* 
    ** get arguments from stack
    */

    if (!(cmap = get_cmap(ee->ostack_ptr-6))) {
        declare_error(typecheck);
    }

    obj = ee->ostack_ptr-5;
    if (obj->type != integer_type) {
        declare_error(typecheck);
    }
    ncolors = obj->value.integer;

    obj = ee->ostack_ptr-4;
    if (obj->type != integer_type) {
        declare_error(typecheck);
    }
    nr = obj->value.integer;

    obj = ee->ostack_ptr-3;
    if (obj->type != integer_type) {
        declare_error(typecheck);
    }
    ng = obj->value.integer;

    obj = ee->ostack_ptr-2;
    if (obj->type != integer_type) {
        declare_error(typecheck);
    }
    nb = obj->value.integer;

    obj = ee->ostack_ptr-1;
    if (obj->type != boolean_type) {
        declare_error(typecheck);
    }
    contig = obj->value.boolean;

    /* allocate temporary memory to hold result of allocation */
    if (!(ppixels = (Pixel *) ALLOCATE_LOCAL(ncolors * sizeof(Pixel)))) {
        declare_error(VMerror);
    }

    /* create return array */
    if (!(pixcorp = new_composite(current_pool, &pobj, array_type, 
				  ncolors, (char *) NULL))) {
        DEALLOCATE_LOCAL((char *) ppixels); 
        declare_error(VMerror);
    }

    /* invoke allocation function and check for error */
#ifdef SYSV
    CHKERROR_FREE(AllocColorPlanes(SERVER_ID, cmap, ncolors, nr, nb, ng,
			          contig, ppixels, &rmask, &gmask, &bmask),
		  DEALLOCATE_LOCAL((char *) ppixels) ;
		  object_decref(&pobj) ;
		 );
#else
    CHKERROR_FREE(AllocColorPlanes(SERVER_ID, cmap, ncolors, nr, nb, ng,
                                  contig, ppixels, &rmask, &gmask, &bmask),
                  (DEALLOCATE_LOCAL((char *) ppixels)
                  object_decref(&pobj)));
#endif /* SYSV */

    object_decref(ee->ostack_ptr-6);

    adj_ostack(-2);		

    /* fill return array */
    obj = pixcorp->corpus.array.objects;
    for (i = 0, ppix = ppixels; i < ncolors; i++, ppix++, obj++) 
	set_integer_object(obj, *ppix);
    *(ee->ostack_ptr-4) = pobj;

    set_integer_object(ee->ostack_ptr-3, rmask);
    set_integer_object(ee->ostack_ptr-2, gmask);
    set_integer_object(ee->ostack_ptr-1, bmask);

    /* done with temporary memory */
    DEALLOCATE_LOCAL(ppixels);

    JUMP_OLD;
}


/*
** Dereference colors which have been previously allocated.
** When the reference count of a color cell drops to zero,
** the color cell is freed.
*/

static int
freecolors_prim(ee) /* cmap [ pixel ... ] mask => - */
    register struct execution_environment *ee;

{
    COLORMAP		cmap;
    struct object	*obj, *o;
    struct corpus	*pixarray;
    Pixel		mask;
    Pixel		*ppixels, *ppix;
    int			i, npix, start;

    check_ostackunderflow(3);

    /* 
    ** get arguments from stack
    */

    if (!(cmap = get_cmap(ee->ostack_ptr-3))) {
        declare_error(typecheck);
    }

    obj = ee->ostack_ptr-2;
    if (!is_array_type(obj->type)) {
        declare_error(typecheck);
    }
    pixarray = corpus_of(*obj);
    start = obj->value.subarray.start;
    npix = obj->value.subarray.length;

    obj = ee->ostack_ptr-1;
    if (obj->type != integer_type) {
        declare_error(typecheck);
    }
    mask = obj->value.integer;

    /* convert pixel array to internal format */
    if (!(ppixels = (Pixel *) ALLOCATE_LOCAL(npix * sizeof(Pixel)))) {
        declare_error(VMerror);
    }    
    o = pixarray->corpus.array.objects + start;
    for (i = 0, ppix = ppixels; i < npix; i++, o++, ppix++) {
        if (o->type != integer_type) {
            DEALLOCATE_LOCAL((char *)ppixels);
	    declare_error(typecheck);
        }
        *ppix = o->value.integer;
    }
       
    /* perform the operation */
    CHKERROR_FREE(FreeColors(cmap, SERVER_ID, npix, ppixels, mask),
		  DEALLOCATE_LOCAL((char *) ppixels));

    DEALLOCATE_LOCAL((char *) ppixels);

    object_decref(ee->ostack_ptr-3);
    object_decref(ee->ostack_ptr-2);
    
    adj_ostack(-3);		

    JUMP_OLD;
}


/* 
** Parses the 'storecolors' dictionary argument into a color item
** list.
**
** 'no_error_code' is returned on success; an error code is returned
** on failure.
**
** On success, 'color_items' contains the list of color items
** derived from the dictionary and 'nci' contains the number of 
** color items found.
*/

static enum error_type	
dict_to_citems (dict, color_items, nci)
DICT	 	*dict;
xColorItem	**color_items;
int		*nci;

{
    DictEnumState	es, DictEnumInit();
    struct object	key, value;
    xColorItem		*pci;
    int			i;
    enum error_type	errcode;

    *nci = dict->used;

    /* do nothing if dictionary is empty */
    if (!*nci) 
	return (no_error_code);

    if (!(*color_items = (xColorItem *) palloc(NO_POOL, *nci * sizeof(xColorItem)))) 
	return (VMerror_error_code);

    es = DictEnumInit(dict); 
    
    pci = *color_items;
    while (DictEnumNext(&key, &value, &es)) {

        /* key must be an integer pixel */
        if (key.type != integer_type) {
	    errcode = typecheck_error_code;
	    goto Bad;
        }
        pci->pixel = key.value.integer;    

        if (value.type == color_type && value.value.color.pcolor.type == 0) {

	      /* 
	      ** Simple case: entry is a color.
	      ** All the flags will be set.
              */
              pci->red   = color_8to16(value.value.color.pcolor.red);
              pci->green = color_8to16(value.value.color.pcolor.green);
              pci->blue  = color_8to16(value.value.color.pcolor.blue);
	      pci->flags = DoRed | DoGreen | DoBlue;

	} else if (is_array_type(value.type)) {
	      struct object	*obj;
              struct corpus	*corp;

	      /* 
	      ** Per-channel case:
	      ** 
	      ** entry is of the form:
	      ** 
              **    [ colortype keyword_flag ... ]
	      **
              */

	      corp = corpus_of(value);
	      if (corp->corpus.array.size == 0) {
	          errcode = typecheck_error_code;
	          goto Bad;
	      }

	      /* first is the color */
	      obj = corp->corpus.array.objects;
	      if (obj->type != color_type || obj->value.color.pcolor.type != 0) {
	          errcode = typecheck_error_code;
	          goto Bad;
	      }
              pci->red   = color_8to16(obj->value.color.pcolor.red);
              pci->green = color_8to16(obj->value.color.pcolor.green);
              pci->blue  = color_8to16(obj->value.color.pcolor.blue);

	      /* variable length list of flag keywords follows */
	      pci->flags = 0;
	      obj++;
	      for (i = 1, ++obj; i < (int)corp->corpus.array.size; i++, obj++) {
	          if      (obj == &dored_keyword) 
	              pci->flags |= DoRed;
		  else if (obj == &dogreen_keyword) 
	              pci->flags |= DoGreen;
		  else if (obj == &dogreen_keyword) 
	              pci->flags |= DoBlue;
		  else {
	              errcode = typecheck_error_code;
	              goto Bad;
	          }
	      }
	  } else {
	      errcode = typecheck_error_code;
	      goto Bad;
          }

	  pci++;
    }

    return (no_error_code);

Bad:
    pfree(*color_items);
    return (errcode);
}


#define declare_error_code(error_code) {	\
    handle_error(ee, error_code);		\
    JUMP_NEW;					\
}


/*
** Set the color of a read-write color cell.
*/

static int
storecolors_prim(ee) /* cmap dict => - */
    register struct execution_environment *ee;

{
    COLORMAP		cmap;
    struct object	*dictobj;
    xColorItem		*color_items;
    int			nci;
    enum error_type	errcode;

    check_ostackunderflow(2);

    /* 
    ** get arguments from stack
    */

    if (!(cmap = get_cmap(ee->ostack_ptr-2))) {
        declare_error(typecheck);
    }

    dictobj = ee->ostack_ptr-1;
    if (dictobj->type != dictionary_type) {
        declare_error(typecheck);
    }

    errcode = dict_to_citems(dict_of(*dictobj), &color_items, &nci);
    if (errcode != no_error_code) {
	declare_error_code(errcode);
    }

    /* perform the operation */
    if (nci) {
        CHKERROR_FREE(StoreColors(cmap, nci, color_items),
		      pfree(color_items));

	pfree(color_items);
    }

    object_decref(ee->ostack_ptr-2);	/* decref colormap */
    object_decref(ee->ostack_ptr-1);	/* decref dictionary */
    adj_ostack(-2);		

    JUMP_OLD;
}


/*
** Return the colors defined in the given pixel locations
** of the given colormap.
*/

static int
querycolors_prim(ee) /* cmap [ pixel ... ] => [ color ... ] */
    register struct execution_environment *ee;

{
    COLORMAP		cmap;
    struct object	*obj, *o;
    struct object 	cobj;
    struct corpus	*pixarray;
    struct corpus	*retcorp;
    Pixel		*ppixels, *ppix;
    int			i, npix, start;
    xrgb		*prgb, *pc;

    check_ostackunderflow(2);

    /* 
    ** get arguments from stack
    */

    if (!(cmap = get_cmap(ee->ostack_ptr-2))) {
        declare_error(typecheck);
    }

    obj = ee->ostack_ptr-1;
    if (!is_array_type(obj->type)) {
        declare_error(typecheck);
    }
    pixarray = corpus_of(*obj);
    start = obj->value.subarray.start;
    npix = obj->value.subarray.length;

    /* convert pixel array to internal format */
    if (!(ppixels = (Pixel *) ALLOCATE_LOCAL(npix * sizeof(Pixel)))) {
        declare_error(VMerror);
    }    
    o = pixarray->corpus.array.objects + start;
    for (i = 0, ppix = ppixels; i < npix; i++, o++, ppix++) {
        if (o->type != integer_type) {
            DEALLOCATE_LOCAL((char *)ppixels);
	    declare_error(typecheck);
        }
        *ppix = o->value.integer;
    }
       
    /* allocate space for returned colors */
    if (!(prgb = (xrgb *) ALLOCATE_LOCAL(npix * sizeof(xrgb)))) {
        DEALLOCATE_LOCAL((char *)ppixels);
        declare_error(VMerror);
    }    

    /* perform the operation */
    CHKERROR_FREE(QueryColors(cmap, npix, ppixels, prgb), 
		  DEALLOCATE_LOCAL((char *) ppixels); 
		  DEALLOCATE_LOCAL((char *) prgb));

    /* no longer need pixel array */
    DEALLOCATE_LOCAL((char *) ppixels);

    /* create return array */
    if (!(retcorp = new_composite(current_pool, &cobj, array_type, 
			      npix, (char *) NULL))) {
        DEALLOCATE_LOCAL((char *) prgb); 
        declare_error(VMerror);
    }

    /* fill return array */
    obj = retcorp->corpus.array.objects;
    for (i = 0, pc = prgb; i < npix; i++, pc++, obj++) {
        struct packedcolor c;

        c.type = 0;
	c.red   = color_16to8(pc->red);
	c.green = color_16to8(pc->green);
	c.blue  = color_16to8(pc->blue);

	set_typed_object(obj, color_type);
        obj->value.color.pcolor = c;
    }

    object_decref(ee->ostack_ptr-2);
    *(ee->ostack_ptr-2) = cobj;

    adj_ostack(-1);		

    DEALLOCATE_LOCAL((char *) prgb);

    JUMP_OLD;
}



/*
** Creates a new color cube in the given colormap.  If there was an 
** existing cube in the colormap, it is freed.
**
** The colormap must be an indexed color colormap.  Otherwise
** an invalidaccess error is returned.
**
** Limitation: if nr == ng == nb == 0 (no color portion specified),
** ngray must equal the colormap size.   This is because the
** code does not currently support subset gray ramps without
** the color portion.  Otherwise, a typecheck error is generated.
*/

static int
newcube_prim(ee) /* colormaptype nr ng nb ngray       =>  - */
	         /* colormaptype nr ng nb ngray base  =>  - */
    register struct execution_environment *ee;

{
    int			arg_num;
    COLORMAP		cmap;
    struct object	*base_obj, *ngray_obj, *nblue_obj,
			*ngreen_obj, *nred_obj;
    int			base_mode;
    int			base, ngray, nblue, ngreen, nred;
    REF			new_ccref, old_ccref;

    check_ostackunderflow(5);

    /*
    ** determine argument form
    */
    if (ee->ostack_ptr[-5].type == colormap_type) {

	/* 
	** 1st polymorphic form.  base defaults to /TopAdjust.
	*/
	arg_num = 5;

        if (!(cmap = get_cmap(ee->ostack_ptr-5))) {
            declare_error(typecheck);
        }

        base_obj   = &topadjust_keyword;
        ngray_obj  = ee->ostack_ptr-1;
        nblue_obj  = ngray_obj-1;
        ngreen_obj = nblue_obj-1;
        nred_obj   = ngreen_obj-1;
    } else {
        check_ostackunderflow(6);

	/* 
	** 2nd polymorphic form.  base given as argument.
	*/
	arg_num = 6;

        if (!(cmap = get_cmap(ee->ostack_ptr-6))) {
            declare_error(typecheck);
        }

        base_obj   = ee->ostack_ptr-1;
        ngray_obj  = base_obj-1;
        nblue_obj  = ngray_obj-1;
        ngreen_obj = nblue_obj-1;
        nred_obj   = ngreen_obj-1;
    }

    /* 
    ** REMINDDDJ: for now, disallow on grabbed colormaps.
    ** It wouldn't be too hard to do (add a locksync and
    ** unlock, it just doesn't seem worth it right now.
    */
    if (cs_cmap_is_grabbed(cmap)) {
        declare_error(invalidaccess);
    }

    /*
    ** validate arguments
    */

    if (base_obj->type == name_type) {
	if (!equal_object(base_obj, &topadjust_keyword)) {
            declare_error(unimplemented);
	}
	base_mode = CS_COLCUBE_BASE_TOPADJUST;
    } else if (base_obj->type == integer_type) {
	base_mode = CS_COLCUBE_BASE_OFFSET;
        base = base_obj->value.integer;
    } else {
	declare_error(typecheck);
    }

    if (ngray_obj->type != integer_type) {
        declare_error(typecheck);
    }
    ngray = ngray_obj->value.integer;

    if (nblue_obj->type != integer_type) {
        declare_error(typecheck);
    }
    nblue = nblue_obj->value.integer;

    if (ngreen_obj->type != integer_type) {
        declare_error(typecheck);
    }
    ngreen = ngreen_obj->value.integer;

    if (nred_obj->type != integer_type) {
        declare_error(typecheck);
    }
    nred = nred_obj->value.integer;

    /* must be indexed color */
    if (!indexed_color_visual(cmap->pVisual)) {
        declare_error(invalidaccess);
    }

    /* if gray ramp only, make sure it spans the full colormap */
    if (nred == 0 && ngreen == 0 && nblue == 0 &&
	ngray != cmap_size(cmap)) {	
	declare_error(typecheck);
    }

    /* create new color cube */
    new_ccref = cs_colcube_create(nred, ngreen, nblue, ngray, cmap_size(cmap),
			             base_mode, base);
    if (is_ref_zero(new_ccref)) {
        declare_error(VMerror)
    }

    /* calculate tables */
    if (!cs_colcube_instantiate(new_ccref)) {
	decref(new_ccref);
	declare_error(undefinedresult);
    }

    old_ccref = cs_cmap_colcube_ref(cmap);
    if (is_ref_zero(old_ccref)) {

	/* no previous cube */

        /* attach new cube to colormap and allocate color cells */
        if (!cs_cmap_colcube_bind(SERVER_ID, cmap, new_ccref)) {
            decref(new_ccref);
	    zero_ref(cs_cmap_colcube_ref(cmap));
    	    declare_error(undefinedresult);
        }

    } else {

	/* had previous cube */

	/* unbind existing cube from colormap */
        if (!cs_cmap_colcube_unbind(SERVER_ID, cmap)) {
	    /* unexpected error.  attempt graceful cleanup. */
	    decref(new_ccref);
	    decref(old_ccref);
	    zero_ref(cs_cmap_colcube_ref(cmap));
	    declare_error(undefinedresult);
        }

        /* attach new cube to colormap and allocate color cells */
        if (!cs_cmap_colcube_bind(SERVER_ID, cmap, new_ccref)) {
	    /* attempt graceful cleanup by rebinding old cube */
	    if (!cs_cmap_colcube_bind(SERVER_ID, cmap, old_ccref)) {
	        /* still failed.  attempt as graceful a cleanup as possible */
	        decref(new_ccref);
	        decref(old_ccref);
	        zero_ref(cs_cmap_colcube_ref(cmap));
    	        declare_error(undefinedresult);
            }
	}
    }

    /* inform lower levels of colors changing */
    cs_reload_cmap(cmap);

    /* SUCCESS - toss arguments */
    object_decref(ee->ostack_ptr-arg_num);
    adj_ostack(-arg_num);		

    JUMP_OLD;
}		


/*
** Dereferences the colormap from the color cube.
** If this was the last colormap referencing the cube, the
** cube is destroyed.
**
** invalidaccess error is generated if there is no cube.
*/

static int
freecube_prim(ee) /* colormaptype  =>  - */
    register struct execution_environment *ee;

{
    COLORMAP		cmap;
    REF			ccref;

    check_ostackunderflow(1);

    if (!(cmap = get_cmap(ee->ostack_ptr-1))) {
        declare_error(typecheck);
    }

    /* 
    ** REMINDDDJ: for now, disallow on grabbed colormaps.
    ** It wouldn't be too hard to do (add a locksync and
    ** unlock, it just doesn't seem worth it right now.
    */
    if (cs_cmap_is_grabbed(cmap)) {
        declare_error(invalidaccess);
    }

    ccref = cs_cmap_colcube_ref(cmap);
    if (is_ref_zero(ccref)) {
	declare_error(invalidaccess);
    }	

    if (!cs_cmap_colcube_unbind(SERVER_ID, cmap)) {
	declare_error(VMerror);
    }

    /* inform lower levels of colors changing */
    cs_reload_cmap(cmap);

    object_decref(ee->ostack_ptr-1);
    adj_ostack(-1);		

    JUMP_OLD;
}


/*
** Disassociates the color cube which is in the given colormap from
** ALL colormaps with which it is associated.  Changes the cube
** to have the given format, then reassociates the cube with all
** the previously associated colormaps.
**
** Arguments are the same as for 'newcube.'
**
** This operator clears any black/white pixel overrides which may
** exist for the cube.  To establish new overrides, use
** 'shiftcube' with a 0 count.
**
** Returns 'invalidaccess' if there is no color cube in the map.
** Also returns 'invalidaccess' if ANY colormaps to which that cube is bound 
** are grabbed, including the argument colormap.
**
** Limitation: if nr == ng == nb == 0 (no color portion specified),
** ngray must equal the colormap size.   This is because the
** code does not currently support subset gray ramps without
** the color portion.   Otherwise, a typecheck error is generated.
*/

static int
changecube_prim(ee) /* colormaptype nr ng nb ngray       =>  - */
	            /* colormaptype nr ng nb ngray base  =>  - */
    register struct execution_environment *ee;

{
    int			arg_num;
    COLORMAP		cmap;
    struct object	*base_obj, *ngray_obj, *nblue_obj,
			*ngreen_obj, *nred_obj;
    int			base_mode;
    int			base, ngray, nblue, ngreen, nred;
    Cube_cmap_binding 	*bound, *b;
    REF			ccref;
    enum error_type	errcode = no_error_code;

    check_ostackunderflow(5);

    /*
    ** determine argument form
    */
    if (ee->ostack_ptr[-5].type == colormap_type) {

	/* 
	** 1st polymorphic form.  base defaults to /TopAdjust.
	*/
	arg_num = 5;

        if (!(cmap = get_cmap(ee->ostack_ptr-5))) {
            declare_error(typecheck);
        }

        base_obj   = &topadjust_keyword;
        ngray_obj  = ee->ostack_ptr-1;
        nblue_obj  = ngray_obj-1;
        ngreen_obj = nblue_obj-1;
        nred_obj   = ngreen_obj-1;

    } else {

        check_ostackunderflow(6);

	/* 
	** 2nd polymorphic form.  base given as argument.
	*/
	arg_num = 6;

        if (!(cmap = get_cmap(ee->ostack_ptr-6))) {
            declare_error(typecheck);
        }

        base_obj   = ee->ostack_ptr-1;
        ngray_obj  = base_obj-1;
        nblue_obj  = ngray_obj-1;
        ngreen_obj = nblue_obj-1;
        nred_obj   = ngreen_obj-1;
    }

    /*
    ** validate arguments
    */

    if (base_obj->type == name_type) {
	if (equal_object(base_obj, &topadjust_keyword)) {
            declare_error(typecheck);
	}
	base_mode = CS_COLCUBE_BASE_TOPADJUST;
    } else if (base_obj->type == integer_type) {
	base_mode = CS_COLCUBE_BASE_OFFSET;
        base = base_obj->value.integer;
    } else {
	declare_error(typecheck);
    }

    if (ngray_obj->type != integer_type) {
        declare_error(typecheck);
    }
    ngray = ngray_obj->value.integer;

    if (nblue_obj->type != integer_type) {
        declare_error(typecheck);
    }
    nblue = nblue_obj->value.integer;

    if (ngreen_obj->type != integer_type) {
        declare_error(typecheck);
    }
    ngreen = ngreen_obj->value.integer;

    if (nred_obj->type != integer_type) {
        declare_error(typecheck);
    }
    nred = nred_obj->value.integer;

    /* must be indexed color */
    if (!indexed_color_visual(cmap->pVisual)) {
        declare_error(invalidaccess);
    }

    /* if gray ramp only, make sure it spans the full colormap */
    if (nred == 0 && ngreen == 0 && nblue == 0 &&
	ngray != cmap_size(cmap)) {	
	declare_error(typecheck);
    }

    ccref = cs_cmap_colcube_ref(cmap);
    if (is_ref_zero(ccref)) {
	declare_error(invalidaccess);
    }	

    /* get list of bound colormaps */
    bound = cs_colcube_get_bindings_and_forget(ccref);
    assert(bound);
	
    /* 
    ** REMINDDDJ: for now, disallow on grabbed colormaps.
    ** It wouldn't be too hard to do (add a locksync and
    ** unlock, it just doesn't seem worth it right now.
    */
    for (b = bound; b; b = b->next) {
        if (cs_cmap_is_grabbed(b->cmap)) {
            errcode = invalidaccess_error_code;
	    goto Exit;
        }
    }

    /* unbind from all colormaps */
    for (b = bound; b; b = b->next) {
        if (!cs_cmap_colcube_unbind(SERVER_ID, b->cmap)) {
	    errcode = undefinedresult_error_code;
	    goto Exit;
	}
    } 	    

    if (!cs_colcube_change (ccref, nred, ngreen, nblue, ngray, base_mode, base)) {
	errcode = undefinedresult_error_code;
	goto Exit;
    }

    /* recalculate tables */
    if (!cs_colcube_instantiate(ccref)) {
	errcode = undefinedresult_error_code;
	goto Exit;
    }

    /* success - rebind back to all colormaps */ 
    for (b = bound; b; b = b->next) {

	/* rebind */
        if (!cs_cmap_colcube_bind(SERVER_ID, b->cmap, ccref)) {
	    errcode = undefinedresult_error_code;
	    goto Exit;
        }

        /* inform lower levels of colors changing */
        cs_reload_cmap(b->cmap);

    }

Exit:

    /* destroy old bound list */
    for (b = bound; b; ) {
        Cube_cmap_binding *bnext = b->next;
	pfree(b);	
	b = bnext;        
    }

    if (errcode == no_error_code) {
        object_decref(ee->ostack_ptr-arg_num);
        adj_ostack(-arg_num);		
        JUMP_OLD;
    } else {
        declare_error_code(errcode);
    }
}



#define NOT_CHANGING	(Pixel)-1

static int
realloc_pixel (cmap, oldpix, newpix, red, green, blue)
COLORMAP	cmap;
Pixel		oldpix, newpix;
unsigned short	red, green, blue;

{
    Pixel    pixel;
    int	    ret;

    if (FreeColors(cmap, SERVER_ID, 1, &oldpix, 0) != Success) 
	return 0;

    cmap->flags |= BeingCreated;
    pixel = newpix;
    ret = AllocColor(cmap, &red, &green, &blue, &pixel, SERVER_ID);
    cmap->flags &= ~BeingCreated;
    if (ret != Success && pixel != newpix)
	return 0;

    return 1;
}


static enum error_type
set_default_blackwhite(cmap, bpix, wpix) 
COLORMAP    cmap;
Pixel	    bpix;
Pixel	    wpix;

{
    SCREENINFO	pScreen = cmap->pScreen;

    /* 
    ** REMINDDDJ: for now, disallow on grabbed colormaps.
    ** It wouldn't be too hard to do (add a locksync and
    ** unlock, it just doesn't seem worth it right now.
    */
    if (!(cmap == pScreen->defaultmap) || 
	cs_cmap_is_grabbed(cmap)) 
	return (invalidaccess_error_code);

    if (bpix != NOT_CHANGING &&
        bpix >= cmap_size(cmap))
	    return (typecheck_error_code);
    if (wpix != NOT_CHANGING &&
        wpix >= cmap_size(cmap))
	    return (typecheck_error_code);
    if (bpix != NOT_CHANGING && wpix != NOT_CHANGING &&
	bpix == wpix)
	    return (typecheck_error_code);

    if (bpix == NOT_CHANGING && wpix == NOT_CHANGING)
        return (no_error_code);
    
    /* for black pixel, free the old one and allocate the new one */
    if (bpix != NOT_CHANGING) {
	unsigned short zero = 0;

	if (!realloc_pixel(cmap, pScreen->blackPixel, bpix, zero, zero, zero))
	    return (undefinedresult_error_code);
	pScreen->blackPixel = bpix;
    }

    /* for white pixel, free the old one and allocate the new one */
    if (wpix != NOT_CHANGING) {
	unsigned short ones = (unsigned short) ~0;

	if (!realloc_pixel(cmap, pScreen->whitePixel, wpix, ones, ones, ones)) 
	    return (undefinedresult_error_code);
	pScreen->whitePixel = wpix;
    }

    /* inform lower levels of colors changing */
    cs_reload_cmap(cmap);

    return (no_error_code);
}


static enum error_type
shift_and_setblackwhite (ccref, count, bpix, wpix)
REF	ccref;
int	count;
Pixel	bpix, wpix;

{
    Cube_cmap_binding 	*bound, *b;
    enum error_type	errcode = no_error_code;

    /* get list of bound colormaps */
    bound = cs_colcube_get_bindings_and_forget(ccref);
    assert(bound);
	
    /* 
    ** REMINDDDJ: for now, disallow on grabbed colormaps.
    ** It wouldn't be too hard to do (add a locksync and
    ** unlock, it just doesn't seem worth it right now.
    */
    for (b = bound; b; b = b->next) {
        if (cs_cmap_is_grabbed(b->cmap)) {
            errcode = invalidaccess_error_code;
	    goto Exit;
        }
    }

    /* unbind from all colormaps */
    for (b = bound; b; b = b->next) {
        if (!cs_cmap_colcube_unbind(SERVER_ID, b->cmap)) {
	    errcode = undefinedresult_error_code;
	    goto Exit;
	}
    } 	    


    /* shift (if requested) */
    if (count) {
        Color_cube  *cc = colcube_ref(ccref);
	Pixel	    boverride, woverride;
        
	/* 
	** suspend overrides while saving previous values.
	**
	** FIXME: eventually, should put this stuff behind the colcube
	** interface.
	*/
	if (cc->boverridden) {
	    boverride = cc->boverride; 	    
	    cc->boverride = CS_COLCUBE_PIXEL_UNSPECIFIED;
	    cc->boverridden = 0;
	} else
	    boverride = CS_COLCUBE_PIXEL_UNSPECIFIED;
	if (cc->woverridden) {
	    woverride = cc->woverride; 	    
	    cc->woverride = CS_COLCUBE_PIXEL_UNSPECIFIED;
	    cc->woverridden = 0;
	} else
	   woverride = CS_COLCUBE_PIXEL_UNSPECIFIED;
	
	if (!cs_colcube_shift(ccref, count)) {
	    errcode = undefinedresult_error_code;
	    goto Exit;
	}

        /* set up to restore old values (if necessary) */
        if (bpix == NOT_CHANGING && boverride != CS_COLCUBE_PIXEL_UNSPECIFIED)
	    bpix = boverride;
        if (wpix == NOT_CHANGING && woverride != CS_COLCUBE_PIXEL_UNSPECIFIED)
	    wpix = woverride;
    }

    /* set new black/white overrides (if changing) */
    if (bpix != NOT_CHANGING) 
	cs_colcube_override_black(ccref, bpix);
    if (wpix != NOT_CHANGING) 
	cs_colcube_override_white(ccref, wpix);

    /* recalculate tables */
    if (!cs_colcube_instantiate(ccref)) {
	errcode = undefinedresult_error_code;
	goto Exit;
    }

    /* success - rebind back to all colormaps */ 
    for (b = bound; b; b = b->next) {

	/* rebind */
        if (!cs_cmap_colcube_bind(SERVER_ID, b->cmap, ccref)) {
	    errcode = undefinedresult_error_code;
	    goto Exit;
        }

        /* inform lower levels of colors changing */
        cs_reload_cmap(b->cmap);
    }

Exit:

    /* destroy old bound list */
    for (b = bound; b; ) {
        Cube_cmap_binding *bnext = b->next;
	pfree(b);	
	b = bnext;        
    }

    return (errcode);
}


/*
** Shifts a color cube in a colormap either upward or downward
** in a colormap.
**
** Optionally, a new black and white override pixel pair may be
** specified at the same time.  count should not be zero when
** this form is used.
**
** invalidaccess error is generated if there is no cube.
**
** Limitation: count is only allowed be non-zero for static class 
** colormaps.  Otherwise a typecheck error is generated.
*/

static int
shiftcube_prim(ee) /* 1st form: colormaptype count =>  - */
		   /* 2nd form: colormaptype count bpix wpix =>  - */
    register struct execution_environment *ee;

{
    COLORMAP		cmap;
    int			count;
    struct object	*obj;
    int			arg_num;
    Pixel		bpix = NOT_CHANGING, 
		        wpix = NOT_CHANGING;
    REF			ccref;
    enum error_type	errcode;

    check_ostackunderflow(2);

    /*
    ** determine argument form
    */
    if (ee->ostack_ptr[-2].type == colormap_type) {

	/* 
	** 1st form.  No black/white specified.
	*/
	arg_num = 2;

        if (!(cmap = get_cmap(ee->ostack_ptr-2))) {
            declare_error(typecheck);
        }

        obj = ee->ostack_ptr-1;
        if (obj->type != integer_type) {
            declare_error(typecheck);
        }
        count = obj->value.integer;

    } else {

        check_ostackunderflow(4);

	/* 
	** 2nd polymorphic form.  black/white specified.
	*/
	arg_num = 4;

        if (!(cmap = get_cmap(ee->ostack_ptr-4))) {
            declare_error(typecheck);
        }

        obj = ee->ostack_ptr-3;
        if (obj->type != integer_type) {
            declare_error(typecheck);
        }
        count = obj->value.integer;

        obj = ee->ostack_ptr-2;
        if (obj->type != integer_type && obj->type != null_type) {
            declare_error(typecheck);
        }
	if (obj->type == integer_type) {
            bpix = (Pixel) obj->value.integer;
        } else if (obj->type == null_type) {
            bpix = NOT_CHANGING;
        } else {
            declare_error(typecheck);
        }

        obj = ee->ostack_ptr-1;
        if (obj->type != integer_type && obj->type != null_type) {
            declare_error(typecheck);
        }
	if (obj->type == integer_type) {
            wpix = (Pixel) obj->value.integer;
	} else if (obj->type == null_type) {
            wpix = NOT_CHANGING;
        } else {
            declare_error(typecheck);
        }
    }

    ccref = cs_cmap_colcube_ref(cmap);

    /* Default colormap, no cube case */
    if (arg_num == 4 && count == 0 && is_ref_zero(ccref)) {
        errcode = set_default_blackwhite(cmap, bpix, wpix);
        if (errcode != no_error_code) {
	    declare_error_code(errcode);
        }
    } else {

	if (count && dynamic_visual(cmap->pVisual)) {
	    declare_error(typecheck);
        }

        if (is_ref_zero(ccref)) {
	    declare_error(invalidaccess);
        }	

        errcode = shift_and_setblackwhite(ccref, count, bpix, wpix);
        if (errcode != no_error_code) {
	    declare_error_code(errcode);
        }

        if (cmap == cmap->pScreen->defaultmap) {
	    if (bpix != NOT_CHANGING)
                cmap->pScreen->blackPixel = bpix;
	    if (wpix != NOT_CHANGING)
	        cmap->pScreen->whitePixel = wpix;
        }
    }


    object_decref(ee->ostack_ptr-arg_num);
    adj_ostack(-arg_num);		

    JUMP_OLD;
}


/*
** This operator returns a dictionary on the stack containing 
** information about the color cube of a given colormap.
** If the colormap does not have a cube, null is returned.
**
** The values of the dictionary entries are integers.
** The keys of the dictionary entries are:
** 
** /RedSamples		Number of samples along red axis.
** 
** /GreenSamples	Number of samples along green axis.
** 
** /BlueSamples		Number of samples along blue axis.
** 
** /ExtraGrays		Number of additional gray levels.
** 
** /TotalGrays		Total number of gray levels (including those in 
** 			the cube.
** 
** /BasePixel		Starting pixel location.
** 
** /CubeSize		Total number of cells allocated for the cube
** 			(including black/white overrides).
** 
** /BlackPixel		Location of black for cube (may be an override).
** 
** /WhitePixel		Location of white for cube (may be an override).
** 
** /RotationCount	Number of pixels ramp has been rotated (gray ramps 
** 			only).
*/

static int
getcubedescription_prim (ee) /* colormaptype  =>  dict | null */
    register struct execution_environment *ee;

{
    COLORMAP		cmap;
    REF			ccref;

    check_ostackunderflow(1);

    if (!(cmap = get_cmap(ee->ostack_ptr-1))) {
        declare_error(typecheck);
    }

    ccref = cs_cmap_colcube_ref(cmap);
    if (is_ref_zero(ccref)) {
        clear_object(ee->ostack_ptr-1);
    } else {
        Color_cube	*cc = colcube_ref(ccref);
        DICT		*dict;
        struct object 	dict_obj, obj;

        dict = (DICT *)
	    new_composite(NO_POOL, &dict_obj, dictionary_type, 9, (char *)NULL);

        set_integer_object(&obj, cc->nred);
        define_object_in_dictionary(redsamples_keyword, obj, dict, NULL);

        set_integer_object(&obj, cc->ngreen);
        define_object_in_dictionary(greensamples_keyword, obj, dict, NULL);

        set_integer_object(&obj, cc->nblue);
        define_object_in_dictionary(bluesamples_keyword, obj, dict, NULL);

        set_integer_object(&obj, cc->nagray);
        define_object_in_dictionary(extragrays_keyword, obj, dict, NULL);

        set_integer_object(&obj, cc->total_grays);
        define_object_in_dictionary(totalgrays_keyword, obj, dict, NULL);

        set_integer_object(&obj, cc->base);
        define_object_in_dictionary(basepixel_keyword, obj, dict, NULL);

        set_integer_object(&obj, cs_colcube_get_size(ccref));
        define_object_in_dictionary(cubesize_keyword, obj, dict, NULL);

        set_integer_object(&obj, cs_colcube_get_black_pixel(ccref));
        define_object_in_dictionary(blackpixel_keyword, obj, dict, NULL);

        set_integer_object(&obj, cs_colcube_get_white_pixel(ccref));
        define_object_in_dictionary(whitepixel_keyword, obj, dict, NULL);

        if (!cc->color_size) {
            set_integer_object(&obj, cc->rot_count);
            define_object_in_dictionary(rotationcount_keyword, obj, dict, NULL);
        }        

        set_object_from_ref(ee->ostack_ptr-1, dict_obj);
    }

    JUMP_OLD;
}


#ifdef DEBUG

/*
** For Testing Purposes Only.
*/

static int
colorcubetest_prim(ee) /* -  =>  bool */
    register struct execution_environment *ee;

{
    check_ostackoverflow(1);

    set_boolean_object(ee->ostack_ptr, cs_colcube_test());

    adj_ostack(1);

    JUMP_OLD;
}

#endif /*DEBUG*/


/*
** Initialize the NeWS colormap operators and associated data.
*/

initialize_ps_cmap()
{
    /* define keywords used by interface */
    allocnone_keyword 		= new_name_from_str("AllocNone");
    allocall_keyword  		= new_name_from_str("AllocAll");
    color_keyword     		= new_name_from_str("Color");
    dored_keyword     		= new_name_from_str("DoRed");
    dogreen_keyword   		= new_name_from_str("DoGreen");
    doblue_keyword    		= new_name_from_str("DoBlue");
    topadjust_keyword 		= new_name_from_str("TopAdjust");
    redsamples_keyword 		= new_name_from_str("RedSamples");
    greensamples_keyword	= new_name_from_str("GreenSamples");
    bluesamples_keyword		= new_name_from_str("BlueSamples");
    extragrays_keyword 		= new_name_from_str("ExtraGrays");
    totalgrays_keyword 		= new_name_from_str("TotalGrays");
    basepixel_keyword 		= new_name_from_str("BasePixel");
    cubesize_keyword 		= new_name_from_str("CubeSize");
    whitepixel_keyword 		= new_name_from_str("WhitePixel");
    blackpixel_keyword 		= new_name_from_str("BlackPixel");
    rotationcount_keyword 	= new_name_from_str("RotationCount");
}

void
dno_ps_cmap(NeWSPackage)
    DICT *NeWSPackage;
{
    /* define operators */
    define_package_operator("createcolormap", createcolormap_prim, NeWSPackage);
    define_package_operator("freecolormap", freecolormap_prim, NeWSPackage);
    define_package_operator("installcolormap",
	installcolormap_prim, NeWSPackage);
    define_package_operator("uninstallcolormap",
	uninstallcolormap_prim, NeWSPackage);
    define_package_operator("listinstalledcolormaps",
	listinstalledcolormaps_prim, NeWSPackage);
    define_package_operator("alloccolor", alloccolor_prim, NeWSPackage);
    define_package_operator("alloccolorcells",
	alloccolorcells_prim, NeWSPackage);
    define_package_operator("alloccolorplanes",
	alloccolorplanes_prim, NeWSPackage);
    define_package_operator("freecolors", freecolors_prim, NeWSPackage);
    define_package_operator("storecolors", storecolors_prim, NeWSPackage);
    define_package_operator("querycolors", querycolors_prim, NeWSPackage);
    define_package_operator("newcube", newcube_prim, NeWSPackage);
    define_package_operator("freecube",	freecube_prim, NeWSPackage);
    define_package_operator("changecube", changecube_prim, NeWSPackage);
    define_package_operator("shiftcube", shiftcube_prim, NeWSPackage);
    define_package_operator("getcubedescription",
	getcubedescription_prim, NeWSPackage);

#ifdef DEBUG
    /* For Testing Purposes Only */
    define_package_operator("_colorcubetest", colorcubetest_prim, NeWSPackage);
#endif /*DEBUG*/
}
