/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_GSBUFF_H
#define _XGLI_GSBUFF_H

#pragma ident	"@(#)GsBuff.h	1.13	92/10/23 SMI"	/* SOURCE	*/

/*
 * Data structures, macros and constants used by the buffer management
 *  routines.
 */

#include "xgli/Drawable.h"
#include "xgli/Cmap.h"

//
// Number of blocks in a buffer
//
#define NUM_BLOCKS 2

//
// Number of blocks to allocate for buffer to hold 
// clipping/viewport info in POST_BUF
//
#define NUM_CLIP_BLOCKS 1

//
// Number of bytes in a block
//
#define BLOCK_SIZE 1024

//
// Shared memory pointer type
//
typedef short Shmem_t;

//
// Number of bytes in a buffer word
//
#define WORD_SIZE sizeof (Shmem_t)

//
// Number of clip rectangles that can be stored in a context block
//
#define XGLI_MAX_CLIPRECTS 40


//
// Constants used by routines
//

//
// XGLI_GPSI_POST
//
#define FREE_BLOCKS 0  // Free blocks with post
#define KEEP_BLOCKS 1  // Keep posted blocks

//
// Values for Gpsi_info.flags field
//
#define INIT_VIEWPORT 0x0001
#define THREE_D_CTX   0x0002

typedef struct
{
  //
  // Used by gp control routines
  //
  int          ioctl_fd;
  char         minordev;
  Shmem_t     *shmem_base;
  unsigned int shmem_offset;
  int          cg_index;

  //
  // Buffer management
  //
  Shmem_t*     current_ptr;       // Next free position in GS buffer.
  Shmem_t*     current_empty_ptr; // Current address of empty GS buffer.
  int          bytes_left;        // Takes into account needed space for 
			          //   EOCL and bitvec.
  unsigned int bitvec;
  short        hw_context;        // Current GPSI hw context block.
  void*        last_xgl_ctx;      // Multiple XGL contexts per GS hw context.

  //
  // Raster & geometry info
  //
  XglRasterWin*    ras;                 // Raster object
  XglDrawable*     drawable;            // DGA object
  Xgl_boolean      is24bit;		// TRUE if 24bit visual
  Xgl_color_type   ras_colormap_type; 	// Raster color type
  Xgl_color        current_hw_color;    // Current color loaded in HW.
  XglCmap*         cmap;                // Color map object
  int              clip_id;
  int              x, y;                // Old window position on screen

  //
  // Viewport scale & offset
  //
  float        xscale, xoffset;
  float        yscale, yoffset;
  float        zscale, zoffset;

  //
  // Misc info
  //
  unsigned short flags;       // THREE_D_CTX, INIT_VIEWPORT
  Shmem_t     *mem_posn;      // Holds last memory position used in
                              //  a GS buffer - used for vector chaining.
  Shmem_t     *smem_posn;     // Holds last memory position used in
                              //  a GS buffer - used for shaded vector chaining.
} Gpsi_dev_info;

//
// Since this is used almost everywhere, the prototype is defined.
//
extern void xgli_gs_gpsi_post_buf(Gpsi_dev_info*, short);

#endif  /* _XGLI_GSBUFF_H */
