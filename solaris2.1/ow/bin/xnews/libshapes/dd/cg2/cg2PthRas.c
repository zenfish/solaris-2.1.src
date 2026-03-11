#ident	"@(#)pathRas.c	23.8 91/07/07 LIBSHAPES/DD SMI"


#ident	"@(#)shapes.h	23.3 91/07/07 LIBSHAPES/INCLUDE/DI SMI"


#ident	"@(#)sh_main.h	23.11 91/07/07 LIBSHAPES/INCLUDE SMI"


#ident	"@(#)config.h	23.7 91/08/20 LIBSHAPES/INCLUDE SMI"






typedef long	Sgn32;
typedef short	Sgn16;
typedef char	Sgn8;
typedef unsigned long	Unsgn32;
typedef unsigned short	Unsgn16;
typedef unsigned char	Unsgn8;


#ident	"@(#)alloca.h	1.1	91/10/03 SMI"

typedef unsigned int	OBJ_KEY;
typedef struct class_PATH *PATH;
typedef struct class_PAT *PATTERN;
typedef struct class_CMAP *CMAP;
typedef struct class_CURSER *CURSER;
typedef struct class_CTX *CONTEXT;
typedef struct class_TRANS *TRANSFORM;
typedef struct class_RAS *RASTER;
typedef struct class_SHAPE *SHAPE;
typedef struct class_SCR *SCREEN;
typedef struct class_HALFTN *HALFTN;
typedef struct class_ET *ET;
typedef struct class_CT *CT;
typedef struct class_WID *WID;
typedef struct sh_mpg *MPG;
typedef struct wid_table *WID_TABLE;
typedef struct visual_info *VISUAL_INFO;



extern Unsgn8	sh_error_get();
extern Unsgn8	sh_error_print();
#ident	"@(#)sh_class.h	23.4 91/11/28 LIBSHAPES/INCLUDE SMI"


typedef void	*OBJID;
typedef OBJID	(*CLASS_OPER)();
typedef Unsgn8	CLASS_TYPE;
typedef Unsgn8	CLASS_ID;

typedef struct  {
	CLASS_TYPE	type;
	CLASS_ID	id;
} CLASS;

typedef struct  {
	CLASS_ID	super;
	CLASS_OPER	 * opers;
} CLASS_DEF;

struct obj_hdr {
	unsigned int	obj_flags : 8;
	unsigned int	obj_size : 24;
	CLASS	obj_class;
	Unsgn16	obj_use;
	CLASS_OPER	 * obj_func;
};

struct class {
	CLASS	CLASS_SUPER;
	CLASS_ID	CLASS_BASE;
	Unsgn8	CLASS_NUMOPERS;
	Unsgn16	CLASS_SIZE;
	CLASS_OPER	 * CLASS_OPERS;
};


typedef enum  {
	CLASS_SIZE,
	CLASS_NUMOPERS,
	CLASS_SUPER,
	CLASS_BASE,
	CLASS_OPERS

} CLASS_attr;











extern CLASS_TYPE  sh_NewType_Class ( ) ;
extern CLASS_ID  sh_Create_Class ( ) ;
extern OBJID	 sh_Create_Obj ( ) ;
extern OBJID	 sh_Temp_Obj ( ) ;
extern OBJID	 sh_New_Obj ( ) ;
extern OBJID	 sh_Size_Obj ( ) ;
extern OBJID	 sh_Copy_Obj ( ) ;
extern void	sh_Set_Class();
extern CLASS	sh_class_none;
extern Unsgn8	sh_obj_dbg;
extern OBJ_KEY	sh_key;
extern struct class *sh_class_type[];

extern Sgn32	sh_shapes_family;
#ident	"@(#)sh_fract.h	23.4 91/07/07 LIBSHAPES/INCLUDE SMI"


typedef int	fract;
extern short	fract_overflows;
extern fract	frmul(), frdiv(), frsqrt();
extern fract	vfradd(), vfrsub(), vfrmul(), vfrdiv();

struct FRACT_STRUCT {
	short	integer;
	unsigned short	fractional;
};

#ident	"@(#)sh_point.h	23.10 91/07/07 LIBSHAPES/INCLUDE SMI"



typedef short	PT_type;






typedef struct { 
	unsigned int	t; 
	int	x, y; 
} POINT_B2D;
typedef struct { 
	unsigned int	t; 
	int	x, y, w; 
} POINT_B2H;
typedef struct { 
	unsigned int	t; 
	float	x, y; 
} POINT_F2D;
typedef struct { 
	unsigned int	t; 
	float	x, y, w; 
} POINT_F2H;

typedef union  {
	POINT_F2H f;
	POINT_B2H b;
	POINT_B2D i;
} POINT;


typedef union  {
	struct { 
		unsigned short	dd, t; 
		int	x, y; 
	} b;
	struct { 
		unsigned short	dd, t; 
		float	x, y; 
	} f;
} PATH_POINT;

typedef struct { 
	short	x, y; 
} COORD_2D;


#ident	"@(#)sh_color.h	23.5 91/07/07 LIBSHAPES/INCLUDE SMI"



typedef short	COL_type;
typedef struct  {
	unsigned short	dd;
	COL_type	  t;
	unsigned char	a, b, g, r;
} COLOR_RGB;
typedef struct  {
	unsigned short	dd;
	COL_type	  t;
	unsigned char	a, v, s, h;
} COLOR_HSV;
typedef struct  {
	unsigned short	dd;
	COL_type	  t;
	unsigned long	i;
} COLOR_INDEX;
typedef union  {
	COLOR_RGB c_rgb;
	COLOR_HSV c_hsv;
	COLOR_INDEX c_index;
} COLOR;




#ident	"@(#)sh_error.h	23.7 91/07/07 LIBSHAPES/INCLUDE SMI"



extern Unsgn8	sh_err_no;
extern char	*sh_err_msg;
extern void	sh_error_int();
extern void	sh_fatal_int();
extern void	sh_error_ctx();
extern void	sh_fatal_ctx();





















































































































































































#ident	"@(#)sh_class.h	23.4 91/11/28 LIBSHAPES/INCLUDE SMI"


#ident	"@(#)sh_SHAPE.h	23.6 91/07/07 LIBSHAPES/INCLUDE SMI"






struct class_SHAPE {
#ident	"@(#)sh_SHAPE.ah	23.3 91/07/07 LIBSHAPES/INCLUDE SMI"


	Unsgn8	shape_flags;
	Unsgn8	SHAPE_SIZE;
	Sgn16	SHAPE_YMIN ;
	Sgn16	SHAPE_YMAX ;
	Sgn16	SHAPE_XMIN ;
	Sgn16	SHAPE_XMAX ;
	Sgn16 	xeol ;
	union
	 {
		Sgn16 yeol ;
		OBJID obj;
	} sh_data;
};






extern SHAPE   sh_Box_Shape();
extern int	sh_UnionN_Shape();
extern SHAPE	sh_Write_Shape();

typedef void	(*RND_FUNC)();
typedef PATH_POINT *(*PATH_FUNC)();
#ident	"@(#)sh_win_grab.h	23.28 92/01/21 LIBSHAPES/INCLUDE SMI"







#ident	"@(#)types.h	1.5	90/01/05 SMI"






#ident	"@(#)machtypes.h	1.3	90/01/20 SMI"

typedef struct _physadr { 
	int	r[1]; 
} *physadr;
typedef struct _label_t { 
	int	val[2]; 
} label_t;
typedef unsigned char	lock_t;

typedef unsigned char	uchar_t;
typedef unsigned short	ushort_t;
typedef unsigned int	uint_t;
typedef unsigned long	ulong_t;
typedef char	*		caddr_t;
typedef long	daddr_t;
typedef long	off_t;
typedef short	cnt_t;
typedef ulong_t		paddr_t;
typedef uchar_t		use_t;
typedef short	sysid_t;
typedef short	index_t;
typedef enum boolean { 
	B_FALSE, B_TRUE 
} boolean_t;

typedef long long	longlong_t;
typedef unsigned long long	u_longlong_t;
typedef longlong_t	offset_t;
typedef longlong_t	diskaddr_t;

typedef union lloff {
	offset_t	_f;
	struct {
		long	_u;
		off_t _l;
	} _p;
} lloff_t;
typedef union lldaddr {
	diskaddr_t	_f;
	struct {
		long	_u;
		daddr_t _l;
	} _p;
} lldaddr_t;
typedef ulong_t k_fltset_t;

typedef long	id_t;





typedef ulong_t	major_t;
typedef ulong_t	minor_t;

typedef short	pri_t;

typedef ushort_t o_mode_t;
typedef short	o_dev_t;
typedef ushort_t o_uid_t;
typedef o_uid_t	o_gid_t;
typedef short	o_nlink_t;
typedef short	o_pid_t;
typedef ushort_t o_ino_t;

typedef int	key_t;
typedef ulong_t	mode_t;
typedef long	uid_t;
typedef uid_t	gid_t;
typedef ulong_t nlink_t;
typedef ulong_t	dev_t;
typedef ulong_t	ino_t;
typedef long	pid_t;
typedef uint_t	size_t;
typedef int	ssize_t;

typedef long	time_t;
typedef long	clock_t;
typedef unsigned char	unchar;
typedef unsigned short	ushort;
typedef unsigned int	uint;
typedef unsigned long	ulong;


typedef long	hostid_t;

