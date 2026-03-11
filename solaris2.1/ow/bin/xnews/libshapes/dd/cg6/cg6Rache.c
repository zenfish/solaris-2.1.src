#ident "@(#)cg6Rache.c	1.25 92/09/28 SHAPES/CG6 SMI"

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



/**********
 *
 *
 *	CG6RACHE - CG6 (Quadro) Offscreen Raster Cache Manager
 *
 **********/

#include "di/shapes.h"
#include "sh_RAS.h"
#include "sh_scr_dev.h"
#include "sh_win_grab.h"
#include "di/sh_SCR.h"
#include "lg_SCR.h"

/**********
 *
 *	GX Offscreen Raster Cache Manager 2D Raster Fixed Memory Map:
 *
 *	Maximum managed size is fixed at 2048 by 4096 pixels although
 *	the algorithm could be extended to any size within reason. 
 *	Maximum raster size is 1600 by 1280.
 *
 *	Split all sections in all quadrants down to 64 by 64 pixels
 *	(not all shown)
 * 0, 0	----------------------------------------------------------------
 *     |_|_|128|256, 0 |512, 0         |1024, 0                         |
 *     |_|_|0__|       |	       |				|
 *     |0  |128|       |	       |				|
 *     |___|___|_______|	       |				|
 *     |0, 256 |256,256|	       |				|
 *     |       |       |	       |				|
 *     |       |       |	       |				|
 *     |_______|_______|_______________|				|
 *     |0, 512	       |512, 512       |				|
 *     |	       |	       |				|
 *     |	       |	       |				|
 *     |	       |	       |				|
 *     |	       |	       |				|
 *     |	       |	       |				|
 *     |	       |	       |				|
 *     |_______________|_______________|________________________________|
 *     |0, 1024			       |1024, 1024			|
 *     |			       |				|
 *     |			       |				|
 *     |			       |				|
 *     |			       |				|
 *     |			       |				|
 *     |			       |				|
 *     |			       |				|
 *     |			       |				|
 *     |			       |				|
 *     |			       |				|
 *     |			       |				|
 *     |			       |				|
 *     |			       |				|
 *     |			       |				|
 *     |_______________________________|________________________________| 2047,
 *     .			       .				. 2047
 *     .			       .				.
 *     .		4 more quadrants same as those above		.
 *     .			       .				.
 *      _______________________________|________________________________  2047,
 *									  4095
 *
 *	Assume most of the first megabyte of memory is used as the visible
 *	part of the screen.  Offscreen rasters are allocated on the above
 *	grid in the remainder of offscreen memory.
 *
 *	Allocation manager data structure is an array of 128 Unsgn16.
 *	Within each array index, bit indexes are related to x, y positions
 *	the same way starting at bit 0 with every 4 bits describing a 128 by
 *	128 pixel block and each single bit describing a 64 by 64 pixel block.
 *	Each index in this array contains enough bits to manage a 256 by
 *	256 pixel area of the screen.  The array can be visualized as being
 *	mapped over pixel memory as shown in the following table:
 *
 *		0      512     1024    1536    2048
 *		---------------------------------
 *		|  0  1	|  4  5 | 16 17	| 20 21	|
 *		|  2  3 |  6  7 | 18 19 | 22 23	|
 *	    512	---------------------------------
 *		|  8  9	| 12 13	| 24 25	| 28 29	|
 *		| 10 11	| 14 15	| 26 27	| 30 31	|
 *	   1024 ---------------------------------
 *		| 32 33	| 36 37	| 48 49	| 52 53	|
 *		| 34 35	| 38 39	| 50 51	| 54 55	|
 *	   1536 ---------------------------------
 *		| 40 41	| 44 45	| 56 57	| 60 61	|
 *		| 42 43	| 46 47	| 58 59	| 62 63	|
 *	   2048 ---------------------------------
 *		| 64 65	| 68 69	| 80 81	| 84 85	|
 *		| 66 67	| 70 71	| 82 83	| 86 87	|
 *	   2560 ---------------------------------
 *		| 72 73	| 76 77	| 88 89	| 92 93	|
 *		| 74 75	| 78 79	| 90 91	| 94 95	|
 *	   3072 ---------------------------------
 *		| 96 97	|100 101|112 113|116 117|
 *		| 98 99	|102 103|114 115|118 119|
 *	   3584 ---------------------------------
 *		|104 105|108 109|120 121|124 125|
 *		|106 107|110 111|122 123|126 127|
 *	   4096 ---------------------------------
 *
 *	This map is the same no matter how much pixel memory actually exists
 *	and how it is organized.  There is never more than 4 megabytes of
 *	actual physical memory available on any single board. 
 *
 *	Shown below is the numeric relationship between array index and
 *	raster x, y position for the top 4 quadrants.
 *
 * Array Index	Location of First Pixel in Raster
 *
 *	0	0,	0			Upper Left Quad
 *	1	256, 	0
 *	2	0,	256
 *	3	256,	256
 *	4	    		512,	0
 *	5	    		768,	0
 *	6			512,	256
 *	7			768,	256
 *	8	0,	512
 *	9	256,	512
 *	10	0,	768
 *	11	256	768
 *	12			512,	512
 *	13			768,	512
 *	14			512,	768
 *	15			768,	768
 *	16	1024, 	0			Upper Right Quad
 *	17	1280,	0
 *	18	1024,	256
 *	19	1280,	256
 *	20			1536,	0
 *	21			1792,	0
 *	22			1536,	256
 *	23			1792,	256
 *	24	1024,	512
 *	25	1280,	512
 *	26	1024,	768
 *	27	1280,	768
 *	28			1536,	512
 *	29			1792,	512
 *	30			1536,	768
 *	31			1792,	768
 *	32	0, 	1024			Lower Left Quad
 *	33	256,	1024
 *	34	0,	1280
 *	35	256	1280
 *	36			512,	1024
 *	37			768,	1024
 *	38			512,	1280
 *	39			768,	1280
 *	40	0,	1536
 *	41	256,	1536
 *	42	0,	1792
 *	43	256,	1792
 *	44			512,	1536
 *	45			768,	1536
 *	46			512,	1792
 *	47			768,	1792
 *	48	1024, 	1024			Lower Right Quad
 *	49	1280,	1024
 *	50	1024,	1280
 *	51	1280,	1280
 *	52			1536,	1024
 *	53			1792,	1024
 *	54			1536,	1280
 *	55			1792,	1280
 *	56	1024,	1536
 *	57	1280,	1536
 *	58	1024,	1792
 *	59	1280,	1792
 *	60			1536,	1536
 *	61			1792,	1536
 *	62			1536,	1792
 *	63			1792,	1792
 *	.
 *	.
 *	.
 *      127
 *
 *
 ********/

