#ident "@(#)m8Cmap.c	23.7 91/07/07 LIBSHAPES/DD SMI"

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


/****
 *
 *	 @@@   @   @   @@@   @@@@
 *	@      @@ @@  @   @  @   @
 *	@      @ @ @  @@@@@  @@@@
 *	@      @   @  @   @  @
 *	 @@@   @   @  @   @  @
 *
 *	CMAP Object Operators
 *
 ****/

#include "di/shapes.h"
#include "sh_RAS.h"
#include "sh_CMAP.h"
#include "di/cmap.h"


/****
 *
 * Apply_Cmap(cmap, col)
 * Screen raster color mapping
 *   Indexed color:
 *	If there is no color map, indexed colors translate directly
 *	Otherwise, they map thru the color map
 *   RGB color:
 *	32 bit: no mapping
 *	 8 bit: use default RGB color map
 *	 1 bit: > 0 map to 1
 *
 ****/
static
apply_cmap_ind_8(cmap, col)	/* 8 bit FB with indexed color */
/*    --needs--			 */
	CMAP	cmap;
FAST	COLOR	*col;
{
	return Get_Col_Index(col);
}

/****
 *
 * Init_Cmap(cmap)
 * Color map initialization function for 8 bit screen rasters
 *
 * returns:
 *   Object ID of CMAP
 *   NULL on error
 *
 ****/
/*ARGSUSED*/
CMAP
sh_init_cmap8(cmap,root,input)
	CMAP	cmap;
    	OBJID	root;
	COL_type input;
{
        cmap->cmap_apply_func = apply_cmap_ind_8;
	new_depth(cmap);
	return (cmap);
}

/****
 *
 * sh_set_cmap8(cmap, attr, val)
 * Color map Set operator for screen rasters
 *
 ****/
void
sh_set_cmap8(cmap, attr, val)
/*    --needs--			 */
FAST	CMAP cmap;
	CMAP_attr attr;
	int	val;
{
	OBJID	data;
	int	old_size, real_size;

	switch (attr)
       {
	case CMAP_INPUT:
	if (Get_Cmap(cmap, CMAP_INPUT) == (COL_type) val) return;
	switch (val)
	  {
	   case COL_INDEX:
           cmap->cmap_apply_func = apply_cmap_ind_8;
	   cmap->CMAP_INPUT = COL_INDEX;
	   new_depth(cmap);
	   break;

	   default:
	   val = cmap->CMAP_INPUT;
	   Error_Internal(SH_CMAP_COL_INPUT,
		"Set_Cmap: Illegal color input type.");
	  }
	break;

	case CMAP_OUTPUT:
	if ((COL_type) val != COL_RGB)
	   Error_Internal(SH_CMAP_COL_OUTPUT,
		"Set_Cmap: Illegal color output type.");
	break;

	default:
	Error_Internal(SH_CMAP_ATTR, "Set_Cmap: Illegal color map attribute.");
       }
}

/****
 *
 * Write_Cmap8(cmap, data, format)
 * Write the color data into the color map assuming the data is exists
 * in the requested input format.
 *
 * returns:
 *   non-zero if color map was installed, 0 otherwise
 *
 ****/
int
sh_write_cmap8(cmap, data, format)
/*    --needs--			 */
FAST	CMAP	cmap;
	Unsgn8	*data;
	Unsgn32	format;
{
/*    --uses--			 */
FAST	Sgn16	count, index, real_size;
FAST	Unsgn8	*cmap_red, *cmap_green, *cmap_blue;

	switch (format)
       {
	case CMAP_UNPACKED_RGB:
       {
	FAST	Unsgn8	*data_red, *data_green, *data_blue;
	CMAP_RGB_UNPACKED data_format = (CMAP_RGB_UNPACKED)data;

	index = data_format->index;
	count = data_format->count;
	data_red = data_format->red;
	data_green = data_format->green;
	data_blue = data_format->blue;
	if (index > cmap->CMAP_SIZE - 1) return(0);
	if (index + count > cmap->CMAP_SIZE)
	   count = cmap->CMAP_SIZE - index;
	real_size = 1 << cmap->cmap_depth;
	cmap_red = (Unsgn8*)cmap->cmap_data;	/* find RGB data */
	cmap_green = cmap_red + real_size;
	cmap_blue = cmap_green + real_size;
	while (--count >= 0)
	  {
	   cmap_red[index] = *data_red++; 
	   cmap_green[index] = *data_green++;
	   cmap_blue[index++] = *data_blue++;
	  }
	break;
       }
	case CMAP_UNPACKED_MASKED_RGB:
       {
	Unsgn8	*data_red, *data_green, *data_blue;
	Unsgn8	*data_allocs;
	CMAP_RGB_UNPACKED_MASKED data_format = (CMAP_RGB_UNPACKED_MASKED)data;

	index = data_format->index;
	count = data_format->count;
	real_size = cmap->CMAP_SIZE;
	data_red = data_format->red;
	data_green = data_format->green;
	data_blue = data_format->blue;
	data_allocs = data_format->allocs;
	if (index > cmap->CMAP_SIZE - 1) return(0);
	if (index + count > cmap->CMAP_SIZE)
	   count = cmap->CMAP_SIZE - index;
	cmap_red = (Unsgn8*)cmap->cmap_data;	/* find RGB data */
	cmap_green = cmap_red + real_size;
	cmap_blue = cmap_green + real_size;
	while (--count >= 0)
	  {
	   if (*data_allocs++) {
	       cmap_red[index] = *data_red++;
	       cmap_green[index] = *data_green++;
	       cmap_blue[index] = *data_blue++;
	   } else {
	       data_red++;
	       data_green++;
	       data_blue++;
	   }
	   index++;
	  }
	break;
       }

	case CMAP_PACKED_RGB:
       {
	FAST	Unsgn32		*data_rgb;
	CMAP_RGB_PACKED	data_format = (CMAP_RGB_PACKED) data;

	index = data_format->index;
	count = data_format->count;
	data_rgb = data_format->rgb;
	if (index > cmap->CMAP_SIZE - 1) return(0);
	if (index + count > cmap->CMAP_SIZE)
	   count = cmap->CMAP_SIZE - index;
	real_size = 1 << cmap->cmap_depth;
	cmap_red = (Unsgn8 *) cmap->cmap_data;	/* find RGB data */
	cmap_green = cmap_red + real_size;
	cmap_blue = cmap_green + real_size;
	while (--count >= 0)
	  {
	    cmap_red[index] = (Unsgn8)(*data_rgb & 255); 
	    cmap_green[index] = (Unsgn8)((*data_rgb >> 8) & 255);
	    cmap_blue[index++] = (Unsgn8)((*data_rgb++ >> 16) & 255);
	  }
	break;
       }

	default:
	Fatal_Internal(SH_CMAP_WRITE_UNKNOWN_FORMAT,
		"\nWrite_Cmap: Unsupported data format.");
	return(0);
       }
	return (~0);
}