typedef unsigned char	u_char;
typedef unsigned short	u_short;
typedef unsigned int	u_int;
typedef unsigned long	u_long;
typedef struct _quad { 
	long	val[2]; 
} quad;






#ident	"@(#)select.h	1.4	89/11/09 SMI"






#ident	"@(#)time.h	1.2	90/05/11 SMI"

struct timeval {
	long	tv_sec;
	long	tv_usec;
};
struct timezone {
	int	tz_minuteswest;
	int	tz_dsttime;
};








struct itimerval {
	struct timeval it_interval;
	struct timeval it_value;
};


typedef struct timestruc {
	time_t 		tv_sec;
	long	tv_nsec;
} timestruc_t;

typedef longlong_t	hrtime_t;
int	adjtime(struct timeval *, struct timeval *);
int	getitimer(int, struct itimerval *);
int	setitimer(int, struct itimerval *, struct itimerval *);





#ident	"@(#)time.h	1.2	90/03/30 SMI"
struct tm {
	int	tm_sec;
	int	tm_min;
	int	tm_hour;
	int	tm_mday;
	int	tm_mon;
	int	tm_year;
	int	tm_wday;
	int	tm_yday;
	int	tm_isdst;
};
extern clock_t clock(void);
extern double	difftime(time_t, time_t);
extern time_t mktime(struct tm *);
extern time_t time(time_t *);
extern char	*asctime(const struct tm *);
extern char	*ctime (const time_t *);
extern struct tm *gmtime(const time_t *);
extern struct tm *localtime(const time_t *);
extern size_t strftime(char *, size_t, const char *, const struct tm *);
extern void	tzset(void);
extern char	*tzname[2];

extern long	timezone;
extern int	daylight;
extern int	cftime(char *, char *, const time_t *);
extern int	ascftime(char *, const char *, const struct tm *);
extern long	altzone;
extern struct tm *getdate(const char *);
extern int	getdate_err;

typedef long	fd_mask;
typedef struct fd_set {
	fd_mask	fds_bits[ ( ( ( 1024 ) + ( ( ( sizeof ( fd_mask ) * 8 ) ) - 1 ) ) / ( ( sizeof ( fd_mask ) * 8 ) ) ) ] ;
} fd_set;
extern int	select(int, fd_set *, fd_set *, fd_set *, struct timeval *);

#ident	"@(#)shapes.h	23.3 91/07/07 LIBSHAPES/INCLUDE/DI SMI"


#ident	"@(#)sh_SHAPE.h	23.6 91/07/07 LIBSHAPES/INCLUDE SMI"


#ident	"@(#)sh_CTX.h	23.13 91/11/28 LIBSHAPES/INCLUDE SMI"



typedef enum  {
	CTX_TYPE, 		 
	CTX_RASTER, 		 
	CTX_COLOR, 		 
	CTX_BACK_COLOR, 	 
	CTX_ROP, 		 
	CTX_PLANE_ENABLE, 	 
	CTX_SHADE, 		 
	CTX_AREA_STYLE, 	 
	CTX_LINE_STYLE, 	 
	CTX_LINE_PATTERN, 	 
	CTX_LINE_SIZE, 	 
	CTX_LINE_SIZE_FRACT,
	CTX_MITER_LIMIT,      
	CTX_MITER_LIMIT_FRACT,
	CTX_FILL_STYLE, 	 
	CTX_FILL_RASTER, 	 
	CTX_FILL_ORG, 	 
	CTX_LINE_CAP,         
	CTX_LINE_JOIN,        
	CTX_PIPELINE, 	 
	CTX_PATH, 		 
	CTX_CLIP_PATH, 	 
	CTX_CLIP_AREA, 	 
	CTX_EMPTY, 		 
	CTX_FLATNESS, 	 
	CTX_VIEW_TRANSFORM, 	 

	CTX_ERROR, 		 
	CTX_PEN, 		 
	CTX_RASTER_PEN, 	 
	CTX_PATH_PEN, 	 
	CTX_PATH_RASTER_PEN, 	 
	CTX_HALFTONE		 

} CTX_attr;


typedef Sgn32	CTX_pick_id;

typedef Unsgn8 CTX_shade;

typedef Unsgn8	CTX_rop;
typedef Unsgn32	CTX_plane_enable;

typedef Unsgn8 CTX_vdc_map;

typedef Unsgn8 CTX_area_style;

typedef Unsgn8 CTX_fill_style;

typedef Unsgn8 CTX_pipeline;

typedef Unsgn8	CTX_line_cap;

typedef Unsgn8 CTX_line_join;

typedef Unsgn8 CTX_line_style;

extern CONTEXT	sh_Create_Context();
extern CONTEXT	sh_Temp_Context();



struct class_CTX {
#ident	"@(#)sh_CTX.ah	23.8 91/07/07 LIBSHAPES/INCLUDE SMI"


	RASTER		CTX_RASTER;
	Unsgn8		CTX_ERROR;
	Unsgn8		CTX_TYPE;
	CTX_shade		CTX_SHADE;
	CTX_pipeline		CTX_PIPELINE;
	CTX_area_style	CTX_AREA_STYLE;
	CTX_fill_style	CTX_FILL_STYLE;
	CTX_rop		CTX_ROP;
	CTX_line_cap		CTX_LINE_CAP;
	CTX_line_join        CTX_LINE_JOIN;
	CTX_line_style	CTX_LINE_STYLE;
	unsigned int	ctx_pipe_flags : 3;
	unsigned int	ctx_clip_area_set :2;
	unsigned int	ctx_pad :11;
	CTX_plane_enable	CTX_PLANE_ENABLE;
	fract		CTX_LINE_SIZE;
	fract		CTX_MITER_LIMIT;
	PATTERN		CTX_LINE_PATTERN;
	COLOR		CTX_COLOR;
	COLOR		CTX_BACK_COLOR;
	TRANSFORM		CTX_VIEW_TRANSFORM;
	RASTER		CTX_FILL_RASTER;

	POINT_B2D		CTX_FILL_ORG ;
	PATH			CTX_PATH;
	PATH			CTX_CLIP_PATH;

	struct obj_hdr CTX_CLIP_AREA_hdr ; 
	struct class_SHAPE CTX_CLIP_AREA ;

	POINT_B2H		CTX_RASTER_PEN ;
	Unsgn32		CTX_FLATNESS;

	OBJ_KEY	ctx_clip_key;

	PATH_POINT	 * ctx_buf_top;
	PATH_POINT	 * ctx_buf_ptr;
	PATH_POINT	 * ctx_buf_end;

	TRANSFORM	ctx_ctm;
	TRANSFORM	ctx_trans_construct;

	unsigned int	ctx_curve_form : 4;
	unsigned int	ctx_curve_order : 4;

	Unsgn8	ctx_pipe_type;
	Unsgn8	ctx_pipe_disp;
	Unsgn8	ctx_draw_disp;

	HALFTN		CTX_HALFTONE;
	Unsgn32	ctx_dd[ 4 ] ;
};


#ident	"@(#)sh_RAS.h	23.33 92/07/06 LIBSHAPES/INCLUDE SMI"



typedef RASTER (*RAS_type)();


extern RASTER	sh_RAS_MEMORY();
extern RASTER	sh_RAS_SCREEN();
extern RASTER	sh_RAS_CHILD();
extern SHAPE	sh_Shape_Raster();
extern SHAPE	sh_Clip_Raster();

typedef enum  {
	RAS_TYPE, 		 
	RAS_ORG, 		 
	RAS_DIM, 		 
	RAS_DEPTH, 		 
	RAS_AREA_STYLE, 	 
	RAS_CLIP_AREA, 	 
	RAS_ANTI_ALIAS, 	 
	RAS_ANTI_ALIAS_SCALE, 
	RAS_PLANE_ENABLE, 	 
	RAS_CMAP, 		 
	RAS_LINEBYTES, 	 
	RAS_DATA, 		 
	RAS_CURSOR_OVERLAP, 	 
	RAS_SMOOTH_SCROLL, 	 
	RAS_CACHE_REQUESTED, 	 
	RAS_CACHE_CONTROL, 	 
	RAS_DOUBLE_BUFFERED, 	 
	RAS_BUFFER, 		 
	RAS_SHARED_RETAINED,  
	RAS_SHARED_RETAINED_SCR_RAS,  
	RAS_SHARED_PIXMAP, 	 
	RAS_SHARED, 		 
	RAS_WIN_GRAB, 	 
	RAS_WIN_FD,           
	RAS_VSYNC, 		 
	RAS_MPG, 		 
	RAS_PLNGRP, 		 
	RAS_MPG_INFO, 	 
	RAS_VISUAL_INFO, 	 
	RAS_Z_BUFFER, 	 
	RAS_HARDWARE_CLIP, 	 
	RAS_ALLOC_WIDS, 	 
	RAS_ALLOC_FCS, 	 
	RAS_BUFFER_INFO, 	 
	RAS_BUFFER_COUNT, 	 
	RAS_BUFFER_DISPLAY, 	 
	RAS_BUFFER_WRITE, 	 
	RAS_BUFFER_READ, 	 
	RAS_CT, 		 
	RAS_WIDTABLE, 	    
	RAS_SERVER_ONLY, 	 
	RAS_EXTERN_CURSOR, 	 
	RAS_EXTERN_DB, 	 
	RAS_SCR_TYPE, 	 
	RAS_SCR_HAS_HDB, 	 
	RAS_SCR_DB_RAS_COUNT, 
	RAS_SCR_VISIBLE_BUFFER,  
	RAS_DB_SIBLING, 	 
	RAS_VISUAL_INDEX, 	 
	RAS_STEREO, 		 
	RAS_EXTCUR_IMAGE_LOCK,

	RAS_EXTCUR_IMAGE_LOCK_FUN,

	RAS_EXTCUR_IMAGE_LOCK_HANDLE,

	RAS_DGA_AVAILABLE, 	 
	RAS_CACHE_SCR_RAS, 	 
	RAS_CACHED		 

} RAS_attr;