/********
 *		OFFSCREEN MEMORY MANAGER IMPLEMENTATION DETAILS
 *
 * GOALS:
 *
 * 1)	Provide a mechanism for efficiently using the extra offscreen memory
 * on GX frame buffers when it is not being used for hardware double buffering.
 *
 * 2)	Implement the mechanism so that hardware double buffering still has
 * highest priority access to GX offscreen memory.
 *
 * 3)	Make the mechanism transparent to the xnews server so that it can be
 * used as effectively as possible.
 *
 * 4)	Provide accelerated graphics rendering performance for graphics
 * operations involving offscreen memory.
 *
 * 5)	The implementation must have minimal negative impact on server memory
 * management performance and server working space size.
 *
 * 6)	It must also have minimal negative impact on existing Shapes graphics
 * rendering performance for both the GX and for memory raster operations.
 *
 *
 *
 * DETAILS:
 *
 *	Since one of the goals was to minimize the server working set size
 * impact, I decided that the offscreen memory allocation management data
 * structure should be a compact fixed size data structure with a fixed mapping
 * to the physical memory organization.  Determining the relationship between a
 * memory allocation management data structure element and an area of offscreen
 * memory should be a simple direct calculation.  Since this data structure was
 * intended to be used to support several memory resolutions I decided the
 * simplest model would be to just create a data structure large enough to
 * manage any of the possible forseen resolutions as long as this data
 * structure was compact enough.  I settled on a linear bitmap array of 16 bit
 * elements.  If each bit in each array element mapped to a fixed 64 pixel by
 * 64 pixel 2D rectangular pixel array in GX memory, it would require an
 * array of only 128 16 bit elements to manage up to 8 megabytes of memory
 * with resolutions up to 2048 by 4096 pixels maximum.  This covered all
 * possible cases in the forseeable future.
 *
 *	To allow for simple direct determination of the correspondence of 
 * array elements to GX memory, the array elements were mapped directly to
 * GX memory in a binary organization as shown in the tables above:
 *
 *	Within each array element each bit represents a 64 pixel by 64 pixel
 * rectangular pixel array, each nibble represents a 128 pixel by 128 pixel
 * rectangular pixel array, and the entire array element represents a 256 pixel
 * by 256 pixel rectangular array.
 *
 *	The array is initialized so that the visible portion of GX memory
 * and the areas of memory which do not physically exist for a particular
 * resolution are marked as preallocated.  Also, to avoid wasting time when
 * traversing the array looking for unallocated memory, a minimum and maximum
 * index are set at initialization time to prevent traversal of preallocated
 * regions.
 *
 *	The process of allocating a raster in offscreen memory is as follows.
 * First determine the raster's dimensions to the nearest binary 64th
 * pixel size greater than or equal to the actual raster dimensions.  This
 * operation generates a temporary allocation test bitmask which may be several
 * array elements in length depending on the raster dimensions.  This test
 * bitmask is then passed over the memory allocation management array searching
 * for similar unallocated bits in the array indicating unallocated offscreen
 * memory.  This technique allows rasters to be packed in offscreen memory as
 * tightly as they will fit with a maximum border of wasted pixel space of up
 * to 63 pixels on up to 2 sides.  Where this allocation search begins in the
 * memory allocation management array and how it progresses is based on the
 * maximum binary dimension of the raster being allocated.  Once the raster's
 * dimensions have been determined, the larger of the two dimensions is bumped
 * up to the next power of 2 and used to control the placement of the temporary
 * allocation test bitmask as it is tested against the memory allocation
 * management array.  In other words, rasters with a maximum size of 64 pixels
 * will be tested against every bit in every array element, rasters with a
 * maximum size of 128 pixels will be tested against every nibble, a maximum
 * dimension of 256 pixels against every element, a maximum of 512 pixels
 * against every 4th element, etc.  This minimizes the time necessary to
 * locate a valid array element to be tested for raster allocation.
 *
 *	While this mechanism can quickly place rasters in valid
 * offscreen memory locations, it tends to allocate offscreen memory more
 * inefficiently the larger the raster size being allocated.  To compensate for
 * this, rasters whose other dimension is less than or equal to half the
 * maximum dimension are also tested to see if they will fit in the bottom or
 * right half of an identified valid location depending on which dimension is
 * larger.  This half-size test effectively eliminates the inefficiencies in
 * allocating larger sized rasters and allows dense packing of rasters with
 * one dimension much larger than the other while maintaining a high
 * performance search mechanism.
 *
 *	Once a pixel area has been allocated there is no need to save
 * information about the raster's location in the memory allocation data
 * structure.  This information is inherently stored in the raster object as
 * it's ras_base, RAS_ORG, and RAS_DIM attributes.  The position of the first
 * pixel of a raster in offscreen memory is defined as (RAS_ORG.x - ras_base.x,
 * RAS_ORG.y - ras_base.y).  This information along with the RAS_DIM attribute
 * is also enough information to directly determine how to deallocate the
 * raster from the memory allocation data structure when necessary.  Since,
 * for most memory rasters RAS_ORG is always set to 0,0 the ras_base value
 * becomes the primary keeper of offscreen memory location information.  This
 * is also how the rasters are operated on in offscreen memory transparently
 * to the server.  Only Shapes uses the ras_base attribute, the server does
 * not even know of it's existence, it is a private Shapes attribute.  Since
 * the attribute already existed in Shapes it's performance impact was already
 * there and extending it's meaning to provide the new functionality had no
 * performance impact.
 *
 *	There is however, one limitation caused by making this mechanism
 * transparent to the server.  Shapes will not allow any raster clip area to be
 * produced which is larger than the visible screen size of a particular
 * screen.  In order to maintain the goal of no performance impact on existing
 * code, I allowed this limitation to apply to offscreen rasters although it
 * does not generally apply to normal 8 bit memory rasters.  Due to this
 * limitation, rasters with dimensions larger than the visible screen size
 * will not be allocated in offscreen memory even though they might fit.
 *
 *	All 8 bit memory rasters allocated in a server process running on
 * one or more screens of which one is a GX framebuffer with extra offscreen
 * memory are candidates for offscreen memory allocation.  Thus, 8 bit
 * save_behinds, 8 bit pixmaps, and 8 bit retained rasters are all
 * automatically placed in offscreen memory if it is available at the time of
 * their allocation or redimensioning.  Rasters that are not candidates for
 * offscreen memory are those with their RAS_PRIVATEDATA attributes set and
 * those which are child rasters of previously allocated 8 bit parent memory
 * rasters.
 *
 *	Since hardware double buffering support is the primary purpose of the
 * GX framebuffer with extra offscreen memory, requests for hardware double
 * buffering are always given highest priority access to offscreen memory.  If
 * hardware double buffering requests occur while offscreen memory is in use
 * for memory rasters, the offscreen memory is automatically depopulated and
 * each offscreen raster is allocated system memory and it's pixels are copied
 * into that system memory so they can continue to be accessed as if nothing
 * had happened to them.  Once a raster has been removed from offscreen
 * memory, it can only return if it is reallocated or redimensioned.  This
 * policy was implemented to prevent memory thrashing and performance delays
 * due to large numbers of pixels being copied when hardware double buffering
 * was being frequently cycled on and off.
 *
 ********/



/****
 *
 * rache_position(rache)
 * Position a raster on the power of 2 grid subdividing the raster cache from
 * the current values of rache_index and rache_bit_index.
 *
 * returns:
 *    Raster position as rache_xmin, rache_ymin.
 *
 ****/
static void
rache_position(rache)
/*	--needs--		*/
FAST	RACHE	*rache;
{
FAST	Unsgn32	index = rache->rache_index;
FAST	Unsgn32	bit_index = rache->rache_bit_index;
FAST	Sgn32	xmin = 0, ymin = 0;

	if (index & 64) ymin += 2048;
	if (index & 32) ymin += 1024;
	if (index & 16) xmin += 1024;
	if (index & 8) ymin += 512;
	if (index & 4) xmin += 512;
	if (index & 2) ymin += 256;
	if (index & 1) xmin += 256;

	if (bit_index & 8) ymin += 128;
	if (bit_index & 4) xmin += 128;
	if (bit_index & 2) ymin += 64;
	if (bit_index & 1) xmin += 64;

	rache->rache_xmin = xmin;
	rache->rache_ymin = ymin;
}
	

/****
 *
 * rache_index(rache)
 * Determine rache_alloc index from rache_xmin and rache_ymin values.
 *
 * returns:
 *    Rache_alloc index as rache_index and rache_bit_index.
 *
 ****/
static void
rache_index(rache)
/*	--needs--		*/
FAST	RACHE	*rache;
{
FAST	Unsgn32	index = 0;
FAST	Unsgn32	bit_index = 0;
FAST	Sgn32	xmin = rache->rache_xmin;
FAST	Sgn32	ymin = rache->rache_ymin;

	if (ymin & 2048) index += 64;
	if (ymin & 1024) index += 32;
	if (xmin & 1024) index += 16;
	if (ymin & 512) index += 8;
	if (xmin & 512) index += 4;
	if (ymin & 256) index += 2;
	if (xmin & 256) index += 1;

	if (ymin & 128) bit_index += 8;
	if (xmin & 128) bit_index += 4;
	if (ymin & 64) bit_index += 2;
	if (xmin & 64) bit_index += 1;

	rache->rache_index = index;
	rache->rache_bit_index = bit_index;
}



/****
 *
 * rache_mask(rache, index, width, height)
 * Generate a mask value at rache->rache_mask[index] corresponding to
 * width, height.
 *
 * returns:
 *    rache->rache_mask[index].
 *
 ****/
static void
rache_mask(rache, index, width, height)
/*	--needs--		*/
FAST	RACHE	*rache;
	Sgn32	index, width, height;
{
FAST	Unsgn32	max_dim;
FAST	Unsgn32	power;

	if ((width <= 0) || (height <= 0))
	  {
	    rache->rache_mask[index] = 0;
	    return;
	  }

	if (width > 256) width = 256;
	if (height > 256) height = 256;

	if (width < height) max_dim = height;
	else max_dim = width;

	power = 64;
	if (max_dim > 64) power = 128;
	if (max_dim > 128) power = 256;

	switch(power)
	  {
	    case 64:
	    rache->rache_mask[index] = RACHE_MASK_64X64;
	    break;

	    case 128:
	    switch(width)
	     {
		case 64:
		rache->rache_mask[index] = RACHE_MASK_64X128;
		break;

		case 128:
		if (height == 64)
		    rache->rache_mask[index] = RACHE_MASK_128X64;
		else rache->rache_mask[index] = RACHE_MASK_128X128;
	     }
	    break;

	    case 256:
	    switch(width)
	      {
		case 64:
		if (height == 192)
		    rache->rache_mask[index] = RACHE_MASK_64X192;
		else rache->rache_mask[index] = RACHE_MASK_64X256;
		break;

		case 128:
		if (height == 192)
		    rache->rache_mask[index] = RACHE_MASK_128X192;
		else rache->rache_mask[index] = RACHE_MASK_128X256;
		break;

		case 192:
		switch(height)
		  {
		    case 64:
		    rache->rache_mask[index] = RACHE_MASK_192X64;
		    break;

		    case 128:
		    rache->rache_mask[index] = RACHE_MASK_192X128;
		    break;

		    case 192:
		    rache->rache_mask[index] = RACHE_MASK_192X192;
		    break;

		    case 256:
		    rache->rache_mask[index] = RACHE_MASK_192X256;
		    break;
		  }
		break;

		case 256:
		switch(height)
		  {
		    case 64:
		    rache->rache_mask[index] = RACHE_MASK_256X64;
		    break;

		    case 128:
		    rache->rache_mask[index] = RACHE_MASK_256X128;
		    break;

		    case 192:
		    rache->rache_mask[index] = RACHE_MASK_256X192;
		    break;

		    case 256:
		    rache->rache_mask[index] = RACHE_MASK_256X256;
		    break;
		  }
		break;

	      }
	  }	
}




