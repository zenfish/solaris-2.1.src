#ifndef lint
/* static char     sccsid[] = "@(#)@(#)diagscrnprnt.h 1.2 91/11/22 Copyright 1987-1990 Sun Microsystems Inc.";		*/
#endif /*not lint*/

#include <stdio.h>
#include <stdlib.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>

typedef struct image_t {      /* Description of rasterfile image. */
  int type ;                  /* Type of image. */
  int width ;                 /* Width in pixels. */
  int height ;                /* Height in pixels. */
  int depth ;                 /* Depth of image. */
  int cmaptype ;              /* Colormap type. */
  int cmapused ;              /* Number of entries used in colormap. */
  int bitmap_pad ;            /* 8, 16, 32 either XY or ZPixmap. */
  int bytes_per_line ;        /* Accelerator to the next image line. */
  unsigned char *red ;        /* Red colormap entries. */
  unsigned char *green ;      /* Green colormap entries. */
  unsigned char *blue ;       /* Blue colormap entries. */
  unsigned char *data ;       /* Image data. */
} image_t ;

extern image_t *dither8to1();
extern image_t *new_image();
extern unsigned int tone_scale_adjust();
extern void left_to_right();
extern void right_to_left();
extern void init_pad();
extern void set_current_pad();
extern int pad_value();
extern int linelen();

#define  LINELEN(w, d)       (((((w) * (d)) + (RASTPAD-1)) >> 3) &~ 1)

#define	 RASTPAD(d)	(d < 17 ? 16 : d) /* Rasterfile rows padded to 16 */
					  /* bits if image is 1 or 8 bit, */
					  /* otherwise, no padding.       */