typedef Unsgn8	RAS_data_type;







struct class_RAS {
#ident	"@(#)sh_RAS.ah	23.18 92/10/08 LIBSHAPES/INCLUDE SMI"


	Unsgn8		RAS_DEPTH;
	unsigned int	RAS_AREA_STYLE : 3;
	unsigned int	RAS_CURSOR_OVERLAP : 1;
	unsigned int	RAS_SMOOTH_SCROLL : 1;
	unsigned int	RAS_ANTI_ALIAS : 1;
	unsigned int	RAS_CACHE_REQUESTED:1;
	unsigned int	RAS_CACHED : 1;
	unsigned int	RAS_DOUBLE_BUFFERED:1;
	unsigned int	RAS_BUFFER:1;
	unsigned int	RAS_SHARED_RETAINED:1;
	unsigned int	RAS_SHARED_PIXMAP:1;
	unsigned int	RAS_SHARED:1;
	unsigned int	ras_parent : 1;
	unsigned int	ras_type_index : 2;
	unsigned int	ras_depth_index : 2;
	unsigned int	ras_shape_clip : 1;
	unsigned int	ras_complex_clip : 1;
	unsigned int	ras_private : 1;
	unsigned int	ras_clip_area_set: 1;
	RAS_type	RAS_TYPE;
	Unsgn32		RAS_PLANE_ENABLE;
	CMAP		RAS_CMAP;
	COORD_2D	RAS_ORG;
	COORD_2D	RAS_DIM;
	struct obj_hdr RAS_CLIP_AREA_hdr ; 
	struct class_SHAPE RAS_CLIP_AREA ;
	unsigned char	*RAS_DATA;
	Unsgn32		RAS_LINEBYTES;
	SCREEN		ras_screen;
	COORD_2D	ras_base;
	struct obj_hdr ras_clip_shape_hdr ; 
	struct class_SHAPE ras_clip_shape ;
	OBJ_KEY		ras_clip_key;
	MPG		RAS_MPG;
	RASTER		RAS_DB_SIBLING;
	SCREEN		rache_screen;
	Unsgn32		 * ras_infop;
};

#ident	"@(#)sh_PATH.h	23.6 91/11/28 LIBSHAPES/INCLUDE SMI"




typedef enum  {
	PATH_TYPE, 		 
	PATH_SIZE, 		 
	PATH_DATA		 

} PATH_attr;


typedef Unsgn8 PATH_type;



typedef struct { 
	Unsgn32 t; 
} PATH_ITEM_TYPE;


typedef enum  {
	PATH_CURVE_BEZIER, 		 
	PATH_CURVE_BSPLINE		 

} PATH_curve_form;
typedef struct  {
	unsigned short	dd, t;
	PATH_curve_form form : 8;
	unsigned char	order;
} PATH_ITEM_CURVE;

typedef union  {
	PATH_ITEM_TYPE type;
	COLOR 	  color;
	POINT 	  point;
	short	rect;
	PATH_ITEM_CURVE curve;
} PATH_ITEM;

extern PATH	sh_Create_Path();
extern PATH	sh_Temp_Path();

struct class_PATH {
#ident	"@(#)sh_PATH.ah	23.2 91/07/07 LIBSHAPES/INCLUDE SMI"


	PATH_type 	PATH_TYPE;
	Unsgn8		path_rendered;
	Unsgn8		path_flags;
	Unsgn8		path_disp;
	OBJID		path_data;
	Unsgn32		path_cur;
	Unsgn32		path_end;
	CONTEXT		path_ctx;
	PATH		path_parent;
	PATH		path_child;
	Unsgn32		path_penofs;
	Unsgn32		path_mark;
	Unsgn32		path_analysis;
};
typedef struct  {
	PATH_ITEM	*(*prd_func)();
	struct obj_hdr prd_obj;
	struct class_PATH prd_path;
} PATHREADER;


extern SHAPE	sh_empty_shape;
#ident	"@(#)sh_TRANS.h	23.8 91/11/28 LIBSHAPES/INCLUDE SMI"



typedef float	MTX_FLT[4][4];

typedef enum  {
	TRANS_TYPE,
	trans_data

} TRANS_attr;

typedef Unsgn8	TRANS_type;

typedef char	TRANS_axis;

extern TRANSFORM	sh_Create_Transform();

struct class_TRANS {
#ident	"@(#)sh_TRANS.ah	23.4 91/07/07 LIBSHAPES/INCLUDE SMI"


	OBJ_KEY		trans_key;
	Unsgn8		TRANS_TYPE;
	Unsgn8		trans_flags;
	unsigned int	trans_mode : 3;
	unsigned int	trans_select : 5;
	CONTEXT		trans_ctx;
	void	(*trans_val_func)();
	MTX_FLT		trans_data;
	SCREEN		trans_screen;
};


#ident	"@(#)sh_CMAP.h	23.8 91/11/28 LIBSHAPES/INCLUDE SMI"



typedef enum  {
	CMAP_INPUT, 		 
	CMAP_OUTPUT, 		 
	CMAP_SIZE, 		 
	CMAP_IOCTL_INDEX	 

} CMAP_attr;

typedef struct  {
	Sgn16	index;
	Sgn16	count;
	Unsgn8	 * red;
	Unsgn8	 * green;
	Unsgn8	 * blue;
} *CMAP_RGB_UNPACKED, CMAP_RGB_UNPACKED_DATA;
typedef struct  {
	Sgn16	index;
	Sgn16	count;
	Unsgn8	 * red;
	Unsgn8	 * green;
	Unsgn8	 * blue;
	Unsgn8	 * allocs;
} *CMAP_RGB_UNPACKED_MASKED, CMAP_RGB_UNPACKED_MASKED_DATA;
typedef struct  {
	Sgn16	index;
	Sgn16	count;
	Unsgn32	 * rgb;
} *CMAP_RGB_PACKED, CMAP_RGB_PACKED_DATA;

extern CMAP	sh_Create_Cmap();
extern CMAP	sh_Temp_Cmap();
struct class_CMAP {
#ident	"@(#)sh_CMAP.ah	23.7 91/07/07 LIBSHAPES/INCLUDE SMI"


	COL_type	CMAP_INPUT;
	COL_type	CMAP_OUTPUT;
	short	CMAP_SIZE;
	int	(*cmap_apply_func)();
	char	cmap_depth;
	char	cmap_flags;
	SCREEN		cmap_screen;
	short	cmap_hwindex;
	short	cmap_vindex;
	short	cmap_hwcount;
	OBJID		cmap_data;
};

#ident	"@(#)sh_scr_dev.h	23.9 92/06/18 LIBSHAPES/INCLUDE SMI"



#ident	"@(#)sh_point.h	23.10 91/07/07 LIBSHAPES/INCLUDE SMI"


#ident	"@(#)sh_SCR.h	23.13 91/07/07 LIBSHAPES/INCLUDE/DI SMI"



typedef unsigned int	(*INT_FUNC)();

typedef enum  {
	SCR_VISUAL_INFO

} SCR_attr;

struct class_SCR {
#ident	"@(#)sh_SCR.ah	23.11 91/07/07 LIBSHAPES/INCLUDE/DI SMI"


	Unsgn8		SCR_NAME[ 20 ] ;
	Unsgn8		SCR_PHYS_DEV;
	Unsgn8		SCR_VIRT_DEV;
	Unsgn8		SCR_DEPTH;
	Unsgn8		scr_depth_index;
	Unsgn16		SCR_CMAP_SIZE;
	Unsgn16		SCR_LINEBYTES;
	Unsgn16		SCR_WIDTH;
	Unsgn16		SCR_HEIGHT;
	Unsgn16		SCR_ACCESSABLE_WIDTH;
	Unsgn16		SCR_ACCESSABLE_HEIGHT;
	int	SCR_DEV_FD;
	int	SCR_WIN_FD;
	Unsgn32		SCR_MAX_PLANE_MASK;
	Unsgn32		SCR_NUMBER_OF_CLIENTS;
	Sgn32		SCR_DB_RAS_COUNT;
	Unsgn8		 * SCR_RAS_START;
	CMAP		 * SCR_CMAPS;
	Unsgn8		SCR_NUM_HWCMAPS;
	PATH_FUNC	 * SCR_PATH_FUN;
	RND_FUNC	 * SCR_STROKE_FUN;
	RND_FUNC	 * SCR_DASH_FUN;
	RND_FUNC	 * SCR_FILL_FUN;
	RND_FUNC	 * SCR_COPY_FUN;
	RND_FUNC	 * SCR_GLYPH_FUN;
	RND_FUNC	 * SCR_TRANS_FUN;
	VISUAL_INFO	SCR_VISUAL_INFO;
	Unsgn8		SCR_VINDEX;
	struct class_SCR **SCR_PSCREENS;
	char	*SCR_PRIVATE;
	unsigned int	SCR_EXTERN_CURSOR : 1;
	unsigned int	SCR_RACHE_ENABLED : 1;
	unsigned int	SCR_RACHE_OFF : 1;
	unsigned int	SCR_HAS_HDB : 1;
	unsigned int	SCR_EXTCUR_IMAGE_LOCK : 1;