/****
 *
 * rache_size(rache, ras)
 * Determine minimum increment of 64 pixel grid cache size for raster.
 *
 * returns:
 *    rache_width, rache_height, rache_max_dim.
 *
 ****/
static void
rache_size(rache, ras)
/*	--needs--		*/
FAST	RACHE	*rache;
FAST	RASTER	ras;
{
FAST	Sgn32	width = 64;
FAST	Sgn32	height = 64;
FAST	Sgn32	max_dim;
FAST	Sgn16	xdim = ras->RAS_DIM.x;
FAST	Sgn16	ydim = ras->RAS_DIM.y;
FAST	Sgn32	i;

	if (xdim > 512)
	  {
	    width = 576;
	    if (xdim > 768)
	      {
		width = 832;
		if (xdim > 1024)
		  {
		    width = 1088;
		    if (xdim > 1280)
		      {
			width = 1344;
			if (xdim > 1344) width = 1408;
			if (xdim > 1408) width = 1472;
			if (xdim > 1472) width = 1536;
			if (xdim > 1536) width = 1600;
			if (xdim > 1600) width = 2048;
		      }
		    else
		      {
			if (xdim > 1088) width = 1152;
			if (xdim > 1152) width = 1216;
			if (xdim > 1216) width = 1280;
			if (xdim > 1280) width = 1344;
		      }
		  }
		else
		  {
		    if (xdim > 832) width = 896;
		    if (xdim > 896) width = 960;
		    if (xdim > 960) width = 1024;
		  }
	      }
	    else
	      {
		if (xdim > 576) width = 640;
		if (xdim > 640) width = 704;
		if (xdim > 704) width = 768;
	      }
	  }
	else
	  {
	    if (xdim > 256)
	      {
		width = 320;
		if (xdim > 320) width = 384;
		if (xdim > 384) width = 448;
		if (xdim > 448) width = 512;
	      }
	    else
	      {
		if (xdim > 64) width = 128;
		if (xdim > 128) width = 192;
		if (xdim > 192) width = 256;
	      }
	  }

	if (ydim > 512)
	  {
	    height = 576;
	    if (ydim > 768)
	      {
		height = 832;
		if (ydim > 1024)
		  {
		    height = 1088;
		    if (ydim > 1280)
		      {
			height = 2048;
		      }
		    else
		      {
			if (ydim > 1088) height = 1152;
			if (ydim > 1152) height = 1216;
			if (ydim > 1216) height = 1280;
			if (ydim > 1280) height = 1344;
		      }
		  }
		else
		  {
		    if (ydim > 832) height = 896;
		    if (ydim > 896) height = 960;
		    if (ydim > 960) height = 1024;
		  }
	      }
	    else
	      {
		if (ydim > 576) height = 640;
		if (ydim > 640) height = 704;
		if (ydim > 704) height = 768;
	      }
	  }
	else
	  {
	    if (ydim > 256)
	      {
		height = 320;
		if (ydim > 320) height = 384;
		if (ydim > 384) height = 448;
		if (ydim > 448) height = 512;
	      }
	    else
	      {
		if (ydim > 64) height = 128;
		if (ydim > 128) height = 192;
		if (ydim > 192) height = 256;
	      }
	  }

	rache->rache_width = width;
	rache->rache_height = height;

	if (width < height) max_dim = height;
	else max_dim = width;

	rache->rache_max_dim = 64;
	if (max_dim > 64) rache->rache_max_dim = 128;
	if (max_dim > 128) rache->rache_max_dim = 256;
	if (max_dim > 256) rache->rache_max_dim = 512;
	if (max_dim > 512) rache->rache_max_dim = 1024;
	if (max_dim > 1024) rache->rache_max_dim = 2048;

	switch(rache->rache_max_dim)
	  {
	    case 64:
	    rache->rache_mask[0] = 1;
	    break;

	    case 128:
	    case 256:
	    rache_mask(rache, 0, width, height);
	    break;

	    case 512:
	    rache->rache_mask[1] = 0;
	    rache->rache_mask[2] = 0;
	    rache->rache_mask[3] = 0;
	    if ((width > 256) && (height > 256))
	      {
		rache->rache_mask[0] = RACHE_MASK_256X256;
		rache_mask(rache, 3, width - 256, height - 256);
	      }
	    else rache_mask(rache, 0, width, height);
	    if (width > 256) rache_mask(rache, 1, width - 256, height);
	    if (height > 256) rache_mask(rache, 2, width, height - 256);
	    break;


	    case 1024:
	    case 2048:
	    for (i = 4; i < 53; i++)
	        rache->rache_mask[i] = 0;
	    
	    if ((width > 512) && (height > 512))
	      {
		rache->rache_mask[0] = RACHE_MASK_256X256;
		rache->rache_mask[1] = RACHE_MASK_256X256;
		rache->rache_mask[2] = RACHE_MASK_256X256;
		rache->rache_mask[3] = RACHE_MASK_256X256;
	        rache_mask(rache, 12, width - 512, height - 512);
	        rache_mask(rache, 13, width - 768, height - 512);
	        rache_mask(rache, 14, width - 512, height - 768);
	        rache_mask(rache, 15, width - 768, height - 768);
	      }
	    else
	      {
		rache_mask(rache, 0, width, height);
	        rache_mask(rache, 1, width - 256, height);
	        rache_mask(rache, 2, width, height - 256);
	        rache_mask(rache, 3, width - 256, height - 256);
	        rache_mask(rache, 12, width - 512, height - 512);
	        rache_mask(rache, 13, width - 768, height - 512);
	        rache_mask(rache, 14, width - 512, height - 768);
	        rache_mask(rache, 15, width - 768, height - 768);
	      }

	    if (width > 512)
	      {
	        rache_mask(rache, 4, width - 512, height);
	        rache_mask(rache, 5, width - 768, height);
	        rache_mask(rache, 6, width - 512, height - 256);
	        rache_mask(rache, 7, width - 768, height - 256);
	      }

	    if (height > 512)
	      {
	        rache_mask(rache, 8, width, height - 512);
	        rache_mask(rache, 9, width - 256, height - 512);
	        rache_mask(rache, 10, width, height - 768);
	        rache_mask(rache, 11, width - 256, height - 768);
	      }

	    if (rache->rache_max_dim == 1024)
		break;

	    if ((width > 1536) && (height > 512))
	      {
		rache->rache_mask[16] = RACHE_MASK_256X256;
		rache->rache_mask[17] = RACHE_MASK_256X256;
		rache->rache_mask[18] = RACHE_MASK_256X256;
		rache->rache_mask[19] = RACHE_MASK_256X256;
	        rache_mask(rache, 28, width - 1536, height - 512);
	        rache_mask(rache, 30, width - 1536, height - 768);
	      }
	    else
	      {
		rache_mask(rache, 16, width - 1024, height);
	        rache_mask(rache, 17, width - 1280, height);
	        rache_mask(rache, 18, width - 1024, height - 256);
	        rache_mask(rache, 19, width - 1280, height - 256);
	        rache_mask(rache, 28, width - 1536, height - 512);
	        rache_mask(rache, 30, width - 1536, height - 768);
	      }

	    if (width > 1536)
	      {
	        rache_mask(rache, 20, width - 1536, height);
	        rache_mask(rache, 22, width - 1536, height - 256);
	      }

	    if (height > 512)
	      {
	        rache_mask(rache, 24, width - 1024, height - 512);
	        rache_mask(rache, 25, width - 1280, height - 512);
	        rache_mask(rache, 26, width - 1024, height - 768);
	        rache_mask(rache, 27, width - 1280, height - 768);
	      }

	    if (height < 1088)
		break;

	    rache_mask(rache, 32, width, height - 1024);
	    rache_mask(rache, 33, width - 256, height - 1024);

	    if (width > 512)
	      {
	        rache_mask(rache, 36, width - 512, height - 1024);
	        rache_mask(rache, 37, width - 768, height - 1024);
	      }

	    if (width < 1088)
		break;

	    rache_mask(rache, 48, width - 1024, height - 1024);
	    rache_mask(rache, 49, width - 1280, height - 1024);
	    rache_mask(rache, 52, width - 1536, height - 1024);

	    break;
	  }
}




/****
 *
 * rache_install(rache)
 * Install a new raster into the raster cache.
 *
 * returns:
 *    0 = fail, non-0 = success
 *
 ****/
