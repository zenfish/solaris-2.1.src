/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Cmap.cc	1.41	92/10/23 SMI"

#include <math.h>
#include "xgli/utils.h"
#include "xgli/Cmap.h"
#include "xgli/CmapDrawable.h"
#include "xgli/SysState.h"


// This value is to avoid clamping when mapping *evenly*
// a range [0,1] in the set {0,1,2,...,N-1}
#define XGLI_SMALL_FLOAT    (0.00001)
#define XGLI_X_MAXCOLOR     ((unsigned short)65535)
#define XGLI_X_FACTOR       (float(XGLI_X_MAXCOLOR) + 1.0 - XGLI_SMALL_FLOAT)

extern void xgli_map_index_to_index (Xgl_cmap,
                                     Xgl_color*, Xgl_usgn32*, Xgl_boolean);
extern void xgli_map_index_to_rgb   (Xgl_cmap,
                                     Xgl_color*, Xgl_usgn32*, Xgl_boolean);
extern void xgli_map_rgb_to_index   (Xgl_cmap,
                                     Xgl_color*, Xgl_usgn32*, Xgl_boolean);
extern void xgli_map_rgb_to_rgb     (Xgl_cmap,
                                     Xgl_color*, Xgl_usgn32*, Xgl_boolean);

extern void xgli_inv_map_index_to_index (Xgl_cmap,
                                         Xgl_color*, Xgl_usgn32*, Xgl_boolean);
extern void xgli_inv_map_index_to_rgb   (Xgl_cmap,
                                         Xgl_color*, Xgl_usgn32*, Xgl_boolean);
extern void xgli_inv_map_rgb_to_index   (Xgl_cmap,
                                         Xgl_color*, Xgl_usgn32*, Xgl_boolean);
extern void xgli_inv_map_rgb_to_rgb     (Xgl_cmap,
                                         Xgl_color*, Xgl_usgn32*, Xgl_boolean);





//
// Constructors
//

XglCmap::XglCmap(XglSysState* sys_state) : XglObject(sys_state)
{
    static Xgl_usgn8 xgli_ncaa_d8[8][8] = {
                         0, 16*4, 32*4, 48*4, 2*4, 18*4, 34*4, 50*4,
                         38*4, 54*4, 4*4, 20*4, 36*4, 52*4, 6*4, 22*4,
                         8*4, 24*4, 40*4, 56*4, 10*4, 26*4, 42*4, 58*4,
                         46*4, 62*4, 12*4, 28*4, 44*4, 60*4, 14*4, 30*4,
                         3*4, 19*4, 35*4, 51*4, 1*4, 17*4, 33*4, 49*4,
                         37*4, 53*4, 7*4, 23*4, 39*4, 55*4, 5*4, 21*4,
                         11*4, 27*4, 43*4, 59*4, 9*4, 25*4, 41*4, 57*4,
                         45*4, 61*4, 15*4, 31*4, 47*4, 63*4, 13*4, 29*4
                     };

    TRACE("XglCmap::XglCmap");

    //
    // Initialize objType
    //
    objType = XGL_CMAP;

    //
    // Initialization of Attributes
    //
    colorCubeBsize = 4;
    colorCubeGsize = 9;
    colorCubeRsize = 6;
    colorMapper = xgli_map_index_to_index;
    inverseColorMapper = xgli_inv_map_index_to_index;
    colorTable = NULL;
    maxColorTableSize = 0;
    rgb = NULL;
    // We allocate right away the maximum
    setMaxColorTableSize(256);
    colorTableSize = 2;
    XGLI_BACK_COLOR (colorTable[0]);
    XGLI_WHITE_RGB  (colorTable[1]);
    ditherMaskN = 8;
    for (Xgl_usgn32 i = 0; i < ditherMaskN; i++) {
        for (Xgl_usgn32 j = 0; j < ditherMaskN; j++) {
            ditherMask[i][j] = (Xgl_usgn32)xgli_ncaa_d8[i][j];
        }
    }
    name = 0;
    rampList = NULL;
    rampNum = 0;

    cmapDrawable = NULL;
    planeMaskMask = (Xgl_usgn32)-1;
    rgb[0].red = rgb[0].green = rgb[0].blue = 0;
    rgb[1].red = rgb[1].green = rgb[1].blue = XGLI_X_MAXCOLOR;

    type = XGL_CMAP_TYPE_INDEX_TO_INDEX;
    numBitsRed = numBitsGreen = numBitsBlue = 8;
    scaleRed   = (float)((1<<numBitsRed)   - XGLI_SMALL_FLOAT);
    scaleGreen = (float)((1<<numBitsGreen) - XGLI_SMALL_FLOAT);
    scaleBlue  = (float)((1<<numBitsBlue)  - XGLI_SMALL_FLOAT);

    shiftRed = 0;
    shiftGreen = 8;
    shiftBlue = 16;

    mapperHasBeenSet = FALSE;
    inverseMapperHasBeenSet = FALSE;
}


