/*      @(#)vglib.h 1.7 90/01/09 Copyr 1988 Sun Microsystems, Inc */

#ifndef _vglib_h  
#define _vglib_h
#include <rpc/types.h>		/* for bool_t and TRUE/FALSE */
#include <nmw/nmwdefs.h>        /* to shut lint up */

#ifndef DIVIUP
#define DIVIUP(x,y) (((x)/(y)) + (((x)%(y))?1 : 0)) /* divide & roundup */
#endif

/* 
 * Device Flags
 */
typedef u_char vglib_dev_flags;

#define VGLIB_625RES     0x20	/* use 625 (vs. 525) line resolution */
#define VGLIB_INTERLACE  0x40	/* use interlace (vs. non-interlace) mode */
#define VGLIB_NINTERLACE 0x1	/* use non-interlace mode */
#define VGLIB_DBL_FREQ	  0x2	/* use double frequency mode */
#define VGLIB_ILEAVE_FR  0x4	/* use interleaved field repeat mode */

struct vglib_dev_info {
	u_short dev_height;
	u_short dev_width;
	bool_t can_grab;
};
typedef struct vglib_dev_info vglib_dev_info;

enum vglib_result {
	VGLIB_OK = 112,
	VGLIB_BAD_INPUT = 112 + 1,
	VGLIB_UNINITIALIZED = 112 + 2,
	VGLIB_DEV_OPEN_ERR = 112 + 3,
	VGLIB_DEV_UNMAPPED = 112 + 4,
	VGLIB_MALLOC_ERR = 112 + 5,
	VGLIB_BAD_IMG_FILE = 112 + 6,
	VGLIB_BAD_IMG_TYPE = 112 + 7,
	VGLIB_FILE_OPEN_ERR = 112 + 8,
	VGLIB_FILE_READ_ERR = 112 + 9,
	VGLIB_FILE_WRITE_ERR = 112 + 10,
	VGLIB_FILE_EXISTS = 112 + 11,
	VGLIB_UNKNOWN_RESULT = 112 + 12,
	VGLIB_INTERNAL_ERR = 1661,
	VGLIB_RPC_ERR = 1818,
};
typedef enum vglib_result vglib_result;

enum vglib_imgtype {
	VGLIB_IMG_RGB888 = 20,
	VGLIB_IMG_RGB555 = 20 + 1,
	VGLIB_IMG_CLUT8 = 20 + 2,
	VGLIB_IMG_CLUT7 = 20 + 3,
	VGLIB_IMG_CLUT4 = 20 + 4,
	VGLIB_IMG_RL7 = 20 + 5,
	VGLIB_IMG_RL3 = 20 + 6,
	VGLIB_IMG_YUV = 20 + 7,
	VGLIB_IMG_DYUV = 20 + 8,
	VGLIB_IMG_RGB8 = 20 + 9,
};
typedef enum vglib_imgtype vglib_imgtype;

enum vglib_color {
	VGLIB_BLACK = 220,
	VGLIB_DRED = 220 + 1,
	VGLIB_DGREEN = 220 + 2,
	VGLIB_DYELLOW = 220 + 3,
	VGLIB_DBLUE = 220 + 4,
	VGLIB_DMAGENTA = 220 + 5,
	VGLIB_DCYAN = 220 + 6,
	VGLIB_GREY1 = 220 + 7,
	VGLIB_GREY2 = 220 + 8,
	VGLIB_LRED = 220 + 9,
	VGLIB_LGREEN = 220 + 10,
	VGLIB_LYELLOW = 220 + 11,
	VGLIB_LBLUE = 220 + 12,
	VGLIB_LMAGENTA = 220 + 13,
	VGLIB_LCYAN = 220 + 14,
	VGLIB_WHITE = 220 + 15,
};
typedef enum vglib_color vglib_color;

enum vglib_model {
	VGLIB_IMG_MRGB = 81,
	VGLIB_IMG_MCIE = 81 + 1,
	VGLIB_IMG_MGRY = 81 + 2,
	VGLIB_IMG_MRGBA = 81 + 3,
	VGLIB_IMG_MHSB = 81 + 4,
	VGLIB_IMG_MCMY = 81 + 5,
	VGLIB_IMG_MYUV = 81 + 6,
	VGLIB_IMG_MBIN = 81 + 7,
};
typedef enum vglib_model vglib_model;

struct vglib_img_props {
	u_short height;
	u_short width;
	u_short depth;
	u_short aspect_x;
	u_short aspect_y;
	u_long img_len;
	vglib_model model;
	vglib_imgtype itype;
	struct {
		u_short	clr_tab_off;
		u_short	clr_tab_len;
	} clut;
	struct {
		u_short yuv_tab_len;
		u_short yuv_start[3];
 	} dyuv;
};
typedef struct vglib_img_props vglib_img_props;

enum vglib_curpat {
	VGLIB_RT_ARROW = 545,
	VGLIB_LT_ARROW = 545 + 1,
	VGLIB_UP_ARROW = 545 + 2,
	VGLIB_DN_ARROW = 545 + 3,
	VGLIB_RUD_ARROW = 545 + 4,
	VGLIB_LUD_ARROW = 545 + 5,
	VGLIB_RDD_ARROW = 545 + 6,
	VGLIB_LDD_ARROW = 545 + 7,
	VGLIB_BOX_CUR = 545 + 8,
	VGLIB_CIRCLE_CUR = 545 + 9,
	VGLIB_POINT_CUR = 545 + 10,
	VGLIB_CROSS_CUR = 545 + 11,
	VGLIB_CUSTOM_CUR = 545 + 12,
};
typedef enum vglib_curpat vglib_curpat;

struct vglib_cursor_def {
	u_char pixwidth;
	u_char pixheight;
	u_char hot_x;
	u_char hot_y;
	struct {
		u_int data_len;
		u_char *data_val;
	} data;
};
typedef struct vglib_cursor_def vglib_cursor_def;

struct vglib_rbox {
	bool_t visible;
	vglib_color color;
	u_short x1;
	u_short y1;
	u_short x2;
	u_short y2;
};
typedef struct vglib_rbox vglib_rbox;

/*
 * Device Dependent Function Declarations:
 */
vglib_result vglib_open_device();
vglib_result vglib_reset_device();
vglib_result vglib_clear_device();
vglib_result vglib_close_device();
vglib_result vglib_query_device();

vglib_result vglib_init_cursor();
vglib_result vglib_show_cursor();
vglib_result vglib_hide_cursor();
vglib_result vglib_move_cursor();
vglib_result vglib_set_cursor_color();
vglib_result vglib_set_cursor_pattern();

vglib_result vglib_init_rbox();
vglib_result vglib_show_rbox();
vglib_result vglib_hide_rbox();
vglib_result vglib_move_rbox();
vglib_result vglib_resize_rbox();
vglib_result vglib_set_rbox_color();

vglib_result vglib_load();
vglib_result vglib_save();
vglib_result vglib_grab();
vglib_result vglib_snap();
vglib_result vglib_copy();
vglib_result vglib_clear();
vglib_result vglib_rotate();
vglib_result vglib_scale();
#endif _vglib_h