static Sgn32
rache_install(rache)
/*	--needs--		*/
FAST	RACHE	*rache;
{
FAST	Unsgn32	mask0, mask1;
FAST	Unsgn32	*rache_alloc_ptr;
FAST	Sgn32 	installed = 0;
FAST	Unsgn32	index = 0;
FAST	Unsgn32	bit_index = 0;

	switch (rache->rache_max_dim)
	  {
	    case 64:		/* Installing a 64 by 64 raster */

	    index = rache->rache_max_index;
	    mask0 = 1;

	    while ((index >= rache->rache_min_index) && (!installed))
	      {
		if (rache->rache_alloc_tbl[index] != RACHE_MASK_256X256)
		  {
		    bit_index = 0;
		    while ((bit_index < 16) &&
			    (rache->rache_alloc_tbl[index] & mask0))
		      {
			bit_index++;
			mask0 <<= 1;
		      }
		    rache->rache_alloc_tbl[index] |= mask0;
		    installed = ~0;
		  }
		else index--;
	      }
	    break;

	    case 128:		/* Installing a 128 by 128 raster */

	    index = rache->rache_min_index;
	    mask0 = rache->rache_mask[0];
	    if (mask0 < 4) mask1 = 2;
	    else mask1 = 4;

	    while ((index <= rache->rache_max_index) && (!installed))
	      {
		if (rache->rache_alloc_tbl[index] != RACHE_MASK_256X256)
		  {
		    bit_index = 0;
		    while ((bit_index < 16) &&
			    (rache->rache_alloc_tbl[index] & mask0))
		      {
			bit_index += mask1;
			mask0 <<= mask1;
		      }
		    if (bit_index < 16)
		      {
			rache->rache_alloc_tbl[index] |= mask0;
			installed = ~0;
		      }
		    else
		      {
			mask0 = rache->rache_mask[0];
			index++;
		      }
		  }
		else index++;
	      }
	    break;


	    case 256:		/* Installing a 256 by 256 raster */

	    index = rache->rache_min_index;
	    mask0 = rache->rache_mask[0];

	    if (mask0 < 256)
	      {
		mask1 = mask0 << 8;
		while ((index <= rache->rache_max_index) && (!installed))
		  {
		    if (!(rache->rache_alloc_tbl[index] & mask0))
		      {
			rache->rache_alloc_tbl[index] |= mask0;
			installed = ~0;
		      }
		    else if (!(rache->rache_alloc_tbl[index] & mask1))
		      {
			rache->rache_alloc_tbl[index] |= mask1;
			bit_index = 8;
			installed = ~0;
		      }
		    else index++;
		  }
	      }
	    else
	      {
		mask1 = mask0 & RACHE_MASK_128X256;
		if (mask0 == mask1)
		  {
		    mask1 <<= 4;
		    while ((index <= rache->rache_max_index) && (!installed))
		      {
			if (!(rache->rache_alloc_tbl[index] & mask0))
			  {
			    rache->rache_alloc_tbl[index] |= mask0;
			    installed = ~0;
			  }
			else if (!(rache->rache_alloc_tbl[index] & mask1))
			  {
			    rache->rache_alloc_tbl[index] |= mask1;
			    bit_index = 4;
			    installed = ~0;
			  }
			else index++;
		      }
		  }
		else
		  {
		    while ((index <= rache->rache_max_index) && (!installed))
		      {
			if (rache->rache_alloc_tbl[index] & mask0) index++;
			else
			  {
			    rache->rache_alloc_tbl[index] |= mask0;
			    installed = ~0;
			  }
		      }
		  }
	      }
	    break;


	    case 512:		/* Installing a 512 by 512 raster */

	    index = (rache->rache_min_index + 3) & 0xFC;

	    if ((rache->rache_mask[1] == 0) && (rache->rache_mask[3] == 0))
	      {
		mask0 = rache->rache_mask[0];
		mask1 = rache->rache_mask[2];

		while ((index <= rache->rache_max_index) && (!installed))
		  {
		    if ((rache->rache_alloc_tbl[index] & mask0) ||
			(rache->rache_alloc_tbl[index + 2] & mask1))
		      {
			index += 1;
		        if ((rache->rache_alloc_tbl[index] & mask0) ||
			    (rache->rache_alloc_tbl[index + 2] & mask1))
		          {
			    index += 3;
			  }
			else
			  {
			    rache->rache_alloc_tbl[index] |= mask0;
			    rache->rache_alloc_tbl[index + 2] |= mask1;
			    installed = ~0;
			  }
		      }
		    else
		      {
			rache->rache_alloc_tbl[index] |= mask0;
			rache->rache_alloc_tbl[index + 2] |= mask1;
			installed = ~0;
		      }
		  }
	      }
	    else
	      {
		mask0 = (rache->rache_mask[0] << 16) | rache->rache_mask[1];
		mask1 = (rache->rache_mask[2] << 16) | rache->rache_mask[3];

		while ((index <= rache->rache_max_index) && (!installed))
		  {
		    rache_alloc_ptr =
			(Unsgn32 *)&rache->rache_alloc_tbl[index];
		    if (rache->rache_height > 256)
		      {
			if ((rache_alloc_ptr[0] & mask0) ||
			    (rache_alloc_ptr[1] & mask1))
			    index += 4;
			else
			  {
			    rache_alloc_ptr[0] |= mask0;
			    rache_alloc_ptr[1] |= mask1;
			    installed = ~0;
			  }
		      }
		    else
		      {
			if (rache_alloc_ptr[0] & mask0)
			  {
			    index += 2;
			    if (rache_alloc_ptr[1] & mask0) index += 2;
			    else
			      {
				rache_alloc_ptr[1] |= mask0;
				installed = ~0;
			      }
			  }
			else
			  {
			    rache_alloc_ptr[0] |= mask0;
			    installed = ~0;
			  }
		      }
		  }
	      }
	    break;

	    case 1024:		/* Installing a 1024 by 1024 raster */

	   {
FAST	    Unsgn32 mask2, mask3;
	    Unsgn32 mask4, mask5, mask6, mask7;

	    index = (rache->rache_min_index + 15) & 0xF0;

	    mask0 = (rache->rache_mask[0] << 16) | rache->rache_mask[1];
	    mask1 = (rache->rache_mask[2] << 16) | rache->rache_mask[3];
	    mask2 = (rache->rache_mask[4] << 16) | rache->rache_mask[5];
	    mask3 = (rache->rache_mask[6] << 16) | rache->rache_mask[7];
	
	    if (rache->rache_height > 512)
	      {
	        mask4 = (rache->rache_mask[8] << 16) | rache->rache_mask[9];
	        mask5 = (rache->rache_mask[10] << 16) | rache->rache_mask[11];
	        mask6 = (rache->rache_mask[12] << 16) | rache->rache_mask[13];
	        mask7 = (rache->rache_mask[14] << 16) | rache->rache_mask[15];
	      }

	    while ((index <= rache->rache_max_index) && (!installed))
	      {
		if (rache->rache_alloc_tbl[index]) index += 16;
		else
		  {
		    rache_alloc_ptr =
			(Unsgn32 *) &rache->rache_alloc_tbl[index];
		    if ((rache->rache_height > 512) &&
			(rache->rache_width > 512))
		      {
			if ((rache_alloc_ptr[0] & mask0) ||
			    (rache_alloc_ptr[1] & mask1) ||
			    (rache_alloc_ptr[2] & mask2) ||
			    (rache_alloc_ptr[3] & mask3) ||
			    (rache_alloc_ptr[4] & mask4) ||
			    (rache_alloc_ptr[5] & mask5) ||
			    (rache_alloc_ptr[6] & mask6) ||
			    (rache_alloc_ptr[7] & mask7))
				index += 16;
			else
			  {
			    rache_alloc_ptr[0] |= mask0;
			    rache_alloc_ptr[1] |= mask1;
			    rache_alloc_ptr[2] |= mask2;
			    rache_alloc_ptr[3] |= mask3;
			    rache_alloc_ptr[4] |= mask4;
			    rache_alloc_ptr[5] |= mask5;
			    rache_alloc_ptr[6] |= mask6;
			    rache_alloc_ptr[7] |= mask7;
			    installed = ~0;
			  }
		      }
		    else if (rache->rache_height <= 512)
		      {
			if ((rache_alloc_ptr[0] & mask0) ||
			    (rache_alloc_ptr[1] & mask1) ||
			    (rache_alloc_ptr[2] & mask2) ||
			    (rache_alloc_ptr[3] & mask3))
			      {
				index += 8;
				if ((rache_alloc_ptr[4] & mask0) ||
				    (rache_alloc_ptr[5] & mask1) ||
				    (rache_alloc_ptr[6] & mask2) ||
				    (rache_alloc_ptr[7] & mask3))
				    index += 8;
				else
				  {
				    rache_alloc_ptr[4] |= mask0;
				    rache_alloc_ptr[5] |= mask1;
				    rache_alloc_ptr[6] |= mask2;
				    rache_alloc_ptr[7] |= mask3;
				    installed = ~0;
				  }
			      }
			else
			  {
			    rache_alloc_ptr[0] |= mask0;
			    rache_alloc_ptr[1] |= mask1;
			    rache_alloc_ptr[2] |= mask2;
			    rache_alloc_ptr[3] |= mask3;
			    installed = ~0;
			  }
		      }
		    else
		      {
			if ((rache_alloc_ptr[0] & mask0) ||
			    (rache_alloc_ptr[1] & mask1) ||
			    (rache_alloc_ptr[4] & mask4) ||
			    (rache_alloc_ptr[5] & mask5))
				index += 16;
			else
			  {
			    rache_alloc_ptr[0] |= mask0;
			    rache_alloc_ptr[1] |= mask1;
			    rache_alloc_ptr[4] |= mask4;
			    rache_alloc_ptr[5] |= mask5;
			    installed = ~0;
			  }
		      } 
		  }
	      }
	   }
	    break;

	    case 2048:		/* Installing a 2048 by 2048 raster */

	    index = 64;

	    while (index < 99)
	      {
		if (rache->rache_alloc_tbl[index] &
		    rache->rache_mask[index - 64])
		    index = 128;
		else index++;
	      }

	    if (index < 128)
	      {
		if (rache->rache_alloc_tbl[36 + 64] &
		    rache->rache_mask[36]) index = 128;
		if (rache->rache_alloc_tbl[37 + 64] &
		    rache->rache_mask[37]) index = 128;
		if (rache->rache_alloc_tbl[48 + 64] &
		    rache->rache_mask[48]) index = 128;
		if (rache->rache_alloc_tbl[49 + 64] &
		    rache->rache_mask[49]) index = 128;
		if (rache->rache_alloc_tbl[52 + 64] &
		    rache->rache_mask[52]) index = 128;
	      }

	    if (index < 128)
	      {	
		index = 64;

		while (index < 99)
		  {
		    rache->rache_alloc_tbl[index] |=
			rache->rache_mask[index - 64];
		    index++;
		  }
		rache->rache_alloc_tbl[36 + 64] |= rache->rache_mask[36];
		rache->rache_alloc_tbl[37 + 64] |= rache->rache_mask[37];
		rache->rache_alloc_tbl[48 + 64] |= rache->rache_mask[48];
		rache->rache_alloc_tbl[49 + 64] |= rache->rache_mask[49];
		rache->rache_alloc_tbl[52 + 64] |= rache->rache_mask[52];
		index = 64;
		installed = ~0;
	      }
	  }

	rache->rache_index = index;
	rache->rache_bit_index = bit_index;
	return(installed);
}