//
// Destructor
//

XglCmap::~XglCmap()
{
    TRACE("XglCmap::~XglCmap");

    XGLI_DELETE_ARRAY(colorTable)
    XGLI_DELETE_ARRAY(rampList)
    XGLI_DELETE_ARRAY(rgb)
}


//
// External Functions: Map to API
//

void XglCmap::getColorCubeSize (Xgl_usgn32 var[]) const 
{ 
    if (var == NULL) {
        XGLI_DI_ERROR(sysState, "di-2", XGL_CMAP, " XGL_CMAP_COLOR_CUBE_SIZE",
		      NULL);
        return;
    }

    var[0] = colorCubeRsize;
    var[1] = colorCubeGsize;
    var[2] = colorCubeBsize;
}

void XglCmap::getColorTable(Xgl_color_list& clist) const
{
    // start_index and length are actually provided by the caller
    Xgl_usgn32 clist_last = clist.start_index + clist.length;
    if (clist_last < 0 || clist_last > maxColorTableSize) {
        XGLI_DI_ERROR(sysState, "di-109", XGL_CMAP, NULL, NULL);
        return;
    }
    Xgl_color* color_internal = colorTable + clist.start_index;
    Xgl_color* color_appl     = clist.colors;
    Xgl_usgn32 i = XGLI_MAX (clist.length, 0);
    while (i--) {
        (color_appl++)->rgb = (color_internal++)->rgb;
    }
}

void XglCmap::getDitherMask(Xgl_usgn32* dither_mask[]) const
{
    Xgl_usgn32     i;
    Xgl_usgn32     j;

    if (dither_mask == NULL) {
        XGLI_DI_ERROR(sysState, "di-183", XGL_CMAP, " XGL_CMAP_DITHER_MASK",
		      NULL);
        return;
    }

    for (i = 0; i < ditherMaskN; i++) {
        for (j = 0; j < ditherMaskN; j++) {
            dither_mask[i][j] = ditherMask[i][j];
        }
    }    
}

Xgl_usgn32 XglCmap::getName() const
{
    if (cmapDrawable) return cmapDrawable->getName();
    else              return name;
}

void XglCmap::getRampList(Xgl_segment ramp_appl[]) const
{
    int i;

    if (ramp_appl == NULL) {
        XGLI_DI_ERROR(sysState, "di-183", XGL_CMAP, 
		      " XGL_CMAP_RAMP_LIST", NULL);
        return;
    }

    for (i=0; i<rampNum; i++) {
        ramp_appl[i] = rampList[i];
    }
}


  //
  // Set functions
  //

void XglCmap::setColorCubeBsize (Xgl_usgn32 var)
{
    if (colorCubeBsize == var) {
        return;
    }

    colorCubeBsize = var;
    setupColorCubeColorTable();
    if (cmapDrawable != NULL) {
        // Get the cmapDrawable to update itself
        cmapDrawable->updateFromCmap(this);
    }

    XglMsg msg;
    msg.flag = XGLI_MSG_STANDARD;
    send(msg);
}


void XglCmap::setColorCubeGsize (Xgl_usgn32 var)
{
    if (colorCubeGsize == var) { 
        return;
    }

    colorCubeGsize = var;
    setupColorCubeColorTable();
    if (cmapDrawable != NULL) {
        // Get the cmapDrawable to update itself
        cmapDrawable->updateFromCmap(this);
    }

    XglMsg msg; 
    msg.flag = XGLI_MSG_STANDARD; 
    send(msg); 
}


void XglCmap::setColorCubeRsize (Xgl_usgn32 var)
{
    if (colorCubeRsize == var) {
        return;
    }

    colorCubeRsize = var; 
    setupColorCubeColorTable();
    if (cmapDrawable != NULL) {
        // Get the cmapDrawable to update itself
        cmapDrawable->updateFromCmap(this);
    }

    XglMsg msg;  
    msg.flag = XGLI_MSG_STANDARD;  
    send(msg);  
}


