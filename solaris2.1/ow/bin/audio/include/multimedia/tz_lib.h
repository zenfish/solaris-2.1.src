/*      @(#)tz_lib.h 1.10 89/04/18 Copyr 1988 Sun Microsystems, Inc */


#ifndef _tz_lib_h
#define _tz_lib_h
/**
 *   Name: 	tz_lib.h
 * 
 *   Description:
 *      Header file for clients of the (Primagraphics) Topaz library.
 *   Defines implementation specific information useful for higher level
 *   functions built upon the Topaz library functions.
 **/
#include <sys/types.h>


/*
 *  Macros
 */
#ifndef DIVIUP
#define DIVIUP(x,y) (((x)/(y)) + (((x)%(y))?1 : 0)) /* divide & roundup */
#endif
#ifndef MIN
#define MIN(a,b) (((a)<(b))?(a):(b))
#endif
#ifndef MAX
#define MAX(a,b) (((a)>(b))?(a):(b))
#endif

/*
 *  Variables that are set at initialization time.
 */
u_int	  TZ_MEM_BASE;
int	  TZ_HEIGHT;

/*
 *  Useful Definitions
 */
#define	TZ_WIDTH	768
#define	TZ_NTSC_HEIGHT	486
#define	TZ_PAL_HEIGHT	576
#define	TZ_525_RES	0
#define	TZ_625_RES	1

#define	TZ_OK			-121	/* successful completion of operation */
#define	TZ_BAD_INPUT		-122	/* supplied bad input parameters */
#define	TZ_UNINITIALIZED 	-123	/* library isn't in initialized state */
#define	TZ_DEV_OPEN_ERR		-124	/* couldn't open vme bus */
#define	TZ_DEV_UNMAPPED		-125	/* device isn't/wasn't mapped in */
#define	TZ_MALLOC_ERR		-126	/* couldn't malloc chunk of memory */
#define	TZ_MEM_READ_ERR		-127	/* memory read error */
#define	TZ_MEM_WRITE_ERR	-128	/* memory write error */
#define	TZ_DEV_UNMAP_ERR	-129	/* error in unmapping device */

typedef enum {
    TZ_525_MODE,
    TZ_625_MODE,
} tz_display_mode;


#define TZ_CURSOR_OVERLAY 0     /* defined plane for drawing cursors */
				/* can or cannot be used by applications */ 
/*
 * TZ_OVL_NPIX          = number of pixels stored per 32-bit overlay word
 * TZ_OVL_LWIDTH(w)     = number of long words need to store <w> pixels
 */
#define TZ_OVL_NPIX            4	    
#define TZ_OVL_LWIDTH(w)       DIVIUP(w, TZ_OVL_NPIX)

#define ADJUST_X(x) MIN(x,TZ_WIDTH-1)

#ifdef DISPLAY_BUG
#define ADJUST_Y(y) MIN(MAX(y,1),TZ_HEIGHT-2)
#else
#define ADJUST_Y(y) MIN(y,TZ_HEIGHT-1)
#endif

/*
 * Public Function Definitions:
 */
int         tz_init(), tz_clear_mem(), tz_reset(), tz_init_creg(); 
int         tz_read888(), tz_read8(), tz_load888(), tz_load8();
int         tz_lnlut(), tz_rgblut(), tz_set_lutval(), tz_showmap();
int         tz_read_rgblut(), tz_open(), tz_const_lut();
int         tz_line(), tz_box(), tz_acq(), tz_grab(), tz_freeze();
int         tz_ovl_color(),tz_ovl_enable(),tz_ovl_disable();
int         tz_ovl_line(), tz_ovl_box(), tz_clear_ovl();
int         tz_ovl_xor_hline(), tz_ovl_xor_vline(), tz_close();
int         tz_scale_8(), tz_scale_888(), tz_rot90_8(), tz_rot90_888();
u_long	    *tz_ovl_address();

#endif /* !_tz_lib_h */