/****
 *
 * rache_remove(rache, ras)
 * Remove raster from the raster cache.
 *
 * returns:
 *
 ****/
static void
rache_remove(rache, ras)
/*	--needs--		*/
FAST	RACHE	*rache;
FAST	RASTER	ras;
{
FAST	Unsgn32	mask0, mask1;
FAST	Unsgn32	*rache_alloc_ptr;
FAST	Sgn32 	installed = 0;
FAST	Sgn32	index;

	rache->rache_xmin = ras->RAS_ORG.x - ras->ras_base.x;
	rache->rache_ymin = ras->RAS_ORG.y - ras->ras_base.y;

	rache_index(rache);
	rache_size(rache, ras);

	switch(rache->rache_max_dim)
	  {

	    case 64:		/* Removing a 64 by 64 raster */

	    mask0 = 1;

	    while (rache->rache_bit_index > 0)
	      {
		mask0 <<= 1;
		rache->rache_bit_index--;
	      }
	    rache->rache_alloc_tbl[rache->rache_index] &= ~mask0;
	    break;


	    case 128:		/* Removing a 128 by 128 raster */

	    mask0 = rache->rache_mask[0];
	    if (rache->rache_ymin & 64) mask1 = 2;
	    else mask1 = 4;

	    while (rache->rache_bit_index > 0)
	      {
		mask0 <<= mask1;
		rache->rache_bit_index -= mask1;
	      }
	    rache->rache_alloc_tbl[rache->rache_index] &= ~mask0;
	    break;


	    case 256:		/* Removing a 256 by 256 raster */

	    mask0 = rache->rache_mask[0];

	    if (rache->rache_ymin & 128)
	      {
	        mask1 = mask0 << 8;
		rache->rache_alloc_tbl[rache->rache_index] &= ~mask1;
	      }
	    else if (rache->rache_xmin & 128)
	      {
	        mask1 = mask0 << 4;
		rache->rache_alloc_tbl[rache->rache_index] &= ~mask1;
	      }
	    else  rache->rache_alloc_tbl[rache->rache_index] &= ~mask0;
	    break;


	    case 512:		/* Removing a 512 by 512 raster */

	    if (rache->rache_xmin & 256)
	      {
		mask0 = rache->rache_mask[0];
		mask1 = rache->rache_mask[2];
		rache->rache_alloc_tbl[rache->rache_index] &= ~mask0;
		rache->rache_alloc_tbl[rache->rache_index + 2] &= ~mask1;
	      }
	    else
	      {	    
		mask0 = (rache->rache_mask[0] << 16) | rache->rache_mask[1];
		mask1 = (rache->rache_mask[2] << 16) | rache->rache_mask[3];

		rache_alloc_ptr =
		    (Unsgn32 *) &rache->rache_alloc_tbl[rache->rache_index];

		if (rache->rache_ymin & 256) rache_alloc_ptr[0] &= ~mask0;
		else
		  {
		    rache_alloc_ptr[0] &= ~mask0;
		    rache_alloc_ptr[1] &= ~mask1;
		  }
	      }
	    break;


	    case 1024:		/* Removing a 1024 by 1024 raster */

	    rache_alloc_ptr =
		(Unsgn32 *) &rache->rache_alloc_tbl[rache->rache_index];

	    mask0 = (rache->rache_mask[0] << 16) | rache->rache_mask[1];
	    mask1 = (rache->rache_mask[2] << 16) | rache->rache_mask[3];

	    if (rache->rache_ymin & 512)
	      {
	        rache_alloc_ptr[0] &= ~mask0;
	        rache_alloc_ptr[1] &= ~mask1;

	        mask0 = (rache->rache_mask[4] << 16) | rache->rache_mask[5];
	        mask1 = (rache->rache_mask[6] << 16) | rache->rache_mask[7];

	        rache_alloc_ptr[2] &= ~mask0;
	        rache_alloc_ptr[3] &= ~mask1;
	      }
	    else
	      {
		rache_alloc_ptr[0] &= ~mask0;
		rache_alloc_ptr[1] &= ~mask1;

		mask0 = (rache->rache_mask[4] << 16) | rache->rache_mask[5];
		mask1 = (rache->rache_mask[6] << 16) | rache->rache_mask[7];

		rache_alloc_ptr[2] &= ~mask0;
		rache_alloc_ptr[3] &= ~mask1;

		if (rache->rache_height > 512)
		  {
		    mask0 =
			(rache->rache_mask[8] << 16) | rache->rache_mask[9];
		    mask1 =
			(rache->rache_mask[10] << 16) | rache->rache_mask[11];

		    rache_alloc_ptr[4] &= ~mask0;
		    rache_alloc_ptr[5] &= ~mask1;

		    mask0 =
			(rache->rache_mask[12] << 16) | rache->rache_mask[13];
		    mask1 =
			(rache->rache_mask[14] << 16) | rache->rache_mask[15];

		    rache_alloc_ptr[6] &= ~mask0;
		    rache_alloc_ptr[7] &= ~mask1;
		  }
	      }
	    break;


	    case 2048:		/* Removing a 2048 by 2048 raster */

	    index = 64;

	    while (index < 99)
	      {
		rache->rache_alloc_tbl[index] &=
		    ~rache->rache_mask[index - 64];
		index++;
	      }
	    rache->rache_alloc_tbl[36 + 64] &= ~rache->rache_mask[36];
	    rache->rache_alloc_tbl[37 + 64] &= ~rache->rache_mask[37];
	    rache->rache_alloc_tbl[48 + 64] &= ~rache->rache_mask[48];
	    rache->rache_alloc_tbl[49 + 64] &= ~rache->rache_mask[49];
	    rache->rache_alloc_tbl[52 + 64] &= ~rache->rache_mask[52];

	    break;
	  }
}



/****
 *
 * convert_to_cg6(ras, scr, parent)
 * Convert a raster from type mem8 to cg6, raster must not be a parent.
 *
 * returns:
 *
 ****/
static void
convert_to_cg6(ras, scr, parent)
/*	--needs--		*/
FAST	RASTER	ras;
FAST	LGSCR	scr;
FAST	RASTER	parent;
{
FAST	Unsgn8	*temp_data = ras->RAS_DATA;

	if (parent)
	  {
	    Assign_Obj(&(ras->ras_screen), scr);
	    ras->RAS_LINEBYTES = ras->ras_screen->SCR_LINEBYTES;
	    ras->RAS_DATA = ras->ras_screen->SCR_RAS_START;
	    Set_Obj(ras, OBJ_CLASS_TYPE, SCR_DEV_CG6);
	    ras->ras_type_index = RAS_CHLD_SCR;
	  }
	else
	  {
	    Assign_Obj(&(ras->ras_screen), scr);
	    ras->RAS_LINEBYTES = ras->ras_screen->SCR_LINEBYTES;
	    ras->RAS_DATA = ras->ras_screen->SCR_RAS_START;
	    Set_Obj(ras, OBJ_CLASS_TYPE, SCR_DEV_CG6);
	    ras->RAS_TYPE = RAS_SCREEN;
	    ras->ras_type_index = RAS_SCR;
	    Write_Raster(ras, temp_data, RAS_ALIGN_32);
	    Destroy_Obj(temp_data);
	  }
/*	color map remains mem8
*/
}			




/****
 *
 * convert_to_mem8(ras, scr, parent)
 * Convert a raster from type cg6 to mem8.  Raster may have become a parent
 * after it was cached or may be a child of that kind of parent.
 *
 * returns: 0 for failure, non-zero for success
 *
 ****/