	INT_FUNC	 * SCR_EXTCUR_IMAGE_LOCK_FUN;

	unsigned char	*SCR_EXTCUR_IMAGE_LOCK_HANDLE;

};

typedef struct  {
	char	*sd_name;
	SCREEN (*sd_open)();
} SCRDEV;
extern SCREEN	sh_Scr_Virt[];
extern SCRDEV	sh_Scr_Dev[];
extern int	Create_Screen_Cmaps();
#ident	"@(#)shape.h	23.6 91/07/07 LIBSHAPES/INCLUDE/DI SMI"



typedef Sgn16	ENTRY;
typedef Unsgn16	UENTRY;





typedef Unsgn32			*WX_LOCKP_T;
typedef struct curg_mpr {
	Unsgn32			curg_linebytes;
	COORD_2D			curg_dim;
	Unsgn8			curg_depth;

} CURG_MPR;
typedef struct curg_info {
	long	c_magic;
	u_int	c_filesuffix;
	caddr_t	c_pad;
	int	c_scurgfd;
	int	c_ref_cnt;
	int	c_state_flag;
	int	c_chng_cnt;
	int	c_index;
	COORD_2D	c_org;
	COORD_2D	c_hot_spot;
	int	c_offset;
	CURG_MPR	 * c_sptr;
	Unsgn32 	c_cookie;
	WX_LOCKP_T  c_slockp;
	WX_LOCKP_T  c_sunlockp;
	int	c_locktype;
	int	c_smemsize;

	CURG_MPR	c_saved_under;
} CURGINFO;
typedef struct shared_retained_gx_info {
	Sgn16	basex;
	Sgn16	basey;
	Unsgn8	mode;
	Unsgn8      pad2[15];
} SHARED_RETAINED_GX_INFO;
typedef union shared_retained_device_info {
	SHARED_RETAINED_GX_INFO gx;
} SHARED_RETAINED_DEVICE_INFO;
typedef struct shared_retained_info {
	Unsgn32	magic;
	Unsgn8	version;
	Unsgn8	obsolete;
	Unsgn8	device;
	Unsgn8	cached;
	Unsgn32	s_cacheseq;
	Unsgn32	s_modified;
	Unsgn8	 * s_wxlink;
	Unsgn32	first_mmap_offset;
	Unsgn32	device_offset;
	Sgn16	width;
	Sgn16	height;
	Unsgn32	linebytes;
	Unsgn32	s_fd;
	Unsgn32	s_size;
	Unsgn8	 * s_pixels;
	Unsgn8	fn[256];
	Unsgn8	scr_name[32];
	Unsgn32	c_fd;
	Unsgn32	c_size;
	Unsgn8	 * c_pixels;
	Unsgn32	c_modified;
	Unsgn32	c_cacheseq;
	Unsgn8	pad1[156];
	SHARED_RETAINED_DEVICE_INFO dev_info;
} SHARED_RETAINED_INFO;
typedef struct shrx_client {
	Unsgn32	c_fd;
	Unsgn32	c_size;
	Unsgn8	 * c_pixels;
	Unsgn32	c_modified;
	Unsgn32	c_cacheseq;
} SHRX_CLIENT;

typedef struct shpx_entry_0 {
	Unsgn32	s_fd;
	Unsgn32     offset;
	Unsgn32	s_size;
} SHPX_ENTRY_0;
typedef struct shpx_entry_1 {
	Sgn32	s_num_shpx;
	Unsgn32     s_dir_seq;
	Unsgn32	s_next_offset;
} SHPX_ENTRY_1;
typedef struct shpx_entry {
	Unsgn32	xid;
	Unsgn32	offset;
	Unsgn32	size;
} SHPX_ENTRY;
typedef union shpx_directory {
	SHPX_ENTRY_0 shpx_entry_0;
	SHPX_ENTRY_1 shpx_entry_1;
	SHPX_ENTRY shpx_entry;
} SHPX_DIRECTORY;
typedef struct shpx_client_entry {
	Unsgn32		cid;
	SHPX_DIRECTORY 	 * shpx_directory;
	Unsgn32		fd;
	Unsgn32		size;
} SHPX_CLIENT_ENTRY;
typedef struct shared_pixmap_info {
	Unsgn32	magic;
	Unsgn8	version;
	Unsgn8	obsolete;
	Unsgn8	device;
	Unsgn8	cached;
	Unsgn32	s_cacheseq;
	Unsgn32	s_modified;
	Unsgn32	data_offset;
	Unsgn32	device_offset;
	Sgn16	width;
	Sgn16	height;
	Unsgn32	linebytes;
	Unsgn32	s_fd;
	Unsgn32	s_size;
	Unsgn32	s_dir_index;
	SHPX_DIRECTORY 	 * s_shpx_dir;
	Unsgn8	 * s_pixels;
	Unsgn8	scr_name[32];
	Unsgn8	pad1[16];
	SHARED_RETAINED_DEVICE_INFO dev_info;
} SHARED_PIXMAP_INFO;
typedef struct shpx_client {
	Unsgn32	c_fd;
	Unsgn32	c_size;
	Unsgn8	 * c_pixels;
	Unsgn32	c_modified;
	Unsgn32	c_cacheseq;
	Unsgn32	c_dir_index;
	Unsgn32	c_dir_seq;
	SHPX_DIRECTORY 	 * c_shpx_dir;
} SHPX_CLIENT;






typedef struct wx_gt {
	char	gt_buf_pg[ 8 ] ;
	char	gt_nfcs;
	char	gt_fcs[ 4 ] ;
	char	gt_buf_fcs[ 8 ] ;
	union {
		Unsgn32     c_32[ 2 ] ;
		Unsgn8      c_8[ 8 ] ;
	} gt_fc_col;
} GT;
typedef struct wx_egret {
	short	number_wids;
	short	start_wid;
	short	wid;
	char	buf_gids[2];
} EGRET;
typedef struct wx_quadro {
	short	legocb;
	caddr_t	bufaddr[2];
} QUADRO;
typedef struct wx_campus2 {
	short	campus2cb;
	short	xvalue;
	char	buf_pgids[4];
} CAMPUS2;
typedef struct wx_dbinfo {
	short	number_buffers;
	short	read_buffer;
	short	write_buffer;
	short	display_buffer;
	off_t   wx_vrtctroff;
	Unsgn32 wx_vert_ctr;
	Unsgn32 * wx_cvrtcntr;
	Unsgn32 * wx_svrtcntr;
	Unsgn32	wx_db_token;
	Unsgn32 WID;
	Unsgn32 UNIQUE;
	union {
		struct wx_gt hawk;
		struct wx_egret egret;
		struct wx_quadro quadro;
		struct wx_campus2 campus2;
		char	pad[128] ;
	} device;
	Unsgn32	wx_db_swapint;
} DBINFO;
typedef struct wx_winfo {

	unsigned long	w_flag;
	long	w_magic;
	long	w_version;
	WX_LOCKP_T    w_cunlockp;


	int	w_sinfofd;
	int	w_sdevfd;
	WX_LOCKP_T    w_slockp;
	int	w_srefcnt;

	char	w_devname[20];
	int	w_cinfofd;
	int	w_cdevfd;
	int	w_crefcnt;
	Unsgn32 	w_cookie;
	Unsgn32 	w_filesuffix;
	WX_LOCKP_T	w_clockp;

	ENTRY		 * w_cclipptr;

	u_int		w_scliplen;



	POINT_B2D     w_org;
	POINT_B2D     w_dim;

	long	w_clipoff;

	long	w_shapeoff;

	long	w_clipseq;
	long	w_ccliplen;

	ENTRY	 * w_sclipptr;

	u_long	filler[2] ;


	u_int	  c_filesuffix;
	CURGINFO * c_sinfo;
	CURGINFO * c_cinfo;
	int	c_cfd;


	short	w_number_wids;
	short	w_start_wid;
	short	w_wid;
	short	w_wid_pad ;

	struct {
		int	xleft, ytop ;
		int	width, height ;
	} w_window_boundary ;
	struct wx_dbinfo wx_dbuf;
	int	w_auxdevfd;
	char	w_auxdevname[20];
	short	w_auxdevid;
	short	w_auxserveronly;
	WX_LOCKP_T    w_sunlockp;
	int	w_extnd_seq ;
	int	w_clientcnt ;
	int	w_oldproto ;
	int	w_locktype ;
	struct wdev *wdev ;
	char	*w_srtndlink;
	u_int	w_chng_cnt;

	struct obj_hdr w_shape_hdr ; 
	struct class_SHAPE w_shape ;
	ENTRY	w_cliparray;
} WXINFO ;


