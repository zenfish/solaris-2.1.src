#ident "@(#)rasterfile.c	24.11 92/09/16 LIBCSCRIPT SMI"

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
 * ras_dump(raster, psfile, colormap)	-- dump image to rasterfile
 * ras_load(psfile, colormap)	-- load image from rasterfile
 */

#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>  

#include <fcntl.h>
#include <sys/errno.h>
#include <sys/ioctl.h>
#include <signal.h>
#include <sys/time.h>

#include <NeWS/psio.h>
#include <graphics/shapes.h>
#include <graphics/sh_clrlst.h>
#include "rasterfile.h"
#include "sh_access.h"
#include "cv_common.h"	

#ifdef LITTLEENDIAN
/*
 * Macros for processing rasterfiles on little endian machines.  The expected
 * rasterfile format on any machine is the Sun rasterfile format in big endian
 * data order.  These macros are used to read rasterfiles on little endian
 * machines to convert them to an order that can be displayed correctly.  The
 * macros also get used to write rasterfiles on little endian machines, so the
 * result is in "appropriate" big endian order. NOTE that if filters or
 * encoding are used, all bets are off here.  The file will probably read
 * without error but will be a surprise when displayed.
 */
#define LONGSIZE	4	/* assume 4 bytes in a long */
#define SHORTSIZE	2	/* assume 2 bytes in a short */

extern unsigned char ReverseBitsInByte[];
/*
 * Byte-swap an array of longs (this means reverse the bytes in each long).
 * Note that size of the array (in bytes) must be an integral number of longs.
 */
#define LONGSWAP(ip, size) {				\
    register int i;					\
    register unsigned char *tmp;			\
    register unsigned long *px;				\
							\
    if (!((size) % LONGSIZE)) {				\
	tmp = (unsigned char *) (ip);			\
    	for (i=(size)/LONGSIZE; i>0; i--) {		\
		px  = (unsigned long *) tmp;		\
		*px = ( (*px << 24) | 			\
			((*px & 0x0000ff00) << 8) |	\
			((*px & 0x00ff0000) >> 8) | 	\
			(*px >> 24) );			\
		tmp += 4;				\
    	}						\
    } else  						\
	return-1;				\
}
/*
 * Bit-swap each byte in an array of bytes. Note that size (in bytes) must be
 * an integral number of shorts.
 * 
 * Little endian machines are byte-swapped within a short compared to big endian
 * machines; frame buffers based on little endian machines are bit- reversed.
 * Raster data in a monochrome rasterfile was written as shorts, so we
 * byte-swap the shorts and then bit-swap each byte to achieve the effect of
 * bit-reversing each short.  The bytes were swapped when the data was read
 * into the buffer, however, so just bit-swap each byte to get the bits
 * reversed for the frame buffer.
 */
#define BITSWAP(ip, size) {				\
    register int i;					\
    register unsigned char *px;				\
							\
    if (!((size) % SHORTSIZE)) {			\
	px = (unsigned char *) (ip);			\
        i = (size) + 1;					\
        while(--i) {					\
	    *px = ReverseBitsInByte[*px];		\
	    ++px;					\
        } 						\
    }							\
}
#endif

static RASTER
create_memory_raster(width, height, depth)
{
    COORD_2D   dim;
    register RASTER ret = (RASTER) Temp_Raster(RAS_MEMORY, 0);

    (void) Get_Error(); /* clear any error state. */
    Set_Raster(ret, RAS_DIM, Coord_2D(&dim, width, height));
    Set_Raster(ret, RAS_DEPTH, depth);
    if (Get_Error()) {
	Destroy_Raster(ret);
	return (RASTER) 0;
    }
    return ret;
}

/*
 * Dump a raster to the specified stream.
 */