static Sgn32
convert_to_mem8(ras, scr, parent)
/*	--needs--		*/
FAST	RASTER	ras;
FAST	SCREEN	scr;
FAST	RASTER	parent;
{
FAST	RACHE	*rache = ((LGSCR)ras->ras_screen)->rache;
FAST	Unsgn8	*new_mem;
FAST	Unsgn32	size;
FAST	Unsgn16	linebytes;
	SCREEN	rache_scr = ras->ras_screen;
	Unsgn32	enable_flag = Get_Screen(rache_scr, SCR_RACHE_ENABLED);

	Set_Screen(rache_scr, SCR_RACHE_ENABLED, 0);

	if (ras->ras_parent) parent = ras; /* parents can not have parents */

	if (parent)	/* if this raster has or is a parent */
	  {
FAST	    RACHE_ITEM	*list_ptr = rache->rache_list;
FAST	    RASTER	child_ras;
FAST	    Sgn32	max_count, count;
	    
	    if (parent->RAS_CACHED)
	      {
		while (list_ptr->cached_ras != parent) list_ptr++;

		/* convert parent */
		linebytes = (((Get_Raster(parent, RAS_WIDTH) *
			ras->RAS_DEPTH + 7)>>3)+3)&~3;
		size = linebytes * Get_Raster(parent, RAS_HEIGHT);
		if (!(new_mem =
			(unsigned char *) New_Obj(CLASS_RAS_DATA, size)))
		  {
		   Error_Internal(SH_RAS_CREATE,
				"Set_Raster: Cannot allocate raster.");
		   Set_Screen(rache_scr, SCR_RACHE_ENABLED, enable_flag);
		   return(0);
		  }
		if (Get_Screen(parent->ras_screen, SCR_DB_RAS_COUNT) == 0)
		    parent->RAS_DATA =
		        Get_Screen(parent->ras_screen, SCR_RAS_START);
		Read_Raster(parent, new_mem, RAS_ALIGN_32 | RAS_DEPTH_8);
		Assign_Obj(&(parent->ras_screen), scr);
		Set_Obj(parent, OBJ_CLASS_TYPE, SCR_DEV_MEM8);
		if (parent->RAS_TYPE == RAS_CHILD)
		    parent->ras_type_index = RAS_CHLD_MEM;
		else
		  {
		    parent->RAS_TYPE = RAS_MEMORY;
		    parent->ras_type_index = RAS_MEM;
		  }
		parent->RAS_LINEBYTES = linebytes;
		parent->RAS_DATA = NULL;
		Assign_Obj(&(parent->RAS_DATA), new_mem);

		if (parent->RAS_TYPE != RAS_CHILD)
		    rache_remove(rache, parent);

		rache->rache_count--;

		parent->ras_base.x = parent->RAS_ORG.x;
		parent->ras_base.y = parent->RAS_ORG.y;

		list_ptr->cached_ras = NULL;
		list_ptr->ras_parent = NULL;

		parent->RAS_CACHED = 0;
	      }

	    max_count = rache->rache_count;

	    count = 0;

	    list_ptr = rache->rache_list;

	    while (count < max_count)	/* find and convert all children */
	      {
		if (!list_ptr->cached_ras) list_ptr++;
		else
		  {
		    count++;
		    if (list_ptr->ras_parent == parent)
		      {
			child_ras = list_ptr->cached_ras;
		        Assign_Obj(&(child_ras->ras_screen), scr);
		        Set_Obj(child_ras, OBJ_CLASS_TYPE, SCR_DEV_MEM8);
		        child_ras->ras_type_index = RAS_CHLD_MEM;
			child_ras->RAS_LINEBYTES = parent->RAS_LINEBYTES;
			child_ras->RAS_DATA = parent->RAS_DATA;

			rache->rache_count--;

			child_ras->ras_base.x = parent->ras_base.x;
			child_ras->ras_base.y = parent->ras_base.y;

			list_ptr->cached_ras = NULL;
			list_ptr->ras_parent = NULL;

			child_ras->RAS_CACHED = 0;
		      }
		    list_ptr++;
	          }
	      }
	  }
	else
	  {
	    if (Get_Raster(ras, RAS_SHARED_RETAINED))
	      {
#ifdef	WINDOWGRABBER
		SHARED_RETAINED_INFO *infop =
		      (SHARED_RETAINED_INFO *)ras->ras_infop;		
		WXINFO *sinfop;

		infop->s_modified++;
		sinfop = (WXINFO *)infop->s_wxlink;
		if (sinfop)
		    sinfop->w_chng_cnt++;
	        infop->cached = 0;
		infop->dev_info.gx.mode = 0;
		linebytes = (((Get_Raster(ras, RAS_WIDTH) *
			ras->RAS_DEPTH + 7)>>3)+3)&~3;
		infop->linebytes = linebytes;
		size = linebytes * Get_Raster(ras, RAS_HEIGHT);
		infop->s_size = size;
		infop->scr_name[0] = 0;
		if (Get_Screen(ras->ras_screen, SCR_DB_RAS_COUNT) == 0)
		    ras->RAS_DATA = Get_Screen(ras->ras_screen,SCR_RAS_START);
		Read_Raster(ras, infop->s_pixels, RAS_ALIGN_32 | RAS_DEPTH_8);
		Assign_Obj(&(ras->ras_screen), scr);
		Set_Obj(ras, OBJ_CLASS_TYPE, SCR_DEV_MEM8);
		ras->RAS_TYPE = RAS_MEMORY;
		ras->ras_type_index = RAS_MEM;
		ras->RAS_LINEBYTES = linebytes;

		rache->rache_count--;

		ras->ras_base.x = ras->RAS_ORG.x;
		ras->ras_base.y = ras->RAS_ORG.y;
		infop->dev_info.gx.basex = ras->ras_base.x;
		infop->dev_info.gx.basey = ras->ras_base.y;
		ras->RAS_DATA = infop->s_pixels;
#endif	/* WINDOWGRABBER */
	      }
	    else if (Get_Raster(ras, RAS_SHARED_PIXMAP))
	      {
#ifdef	WINDOWGRABBER
		SHARED_PIXMAP_INFO *infop =
		      (SHARED_PIXMAP_INFO *)ras->ras_infop;		

		infop->s_modified++;
	        infop->cached = 0;
		infop->dev_info.gx.mode = 0;
		linebytes = (((Get_Raster(ras, RAS_WIDTH) *
			ras->RAS_DEPTH + 7)>>3)+3)&~3;
		infop->linebytes = linebytes;
		size = linebytes * Get_Raster(ras, RAS_HEIGHT);
		infop->s_size = size;
		infop->scr_name[0] = 0;
		if (Get_Screen(ras->ras_screen, SCR_DB_RAS_COUNT) == 0)
		    ras->RAS_DATA = Get_Screen(ras->ras_screen,SCR_RAS_START);
		Read_Raster(ras, infop->s_pixels, RAS_ALIGN_32 | RAS_DEPTH_8);
		Assign_Obj(&(ras->ras_screen), scr);
		Set_Obj(ras, OBJ_CLASS_TYPE, SCR_DEV_MEM8);
		ras->RAS_TYPE = RAS_MEMORY;
		ras->ras_type_index = RAS_MEM;
		ras->RAS_LINEBYTES = linebytes;

		rache->rache_count--;

		ras->ras_base.x = ras->RAS_ORG.x;
		ras->ras_base.y = ras->RAS_ORG.y;
		infop->dev_info.gx.basex = ras->ras_base.x;
		infop->dev_info.gx.basey = ras->ras_base.y;
		ras->RAS_DATA = infop->s_pixels;
#endif	/* WINDOWGRABBER */
	      }
	    else
	      {
		linebytes = (((Get_Raster(ras, RAS_WIDTH) *
			ras->RAS_DEPTH + 7)>>3)+3)&~3;
		size = linebytes * Get_Raster(ras, RAS_HEIGHT);
		if (!(new_mem = (unsigned char *)New_Obj(CLASS_RAS_DATA,size)))
		  {
		   Error_Internal(SH_RAS_CREATE,
				"Set_Raster: Cannot allocate raster.");
		   Set_Screen(rache_scr, SCR_RACHE_ENABLED, enable_flag);
		   return(0);
		  }
		if (Get_Screen(ras->ras_screen, SCR_DB_RAS_COUNT) == 0)
		    ras->RAS_DATA = Get_Screen(ras->ras_screen,SCR_RAS_START);
		Read_Raster(ras, new_mem, RAS_ALIGN_32 | RAS_DEPTH_8);
		Assign_Obj(&(ras->ras_screen), scr);
		Set_Obj(ras, OBJ_CLASS_TYPE, SCR_DEV_MEM8);
		ras->RAS_TYPE = RAS_MEMORY;
		ras->ras_type_index = RAS_MEM;
		ras->RAS_LINEBYTES = linebytes;
		ras->RAS_DATA = NULL;

		rache->rache_count--;

		ras->ras_base.x = ras->RAS_ORG.x;
		ras->ras_base.y = ras->RAS_ORG.y;
		Assign_Obj(&(ras->RAS_DATA), new_mem);
	      }
	  }
	Set_Screen(rache_scr, SCR_RACHE_ENABLED, enable_flag);
	return(1);
}



/****
 *
 * sh_cg6_rache_dealloc(ras, scr)
 * Deallocate a raster from the raster cache and conditionally convert raster
 * to mem8.
 *
 * returns: 0 for failure, non-zero for success
 *
 ****/