void XglCmap::setColorCubeSize (const Xgl_usgn32 var[])
{
    if (var == NULL) {
        XGLI_DI_ERROR(sysState, "di-183", XGL_CMAP, 
		      " XGL_CMAP_COLOR_CUBE_SIZE",   NULL);
        return;
    }

    if (colorCubeRsize == var[0] &&
        colorCubeGsize == var[1] &&
        colorCubeBsize == var[2] ) {
        return;
    }

    colorCubeRsize = var[0];
    colorCubeGsize = var[1];
    colorCubeBsize = var[2];
    setupColorCubeColorTable();
    if (cmapDrawable != NULL) {
        // Get the cmapDrawable to update itself
        cmapDrawable->updateFromCmap(this);
    }

    XglMsg msg;   
    msg.flag = XGLI_MSG_STANDARD;   
    send(msg);
}


void XglCmap::setColorMapper(void (*func)
        (Xgl_cmap, Xgl_color*, Xgl_usgn32*, Xgl_boolean))
{
    if (colorMapper == func) {
        return;
    }

    if (func == NULL) {
        XGLI_DI_ERROR(sysState, "di-183", XGL_CMAP, " XGL_CMAP_COLOR_MAPPER",
		      NULL);
        return;
    }

    colorMapper = func;
    mapperHasBeenSet = TRUE;
    XglMsg msg;   
    msg.flag = XGLI_MSG_STANDARD;   
    send(msg);
}


void XglCmap::setInverseColorMapper(void (*func)
        (Xgl_cmap, Xgl_color*, Xgl_usgn32*, Xgl_boolean))
{
    if (inverseColorMapper == func) {
        return;
    }

    if (func == NULL) {
        XGLI_DI_ERROR(sysState, "di-183", XGL_CMAP, 
		      " XGL_CMAP_INVERSE_COLOR_MAPPER", NULL);
        return;
    }

    inverseColorMapper = func;
    inverseMapperHasBeenSet = TRUE;
    XglMsg msg;   
    msg.flag = XGLI_MSG_STANDARD;   
    send(msg);
}


void XglCmap::setColorTable (const Xgl_color_list& clist)
{
    // start_index and length are actually provided by the caller
    Xgl_usgn32 clist_last = clist.start_index + clist.length;
    Xgl_color* color_appl = clist.colors;

    if (clist_last < 0 || clist_last > maxColorTableSize) {
        XGLI_DI_ERROR(sysState, "di-109", XGL_CMAP, NULL, NULL);
        return;
    }

    clist_last = XGLI_MAX (clist_last, 0);

    // TODO: Difference with 2.0: we don't reset colorTableSize
    // if smaller than clist_last
    for (Xgl_usgn32 ivar = clist.start_index; ivar < clist_last; ivar++) {
        colorTable[ivar].rgb = (color_appl++)->rgb;
        rgb[ivar].red   = (unsigned short)
                          (colorTable[ivar].rgb.r * XGLI_X_FACTOR);
        rgb[ivar].green = (unsigned short)
                          (colorTable[ivar].rgb.g * XGLI_X_FACTOR);
        rgb[ivar].blue  = (unsigned short)
                          (colorTable[ivar].rgb.b * XGLI_X_FACTOR);
    }

    if (cmapDrawable != NULL) {
        // Get the cmapDrawable to update itself
        cmapDrawable->updateFromCmap(this);
    }

    XglMsg msg;
    msg.flag = XGLI_MSG_STANDARD;
    send(msg);
}


void XglCmap::setColorTableSize (Xgl_usgn32 new_size)
{
    if (colorTableSize == new_size) {
        return;
    }

    if (new_size < 2 || new_size > maxColorTableSize) {
        XGLI_DI_ERROR(sysState, "di-2", XGL_CMAP, 
		      " XGL_CMAP_COLOR_TABLE_SIZE", NULL);
        return;
    }

    colorTableSize = new_size;

    XglMsg msg;
    msg.flag = XGLI_MSG_STANDARD;
    send(msg);
}


void XglCmap::setDitherMask (const Xgl_usgn32* const * dither_mask)
{
    // We always use ditherMaskN x ditherMaskN
    for (Xgl_usgn32 i = 0; i < ditherMaskN; i++) {
        for (Xgl_usgn32 j = 0; j < ditherMaskN; j++) {
            ditherMask[i][j] = dither_mask[i][j];
        }
    }

    XglMsg msg;
    msg.flag = XGLI_MSG_STANDARD;
    send(msg);
}