int
ras_dump(input_ras, output, colormap)
    RASTER      input_ras;
    PSFILE      *output;
    COLORLIST   *colormap;
{
    register RASTER	copy_ras = 0;
    register CONTEXT	ctx;
    int         type = RT_BYTE_ENCODED;
    int         unencoded_length;
    struct rasterfile rh;
    POINT_2D   pt;

#ifdef DEBUG
    int         fsize;
#endif

    /* raster must have it's origin at 0, 0 */
    if (input_ras->RAS_ORG.x != 0) {
	ctx = cv_the_scratch_context();
	copy_ras = create_memory_raster(input_ras->RAS_DIM.x,
					input_ras->RAS_DIM.y,
					input_ras->RAS_DEPTH);
	if (copy_ras == 0)
	    return -1;
	Set_Context(ctx, CTX_RASTER, copy_ras);
	if (Get_Context(ctx, CTX_PATH) != 0)
	    Clear_Path(Get_Context(ctx, CTX_PATH), PATH_RESET);
	Set_Context(ctx, CTX_RASTER_PEN, Point_I2D(&pt, 0, 0));
	Display_Raster(input_ras, ctx, (RASTER) NULL);
    }
    else
	copy_ras = input_ras;

    rh.ras_magic = RAS_MAGIC;
    rh.ras_width = copy_ras->RAS_DIM.x;
    rh.ras_height = copy_ras->RAS_DIM.y;
    rh.ras_depth = copy_ras->RAS_DEPTH;
    unencoded_length = ((copy_ras->RAS_DIM.x * copy_ras->RAS_DEPTH + 15)
			>> 4 << 1) * copy_ras->RAS_DIM.y;
    rh.ras_length = encoded_length(copy_ras);
    if (unencoded_length <= rh.ras_length) {
	type = RT_STANDARD;
	rh.ras_length = unencoded_length;
    }
    rh.ras_type = type;
    if (colormap == 0 || colormap->length <= 2) {
	rh.ras_maptype = RMT_NONE;
	rh.ras_maplength = 0;
    }
    else {
	rh.ras_maptype = RMT_EQUAL_RGB;
	rh.ras_maplength = colormap->length * 3;
    }
    (void)ras_dump_header(output, &rh, colormap);

#ifdef DEBUG
    psio_flush(output);
    fsize = lseek(psio_fileno(output), 0, 1);
#endif

    if (type == RT_BYTE_ENCODED)
	write_encoded(copy_ras, output);
    else
	write_standard(copy_ras, output);

    psio_flush(output);

#ifdef DEBUG
    fsize = lseek(psio_fileno(output), 0, 1) - fsize;
    if ( fsize != rh.ras_length && 
	 !((fsize == 0) && (errno == ESPIPE)) ){
	write(2, "Raster write error\n", 19);
	abort(1);
    }
#endif

    if (copy_ras != input_ras)
	Set_Context(ctx, CTX_RASTER, cv_the_empty_raster());
    return 0;
}

/*
 * Dump the header to the specified stream.
 */
static int
ras_dump_header(output, rh, colormap)
    PSFILE     *output;
    register struct rasterfile *rh;
    register COLORLIST *colormap;
{

#ifdef LITTLEENDIAN
    /*
     * See notes near macro definitions for details. Because the rasterfile
     * struct is still used here, convert it back to the way we found it after
     * writing it out.
     */
    LONGSWAP(rh, sizeof(*rh));
#endif

    if (psio_write((unsigned char *) rh, sizeof(*rh), 1, output) != 1) {

#ifdef LITTLEENDIAN
	LONGSWAP(rh, sizeof(*rh));
#endif

	return -1;
    }

#ifdef LITTLEENDIAN
    else {
	LONGSWAP(rh, sizeof(*rh));
    }
#endif

    if (rh->ras_maptype == RMT_EQUAL_RGB
	    && colormap != 0) {
	register    i;
	assert(colormap != 0);
	assert(colormap->length * 3 == rh->ras_maplength);
	for (i = 0; i < colormap->length; i++)
	    psio_putc(colormap->color[i].red, output);
	for (i = 0; i < colormap->length; i++)
	    psio_putc(colormap->color[i].green, output);
	for (i = 0; i < colormap->length; i++)
	    psio_putc(colormap->color[i].blue, output);
    }
    return 0;
}

/*
 * Load the color map from the specified stream.
 */
static int
ras_load_colormap(input, rh, colormap)
    PSFILE     *input;
    register struct rasterfile *rh;
    register COLORLIST **colormap;
{
    static COLORLIST *tempcmap;
    static      tempsize;
    if (colormap == 0) {
	/*
	 * The client is assuming that it already has the correct color map.
	 * we don't use fseek in case input is a pipe.
	 */
	register int bytes_to_discard = rh->ras_maplength;
	while (bytes_to_discard--) {
	    (void) psio_getc(input);
	}
	return 0;
    }
    if (rh->ras_maptype == RMT_NONE) {
	*colormap = 0;
	return 0;
    }
    if (rh->ras_maplength > tempsize * 3) {
	if (tempcmap)
	    qfree((char *)tempcmap);
	tempsize = rh->ras_maplength / 3;
	tempcmap = (COLORLIST *) palloc(NO_POOL, COLORLIST_SIZE(tempsize));
    }
    tempcmap->length = rh->ras_maplength / 3;
    {
	register    i;
	for (i = 0; i < tempcmap->length; i++)
	    tempcmap->color[i].red = psio_getc(input);
	for (i = 0; i < tempcmap->length; i++)
	    tempcmap->color[i].green = psio_getc(input);
	for (i = 0; i < tempcmap->length; i++)
	    tempcmap->color[i].blue = psio_getc(input);
    }
    *colormap = tempcmap;
    return 0;
}