Sgn32
sh_cg6_rache_dealloc(ras, scr)
/*	--needs--		*/
FAST	RASTER	ras;
FAST	SCREEN	scr;	/* screen object of type mem8 */
{
extern	SCREEN	sh_Scr_Virt[];	/* virtual screen table */
FAST	RACHE	*rache = ((LGSCR)ras->ras_screen)->rache;
FAST	RACHE_ITEM	*list_ptr = rache->rache_list;

	if (ras->RAS_TYPE != RAS_CHILD) rache_remove(rache, ras);

	while (list_ptr->cached_ras != ras) list_ptr++;

	if (scr)
	  {
	    if (!convert_to_mem8(ras, scr, list_ptr->ras_parent))
	       return(0);
	  }
	else
	  {
	    Assign_Obj(&(ras->ras_screen), sh_Scr_Virt[SCR_DEV_MEM8]);
	    rache->rache_count--;
	  }

	list_ptr->cached_ras = NULL;
	list_ptr->ras_parent = NULL;

	ras->RAS_CACHED = 0;
        return(1);
}



/****
 *
 * sh_cg6_rache_alloc(ras, scr, parent)
 * Allocate a raster in the raster cache for a screen and convert raster
 * to cg6.  If it is a child raster, parent must be an already cached raster.
 *
 * returns:
 *	0 = fail, non-0 = success
 *
 ****/
Sgn32
sh_cg6_rache_alloc(ras, scr, parent)
/*	--needs--		*/
FAST	RASTER	ras;
FAST	LGSCR	scr;
FAST	RASTER	parent;
{
extern	SCREEN	sh_Scr_Virt[];		/* virtual screen table */
FAST	Sgn32	count = 0;
FAST	RACHE	*rache = scr->rache;
FAST	RACHE_ITEM	*list_ptr = rache->rache_list;
FAST	Sgn32 	installed = 0;

	if (rache->rache_count < RACHE_MAX)
	  {
	    if (parent)	/* if this is a child raster */
	      {
		rache->rache_count++;
		while ((count++ < RACHE_MAX) && (list_ptr->cached_ras != NULL))
		    list_ptr++;
		list_ptr->cached_ras = ras;
		list_ptr->ras_parent = parent;
		ras->ras_base.x = parent->ras_base.x;
		ras->ras_base.y = parent->ras_base.y;
		convert_to_cg6(ras, scr, parent);
		ras->RAS_CACHED = ~0;
		installed = ~0;
	      }
	    else
	      {
		rache_size(rache, ras);

		/* for generic clipping code to work correctly */
		if ((ras->RAS_DIM.x > scr->SCR_WIDTH) ||
		    (ras->RAS_DIM.y > scr->SCR_HEIGHT))
		    return(installed);

		if (installed = rache_install(rache))
		  {
		    rache->rache_count++;

		    while ((count++ < RACHE_MAX) &&
			(list_ptr->cached_ras != NULL))
			    list_ptr++;
		    list_ptr->cached_ras = ras;
		    rache_position(rache);
		    ras->ras_base.x = ras->RAS_ORG.x - rache->rache_xmin;
		    ras->ras_base.y = ras->RAS_ORG.y - rache->rache_ymin;
		    convert_to_cg6(ras, scr, NULL);
		    ras->RAS_CACHED = ~0;
		  }

		/* try to force allocation if RAS_CACHE_REQUESTED */
		if ((!installed) && (ras->RAS_CACHE_REQUESTED))
		  {
		    count  = rache->rache_count;
		    while (count > 0)
		      {
			if (!list_ptr->cached_ras) list_ptr++;
			else
			  {
			    RASTER cached_ras = list_ptr->cached_ras;

			    count--;
			    if ((!list_ptr->ras_parent) &&
				(!cached_ras->RAS_CACHE_REQUESTED) &&
				(cached_ras->RAS_DIM.x >= ras->RAS_DIM.x) &&
				(cached_ras->RAS_DIM.y >= ras->RAS_DIM.y))
			      {
				sh_wg_lockall(NULL);
				if (sh_cg6_rache_dealloc(cached_ras,
				        sh_Scr_Virt[SCR_DEV_MEM8]))
				  {
				    rache_size(rache, ras);

				    if (installed = rache_install(rache))
				      {
					rache->rache_count++;

					while ((count++ < RACHE_MAX) &&
					    (list_ptr->cached_ras != NULL))
						list_ptr++;
					list_ptr->cached_ras = ras;
					rache_position(rache);
					ras->ras_base.x =
					    ras->RAS_ORG.x - rache->rache_xmin;
					ras->ras_base.y =
					    ras->RAS_ORG.y - rache->rache_ymin;
					convert_to_cg6(ras, scr, NULL);
					ras->RAS_CACHED = ~0;
				      }
				  }
				sh_wg_unlockall(NULL);
				return(installed);
			      }
			    else list_ptr++;
			  }
		      }
		    count = rache->rache_count;		    
		    list_ptr = rache->rache_list;
		    sh_wg_lockall(NULL);
		    while (count > 0)
		      {
			if (!list_ptr->cached_ras) list_ptr++;
			else
			  {
			    RASTER cached_ras = list_ptr->cached_ras;

			    count--;
			    if ((!list_ptr->ras_parent) &&
				(!cached_ras->RAS_CACHE_REQUESTED))
			      {
			        count -= rache->rache_count;
				if (sh_cg6_rache_dealloc(cached_ras,
				        sh_Scr_Virt[SCR_DEV_MEM8]))
				  {
				    count += rache->rache_count;

				    rache_size(rache, ras);

				    if (installed = rache_install(rache))
				      {
					rache->rache_count++;

					while ((count++ < RACHE_MAX) &&
					    (list_ptr->cached_ras != NULL))
						list_ptr++;
					list_ptr->cached_ras = ras;
					rache_position(rache);
					ras->ras_base.x =
					    ras->RAS_ORG.x - rache->rache_xmin;
					ras->ras_base.y =
					    ras->RAS_ORG.y - rache->rache_ymin;
					convert_to_cg6(ras, scr, NULL);
					ras->RAS_CACHED = ~0;
					sh_wg_unlockall(NULL);
					return(installed);
				      }
				  }
			      }
			    else list_ptr++;
			  }
		      }
		    sh_wg_unlockall(NULL);
		  }
	      }
	  }
	return(installed);
}




/****
 *
 * sh_cg6_rache_realloc(ras, scr, width, height)
 * Reallocate a raster already in the raster cache with new width and height
 * and if it fails convert raster to mem8.  Child rasters cannot be resized
 * without first being destroyed so no need to worry about child rasters.
 * 
 * NOTE: Must be called before RAS_DIM is changed.
 *
 * returns:
 *
 ****/
void
sh_cg6_rache_realloc(ras, scr, width, height)
/*	--needs--		*/
FAST	RASTER	ras;
FAST	SCREEN	scr;	/* screen object of type mem8 */
FAST	Sgn32	width, height;
{
FAST	RACHE	*rache = ((LGSCR)ras->ras_screen)->rache;
FAST	RACHE_ITEM	*list_ptr = rache->rache_list;
FAST	Sgn32	installed = 0;	

	rache_remove(rache, ras);
	
	ras->RAS_DIM.x = width;
	ras->RAS_DIM.y = height;

	rache_size(rache, ras);


		/* for generic clipping code to work correctly */
	if ((ras->RAS_DIM.x <= ras->ras_screen->SCR_WIDTH) &&
	    (ras->RAS_DIM.y <= ras->ras_screen->SCR_HEIGHT) &&
	    (installed = rache_install(rache)))
	  {
	    rache_position(rache);
	    ras->ras_base.x = ras->RAS_ORG.x - rache->rache_xmin;
	    ras->ras_base.y = ras->RAS_ORG.y - rache->rache_ymin;
	  }
	else
	  {
	    while (list_ptr->cached_ras != ras) list_ptr++;

	    convert_to_mem8(ras, scr, list_ptr->ras_parent);

	    list_ptr->cached_ras = NULL;
	    list_ptr->ras_parent = NULL;

	    ras->RAS_CACHED = 0;

	  }
}


/****
 *
 * sh_cg6_rache_init(scr)
 * Initialize raster cache for a screen.
 *
 * returns:
 *	0 = fail, non-0 = success
 *
 ****/