void XglCmap::setName (Xgl_usgn32 var)
{
    // Note: this *var* might not be unique: we can't skip the action
    //       if identical ...
    name = var;
    if (cmapDrawable != NULL) {
        cmapDrawable->setName(var);
    }

    XglMsg msg; 
    msg.flag = XGLI_MSG_STANDARD;
    send(msg);
}


void XglCmap::setRampList (const Xgl_segment ramp_list[])
{
    if (ramp_list == NULL) {
        XGLI_DI_ERROR(sysState, "di-2", XGL_CMAP, " XGL_CMAP_RAMP_LIST",
		      NULL);
	return;
    }

    for (Xgl_usgn32 i=0; i<rampNum; i++) {
        rampList[i] = ramp_list[i];
    }

    XglMsg msg;
    msg.flag = XGLI_MSG_STANDARD;
    send(msg);
}


void XglCmap::setRampNum (Xgl_usgn32 new_num)
{
    if (new_num < 1) {
        XGLI_DI_ERROR(sysState, "di-2", XGL_CMAP, " XGL_CMAP_RAMP_NUM", NULL);
	return;
    }

    if (new_num != rampNum) {

        // Get a new array of segments, if needed
        Xgl_segment*    new_segments;
        if (new_num != 0) {
            new_segments = new Xgl_segment[new_num];
        }
        else {
            new_segments = NULL;
        }

        // Copy the segments that fit in the new array
        // then get rid of the old segments array
        if (rampNum != 0) {
            Xgl_usgn32      keep = XGLI_MIN(new_num, rampNum);

            // note: if new_num == 0, we won't copy anything
            for (Xgl_usgn32 i=0; i<keep; i++) {
                new_segments[i] = rampList[i];
            }
            XGLI_DELETE_ARRAY(rampList)
        }

        // Update the data
        rampNum = new_num;
        rampList = new_segments;

        XglMsg msg; 
        msg.flag = XGLI_MSG_STANDARD; 
        send(msg); 
    }
}


//
// Internal Functions
//

void XglCmap::setColorMapping(XglCmapDrawable* var,
                              Xgl_color_type   color_type,
                              Xgl_color_type   real_color_type)
{
    if (var != NULL) cmapDrawable = var;

    if (color_type == XGL_COLOR_INDEX) {
        if (real_color_type == XGL_COLOR_INDEX) {
            type = XGL_CMAP_TYPE_INDEX_TO_INDEX;
            if (mapperHasBeenSet == FALSE)
                colorMapper = xgli_map_index_to_index;
            if (inverseMapperHasBeenSet == FALSE)
                inverseColorMapper = xgli_inv_map_index_to_index;
            // Note: the default set-up is OK
        }
        else {
            type = XGL_CMAP_TYPE_INDEX_TO_RGB;
            if (mapperHasBeenSet == FALSE)
                colorMapper = xgli_map_index_to_rgb;
            if (inverseMapperHasBeenSet == FALSE)
                inverseColorMapper = xgli_inv_map_index_to_rgb;
            // TODO: setup an XGL_CMAP_TYPE_INDEX_TO_RGB Cmap
        }
    }
    else {
        if (real_color_type == XGL_COLOR_INDEX) {
            type = XGL_CMAP_TYPE_RGB_TO_INDEX;
            if (mapperHasBeenSet == FALSE)
                colorMapper = xgli_map_rgb_to_index;
            if (inverseMapperHasBeenSet == FALSE)
                inverseColorMapper = xgli_inv_map_rgb_to_index;

            setupColorCubeColorTable();
        }
        else {
            type = XGL_CMAP_TYPE_RGB_TO_RGB;
            if (mapperHasBeenSet == FALSE)
                colorMapper = xgli_map_rgb_to_rgb;
            if (inverseMapperHasBeenSet == FALSE)
                inverseColorMapper = xgli_inv_map_rgb_to_rgb;
            // TODO: setup an XGL_CMAP_TYPE_RGB_TO_RGB Cmap
        }
    }
}