/*
 * Load a raster from the specified stream.
 */
RASTER
ras_load(input, colormap)
    PSFILE     *input;
    COLORLIST **colormap;
{
    struct rasterfile rh;
    register RASTER result;

    {
	register    c;
	while ((c = psio_getc(input)) != EOF && (c == ' ' || c == '\n' || c == '\t'));
	psio_ungetc(c, input);
    }
    if (psio_read((unsigned char *) &rh, sizeof(rh), 1, input) != 1)
	return 0;

#ifdef LITTLEENDIAN
    LONGSWAP(&rh, sizeof(rh));
#endif

    if (rh.ras_magic != RAS_MAGIC)
	return 0;
    if (ras_load_colormap(input, &rh, colormap) < 0)
	return 0;
    result = create_memory_raster(rh.ras_width, rh.ras_height,
				  rh.ras_depth == 24 ? 32 : rh.ras_depth);
    if (result == 0)
	return (RASTER) 1;		/* cause VMerror */
    if (rh.ras_type == RT_BYTE_ENCODED)
	read_encoded(result, input, rh.ras_depth);
    else
	read_standard(result, input, rh.ras_depth);
    return result;
}


/*
 * The "run-length encoding" is defined as:
 * 
 * <byte><byte>...<ESC><0>...<byte><ESC><count><byte>...
 * 
 * where the same definition of <count> applies.  One- or two-character sequences
 * are left unencoded; three-or-more character sequences are encoded as
 * <ESC><count><byte>.  <ESC> is one special character code, not necessarily
 * the ASCII character ESC.  Each single <ESC> in the input data stream is
 * encoded as <ESC><0>, because the <count> in this scheme can never be 0
 * (actual count can never be 1).
 */

#define BUF_SIZ		1024
#define ESCAPE		((unsigned char) '\200')

/* Calculate the number of bytes needed to run length encode ras */
static int
encoded_length(ras)
    register RASTER ras;
{
    short       width = (ras->RAS_DIM.x * ras->RAS_DEPTH + 15) >> 4 << 1;
    register    y;
    register    prevc = -1;
    register    prevcount = 0;
    register    count = 0;
    register    thiscount;
    for (y = 0; y < ras->RAS_DIM.y; y++) {
	register unsigned char *data = ras_rowaddr(ras, y)
	+ ras_xoffset(ras, 0);
	register unsigned char *datalimit = data + width;
	while (data < datalimit) {
	    register    thisc = *data++;
	    if (thisc == prevc)
		prevcount++;
	    else {
		while (prevcount > 0) {
		    thiscount = prevcount;
		    if (thiscount > 256)
			thiscount = 256;
		    if (prevc == ESCAPE || thiscount >= 3) {
			count += 2;
			if (thiscount >= 2)
			    count++;
			prevcount -= thiscount;
		    }
		    else {
			while (--thiscount >= 0)
			    count++;
			break;
		    }
		}
		prevc = thisc;
		prevcount = 1;
	    }
	}
    }
    while (prevcount > 0) {
	thiscount = prevcount;
	if (thiscount > 256)
	    thiscount = 256;
	if (prevc == ESCAPE || thiscount >= 3) {
	    count += 2;
	    if (thiscount >= 2)
		count++;
	    prevcount -= thiscount;
	}
	else {
	    while (--thiscount >= 0)
		count++;
	    break;
	}
    }
    return count;
}