typedef struct wx_client {
	WXINFO		*w_info ;
	struct wx_client *w_next ;
	caddr_t		w_client ;
	int	w_clip_seq ;
	int	w_extnd_seq ;
	int	w_cinfofd;
	int	w_cdevfd;
	int	w_crefcnt;
	Unsgn32 	w_cookie;
	WX_LOCKP_T	w_clockp;
	WX_LOCKP_T	w_cunlockp;
	ENTRY		 * w_cclipptr;

	long	w_ccliplen;


	CURGINFO * c_cinfo;
	int	c_cfd;
} WXCLIENT ;
typedef struct wx_winlist {
	WXINFO		*w_info ;
	char	*clientp;
	struct wx_winlist *w_next;
	Unsgn32		w_cookie;
	int	w_refcnt;
} WXWINLIST;
extern Unsgn32 *sh_wg_dummy;
extern caddr_t	sh_wg_wlist;

#ident	"@(#)sh_scr_dev.h	23.9 92/06/18 LIBSHAPES/INCLUDE SMI"



#ident	"@(#)sh_RAS.h	23.33 92/07/06 LIBSHAPES/INCLUDE SMI"


#ident	"@(#)sh_PATH.h	23.6 91/11/28 LIBSHAPES/INCLUDE SMI"



#ident	"@(#)sh_PAT.h	23.7 92/02/25 LIBSHAPES/INCLUDE SMI"


extern float	sh_pat_ofs;

typedef Unsgn8 PAT_type;

typedef enum {
	PAT_TYPE, 		 
	PAT_OFFSET, 		 
	PAT_DATA, 		 
	PAT_SIZE, 		 
	PAT_SPACE		 

} PAT_attr;


struct class_PAT {
#ident	"@(#)sh_PAT.ah	23.3 91/07/07 LIBSHAPES/INCLUDE SMI"


	PAT_type	PAT_TYPE;
	Unsgn8		PAT_SIZE;
	float	PAT_SPACE;
	float	PAT_OFFSET;
	fract		PAT_DATA[1];
};
#ident	"@(#)sh_TRANS.h	23.8 91/11/28 LIBSHAPES/INCLUDE SMI"


#ident	"@(#)sh_CURSOR.h	23.12 91/07/07 LIBSHAPES/INCLUDE SMI"


#ident	"@(#)sh_mpg.h	1.11 91/07/07 LIBSHAPES/INCLUDE SMI"

typedef struct {
	Unsgn16 width;
	Unsgn16 height;
} DIMS;
typedef struct per_visual_info {
	Unsgn8 	number_hwcmaps;
	Unsgn8 	visual_depth;
	Unsgn8 	bits_per_pixel;
	Unsgn8 	dynamic;
	Unsgn8 	direct;
	Unsgn32 	red_mask;
	Unsgn32 	green_mask;
	Unsgn32 	blue_mask;
	int	red_offset;
	int	green_offset;
	int	blue_offset;
	short	bits_per_rgb;
	short	colormap_entries;
	Unsgn8  	nplanes;
	Unsgn8	number_buffers;
	Unsgn8	allowable_default;
	Unsgn8	exported;

	Unsgn8	allplanes_member;
	CT	 	lri;
	CT	 	mri;
	WID_TABLE	wtable;
	Unsgn16	overload_count;
} *PER_VISUAL_INFO;

struct visual_info {
	DIMS	scrsize_pix;
	DIMS	scrsize_mm;
	DIMS	cursor_best_size;
	DIMS	stipple_best_size;
	DIMS 	tile_best_size;
	char	*colorname_path;
	Unsgn8 	preferred_visual;
	Unsgn8	sv_support_level;
	Unsgn8 	nvinfo;
	struct per_visual_info *vinfo;
};

struct sh_mpg {
	unsigned int	buffer_count :4;
	WID			wid;
	Unsgn8		read_buffer;
	Unsgn8		write_buffer;
	Unsgn8		display_buffer;
	Unsgn8		visual_index;
	Unsgn8		flavor;
	Unsgn16		plane_group;
	int	phys_planegroups;
	CT			ct;
	char	*mpg_info;
	char	*private;
};

typedef enum  {
	CURS_RASTER, 		 
	CURS_COLORS, 		 
	CURS_ORG, 			 
	CURS_UPDATE, 		 
	CURS_HOT_SPOT, 		 
	CURS_IMAGE_RASTER, 		 
	CURS_MASK_RASTER, 		 
	CURS_NEEDS_CUES, 		 
	CURS_GRAB_PAGE		 

}    CURS_attr;




extern Unsgn8	sh_cursor_lock;
extern Sgn32	sh_imm_status;



struct class_CURSER {
#ident	"@(#)sh_CURSOR.ah	23.6 91/07/07 LIBSHAPES/INCLUDE SMI"


	RASTER		CURS_RASTER;
	COLOR		CURS_COLOR;
	COLOR		CURS_BACK_COLOR;
	COORD_2D	CURS_ORG;
	COORD_2D	CURS_HOT_SPOT;
	RASTER		CURS_IMAGE_RASTER;
	RASTER		CURS_MASK_RASTER;
	unsigned int	CURS_NEEDS_CUES : 1;
	int	*CURS_GRAB_PAGE;

	unsigned int	curs_is_valid : 1;
	unsigned int	curs_backing_is_valid : 1;
	unsigned int	curs_method : 3;
	RASTER		curs_backing_raster;
	struct obj_hdr curs_clip_shape_hdr ; 
	struct class_SHAPE curs_clip_shape ;
	COLOR		curs_color_frgd;
	COLOR		curs_color_bkgd;
	COORD_2D	curs_prev_org;
	COORD_2D	curs_dim;
	int	curs_planegroups;
};
#ident	"@(#)fb_render.h	23.15 91/07/07 LIBSHAPES/INCLUDE/DI SMI"


#ident	"@(#)sh_SHAPE.h	23.6 91/07/07 LIBSHAPES/INCLUDE SMI"


#ident	"@(#)sh_CTX.h	23.13 91/11/28 LIBSHAPES/INCLUDE SMI"


#ident	"@(#)sh_CMAP.h	23.8 91/11/28 LIBSHAPES/INCLUDE SMI"


#ident	"@(#)shape.h	23.6 91/07/07 LIBSHAPES/INCLUDE/DI SMI"


#ident	"@(#)sh_ET.h	23.7 91/07/07 LIBSHAPES/INCLUDE/DI SMI"



typedef enum  {
	ET_NEDGES,
	ET_START,
	ET_BOUND,
	ET_CUR,
	ET_LAST,

} ET_attr;
typedef union { 
	float	f; 
	Sgn32 i; 
} EDGE_COORD;
typedef struct sh_poly_edge_table {
	Sgn8		direction;
	Unsgn8	edge_type;
	EDGE_COORD	xstart, ystart;
	EDGE_COORD	xend, yend;
	EDGE_COORD	wstart;
	EDGE_COORD	wend;
	union {
		struct {
			Sgn32	breserr;
			Sgn32	in1, in2, in3, in4;
		} line_2d;
		struct {
			SHAPE	shape;
			ENTRY	 * y_ptr;
			EDGE_COORD x[2], y[2], w[2];
		} curve_2d;
	} edge;
	struct sh_poly_edge_table *nxt;
} POLY_EDGE;
typedef struct et_blk {
	struct et_blk *et_next;
	struct et_blk *et_prev;
} *ET_BLK;
struct class_ET {
#ident	"@(#)sh_ET.ah	23.2 91/07/07 LIBSHAPES/INCLUDE/DI SMI"


	ET_BLK		et_next;
	ET_BLK		et_this;
	short	ET_NEDGES;
	POLY_EDGE	 * ET_START;
	POLY_EDGE	 * ET_BOUND;
	POLY_EDGE	 * ET_CUR;
	POLY_EDGE	 * ET_LAST;
	POLY_EDGE	 * et_end;
};

extern ET    sh_Static_Et();










#ident	"@(#)stdio.h	1.2	90/03/29 SMI"
typedef long	fpos_t;
typedef struct  {
	int	_cnt;
	unsigned char	*_ptr;
	unsigned char	*_base;
	unsigned char	_flag;
	unsigned char	_file;
} FILE;
extern FILE		__iob[ 20 ] ;
extern FILE		*_lastbuf;
extern unsigned char	*_bufendtab[];
extern unsigned char	_sibuf[], _sobuf[];
extern int	remove(const char *);
extern int	rename(const char *, const char *);
extern FILE	*tmpfile(void);
extern char	*tmpnam(char *);
extern int	fclose(FILE *);
extern int	fflush(FILE *);
extern FILE	*fopen(const char *, const char *);
extern FILE	*freopen(const char *, const char *, FILE *);
extern void	setbuf(FILE *, char *);
extern int	setvbuf(FILE *, char *, int, size_t);

extern int	fprintf(FILE *, const char *, ...);

extern int	fscanf(FILE *, const char *, ...);

extern int	printf(const char *, ...);

extern int	scanf(const char *, ...);

extern int	sprintf(char *, const char *, ...);

extern int	sscanf(const char *, const char *, ...);
extern int	vfprintf(FILE *, const char *, void *);
extern int	vprintf(const char *, void *);
extern int	vsprintf(char *, const char *, void *);
extern int	fgetc(FILE *);
extern char	*fgets(char *, int, FILE *);
extern int	fputc(int, FILE *);
extern int	fputs(const char *, FILE *);
extern int	getc(FILE *);
extern int	getchar(void);
extern char	*gets(char *);
extern int	putc(int, FILE *);
extern int	putchar(int);
extern int	puts(const char *);
extern int	ungetc(int, FILE *);
extern size_t	fread(void *, size_t, size_t, FILE *);
#pragma	int_to_unsigned fread
extern size_t	fwrite(const void *, size_t, size_t, FILE *);
#pragma	int_to_unsigned fwrite
extern int	fgetpos(FILE *, fpos_t *);
extern int	fseek(FILE *, long, int);
extern int	fsetpos(FILE *, const fpos_t *);
extern long	ftell(FILE *);
extern void	rewind(FILE *);
extern void	clearerr(FILE *);
extern int	feof(FILE *);
extern int	ferror(FILE *);
extern void	perror(const char *);
extern int	__filbuf(FILE *);
extern int	__flsbuf(int, FILE *);