// Setup an XGL_CMAP_TYPE_RGB_TO_INDEX Cmap
void XglCmap::setupColorCubeColorTable()
{
    Xgl_color_list       color_list;
    Xgl_color           *color_table;
    Xgl_usgn32           color_table_size,
                         ir,
                         ig,
                         ib,
                         index = 0;
    float                loc_g,
                         loc_b;

    if (type != XGL_CMAP_TYPE_RGB_TO_INDEX) {
        return;
    }

    color_table_size = colorCubeBsize * colorCubeGsize * colorCubeRsize;
    if (color_table_size > maxColorTableSize)
	setMaxColorTableSize (color_table_size);
    setColorTableSize (color_table_size);

    color_table = new Xgl_color[colorTableSize];
    color_list.start_index = 0;
    color_list.length = colorTableSize;
    color_list.colors = color_table;

    for (ib = 0; ib < colorCubeBsize; ib++) {
	loc_b = float (ib) / (colorCubeBsize - 1);
	for (ig = 0; ig < colorCubeGsize; ig++) {
	    loc_g = float (ig) / (colorCubeGsize - 1);
	    for (ir = 0; ir < colorCubeRsize; ir++) {
		color_table[index].rgb.r = float (ir) / (colorCubeRsize - 1);
		color_table[index].rgb.g = loc_g;
		color_table[index].rgb.b = loc_b;
		index++;
	    }
	}
    }

    setColorTable (color_list);
    delete[] color_table;
}


void XglCmap::setMaxColorTableSize(Xgl_usgn32 max_color_table_size)
{
    Xgl_color*       new_color_table;
    Xgli_rgb_ushort* new_rgb;
    Xgl_usgn32       min_size;

    if (max_color_table_size == maxColorTableSize) {
        return;
    }

    // Allocate the new color table
    if (max_color_table_size != 0) {
        new_color_table = new Xgl_color[max_color_table_size];
        new_rgb = new Xgli_rgb_ushort[max_color_table_size];
        if (new_color_table == NULL) {
	    XGLI_DI_ERROR(sysState, "di-1", XGL_CMAP, NULL, NULL);
            return;
        }
    }
    else {
        new_color_table = NULL;
        new_rgb = NULL;
    }

    // Copy the old colors in the new table
    // Note: is that required by XGL API ?
    min_size     = XGLI_MIN(max_color_table_size, maxColorTableSize);
    for (Xgl_usgn32 ivar=0; ivar<min_size; ivar++) {
        new_color_table[ivar] = colorTable[ivar];
        new_rgb[ivar] = rgb[ivar];
    }

    // Get rid of the old color table
    XGLI_DELETE_ARRAY(colorTable)
    XGLI_DELETE_ARRAY(rgb)

    colorTable = new_color_table;
    rgb = new_rgb;
    maxColorTableSize = max_color_table_size;
    if (colorTableSize > maxColorTableSize) {
        colorTableSize = maxColorTableSize;
    }
}

//
// Default color mapper and inverse mapper functions
//

/*
    INDEX_TO_INDEX
    --------------

    The mapping is done thru the XGL_WIN_RAS_PIXEL_MAPPING array
        pixel = XGL_WIN_RAS_PIXEL_MAPPING[Xgl_color.index]
        (we will assume 0 <= Xgl_color.index < XGL_CMAP_COLOR_TABLE_SIZE
         this means no clamping)
        (also the XGL_WIN_RAS_PIXEL_MAPPING is not checked for
         inconsistency)
*/

void xgli_map_index_to_index(Xgl_cmap    cmap,
                             Xgl_color*  in_color,
                             Xgl_usgn32* out_pixel,
                             Xgl_boolean use_pixel_mapping)
{
    XglCmap*         local_cmap = (XglCmap*)cmap;
    XglCmapDrawable* cmap_drawable = local_cmap->getCmapDrawable();

    if (use_pixel_mapping == FALSE || cmap_drawable == NULL) {
        *out_pixel = in_color->index;
    }
    else {
        *out_pixel = cmap_drawable->getPixelMapping()[in_color->index];
    }   
}

void xgli_inv_map_index_to_index(Xgl_cmap    cmap,
                                 Xgl_color*  out_color,
                                 Xgl_usgn32* in_pixel,
                                 Xgl_boolean use_pixel_mapping)
{
    XglCmap*     local_cmap = (XglCmap*)cmap;
    XglCmapDrawable* cmap_drawable = local_cmap->getCmapDrawable();
    Xgl_usgn32   color_table_size = local_cmap->getColorTableSize();

    if (use_pixel_mapping == FALSE || cmap_drawable == NULL) {
        out_color->index = *in_pixel;
    }
    else {
	Xgl_usgn32*  pixel_mapping = cmap_drawable->getPixelMapping();
	
        for (Xgl_usgn32 ivar=0; ivar<color_table_size; ivar++) {
            if (pixel_mapping[ivar] == *in_pixel) {
                out_color->index = ivar;
                break;
            }
        }
    }
    // Note: if in_pixel is invalid, we just don't change rgb_color
}