static int
write_encoded(ras, f)
    register RASTER ras;
    register PSFILE *f;
{
    short       width = (ras->RAS_DIM.x * ras->RAS_DEPTH + 15) >> 4 << 1;
    register    y;
    register    prevc = -1;
    register    prevcount = 0;
    register    thiscount;
    for (y = 0; y < ras->RAS_DIM.y; y++) {
	register unsigned char *data = ras_rowaddr(ras, y)
	+ ras_xoffset(ras, 0);
	register unsigned char *datalimit = data + width;
	while (data < datalimit) {
	    register    thisc = *data++;
	    if (thisc == prevc)
		prevcount++;
	    else {
		while (prevcount > 0) {
		    thiscount = prevcount;
		    if (thiscount > 256)
			thiscount = 256;
		    if (prevc == ESCAPE || thiscount >= 3) {
			psio_putc(ESCAPE, f);
			psio_putc((unsigned char)(thiscount - 1), f);
			if (thiscount >= 2)
			    psio_putc((unsigned char)(prevc), f);
			prevcount -= thiscount;
		    }
		    else {
			while (--thiscount >= 0)
			    psio_putc((unsigned char)(prevc), f);
			break;
		    }
		}
		prevc = thisc;
		prevcount = 1;
	    }
	}
    }
    while (prevcount > 0) {
	thiscount = prevcount;
	if (thiscount > 256)
	    thiscount = 256;
	if (prevc == ESCAPE || thiscount >= 3) {
	    psio_putc(ESCAPE, f);
	    psio_putc((unsigned char)(thiscount - 1), f);
	    if (thiscount >= 2)
		psio_putc((unsigned char)(prevc), f);
	    prevcount -= thiscount;
	}
	else {
	    while (--thiscount >= 0)
		psio_putc((unsigned char)(prevc), f);
	    break;
	}
    }
}

static int
read_encoded(ras, f, true_depth)
    register RASTER ras;
    register PSFILE *f;
{
    short       width = (ras->RAS_DIM.x * ras->RAS_DEPTH + 15) >> 4 << 1;
    register    y;
    register    prevc = -1;
    register    prevcount = 0;
    for (y = 0; y < ras->RAS_DIM.y; y++) {
	register unsigned char *data = ras_rowaddr(ras, y)
	+ ras_xoffset(ras, 0);
	register unsigned char *datalimit = data + width;
	if (true_depth == 24) {
	    assert(ras->RAS_DEPTH == 32);
	    while (data < datalimit) {
		if (--prevcount < 0) {
		    prevc = psio_getc(f);
		    if (prevc == EOF)
			return;
		    if (prevc == ESCAPE) {
			prevcount = psio_getc(f);
			if (prevcount >= 1)
			    prevc = psio_getc(f);
		    }
		}
		if (((int) data & 3) == 0)
		    *data++ = 0;/* insert pad byte */
		*data++ = prevc;
	    }
	} else {
	    while (data < datalimit) {
		if (--prevcount < 0) {
		    prevc = psio_getc(f);
		    if (prevc == EOF)
			return;
		    if (prevc == ESCAPE) {
			prevcount = psio_getc(f);
			if (prevcount >= 1)
			    prevc = psio_getc(f);
		    }
		}
		*data++ = prevc;
	    }
	}
    }
}

static int
write_standard(ras, f)
    register RASTER ras;
    register PSFILE *f;
{
    short       width = (ras->RAS_DIM.x * ras->RAS_DEPTH + 15) >> 4 << 1;
    register    y;
    for (y = 0; y < ras->RAS_DIM.y; y++) {
	register unsigned char *data = ras_rowaddr(ras, y)
	+ ras_xoffset(ras, 0);
	register unsigned char *datalimit = data + width;
	while (data < datalimit)
	    psio_putc(*data++, f);
    }
}

static int
read_standard(ras, f, true_depth)
    register RASTER ras;
    register PSFILE *f;
{
    short       width = (ras->RAS_DIM.x * ras->RAS_DEPTH + 15) >> 4 << 1;
    register    y;
#ifdef LITTLEENDIAN
    short       mirror = ras->RAS_DEPTH >> 1;
#endif
    for (y = 0; y < ras->RAS_DIM.y; y++) {
	register unsigned char *data = ras_rowaddr(ras, y)
	+ ras_xoffset(ras, 0);
	register unsigned char *datalimit = data + width;
	if (true_depth == 24) {
	    assert(ras->RAS_DEPTH == 32);
	    while (data < datalimit) {
		/* expand 24 to 32 bits by padding the K field with 0 */
		*data++ = 0;
		*data++ = psio_getc(f);
		*data++ = psio_getc(f);
		*data++ = psio_getc(f);
	    }
	    /* rasterfiles with odd number of columns have a pad byte
	       at the end of row to get even number of bytes per row.
	       Skip this byte */
	    if (((int) ras->RAS_DIM.x & 1) != 0)
		psio_getc(f); 
		
	} else {
#ifdef LITTLEENDIAN
	    if (mirror) {
#endif
		while (data < datalimit)
		    *data++ = psio_getc(f);
#ifdef LITTLEENDIAN
	    } else {
		while (data < datalimit)
		    *data++ = ReverseBitsInByte[psio_getc(f)];
	    }
#endif
	}
    }
}