Sgn32
sh_cg6_rache_init(scr)
/*	--needs--		*/
FAST	LGSCR	scr;
{
FAST	Unsgn32	*rache_alloc_ptr;
FAST	Unsgn32	index;
FAST	RACHE	*rache;
	Sgn32	ymin, ymax, xmin, xmax;
	Unsgn16	mask;
	

	if (!scr->rache)
	  {
	   if (!(scr->rache =
		(RACHE *) New_Obj(CLASS_SCR, sizeof(RACHE))))
		    return(0);
	   Set_Screen(scr, SCR_RACHE_ENABLED, 0);
	  }		
	rache = scr->rache;
	rache_alloc_ptr = (Unsgn32 *) rache->rache_alloc_tbl;
	
	for (index = 0; index < (RACHE_SIZE >> 1); index++)
	    rache_alloc_ptr[index] = ~0;

	for (index = 0; index < RACHE_MAX; index++)
	  {
	    rache->rache_list[index].cached_ras = NULL;
	    rache->rache_list[index].ras_parent = NULL;
	  }

	rache->rache_count = 0;
/*
 *
 *	   Assumes 4 Megabytes total with a maximum possible grid of 2048 
 *	   (wide) by 4096 (high) pixels, memory width always same as screen
 *	   pixel width so remainder of width up to 2048 needs initialized as
 *	   preallocated, frame buffer assumed to start at top (pixel 0, 0)
 *	   which also gets preallocated.
 */

	xmin = 0;
	ymin = (scr->SCR_HEIGHT + 63) & ~63;
	rache->rache_xmin = xmin;
	rache->rache_ymin = ymin;
	
	rache_index(rache);

	rache->rache_min_index = rache->rache_index;

	xmax = scr->SCR_ACCESSABLE_WIDTH - 64;
	ymax = scr->SCR_ACCESSABLE_HEIGHT - 64;
	rache->rache_xmin = xmax;
	rache->rache_ymin = ymax;
	
	rache_index(rache);

	rache->rache_max_index = rache->rache_index;

	for (rache->rache_ymin = ymin; rache->rache_ymin <= ymax;
	         rache->rache_ymin += 64)
	    for (rache->rache_xmin = xmin; rache->rache_xmin <= xmax;
		     rache->rache_xmin += 64)
	      {
		rache_index(rache);
		mask = 1;
		while (rache->rache_bit_index > 0)
		  {
		    mask <<= 1;
		    rache->rache_bit_index--;
		  }
		rache->rache_alloc_tbl[rache->rache_index] &= ~mask;
	      }

	return(~0);
}	



/****
 *
 * sh_cg6_rache_init_db(scr)
 * Initialize raster cache for a screen in double buffer mode.
 *
 * returns:
 *	0 = fail, non-0 = success
 *
 ****/
Sgn32
sh_cg6_rache_init_db(scr)
/*	--needs--		*/
FAST	LGSCR	scr;
{
FAST	Unsgn16	*rache_alloc_ptr;
FAST	Unsgn32	index;
FAST	RACHE	*rache;
	Sgn32	ymax;
	

	rache = scr->rache;
	rache_alloc_ptr = (Unsgn16 *) rache->rache_alloc_tbl;
	
	ymax = (scr->SCR_ACCESSABLE_HEIGHT >> 1) & ~63;
	rache->rache_xmin = 0;
	rache->rache_ymin = ymax;
	
	rache_index(rache);

	rache->rache_max_index = rache->rache_index;

	for (index = rache->rache_max_index; index < RACHE_SIZE; index++)
	    rache_alloc_ptr[index] = ~0;

	return(~0);
}	



/****
 *
 * sh_cg6_rache_depopulate(scr)
 * Remove and convert all currently cached rasters from raster cache on this
 * screen.
 *
 * returns:
 *
 ****/
void
sh_cg6_rache_depopulate(scr)
/*	--needs--		*/
FAST	LGSCR	scr;		/* GX screen object */
{
extern	SCREEN	sh_Scr_Virt[];	/* virtual screen table */
FAST	RACHE	*rache = scr->rache;
FAST	Sgn32	index = 0;
	Unsgn32	enable_flag = Get_Screen(scr, SCR_RACHE_ENABLED);

	Set_Screen(scr, SCR_RACHE_ENABLED, 0);
	
	while ((rache->rache_count > 0) && (index < RACHE_MAX))
	  {
	    if (rache->rache_list[index].cached_ras)
		sh_cg6_rache_dealloc(rache->rache_list[index].cached_ras,
					sh_Scr_Virt[SCR_DEV_MEM8]);
	    index++;
	  }

	Set_Screen(scr, SCR_RACHE_ENABLED, enable_flag);
}




/****
 *
 * sh_cg6_rache_disable(scr)
 * Remove and convert all currently cached rasters from raster cache on this
 * screen and disable raster caching for this screen.  This routine is for
 * internal Shapes use only.
 *
 * returns:
 *
 ****/
void
sh_cg6_rache_disable(scr)
/*	--needs--		*/
FAST	LGSCR	scr;		/* GX screen object */
{
	sh_cg6_rache_depopulate(scr);
	Set_Screen(scr, SCR_RACHE_ENABLED, 0);
}



/****
 *
 * sh_cg6_rache_enable(scr)
 * Enable raster caching on screen scr but only if it has not been externally
 * disabled (turned off).  This routine is for internal Shapes use only.
 *
 * returns:
 *
 ****/
void
sh_cg6_rache_enable(scr)
/*	--needs--		*/
FAST	LGSCR	scr;		/* GX screen object */
{
	if (!Get_Screen(scr, SCR_RACHE_OFF))
	    Set_Screen(scr, SCR_RACHE_ENABLED, ~0);
}



/****
 *
 * sh_rache_control(ras, onflag)
 * This routine is for external control of the raster caching mechanism.
 * A flag value of 0 = turn off raster caching, non-0 = turn on.
 * returns:
 *
 ****/
void
sh_rache_control(ras, onflag)
/*	--needs--		*/
RASTER	ras;
Unsgn32	onflag;
{
extern	SCREEN	sh_rache_scr0, sh_rache_scr1;
FAST	LGSCR	scr;
	

	if (onflag)
	  {
	    if (ras->ras_screen == sh_rache_scr0)
	      {
		Set_Screen(sh_rache_scr0, SCR_RACHE_OFF, 0);
		Set_Screen(sh_rache_scr0, SCR_RACHE_ENABLED, ~0);
		return;
	      }
	    if (ras->ras_screen == sh_rache_scr1)
	      {
		Set_Screen(sh_rache_scr1, SCR_RACHE_OFF, 0);
		Set_Screen(sh_rache_scr1, SCR_RACHE_ENABLED, ~0);
		return;
	      }
	    scr = (LGSCR)ras->ras_screen;
	    if (scr->rache &&
		(Get_Screen(ras->ras_screen, SCR_RACHE_OFF) != 0))
	      {
		Set_Screen(ras->ras_screen, SCR_RACHE_OFF, 0);
		Set_Screen(ras->ras_screen, SCR_RACHE_ENABLED, ~0);
	      }
	  }
	else
	  {
	    if (ras->ras_screen == sh_rache_scr0)
	      {
		sh_cg6_rache_disable(sh_rache_scr0);
		Set_Screen(sh_rache_scr0, SCR_RACHE_OFF, ~0);
		return;
	      }
	    if (ras->ras_screen == sh_rache_scr1)
	      {
		sh_cg6_rache_disable(sh_rache_scr1);
		Set_Screen(sh_rache_scr1, SCR_RACHE_OFF, ~0);
		return;
	      }
	    scr = (LGSCR)ras->ras_screen;
	    if (scr->rache &&
		(Get_Screen(ras->ras_screen, SCR_RACHE_OFF) == 0))
	      {
		sh_cg6_rache_disable(ras->ras_screen);
		Set_Screen(ras->ras_screen, SCR_RACHE_OFF, ~0);
	      }
	  }
}


#ifdef	DEBUG

/****
 *
 * sh_cg6_rache_print(scr)
 * Print raster cache for a screen.
 *
 * returns:
 *
 ****/
void
sh_cg6_rache_print(scr)
/*	--needs--		*/
FAST	LGSCR	scr;
{
FAST	RACHE	*rache = scr->rache;
FAST	Unsgn32	index = 0;
FAST	Unsgn16	mask;
	
	eprintf("\n");
	eprintf("\n                      1 1 1 1 1 1 1 1 2");
	eprintf("\n        1 2 3 5 6 7 8 0 1 2 4 5 6 7 9 0");
	eprintf("\n        2 5 8 1 4 6 9 2 5 8 0 3 6 9 2 4");
	eprintf("\n      0 8 6 4 2 0 8 6 4 2 0 8 6 4 2 0 8");
	eprintf("\n      | | | | | | | | | | | | | | | | |    index  request  raster  parent ");


	for (rache->rache_ymin = 0;
	    rache->rache_ymin <= scr->SCR_ACCESSABLE_HEIGHT;
	    rache->rache_ymin += 64)
	  {
	    eprintf("\n %4i-", rache->rache_ymin);
	    for (rache->rache_xmin = 0; rache->rache_xmin < 2048;
		rache->rache_xmin += 64)
	      {
		rache_index(rache);
		mask = 1 << rache->rache_bit_index;
		if (rache->rache_alloc_tbl[rache->rache_index] & mask)
		    eprintf("*");
		else eprintf(" ");
	      }
	    while ((index < RACHE_MAX - 1)
		&& (!rache->rache_list[index].cached_ras))
		    index++;
	    if (rache->rache_list[index].cached_ras)
	      {
	        if (rache->rache_list[index].cached_ras->RAS_CACHE_REQUESTED)
		    eprintf("       %3i      %s  %X  %X", index,
		        "yes",
		        rache->rache_list[index].cached_ras,
		        rache->rache_list[index].ras_parent);    
		else
		    eprintf("       %3i      %s  %X  %X", index,
		        " no",
		        rache->rache_list[index].cached_ras,
		        rache->rache_list[index].ras_parent);    
	        index++;
	      }
	  }
	eprintf("\n %4i-\n", rache->rache_ymin);
	eprintf("\n Cached raster count = %3i\n", rache->rache_count);
}	

#endif	/* DEBUG */