/*
    INDEX_TO_RGB
    ------------

    XGL defaults this function with a Cmap look-up followed
    by an X multichannel pixel reformating:

    Starting from Xgl_color.index
        Xgl_color.rgb = XGL_CMAP_COLOR_TABLE[Xgl_color.index]
        (we will assume 0 <= Xgl_color.index < XGL_CMAP_COLOR_TABLE_SIZE
         this means no clamping)
    then
        ir = (unsigned int)(  (NRED - EPSILON) * r)
        ig = (unsigned int)((NGREEN - EPSILON) * g)
        ib = (unsigned int)( (NBLUE - EPSILON) * b)
        (we will assume r, g and b are within [0.0, 1.0]
         this means no clamping)
    then
        pixel = ir << SRED | ig << SGREEN | ib << SBLUE
    then
        pixel = pixel | Xpixel;
        (with Xpixel the word that we must OR to get the correct
         X pixel)

    Note: all the operations above can be compacted in a cheaper
          pixelMapping array look-up
              pixel = pixelMapping[Xgl_color.index]
*/

// Note: the pixel mapping is not defined for the time being on
//       multi-channel pixels.
void xgli_map_index_to_rgb(Xgl_cmap    cmap,
                           Xgl_color*  in_color,
                           Xgl_usgn32* out_pixel,
                           Xgl_boolean )
{
    XglCmap*       local_cmap = (XglCmap*)cmap;
    Xgl_color_rgb* rgb_color;
    Xgl_usgn32     ir, ig, ib;

    rgb_color = &local_cmap->getColorTable()[in_color->index].rgb;

    ir = (unsigned int)(local_cmap->getScaleRed()   * rgb_color->r);
    ig = (unsigned int)(local_cmap->getScaleGreen() * rgb_color->g);
    ib = (unsigned int)(local_cmap->getScaleBlue()  * rgb_color->b);

    // TODO: we should OR the Xpixel with this.
    *out_pixel = ir << local_cmap->getShiftRed()   |
                 ig << local_cmap->getShiftGreen() |
                 ib << local_cmap->getShiftBlue();
}

// Note: the pixel mapping is not defined for the time being on
//       multi-channel pixels.
void xgli_inv_map_index_to_rgb(Xgl_cmap    cmap,
                               Xgl_color*  out_color,
                               Xgl_usgn32* in_pixel,
                               Xgl_boolean )
{
    XglCmap*       local_cmap = (XglCmap*)cmap;
    float          ir, ig, ib;
    Xgl_usgn32     index = 0;
    Xgl_color_rgb  rgb_color;
    Xgl_usgn32     color_table_size = local_cmap->getColorTableSize();
    Xgl_color*     color_table = local_cmap->getColorTable();
    float          distance, smallest_distance = 3;

    // TODO: we should remove the bits from Xpixel
    ir = ((*in_pixel) >> local_cmap->getShiftRed()) &
         ((1 << local_cmap->getNumBitsRed()) - 1);
    ig = ((*in_pixel) >> local_cmap->getShiftGreen()) &
         ((1 << local_cmap->getNumBitsGreen()) - 1);
    ib = ((*in_pixel) >> local_cmap->getShiftBlue()) &
         ((1 << local_cmap->getNumBitsBlue()) - 1);

    rgb_color.r = ir / (unsigned int)(local_cmap->getScaleRed());
    rgb_color.g = ig / (unsigned int)(local_cmap->getScaleGreen());
    rgb_color.b = ib / (unsigned int)(local_cmap->getScaleBlue());

    // TODO: what is a good distance ???
    for (Xgl_usgn32 ivar=0; ivar<color_table_size; ivar++) {
        distance = fabs(color_table[ivar].rgb.r - rgb_color.r) +
                   fabs(color_table[ivar].rgb.g - rgb_color.g) +
                   fabs(color_table[ivar].rgb.b - rgb_color.b);
        if (distance < smallest_distance) {
            smallest_distance = distance;
            index = ivar;
        }
    }
    out_color->index = index;
}

/*
    RGB_TO_INDEX
    ------------

    XGL defaults the function with a Color Cube calculation.

    Starting from Xgl_color.rgb

    PseudoColor, map evenly [0,1] rgb values to {0,...,N-1}
            ir = (unsigned int)((RSIZE - EPSILON) * r)
            ig = (unsigned int)((GSIZE - EPSILON) * g)
            ib = (unsigned int)((BSIZE - EPSILON) * b)
            (we will assume r,g and b are within [0.0, 1.0]
             this means no clamping of ir, ig and ib)
        then
            Index = ir + RSIZE( ig + GSIZE * ib)

    pixel = XGL_WIN_RAS_PIXEL_MAPPING[Index] which could up being
    pixel = Index + XGL_CMAP_OFFSET if XGL allocates a contiguous
            X colormap.
*/