/****
 *
 * Read_Cmap8(cmap, data, format)
 * Read the color data from the color map producing it using the requested
 * output format.
 *
 * returns:
 *   non-zero if color map was installed, 0 otherwise
 *
 ****/
int
sh_read_cmap8(cmap, data, format)
/*    --needs--			 */
FAST	CMAP	cmap;
	Unsgn8	*data;
	Unsgn32	format;
{
/*    --uses--			 */
FAST	Sgn16	count, index, real_size;
FAST	Unsgn8	*cmap_red, *cmap_green, *cmap_blue;

	switch(format)
	  {
	    case CMAP_UNPACKED_RGB:
	      {
		FAST	Unsgn8		*data_red, *data_green, *data_blue;
			CMAP_RGB_UNPACKED data_format =
						(CMAP_RGB_UNPACKED)data;
		index = data_format->index;
		count = data_format->count;
		data_red = data_format->red;
		data_green = data_format->green;
		data_blue = data_format->blue;
		if (index > cmap->CMAP_SIZE - 1)
		    return(0);
		if (index + count > cmap->CMAP_SIZE)
		    count = cmap->CMAP_SIZE - index;
		real_size = 1 << cmap->cmap_depth;
		cmap_red = (Unsgn8*)cmap->cmap_data;	/* find RGB data */
		cmap_green = cmap_red + real_size;
		cmap_blue = cmap_green + real_size;
		while (--count >= 0)
		  {
		    *data_red++ = cmap_red[index];
		    *data_green++ = cmap_green[index];
		    *data_blue++ = cmap_blue[index++];
		  }
	      }
	    break;

	    case CMAP_PACKED_RGB:
	      {
		FAST	Unsgn32		*data_rgb;
			CMAP_RGB_PACKED data_format = (CMAP_RGB_PACKED)data;
		index = data_format->index;
		count = data_format->count;
		data_rgb = data_format->rgb;
		if (index > cmap->CMAP_SIZE - 1)
		    return(0);
		if (index + count > cmap->CMAP_SIZE)
		    count = cmap->CMAP_SIZE - index;
		real_size = 1 << cmap->cmap_depth;
		cmap_red = (Unsgn8*)cmap->cmap_data;	/* find RGB data */
		cmap_green = cmap_red + real_size;
		cmap_blue = cmap_green + real_size;
		while (--count >= 0)
		  {
		    *data_rgb++ = (cmap_blue[index] << 16)
				    | (cmap_green[index] << 8)
				    | (cmap_red[index]);
		    index++;
		  }
	      }
	    break;

	    default:
	    Fatal_Internal(SH_CMAP_READ_UNKNOWN_FORMAT,
		"\nRead_Cmap: Unsupported data format.");
	    return(0);
	  }
	return (~0);
}


/****
 *
 * new_depth(cmap)
 * Calculate the color map depth from the size
 *
 ****/
new_depth(cmap)
/*    --needs--			 */
FAST	CMAP	cmap;
{
	Unsgn32	size, power;		/* color map size */
	
	size = cmap->CMAP_SIZE;
	if (size > 256)
	  {
	   size &= 255;
	   Error_Internal(SH_CMAP_TOO_BIG,
		"Set_Cmap: CMAP_SIZE too large.");
	  }
	
	cmap->cmap_depth = 8;
	power = 128;
	while (power > 1)
	  {
	    if (size > power) return;
	    power >>= 1;
	    --cmap->cmap_depth;
	  }
}

/****
 *
 * Dispatch functions for CMAP operations
 *
 ****/
	CLASS_OPER sh_Ops_Cmap8[] = {
(CLASS_OPER)	NULL,		/* destroy */
(CLASS_OPER)	sh_init_cmap8,
(CLASS_OPER)	NULL,		/* get */
(CLASS_OPER)	sh_set_cmap8,
(CLASS_OPER)	NULL,		/* print */
(CLASS_OPER)	NULL,		/* install */
(CLASS_OPER)	NULL,		/* remove */
(CLASS_OPER)	sh_read_cmap8,
(CLASS_OPER)	sh_write_cmap8,
};