extern FILE	*fdopen(int, const char *);
extern char	*ctermid(char *);
extern int	fileno(FILE *);

extern FILE	*popen(const char *, const char *);
extern char	*cuserid(char *);
extern char	*tempnam(const char *, const char *);
extern int	getw(FILE *);
extern int	putw(int, FILE *);
extern int	pclose(FILE *);





#ident	"@(#)fcntl.h	1.2	90/03/28 SMI"










#ident	"@(#)fcntl.h	1.4	89/11/09 SMI"










typedef struct flock {
	short	l_type;
	short	l_whence;
	off_t	l_start;
	off_t	l_len;
	long	l_sysid;
	pid_t	l_pid;
	long	pad[4];
} flock_t;


extern int	fcntl(int, int, ...);
extern int	open(const char *, int, ...);
extern int	creat(const char *, mode_t);
extern Sgn32	sh_imm_status;
extern Sgn32	*sh_imm_tec;
extern Sgn32	*sh_imm_mem;
extern CONTEXT	sh_imm_ctx;
extern RASTER	sh_imm_ras;
typedef struct  {

	struct obj_hdr et_hdr ; 
	struct class_ET et ;

	CONTEXT	ctx;
	Unsgn8	curve_form, curve_order;
	POINT_B2D	org ;
	Sgn32	xoff, yoff;
	POINT_B2H	pen ;
	POINT_B2H	hol_move ;
	Unsgn8	hol_close;
	Unsgn8	pipe_disp;
	Unsgn8	pipe_type;

	RND_FUNC	rnd_line;
	RND_FUNC	rnd_curve;
	RND_FUNC	rnd_pgon;
	RND_FUNC	rnd_shape;
	RND_FUNC	rnd_copy;
	RND_FUNC	rnd_glyph;
	PATH_FUNC	curve_pipe;
} FBREND;

typedef struct  {
	Unsgn32	col;
	Unsgn32	bcol;
	CTX_rop	rop;
	Unsgn32	disp;
	Unsgn32	plane_enable;
	Unsgn32	area_style;
	Unsgn32	fill_style;
	RASTER	fill_raster;
	POINT_B2D	fill_origin ;
	Unsgn32      dash_idx;
	Unsgn32      dash_offset;
	fract        * dash_pat;
	Unsgn8	aa;
} FBATTR;

extern FBREND	sh_fb_gc;

extern FBATTR	sh_fb_attrs;


#ident	"@(#)sh_SCR.h	23.13 91/07/07 LIBSHAPES/INCLUDE/DI SMI"


#ident	"@(#)path.h	23.4 91/07/07 LIBSHAPES/INCLUDE/DI SMI"


extern PATH_POINT	sh_p;






#ident	"@(#)cmap.h	23.5 91/07/07 LIBSHAPES/INCLUDE/DI SMI"


extern Unsgn8	sh_red_map[];
extern Unsgn8	sh_green_map[];
extern Unsgn8	sh_blue_map[];
extern Unsgn16	sh_start_map;
extern Unsgn16	sh_size_map;
#ident	"@(#)fb_ctx.h	23.4 91/07/07 LIBSHAPES/INCLUDE/DI SMI"








#ident	"@(#)pathMac.h	23.7 91/11/15 LIBSHAPES_DD_CG2 SMI"


#ident	"@(#)cmap.h	23.5 91/07/07 LIBSHAPES/INCLUDE/DI SMI"








#ident	"@(#)memreg.h	1.16	88/02/08 SMI"

struct memropc {
	u_short mrc_dest;
	u_short mrc_source1;
	u_short mrc_source2;
	u_short mrc_pattern;
	u_short mrc_mask1;
	u_short mrc_mask2;
	short	mrc_shift;

	short	mrc_op;
	short	mrc_width;
	short	mrc_opcount;
	short	mrc_decoderout;
	short	mrc_x11;
	short	mrc_x12;
	short	mrc_x13;
	short	mrc_x14;
	short	mrc_x15;
};



#ident	"@(#)cg2reg.h	1.11	88/02/08 SMI"





union bitplane {
	short	word[ 900 ] [ 1152 / ( 8 * sizeof ( short ) ) ] ;
	short	sword[ 1024 ] [ 1024 / ( 8 * sizeof ( short ) ) ] ;
};
union byteplane {
	u_char pixel[ 900 ] [ 1152 ] ;
	u_char spixel[ 1024 ] [ 1024 ] ;
};
struct cg2memfb {
	union bitplane memplane[8];
	union byteplane pixplane;
};

struct cg2statusreg {
	u_int unused : 2;
	u_int fastread : 1;
	u_int id : 1;
	u_int resolution : 4;
	unsigned	retrace : 1;
	unsigned	inpend	 : 1;
	unsigned	ropmode : 3;
	unsigned	inten	 : 1;
	unsigned	update_cmap : 1;


	unsigned	video_enab  : 1;
};

struct cg2_status2 {
	u_int gpintreq : 1;
	u_int gpintdis : 1;
	u_int unused : 13;
	u_int gpbus : 1;
};

struct dblbufreg {
	u_int display_b : 1;

	u_int read_b : 1;
	u_int nowrite_b : 1;
	u_int nowrite_a : 1;
	u_int read_ecmap : 1;

	u_int fast_read : 1;
	u_int wait : 1;


	u_int update_ecmap : 1;
	u_int reserved : 8;
};

struct cg2_zoom {
	union {
		unsigned short	reg;

		char	pad[4096];
	} wordpan;
	union {
		struct {
			unsigned	unused  : 8;
			unsigned	lineoff : 4;
			unsigned	pixzoom : 4;
		} reg;
		short	word;
		char	pad[4096];
	} zoom;
	union {
		struct {
			unsigned	unused   : 8;
			unsigned	lorigin  : 4;
			unsigned	pixeloff : 4;
		} reg;
		short	word;
		char	pad[4096];
	} pixpan;
	union {

		unsigned short	reg;
		char	pad[4096];
	} varzoom;
};

struct cg2_nozoom {
	union {
		struct dblbufreg reg;
		short	word;
		char	pad[4096];
	} dblbuf;
	union {
		unsigned short	reg;
		char	pad [4096];
	} dmabase;
	union {
		unsigned short	reg;
		char	pad [4096];
	} dmawidth;
	union {
		unsigned short	reg;

		char	pad[4096];
	} framecnt;
};

struct cg2fb {
	union {
		union bitplane ropplane[8];
		union byteplane roppixel;
	} ropio;
	union {
		struct memropc ropregs;
		struct {
			char	pad[2048];
			struct memropc ropregs;
		} prime;
		char	pad[4096];
	} ropcontrol[9];
	union {
		struct cg2statusreg reg;
		short	word;
		char	pad[4096];
	} status;
	union {
		unsigned short	reg;
		char	pad[4096];
	} ppmask;
	union {
		struct cg2_zoom zoom;
		struct cg2_nozoom nozoom;
	} misc;
	union {
		unsigned short	reg;
		char	pad[32];
	} intrptvec;
	union {
		u_short reg;
		char	pad[16];
	} id;
	union {
		struct cg2_status2 reg;
		u_short word;
		char	pad[16];
	} status2;
	union {
		u_short reg;
		char	pad[4032];
	} ropmode;
	u_short redmap[256];
	u_short greenmap[256];
	u_short bluemap[256];
};








#ident	"@(#)ras.h	23.3 91/07/07 LIBSHAPES_DD_CG2 SMI"





extern Unsgn8	sh_ROP_to_CG2_PIX_MODE[];
extern Unsgn8	sh_ROP_to_CG2_FUNC[];





extern Unsgn16		sh_cg2_lmask[], sh_cg2_rmask[];
#ident	"@(#)sh_CURSOR.h	23.12 91/07/07 LIBSHAPES/INCLUDE SMI"














extern PATH sh_path_temp;
sh_cg2_Path_Raster ( ras , path , ctx , how )