void xgli_map_rgb_to_index(Xgl_cmap    cmap,
                           Xgl_color*  in_color,
                           Xgl_usgn32* out_pixel,
                           Xgl_boolean use_pixel_mapping)
{
    XglCmap*         local_cmap = (XglCmap*)cmap;
    Xgl_color_rgb*   rgb_color = &(in_color->rgb);
    XglCmapDrawable* cmap_drawable = local_cmap->getCmapDrawable();
    Xgl_usgn32       ir, ig, ib, index;

    // TODO: optimize by caching the substraction (in scale{Red,Green,Blue} ?)
    ir = (unsigned int)((local_cmap->getColorCubeRsize() - XGLI_SMALL_FLOAT)
                       * rgb_color->r);
    ig = (unsigned int)((local_cmap->getColorCubeGsize() - XGLI_SMALL_FLOAT)
                       * rgb_color->g);
    ib = (unsigned int)((local_cmap->getColorCubeBsize() - XGLI_SMALL_FLOAT)
                       * rgb_color->b);

    index = ir + local_cmap->getColorCubeRsize() *
           (ig + local_cmap->getColorCubeGsize() * ib);

    if (use_pixel_mapping == FALSE || cmap_drawable == NULL) {
        *out_pixel = index;
    }
    else {
        *out_pixel = cmap_drawable->getPixelMapping()[index];
    }   
}

void xgli_inv_map_rgb_to_index(Xgl_cmap    cmap,
                               Xgl_color*  out_color,
                               Xgl_usgn32* in_pixel,
                               Xgl_boolean use_pixel_mapping)
{
    XglCmap*          local_cmap = (XglCmap*)cmap;
    XglCmapDrawable*  cmap_drawable = local_cmap->getCmapDrawable();
    Xgl_usgn32        color_table_size = local_cmap->getColorTableSize();
    Xgl_usgn32        ir, ig, ib, index=0;

    if (use_pixel_mapping == FALSE || cmap_drawable == NULL) {
        index = *in_pixel;
    }
    else {
	Xgl_usgn32*       pixel_mapping = cmap_drawable->getPixelMapping();

        for (Xgl_usgn32 ivar=0; ivar<color_table_size; ivar++) {
            if (pixel_mapping[ivar] == *in_pixel) {
                index = ivar;
                break;
            }
        }
    }
    // Note: if in_pixel is invalid, we just use 0

    ib = index / (local_cmap->getColorCubeRsize() * 
                  local_cmap->getColorCubeGsize());
    index = index - ib * (local_cmap->getColorCubeRsize() * 
                          local_cmap->getColorCubeGsize());
    ig = index / local_cmap->getColorCubeRsize();
    ir = index - ig * local_cmap->getColorCubeRsize();

    // TODO: optimize by caching the substraction (in scale{Red,Green,Blue} ?)
    out_color->rgb.r = float(ir) / (local_cmap->getColorCubeRsize() - 1);
    out_color->rgb.g = float(ig) / (local_cmap->getColorCubeGsize() - 1);
    out_color->rgb.b = float(ib) / (local_cmap->getColorCubeBsize() - 1);
}

/*
    RGB_TO_RGB
    ----------
    XGL defaults this function with a repackaging from a floating point
    color to a multichannel X pixel (see XGL_CMAP_TYPE_INDEX_TO_RGB
    case above).

    Starting from Xgl_color.rgb, map evenly [0,1] rgb values to {0,...,N-1}
        ir = (unsigned int)((NRED   - EPSILON) * r)
        ig = (unsigned int)((NGREEN - EPSILON) * g)
        ib = (unsigned int)((NBLUE  - EPSILON) * b)
        (we will assume r,g and b are within [0.0, 1.0]
         this means no clamping)
    then
        pixel = ir << SRED | ig << SGREEN | ib << SBLUE
    then
        pixel = pixel | Xpixel;
        (with Xpixel the word that we must OR to get the correct
         X pixel)
*/

// Note: the pixel mapping is not defined for the time being on
//       multi-channel pixels.
void xgli_map_rgb_to_rgb(Xgl_cmap    cmap,
                         Xgl_color*  in_color,
                         Xgl_usgn32* out_pixel,
                         Xgl_boolean )
{
    XglCmap*         local_cmap = (XglCmap*)cmap;
    Xgl_usgn32       ir, ig, ib;

    ir = (unsigned int)(local_cmap->getScaleRed()   * in_color->rgb.r);
    ig = (unsigned int)(local_cmap->getScaleGreen() * in_color->rgb.g);
    ib = (unsigned int)(local_cmap->getScaleBlue()  * in_color->rgb.b);

    // TODO: we should OR the Xpixel with this.
    *out_pixel = ir << local_cmap->getShiftRed()   |
                 ig << local_cmap->getShiftGreen() |
                 ib << local_cmap->getShiftBlue();
}

// Note: the pixel mapping is not defined for the time being on
//       multi-channel pixels.
void xgli_inv_map_rgb_to_rgb(Xgl_cmap    cmap,
                             Xgl_color*  out_color,
                             Xgl_usgn32* in_pixel,
                             Xgl_boolean )
{
    XglCmap*         local_cmap = (XglCmap*)cmap;
    float            ir, ig, ib;

    // TODO: we should remove the bits from Xpixel
    ir = ((*in_pixel) >> local_cmap->getShiftRed()) &
         ((1 << local_cmap->getNumBitsRed()) - 1);
    ig = ((*in_pixel) >> local_cmap->getShiftGreen()) &
         ((1 << local_cmap->getNumBitsGreen()) - 1);
    ib = ((*in_pixel) >> local_cmap->getShiftBlue()) &
         ((1 << local_cmap->getNumBitsBlue()) - 1);

    out_color->rgb.r = ir / (unsigned int)(local_cmap->getScaleRed());
    out_color->rgb.g = ig / (unsigned int)(local_cmap->getScaleGreen());
    out_color->rgb.b = ib / (unsigned int)(local_cmap->getScaleBlue());
}


Xgl_usgn32 XglCmap::getPlaneMaskMask() const
{
    Xgl_usgn32 plane_mask_mask;


    // If Application manages X colormap
    if (name) {
        plane_mask_mask = (Xgl_usgn32)-1;
    }
    else {
        // If Memory Raster
        if (cmapDrawable == NULL) {
            // process the 4 cases of XGL_CMAP_TYPE
            if (type == XGL_CMAP_TYPE_INDEX_TO_INDEX) {
                plane_mask_mask = (Xgl_usgn32)-1;
            }
            else if (type == XGL_CMAP_TYPE_INDEX_TO_RGB) {
                plane_mask_mask =  ((1 <<numBitsRed)-1) << shiftRed |
                                   ((1 <<numBitsGreen)-1)<<shiftGreen| 
                                   ((1 <<numBitsBlue)-1) << shiftBlue;
            }
            else if (type == XGL_CMAP_TYPE_RGB_TO_INDEX) {
                Xgl_usgn32 value = colorCubeRsize * colorCubeGsize * colorCubeBsize;
                Xgl_usgn32 index = value;
                Xgl_usgn32 num_planes = 0;

                while (index>>=1)
                    num_planes++;

                if ((1<<num_planes) < value)
                    num_planes++;
                if (num_planes == 32) 
                    plane_mask_mask = Xgl_usgn32 (-1);
                else 
                    plane_mask_mask = (1<<num_planes) - 1;
                
            }
            else if (type == XGL_CMAP_TYPE_RGB_TO_RGB) {
                plane_mask_mask = ((1 <<numBitsRed)-1) << shiftRed |
                                   ((1 <<numBitsGreen)-1)<<shiftGreen| 
                                   ((1 <<numBitsBlue)-1) << shiftBlue;

            }
        }
        else { // Window Raster
            // Process the 4 cases of XGL_CMAP_TYPE
            if (type == XGL_CMAP_TYPE_INDEX_TO_INDEX) {
                plane_mask_mask = cmapDrawable->getPlaneMask();
            }
            else if (type == XGL_CMAP_TYPE_INDEX_TO_RGB) {
                plane_mask_mask = ((1 <<numBitsRed)-1) << shiftRed |
                                   ((1 <<numBitsGreen)-1)<<shiftGreen| 
                                   ((1 <<numBitsBlue)-1) << shiftBlue;

            }
            else if (type == XGL_CMAP_TYPE_RGB_TO_INDEX) {
                plane_mask_mask = cmapDrawable->getPlaneMask();
            }
            else if (type == XGL_CMAP_TYPE_RGB_TO_RGB) {
                plane_mask_mask = ((1 <<numBitsRed)-1) << shiftRed |
                                   ((1 <<numBitsGreen)-1)<<shiftGreen| 
                                   ((1 <<numBitsBlue)-1) << shiftBlue;            }
        }
    }

    return plane_mask_mask;
}