RASTER	ras;
register PATH	path ;
register CONTEXT ctx ;
Unsgn8	how;
{
	register RND_FUNC *rnd_func ;
	register Unsgn16	disp , pipe ;
	Unsgn8	empty = 0, pathfg;
	SHAPE	clip;
	int	mark;
	int	pathofs;
	extern PATH_POINT *sh_fb_curve_disp ( ) ; 
	;
	sh_cursor_lock += 1 ; 
	sh_imm_status = 0 ;
	do { 
		if ( ( !( ( ( RASTER ) ( ras ) ) ->RAS_SHARED ) ) &&
		    ( ( WXINFO * ) ( ras ) ->ras_infop ) ->w_srefcnt ++
		    == 0 ) 
			( *( int *) ( ( ( WXINFO * ) ( ras ) ->ras_infop ) ->w_slockp ) ) =
			    1 ; 
	} while ( 0 ) ;
	pathfg = path->path_flags;
	( sh_fb_gc . ctx ) = ctx ;
	clip =  ( ( ras ) ->ras_clip_key == ( ctx ) ->ctx_clip_key ?
	    ( ras ) ->ras_clip_shape . SHAPE_SIZE == 0 ? ( SHAPE ) 0 :
	    &( ras ) ->ras_clip_shape : 
	( SHAPE ) ( ( ( ( ( struct obj_hdr *) ( ras ) ) -
	    1 ) ->obj_func ) [ 17 ] ) ( ras , ctx ) ) ;
	pipe = ctx->ctx_pipe_type;
	( sh_fb_attrs . rop ) = ctx ->CTX_ROP ; 
	( sh_fb_attrs . plane_enable ) = ( Unsgn32 ) ctx ->CTX_PLANE_ENABLE ; 
	( sh_fb_attrs . col ) = ( ( ( ( COLOR * ) ( &( ctx ->CTX_COLOR ) ) ) ->c_index . i ) ) ; 
	( sh_fb_gc . org . x ) = ( ( fract ) ( ( ras ->RAS_ORG . x ) *
	    ( 1 << 16 ) ) ) ; 
	( sh_fb_gc . org . y ) = ( ( fract ) ( ( ras ->RAS_ORG . y ) *
	    ( 1 << 16 ) ) ) ; 
	( sh_fb_gc . curve_pipe ) = sh_fb_curve_disp ; 
	( sh_fb_attrs . disp ) = ctx ->ctx_draw_disp &
	    ( 0x0E | 0x01 ) ; 
	( sh_fb_attrs . area_style ) = ctx ->CTX_AREA_STYLE ; 
	if ( ( sh_fb_attrs . fill_style ) = ctx ->CTX_FILL_STYLE ) { 
		( sh_fb_attrs . fill_style ) &= 3 ; 
		( sh_fb_attrs . fill_raster ) = ctx ->CTX_FILL_RASTER ; 
		( sh_fb_attrs . fill_origin ) = ctx ->CTX_FILL_ORG ; 
		( sh_fb_attrs . bcol ) = ( ( ( ( COLOR *
		    ) ( &( ctx ->CTX_BACK_COLOR ) ) ) ->c_index . i ) ) ; 
	};
	switch (path->path_disp | pipe | (how & ( 32 |
	    1 ) ) ) {

	default:
		;
		goto exit;

	case 1 | 0 | 16 :
	case 1 | 0 | 16 | 32 :
		if (( ( ( PATH_POINT * ) ( ( ( PATH ) ( path ) ) ->path_data ) ) +
		    path ->path_cur ) ->b . t != ( ( ( 8 <<
		    3 ) ) | ( 8 ) ) )
			if (!( ( ( PATH ) ( ( ( ( ( struct obj_hdr *) ( path ) ) -
			    1 ) ->obj_func ) [ 11 ] ) ( path ,
			     0 ) ) ) ) 
				goto exit ;
		goto dp_vec;
	case 1 | 2 | 16 :
	case 1 | 2 | 16 | 32 :
		if (( ( ( PATH_POINT * ) ( ( ( PATH ) ( path ) ) ->path_data ) ) +
		    path ->path_cur ) ->b . t != ( ( ( 8 <<
		    3 ) ) | ( 8 ) ) )
			if (!( ( ( PATH ) ( ( ( ( ( struct obj_hdr *) ( path ) ) -
			    1 ) ->obj_func ) [ 11 ] ) ( path ,
			     0 ) ) ) ) 
				goto exit ;
		goto dp_area;
	case 1 | 6 | 16 :
	case 1 | 6 | 16 | 32 :
		if (( ( ( PATH_POINT * ) ( ( ( PATH ) ( path ) ) ->path_data ) ) +
		    path ->path_cur ) ->b . t != ( ( ( 8 <<
		    3 ) ) | ( 8 ) ) )
			if (!( ( ( PATH ) ( ( ( ( ( struct obj_hdr *) ( path ) ) -
			    1 ) ->obj_func ) [ 11 ] ) ( path ,
			     0 ) ) ) ) 
				goto exit ;
		goto dp_outl;

	case 1 | 0 :
		if (path->path_ctx) {
			ctx = path->path_ctx;
			goto cur_vec;
		}
dp_vec:	 
		;
		goto rnd_vec;
	case 1 | 2 :
		if (path->path_ctx) {
			ctx = path->path_ctx;
			goto cur_area;
		}
dp_area: 
		;
		goto rnd_area;
	case 1 | 6 :
		if (path->path_ctx) {
			ctx = path->path_ctx;
			goto cur_outl;
		}
dp_outl: 
		;
		goto rnd_outl;

	case 1 | 0 | 32 :
cur_vec:
		if ( ctx ->ctx_pipe_flags ) 
			( ( *( ( TRANSFORM ) ( ctx ->ctx_ctm ) ) ->trans_val_func ) ( ctx ->ctx_ctm ) ) ;
		if ((path->path_cur =  ( ( ( CONTEXT ) ( ctx ) ) ->ctx_buf_ptr -
		    ( ( CONTEXT ) ( ctx ) ) ->ctx_buf_top ) ) >
		    path->path_mark) {
			mark = path->path_mark;
			path->path_mark = path->path_cur;
			( ( PATH ) ( ( ( ( ( struct obj_hdr *) ( ctx ->ctx_ctm ) ) -
			    1 ) ->obj_func ) [ 16 ] ) ( ctx ->ctx_ctm ,
			     path , mark ) ) ;
		}
		ctx =  ( sh_fb_gc . ctx ) ;
rnd_vec:
		if (!clip || (path->path_cur == 0)) 
			goto exit;

vec:	 
		;
		if ( clip ) { 
			extern CURSER sh_cursor ; 
			extern Unsgn8 sh_cursor_is_visible ; 
			if ( ( sh_cursor_is_visible &&
			    ras ->RAS_CURSOR_OVERLAP && ( ras ->ras_screen ->SCR_DEV_FD ==
			    sh_cursor ->CURS_RASTER ->ras_screen ->SCR_DEV_FD ) &&
			    ( ( sh_cursor ->curs_method ==
			    0 ) || ( ( sh_cursor ->curs_method ==
			    4 ) && ( ras ->RAS_MPG && ( ras ->RAS_MPG ->phys_planegroups &
			    sh_cursor ->curs_planegroups ) ) ) ) ) &&
			    !( ( sh_cursor ->CURS_ORG . y +
			    sh_cursor ->curs_dim . y < ( clip ->SHAPE_YMIN ) ) ||
			    ( sh_cursor ->CURS_ORG . y > ( clip ->SHAPE_YMAX ) ) ) &&
			    !( ( sh_cursor ->CURS_ORG . x +
			    sh_cursor ->curs_dim . x < ( clip ->SHAPE_XMIN ) ) ||
			    ( sh_cursor ->CURS_ORG . x > ( clip ->SHAPE_XMAX ) ) ) ) 
				( *( ( ( ( ( struct obj_hdr *) ( sh_cursor ) ) -
				    1 ) ->obj_func ) [ 5 ] ) ) ( sh_cursor ) ; 
		};  
		do { 
			register struct cg2fb *cg = ( ( struct cg2fb *) ( ( Sgn8 *) ( ( ras ) ->RAS_DATA ) +
			    sizeof ( union byteplane ) ) ) ; 
			register struct memropc *allrop =
			    &cg ->ropcontrol [ 8 ] . ropregs ; 
			cg ->ppmask . reg = ( Unsgn8 ) ( ( ( &( sh_fb_attrs ) ) ) ->plane_enable &
			    255 ) ; 
			( cg ) ->status . reg . ropmode =
			    ( sh_ROP_to_CG2_PIX_MODE [ ( Sgn32 ) ( ( & ( sh_fb_attrs ) ) ) -> rop ] ) ; 
			( ( cg ) ->ropcontrol [ ( 8 ) ] . ropregs . mrc_op =
			    ( sh_ROP_to_CG2_FUNC [ ( Sgn32 ) ( ( & ( sh_fb_attrs ) ) ) -> rop ] ) ) ; 
			( ( cg ) ->ropcontrol [ ( 8 ) ] . ropregs . mrc_pattern =
			    ( 0 ) ) ; 
			( cg ) ->ropcontrol [ ( 8 ) ] . prime . ropregs . mrc_source1 =
			    ( ( ( ( &( sh_fb_attrs ) ) ) ->col ) |
			    ( ( ( ( &( sh_fb_attrs ) ) ) ->col ) <<
			    8 ) ) ; 
			allrop ->mrc_mask1 = allrop ->mrc_mask2 =
			    allrop ->mrc_width = allrop ->mrc_opcount =
			    0 ; 
			allrop ->mrc_shift = 0x100 ; 
		} while ( 0 ) ; 
		rnd_func = ( ras ->ras_shape_clip * 5 ) +
		    ( ( ( SCREEN ) ( ras ->ras_screen ) ) ->SCR_STROKE_FUN ) ; 
		if ( ctx ->CTX_LINE_STYLE ) { 
			( sh_fb_attrs . bcol ) = ( ( ( ( COLOR *
			    ) ( &( ctx ->CTX_BACK_COLOR ) ) ) ->c_index . i ) ) ; 
			if ( ctx ->CTX_LINE_PATTERN ->PAT_SPACE !=
			    0.0 ) { 
				rnd_func = ( ras ->ras_shape_clip *
				    5 ) + ( ( ( SCREEN ) ( ras ->ras_screen ) ) ->SCR_DASH_FUN ) ; 
				 { 
					PATTERN tDashPat ; 
					int	tDashOff ; 
					tDashPat = ( ( ( CONTEXT ) ( ctx ) ) ->CTX_LINE_PATTERN ) ; 
					tDashOff = ( int
					    ) ( ( ( PATTERN ) tDashPat ) ->PAT_OFFSET ) ; 
					( sh_fb_attrs . dash_offset ) =
					    tDashOff ; 
					( sh_fb_attrs . dash_pat ) =
					    ( fract * ) ( ( ( PATTERN ) tDashPat ) ->PAT_DATA ) ; 
				} 
				( sh_fb_attrs . dash_idx ) =
				    0 ; 
			} 
		} 
		( sh_fb_gc . rnd_shape ) = ( ( RND_FUNC *
		    *) rnd_func ) [ 0 ] [ ctx -> ctx_draw_disp ] ; 
		( sh_fb_gc . rnd_line ) = ( ( RND_FUNC *
		    *) rnd_func ) [ 1 ] [ ( int ) ctx -> CTX_FILL_STYLE ] ;
		if (pathfg &  2 ) {
			pipe |=  4 ;
			( sh_fb_gc . hol_close ) = 1 ;
			*((PATH_POINT * ) & ( sh_fb_gc . hol_move ) ) =
			    *( ( PATH_POINT * ) & ( sh_fb_gc . pen ) ) ;
		}
		break;

	case 1 | 2 | 32 :
cur_area:
		if ( ctx ->ctx_pipe_flags ) 
			( ( *( ( TRANSFORM ) ( ctx ->ctx_ctm ) ) ->trans_val_func ) ( ctx ->ctx_ctm ) ) ;
		if ((path->path_cur =  ( ( ( CONTEXT ) ( ctx ) ) ->ctx_buf_ptr -
		    ( ( CONTEXT ) ( ctx ) ) ->ctx_buf_top ) ) >
		    path->path_mark) {
			mark = path->path_mark;
			path->path_mark = path->path_cur;
			( ( PATH ) ( ( ( ( ( struct obj_hdr *) ( ctx ->ctx_ctm ) ) -
			    1 ) ->obj_func ) [ 16 ] ) ( ctx ->ctx_ctm ,
			     path , mark ) ) ;
		}
		ctx =  ( sh_fb_gc . ctx ) ;
rnd_area:
		if (!clip) 
			goto exit;
		if (path->path_cur == 0) 
			empty = 1;

area:	 
		;
		rnd_func = ( ras ->ras_shape_clip * 5 ) +
		    ( ( ( SCREEN ) ( ras ->ras_screen ) ) ->SCR_FILL_FUN ) ; 
		( sh_fb_gc . rnd_pgon ) = ( ( RND_FUNC *
		    *) rnd_func ) [ 3 ] [ ( int ) ctx -> CTX_FILL_STYLE ] ; 
		( sh_fb_gc . rnd_shape ) = ( ( RND_FUNC *
		    *) rnd_func ) [ 0 ] [ ctx -> ctx_draw_disp ] ; 
		if ( empty ) { 
			do { 
				if ( ( !( ( ( RASTER ) ( ras ) ) ->RAS_SHARED ) ) &&
				    --( ( WXINFO * ) ( ras ) ->ras_infop ) ->w_srefcnt ==
				    0 ) 
					( *( int *) ( ( ( WXINFO *
					    ) ( ras ) ->ras_infop ) ->w_sunlockp ) ) =
					    0 ; 
			} while ( 0 ) ; 
			sh_cursor_lock -= 1 ; 
			return ; 
		};
		break;

	case 1 | 6 | 32 :
cur_outl:
		if ( ctx ->ctx_pipe_flags ) 
			( ( *( ( TRANSFORM ) ( ctx ->ctx_ctm ) ) ->trans_val_func ) ( ctx ->ctx_ctm ) ) ;
		if ((path->path_cur =  ( ( ( CONTEXT ) ( ctx ) ) ->ctx_buf_ptr -
		    ( ( CONTEXT ) ( ctx ) ) ->ctx_buf_top ) ) >
		    path->path_mark) {
			mark = path->path_mark;
			path->path_mark = path->path_cur;
			( ( PATH ) ( ( ( ( ( struct obj_hdr *) ( ctx ->ctx_ctm ) ) -
			    1 ) ->obj_func ) [ 16 ] ) ( ctx ->ctx_ctm ,
			     path , mark ) ) ;
		}
		ctx =  ( sh_fb_gc . ctx ) ;
rnd_outl:
		 {

			POINT_B2D width;
			int	apply;
			if (!clip || (path->path_cur ==
			    0)) 
				goto exit;
outl:
			;
			( ( ( ( PATH_POINT * ) ( ( ( PATH_POINT *
			    ) ( ( ( PATH ) ( path ) ) ->path_data ) ) +
			    ( ( ( PATH ) ( path ) ) ->path_cur ) ) ) ->b . t ) =
			    ( ( ( 8 << 3 ) ) | ( 8 ) ) ) ;
			apply = 0;
			pipe &= ~ 6 ;

			if (ctx->CTX_LINE_SIZE > 0) {
				sh_path_temp->path_ctx =
				    0 ;
				width.t =  0 | ( 4 << 3 ) ;
				width.x = width.y = ctx->CTX_LINE_SIZE;
				if (ctx->ctx_ctm)  
					( ( void ) ( ( ( ( ( struct obj_hdr *) ( ctx ->ctx_ctm ) ) -
					    1 ) ->obj_func ) [ 11 ] ) ( ctx ->ctx_ctm ,
					     &width ) ) ;
				if ( ( ( ( width . x ) >
				    0 ) ? ( width . x ) : -( width . x ) ) <
				    ( ( ( fract ) ( ( 3 ) *
				    ( 1 << 16 ) ) ) / ( 2 ) ) &&
				    ( ( ( width . y ) > 0 ) ?
				    ( width . y ) : -( width . y ) ) <
				    ( ( ( fract ) ( ( 3 ) *
				    ( 1 << 16 ) ) ) / ( 2 ) ) ) {
					goto vec_apply;
				}
				apply =  0x20 | 0x40 ;
				pipe |=  2 ;
				if (path =  ( ( PATH ) ( ( ( ( ( struct obj_hdr *) ( path ) ) -
				    1 ) ->obj_func ) [ 16 ] ) ( path ,
				     sh_path_temp , ctx , apply ) ) ) {  
					; 
				}
				goto area;
			}
vec_apply:
			if ( (ctx->CTX_LINE_STYLE !=  0 ) &&
			    (ctx->CTX_LINE_PATTERN !=  0 ) ) {
				apply =  0x20 ;
				if ( (ctx->CTX_LINE_PATTERN->PAT_SPACE !=
				    0.0 ) &&  ( ( path ) ->path_flags &
				    16 ) )
					apply |=  0x80 ;
			}
			if (path =  ( ( PATH ) ( ( ( ( ( struct obj_hdr *) ( path ) ) -
			    1 ) ->obj_func ) [ 16 ] ) ( path ,
			     sh_path_temp , ctx , apply ) ) ) {  
				; 
			}
			goto vec;
		}
	}

	( ( ( ( PATH_POINT * ) ( ( ( PATH_POINT * ) ( ( ( PATH ) ( path ) ) ->path_data ) ) +
	    ( ( ( PATH ) ( path ) ) ->path_cur ) ) ) ->b . t ) =
	    ( ( ( 8 << 3 ) ) | ( 8 ) ) ) ;
	( sh_fb_gc . pen ) . x = ctx ->CTX_RASTER_PEN . x +
	    ( sh_fb_gc . org . x ) ; 
	( sh_fb_gc . pen ) . y = ctx ->CTX_RASTER_PEN . y +
	    ( sh_fb_gc . org . y ) ; 
	( *( ( ( PATH_FUNC * ) ( ( ( SCREEN ) ( ras ->ras_screen ) ) ->SCR_PATH_FUN ) ) [ ( ( sh_fb_gc . pipe_type ) = pipe ) >> 1 ] ) ) ( ctx ,
	     path ->path_data ) ; 
	ctx ->CTX_RASTER_PEN . x = ( sh_fb_gc . pen ) . x -
	    ( sh_fb_gc . org . x ) ; 
	ctx ->CTX_RASTER_PEN . y = ( sh_fb_gc . pen ) . y -
	    ( sh_fb_gc . org . y ) ; 
	( ( struct cg2fb *) ( ( Sgn8 * ) ( ras ->RAS_DATA ) +
	    sizeof ( union byteplane ) ) ) ->ppmask . reg =
	    255 ;
exit:
	;
	do { 
		if ( ( !( ( ( RASTER ) ( ras ) ) ->RAS_SHARED ) ) &&
		    --( ( WXINFO * ) ( ras ) ->ras_infop ) ->w_srefcnt ==
		    0 ) 
			( *( int *) ( ( ( WXINFO * ) ( ras ) ->ras_infop ) ->w_sunlockp ) ) =
			    0 ; 
	} while ( 0 ) ;
	sh_cursor_lock -= 1 ;
	( ( ctx ) ->CTX_ERROR = sh_err_no ) ; 
	 { 
	}
	return(1);
}


#ident "acomp: (CDS) SPARCompilers 2.0 20 May 1992"
