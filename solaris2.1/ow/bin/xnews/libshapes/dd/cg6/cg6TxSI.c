#ident	"@(#)cg6TxS.c	23.6 91/07/24 SHAPES/CG6 SMI"





#ident	"@(#)shapes.h	23.3 91/07/07 LIBSHAPES/INCLUDE/DI SMI"







#ident	"@(#)sh_main.h	23.11 91/07/07 LIBSHAPES/INCLUDE SMI"






#ident	"@(#)config.h	23.7 91/08/20 LIBSHAPES/INCLUDE SMI"















typedef long    Sgn32;
typedef short   Sgn16;
typedef char    Sgn8;

typedef unsigned long Unsgn32;
typedef unsigned short Unsgn16;
typedef unsigned char Unsgn8;










#ident	"@(#)alloca.h	1.1	91/10/03 SMI"













typedef unsigned int OBJ_KEY;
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




extern Unsgn8   sh_error_get();
extern Unsgn8   sh_error_print();


#ident	"@(#)sh_class.h	23.4 91/11/28 LIBSHAPES/INCLUDE SMI"








typedef void   *OBJID;
typedef         OBJID(*CLASS_OPER) ();
typedef Unsgn8  CLASS_TYPE;
typedef Unsgn8  CLASS_ID;


typedef struct {
	CLASS_TYPE      type;
	CLASS_ID        id;
}               CLASS;


typedef struct {
	CLASS_ID        super;
	CLASS_OPER     *opers;
}               CLASS_DEF;


struct obj_hdr {
	unsigned int    obj_flags:8;
	unsigned int    obj_size:24;
	CLASS           obj_class;
	Unsgn16         obj_use;
	CLASS_OPER     *obj_func;
};



struct class {
	CLASS           CLASS_SUPER;
	CLASS_ID        CLASS_BASE;
	Unsgn8          CLASS_NUMOPERS;
	Unsgn16         CLASS_SIZE;
	CLASS_OPER     *CLASS_OPERS;
};






typedef enum {
	CLASS_SIZE,
	CLASS_NUMOPERS,
	CLASS_SUPER,
	CLASS_BASE,
	CLASS_OPERS
}               CLASS_attr;




























extern CLASS_TYPE 
sh_NewType_Class();
extern CLASS_ID 
sh_Create_Class();
extern OBJID 
sh_Create_Obj();
extern OBJID 
sh_Temp_Obj();
extern OBJID 
sh_New_Obj();
extern OBJID 
sh_Size_Obj();
extern OBJID 
sh_Copy_Obj();
extern void     sh_Set_Class();

extern CLASS    sh_class_none;
extern Unsgn8   sh_obj_dbg;
extern OBJ_KEY  sh_key;
extern struct class *sh_class_type[];


extern Sgn32    sh_shapes_family;

#ident	"@(#)sh_fract.h	23.4 91/07/07 LIBSHAPES/INCLUDE SMI"







typedef int     fract;

extern short    fract_overflows;

extern fract    frmul(), frdiv(), frsqrt();
extern fract    vfradd(), vfrsub(), vfrmul(), vfrdiv();










struct FRACT_STRUCT {
	short           integer;
	unsigned short  fractional;
};



#ident	"@(#)sh_point.h	23.10 91/07/07 LIBSHAPES/INCLUDE SMI"








typedef short   PT_type;















typedef struct {
	unsigned int    t;
	int             x, y;
}               POINT_B2D;
typedef struct {
	unsigned int    t;
	int             x, y, w;
}               POINT_B2H;
typedef struct {
	unsigned int    t;
	float           x, y;
}               POINT_F2D;
typedef struct {
	unsigned int    t;
	float           x, y, w;
}               POINT_F2H;




typedef union {
	POINT_F2H       f;
	POINT_B2H       b;
	POINT_B2D       i;
}               POINT;





typedef union {
	struct {
		unsigned short  dd, t;
		int             x, y;
	}               b;
	struct {
		unsigned short  dd, t;
		float           x, y;
	}               f;
}               PATH_POINT;


typedef struct {
	short           x, y;
}               COORD_2D;








#ident	"@(#)sh_color.h	23.5 91/07/07 LIBSHAPES/INCLUDE SMI"








typedef short   COL_type;

typedef struct {
	unsigned short  dd;
	COL_type        t;
	unsigned char   a, b, g, r;
}               COLOR_RGB;

typedef struct {
	unsigned short  dd;
	COL_type        t;
	unsigned char   a, v, s, h;
}               COLOR_HSV;

typedef struct {
	unsigned short  dd;
	COL_type        t;
	unsigned long   i;
}               COLOR_INDEX;

typedef union {
	COLOR_RGB       c_rgb;
	COLOR_HSV       c_hsv;
	COLOR_INDEX     c_index;
}               COLOR;















#ident	"@(#)sh_error.h	23.7 91/07/07 LIBSHAPES/INCLUDE SMI"








extern Unsgn8   sh_err_no;
extern char    *sh_err_msg;
extern void     sh_error_int();
extern void     sh_fatal_int();
extern void     sh_error_ctx();
extern void     sh_fatal_ctx();



























































































































































































#ident	"@(#)sh_class.h	23.4 91/11/28 LIBSHAPES/INCLUDE SMI"






#ident	"@(#)sh_SHAPE.h	23.6 91/07/07 LIBSHAPES/INCLUDE SMI"
















struct class_SHAPE {
#ident	"@(#)sh_SHAPE.ah	23.3 91/07/07 LIBSHAPES/INCLUDE SMI"






	Unsgn8          shape_flags;
	Unsgn8          SHAPE_SIZE;
	Sgn16           SHAPE_YMIN;
	Sgn16           SHAPE_YMAX;
	Sgn16           SHAPE_XMIN;
	Sgn16           SHAPE_XMAX;
	Sgn16           xeol;
	union {
		Sgn16           yeol;
		OBJID           obj;
	}               sh_data;

};

































extern SHAPE    sh_Box_Shape();
extern int      sh_UnionN_Shape();
extern SHAPE    sh_Write_Shape();





typedef void    (*RND_FUNC) ();
typedef PATH_POINT *(*PATH_FUNC) ();






#ident	"@(#)sh_CTX.h	23.13 91/11/28 LIBSHAPES/INCLUDE SMI"








typedef enum {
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
}               CTX_attr;






typedef Sgn32   CTX_pick_id;


typedef Unsgn8  CTX_shade;






typedef Unsgn8  CTX_rop;


typedef Unsgn32 CTX_plane_enable;


typedef Unsgn8  CTX_vdc_map;



typedef Unsgn8  CTX_area_style;



typedef Unsgn8  CTX_fill_style;




typedef Unsgn8  CTX_pipeline;



typedef Unsgn8  CTX_line_cap;



typedef Unsgn8  CTX_line_join;



typedef Unsgn8  CTX_line_style;





extern CONTEXT  sh_Create_Context();
extern CONTEXT  sh_Temp_Context();









struct class_CTX {
#ident	"@(#)sh_CTX.ah	23.8 91/07/07 LIBSHAPES/INCLUDE SMI"






	RASTER          CTX_RASTER;
	Unsgn8          CTX_ERROR;
	Unsgn8          CTX_TYPE;
	CTX_shade       CTX_SHADE;
	CTX_pipeline    CTX_PIPELINE;
	CTX_area_style  CTX_AREA_STYLE;
	CTX_fill_style  CTX_FILL_STYLE;
	CTX_rop         CTX_ROP;
	CTX_line_cap    CTX_LINE_CAP;
	CTX_line_join   CTX_LINE_JOIN;
	CTX_line_style  CTX_LINE_STYLE;
	unsigned int    ctx_pipe_flags:3;
	unsigned int    ctx_clip_area_set:2;
	unsigned int    ctx_pad:11;
	CTX_plane_enable CTX_PLANE_ENABLE;
	fract           CTX_LINE_SIZE;
	fract           CTX_MITER_LIMIT;
	PATTERN         CTX_LINE_PATTERN;
	COLOR           CTX_COLOR;
	COLOR           CTX_BACK_COLOR;
	TRANSFORM       CTX_VIEW_TRANSFORM;
	RASTER          CTX_FILL_RASTER;

	POINT_B2D       CTX_FILL_ORG;
	PATH            CTX_PATH;
	PATH            CTX_CLIP_PATH;

	struct obj_hdr  CTX_CLIP_AREA_hdr;
	struct class_SHAPE CTX_CLIP_AREA;

	POINT_B2H       CTX_RASTER_PEN;
	Unsgn32         CTX_FLATNESS;

	OBJ_KEY         ctx_clip_key;



	PATH_POINT     *ctx_buf_top;
	PATH_POINT     *ctx_buf_ptr;
	PATH_POINT     *ctx_buf_end;

	TRANSFORM       ctx_ctm;
	TRANSFORM       ctx_trans_construct;

	unsigned int    ctx_curve_form:4;
	unsigned int    ctx_curve_order:4;

	Unsgn8          ctx_pipe_type;
	Unsgn8          ctx_pipe_disp;
	Unsgn8          ctx_draw_disp;


	HALFTN          CTX_HALFTONE;


	Unsgn32         ctx_dd[4];
};



















#ident	"@(#)sh_CMAP.h	23.8 91/11/28 LIBSHAPES/INCLUDE SMI"








typedef enum {
	CMAP_INPUT,
	CMAP_OUTPUT,
	CMAP_SIZE,
	CMAP_IOCTL_INDEX
}               CMAP_attr;






typedef struct {
	Sgn16           index;
	Sgn16           count;
	Unsgn8         *red;
	Unsgn8         *green;
	Unsgn8         *blue;
}              *CMAP_RGB_UNPACKED, CMAP_RGB_UNPACKED_DATA;

typedef struct {
	Sgn16           index;
	Sgn16           count;
	Unsgn8         *red;
	Unsgn8         *green;
	Unsgn8         *blue;
	Unsgn8         *allocs;
}              *CMAP_RGB_UNPACKED_MASKED, CMAP_RGB_UNPACKED_MASKED_DATA;

typedef struct {
	Sgn16           index;
	Sgn16           count;
	Unsgn32        *rgb;
}              *CMAP_RGB_PACKED, CMAP_RGB_PACKED_DATA;











extern CMAP     sh_Create_Cmap();
extern CMAP     sh_Temp_Cmap();


struct class_CMAP {
#ident	"@(#)sh_CMAP.ah	23.7 91/07/07 LIBSHAPES/INCLUDE SMI"






	COL_type        CMAP_INPUT;
	COL_type        CMAP_OUTPUT;
	short           CMAP_SIZE;
	int             (*cmap_apply_func) ();
	char            cmap_depth;
	char            cmap_flags;
	SCREEN          cmap_screen;
	short           cmap_hwindex;
	short           cmap_vindex;
	short           cmap_hwcount;
	OBJID           cmap_data;

};






#ident	"@(#)sh_CURSOR.h	23.12 91/07/07 LIBSHAPES/INCLUDE SMI"







#ident	"@(#)sh_mpg.h	1.11 91/07/07 LIBSHAPES/INCLUDE SMI"







typedef struct {
	Unsgn16         width;
	Unsgn16         height;
}               DIMS;

typedef struct per_visual_info {
	Unsgn8          number_hwcmaps;
	Unsgn8          visual_depth;
	Unsgn8          bits_per_pixel;
	Unsgn8          dynamic;
	Unsgn8          direct;
	Unsgn32         red_mask;
	Unsgn32         green_mask;
	Unsgn32         blue_mask;
	int             red_offset;
	int             green_offset;
	int             blue_offset;
	short           bits_per_rgb;
	short           colormap_entries;
	Unsgn8          nplanes;
	Unsgn8          number_buffers;
	Unsgn8          allowable_default;
	Unsgn8          exported;


	Unsgn8          allplanes_member;

	CT              lri;
	CT              mri;
	WID_TABLE       wtable;
	Unsgn16         overload_count;
}              *PER_VISUAL_INFO;





struct visual_info {
	DIMS            scrsize_pix;
	DIMS            scrsize_mm;
	DIMS            cursor_best_size;
	DIMS            stipple_best_size;
	DIMS            tile_best_size;
	char           *colorname_path;
	Unsgn8          preferred_visual;
	Unsgn8          sv_support_level;
	Unsgn8          nvinfo;
	struct per_visual_info *vinfo;
};



struct sh_mpg {
	unsigned int    buffer_count:4;
	WID             wid;
	Unsgn8          read_buffer;
	Unsgn8          write_buffer;
	Unsgn8          display_buffer;
	Unsgn8          visual_index;
	Unsgn8          flavor;
	Unsgn16         plane_group;
	int             phys_planegroups;
	CT              ct;
	char           *mpg_info;
	char           *private;
};



typedef enum {
	CURS_RASTER,
	CURS_COLORS,
	CURS_ORG,
	CURS_UPDATE,
	CURS_HOT_SPOT,
	CURS_IMAGE_RASTER,
	CURS_MASK_RASTER,
	CURS_NEEDS_CUES,
	CURS_GRAB_PAGE
}               CURS_attr;


















extern Unsgn8   sh_cursor_lock;
extern Sgn32    sh_imm_status;























struct class_CURSER {
#ident	"@(#)sh_CURSOR.ah	23.6 91/07/07 LIBSHAPES/INCLUDE SMI"






	RASTER          CURS_RASTER;
	COLOR           CURS_COLOR;
	COLOR           CURS_BACK_COLOR;
	COORD_2D        CURS_ORG;
	COORD_2D        CURS_HOT_SPOT;
	RASTER          CURS_IMAGE_RASTER;
	RASTER          CURS_MASK_RASTER;
	unsigned int    CURS_NEEDS_CUES:1;
	int            *CURS_GRAB_PAGE;

	unsigned int    curs_is_valid:1;
	unsigned int    curs_backing_is_valid:1;
	unsigned int    curs_method:3;
	RASTER          curs_backing_raster;
	struct obj_hdr  curs_clip_shape_hdr;
	struct class_SHAPE curs_clip_shape;
	COLOR           curs_color_frgd;
	COLOR           curs_color_bkgd;
	COORD_2D        curs_prev_org;
	COORD_2D        curs_dim;
	int             curs_planegroups;
};

#ident	"@(#)sh_RAS.h	23.33 92/07/06 LIBSHAPES/INCLUDE SMI"







typedef         RASTER(*RAS_type) ();






extern RASTER   sh_RAS_MEMORY();
extern RASTER   sh_RAS_SCREEN();
extern RASTER   sh_RAS_CHILD();
extern SHAPE    sh_Shape_Raster();
extern SHAPE    sh_Clip_Raster();



typedef enum {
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
}               RAS_attr;












typedef Unsgn8  RAS_data_type;
























struct class_RAS {
#ident	"@(#)sh_RAS.ah	23.18 92/10/08 LIBSHAPES/INCLUDE SMI"






	Unsgn8          RAS_DEPTH;
	unsigned int    RAS_AREA_STYLE:3;
	unsigned int    RAS_CURSOR_OVERLAP:1;
	unsigned int    RAS_SMOOTH_SCROLL:1;
	unsigned int    RAS_ANTI_ALIAS:1;
	unsigned int    RAS_CACHE_REQUESTED:1;
	unsigned int    RAS_CACHED:1;
	unsigned int    RAS_DOUBLE_BUFFERED:1;
	unsigned int    RAS_BUFFER:1;
	unsigned int    RAS_SHARED_RETAINED:1;
	unsigned int    RAS_SHARED_PIXMAP:1;
	unsigned int    RAS_SHARED:1;
	unsigned int    ras_parent:1;
	unsigned int    ras_type_index:2;
	unsigned int    ras_depth_index:2;
	unsigned int    ras_shape_clip:1;
	unsigned int    ras_complex_clip:1;
	unsigned int    ras_private:1;
	unsigned int    ras_clip_area_set:1;
	RAS_type        RAS_TYPE;
	Unsgn32         RAS_PLANE_ENABLE;
	CMAP            RAS_CMAP;
	COORD_2D        RAS_ORG;
	COORD_2D        RAS_DIM;
	struct obj_hdr  RAS_CLIP_AREA_hdr;
	struct class_SHAPE RAS_CLIP_AREA;
	unsigned char  *RAS_DATA;
	Unsgn32         RAS_LINEBYTES;

	SCREEN          ras_screen;
	COORD_2D        ras_base;
	struct obj_hdr  ras_clip_shape_hdr;
	struct class_SHAPE ras_clip_shape;
	OBJ_KEY         ras_clip_key;

	MPG             RAS_MPG;
	RASTER          RAS_DB_SIBLING;
	SCREEN          rache_screen;

	Unsgn32        *ras_infop;



};












#ident	"@(#)sh_SHAPE.h	23.6 91/07/07 LIBSHAPES/INCLUDE SMI"







#ident	"@(#)sh_win_grab.h	23.28 92/01/21 LIBSHAPES/INCLUDE SMI"















#ident	"@(#)types.h	1.5	90/01/05 SMI"











#ident	"@(#)machtypes.h	1.3	90/01/20 SMI"




typedef struct _physadr {
	int             r[1];
}              *physadr;

typedef struct _label_t {
	int             val[2];
}               label_t;

typedef unsigned char lock_t;






typedef unsigned char uchar_t;
typedef unsigned short ushort_t;
typedef unsigned int uint_t;
typedef unsigned long ulong_t;

typedef char   *caddr_t;
typedef long    daddr_t;
typedef long    off_t;
typedef short   cnt_t;

typedef ulong_t paddr_t;
typedef uchar_t use_t;
typedef short   sysid_t;
typedef short   index_t;
typedef enum boolean {
	B_FALSE, B_TRUE
}               boolean_t;


typedef long long longlong_t;
typedef unsigned long long u_longlong_t;

typedef longlong_t offset_t;
typedef longlong_t diskaddr_t;


typedef union lloff {
	offset_t        _f;
	struct {
		long            _u;
		off_t           _l;
	}               _p;
}               lloff_t;

typedef union lldaddr {
	diskaddr_t      _f;
	struct {
		long            _u;
		daddr_t         _l;
	}               _p;
}               lldaddr_t;

typedef ulong_t k_fltset_t;



typedef long    id_t;








typedef ulong_t major_t;
typedef ulong_t minor_t;




typedef short   pri_t;


typedef ushort_t o_mode_t;
typedef short   o_dev_t;
typedef ushort_t o_uid_t;
typedef o_uid_t o_gid_t;
typedef short   o_nlink_t;
typedef short   o_pid_t;
typedef ushort_t o_ino_t;




typedef int     key_t;
typedef ulong_t mode_t;

typedef long    uid_t;

typedef uid_t   gid_t;
typedef ulong_t nlink_t;
typedef ulong_t dev_t;
typedef ulong_t ino_t;
typedef long    pid_t;

typedef uint_t  size_t;

typedef int     ssize_t;


typedef long    time_t;

typedef long    clock_t;



typedef unsigned char unchar;
typedef unsigned short ushort;
typedef unsigned int uint;
typedef unsigned long ulong;










typedef long    hostid_t;




typedef unsigned char u_char;
typedef unsigned short u_short;
typedef unsigned int u_int;
typedef unsigned long u_long;
typedef struct _quad {
	long            val[2];
}               quad;











#ident	"@(#)select.h	1.4	89/11/09 SMI"











#ident	"@(#)time.h	1.2	90/05/11 SMI"





struct timeval {
	long            tv_sec;
	long            tv_usec;
};

struct timezone {
	int             tz_minuteswest;
	int             tz_dsttime;
};



















struct itimerval {
	struct timeval  it_interval;
	struct timeval  it_value;
};






typedef struct timestruc {
	time_t          tv_sec;
	long            tv_nsec;
}               timestruc_t;


typedef longlong_t hrtime_t;


int             adjtime(struct timeval *, struct timeval *);
int             getitimer(int, struct itimerval *);
int             setitimer(int, struct itimerval *, struct itimerval *);








#ident	"@(#)time.h	1.2	90/03/30 SMI"





struct tm {
	int             tm_sec;
	int             tm_min;
	int             tm_hour;
	int             tm_mday;
	int             tm_mon;
	int             tm_year;
	int             tm_wday;
	int             tm_yday;
	int             tm_isdst;
};


extern clock_t  clock(void);
extern double   difftime(time_t, time_t);
extern time_t   mktime(struct tm *);
extern time_t   time(time_t *);
extern char    *asctime(const struct tm *);
extern char    *ctime(const time_t *);
extern struct tm *gmtime(const time_t *);
extern struct tm *localtime(const time_t *);
extern size_t   strftime(char *, size_t, const char *, const struct tm *);

extern void     tzset(void);

extern char    *tzname[2];



extern long     timezone;
extern int      daylight;


extern int      cftime(char *, char *, const time_t *);
extern int      ascftime(char *, const char *, const struct tm *);
extern long     altzone;
extern struct tm *getdate(const char *);
extern int      getdate_err;










typedef long    fd_mask;

typedef struct fd_set {
	fd_mask         fds_bits[(((1024) + (((sizeof(fd_mask) * 8)) - 1)) / ((sizeof(fd_mask) * 8)))];
}               fd_set;





extern int      select(int, fd_set *, fd_set *, fd_set *, struct timeval *);







#ident	"@(#)shapes.h	23.3 91/07/07 LIBSHAPES/INCLUDE/DI SMI"






#ident	"@(#)sh_SHAPE.h	23.6 91/07/07 LIBSHAPES/INCLUDE SMI"







#ident	"@(#)sh_CTX.h	23.13 91/11/28 LIBSHAPES/INCLUDE SMI"






#ident	"@(#)sh_RAS.h	23.33 92/07/06 LIBSHAPES/INCLUDE SMI"






#ident	"@(#)sh_PATH.h	23.6 91/11/28 LIBSHAPES/INCLUDE SMI"









typedef enum {
	PATH_TYPE,
	PATH_SIZE,
	PATH_DATA
}               PATH_attr;





typedef Unsgn8  PATH_type;







typedef struct {
	Unsgn32         t;
}               PATH_ITEM_TYPE;




typedef enum {
	PATH_CURVE_BEZIER,
	PATH_CURVE_BSPLINE
}               PATH_curve_form;

typedef struct {
	unsigned short  dd, t;
	PATH_curve_form form:8;
	unsigned char   order;
}               PATH_ITEM_CURVE;




typedef union {
	PATH_ITEM_TYPE  type;
	COLOR           color;
	POINT           point;
	short           rect;
	PATH_ITEM_CURVE curve;
}               PATH_ITEM;




extern PATH     sh_Create_Path();
extern PATH     sh_Temp_Path();










struct class_PATH {
#ident	"@(#)sh_PATH.ah	23.2 91/07/07 LIBSHAPES/INCLUDE SMI"






	PATH_type       PATH_TYPE;

	Unsgn8          path_rendered;
	Unsgn8          path_flags;
	Unsgn8          path_disp;
	OBJID           path_data;
	Unsgn32         path_cur;
	Unsgn32         path_end;
	CONTEXT         path_ctx;
	PATH            path_parent;
	PATH            path_child;
	Unsgn32         path_penofs;
	Unsgn32         path_mark;
	Unsgn32         path_analysis;
};

typedef struct {
	PATH_ITEM      *(*prd_func) ();
	struct obj_hdr  prd_obj;
	struct class_PATH prd_path;
}               PATHREADER;












extern SHAPE    sh_empty_shape;


#ident	"@(#)sh_TRANS.h	23.8 91/11/28 LIBSHAPES/INCLUDE SMI"








typedef float   MTX_FLT[4][4];


typedef enum {
	TRANS_TYPE,
	trans_data
}               TRANS_attr;


typedef Unsgn8  TRANS_type;





typedef char    TRANS_axis;




extern TRANSFORM sh_Create_Transform();


struct class_TRANS {
#ident	"@(#)sh_TRANS.ah	23.4 91/07/07 LIBSHAPES/INCLUDE SMI"






	OBJ_KEY         trans_key;
	Unsgn8          TRANS_TYPE;

	Unsgn8          trans_flags;
	unsigned int    trans_mode:3;
	unsigned int    trans_select:5;
	CONTEXT         trans_ctx;
	void            (*trans_val_func) ();
	MTX_FLT         trans_data;
	SCREEN          trans_screen;
};













#ident	"@(#)sh_CMAP.h	23.8 91/11/28 LIBSHAPES/INCLUDE SMI"






#ident	"@(#)sh_scr_dev.h	23.9 92/06/18 LIBSHAPES/INCLUDE SMI"














#ident	"@(#)sh_point.h	23.10 91/07/07 LIBSHAPES/INCLUDE SMI"






#ident	"@(#)sh_SCR.h	23.13 91/07/07 LIBSHAPES/INCLUDE/DI SMI"










typedef unsigned int (*INT_FUNC) ();


typedef enum {
	SCR_VISUAL_INFO
}               SCR_attr;






struct class_SCR {
#ident	"@(#)sh_SCR.ah	23.11 91/07/07 LIBSHAPES/INCLUDE/DI SMI"






	Unsgn8          SCR_NAME[20];
	Unsgn8          SCR_PHYS_DEV;
	Unsgn8          SCR_VIRT_DEV;
	Unsgn8          SCR_DEPTH;
	Unsgn8          scr_depth_index;
	Unsgn16         SCR_CMAP_SIZE;
	Unsgn16         SCR_LINEBYTES;
	Unsgn16         SCR_WIDTH;
	Unsgn16         SCR_HEIGHT;
	Unsgn16         SCR_ACCESSABLE_WIDTH;
	Unsgn16         SCR_ACCESSABLE_HEIGHT;
	int             SCR_DEV_FD;
	int             SCR_WIN_FD;
	Unsgn32         SCR_MAX_PLANE_MASK;
	Unsgn32         SCR_NUMBER_OF_CLIENTS;
	Sgn32           SCR_DB_RAS_COUNT;
	Unsgn8         *SCR_RAS_START;
	CMAP           *SCR_CMAPS;
	Unsgn8          SCR_NUM_HWCMAPS;
	PATH_FUNC      *SCR_PATH_FUN;
	RND_FUNC       *SCR_STROKE_FUN;
	RND_FUNC       *SCR_DASH_FUN;
	RND_FUNC       *SCR_FILL_FUN;
	RND_FUNC       *SCR_COPY_FUN;
	RND_FUNC       *SCR_GLYPH_FUN;
	RND_FUNC       *SCR_TRANS_FUN;
	VISUAL_INFO     SCR_VISUAL_INFO;
	Unsgn8          SCR_VINDEX;
	struct class_SCR **SCR_PSCREENS;
	char           *SCR_PRIVATE;
	unsigned int    SCR_EXTERN_CURSOR:1;
	unsigned int    SCR_RACHE_ENABLED:1;
	unsigned int    SCR_RACHE_OFF:1;
	unsigned int    SCR_HAS_HDB:1;
	unsigned int    SCR_EXTCUR_IMAGE_LOCK:1;

	INT_FUNC       *SCR_EXTCUR_IMAGE_LOCK_FUN;

	unsigned char  *SCR_EXTCUR_IMAGE_LOCK_HANDLE;

};


typedef struct {
	char           *sd_name;
	                SCREEN(*sd_open) ();
}               SCRDEV;

extern SCREEN   sh_Scr_Virt[];
extern SCRDEV   sh_Scr_Dev[];
extern int      Create_Screen_Cmaps();

#ident	"@(#)shape.h	23.6 91/07/07 LIBSHAPES/INCLUDE/DI SMI"









typedef Sgn16   ENTRY;
typedef Unsgn16 UENTRY;





















typedef Unsgn32 *WX_LOCKP_T;

typedef struct curg_mpr {
	Unsgn32         curg_linebytes;
	COORD_2D        curg_dim;
	Unsgn8          curg_depth;

}               CURG_MPR;

typedef struct curg_info {

	long            c_magic;
	u_int           c_filesuffix;
	caddr_t         c_pad;
	int             c_scurgfd;
	int             c_ref_cnt;
	int             c_state_flag;
	int             c_chng_cnt;
	int             c_index;
	COORD_2D        c_org;
	COORD_2D        c_hot_spot;
	int             c_offset;
	CURG_MPR       *c_sptr;
	Unsgn32         c_cookie;
	WX_LOCKP_T      c_slockp;
	WX_LOCKP_T      c_sunlockp;
	int             c_locktype;
	int             c_smemsize;


	CURG_MPR        c_saved_under;
}               CURGINFO;



typedef struct shared_retained_gx_info {
	Sgn16           basex;
	Sgn16           basey;
	Unsgn8          mode;
	Unsgn8          pad2[15];
}               SHARED_RETAINED_GX_INFO;


typedef union shared_retained_device_info {
	SHARED_RETAINED_GX_INFO gx;
}               SHARED_RETAINED_DEVICE_INFO;


typedef struct shared_retained_info {
	Unsgn32         magic;
	Unsgn8          version;
	Unsgn8          obsolete;
	Unsgn8          device;
	Unsgn8          cached;
	Unsgn32         s_cacheseq;
	Unsgn32         s_modified;
	Unsgn8         *s_wxlink;
	Unsgn32         first_mmap_offset;
	Unsgn32         device_offset;
	Sgn16           width;
	Sgn16           height;
	Unsgn32         linebytes;
	Unsgn32         s_fd;
	Unsgn32         s_size;
	Unsgn8         *s_pixels;
	Unsgn8          fn[256];
	Unsgn8          scr_name[32];
	Unsgn32         c_fd;
	Unsgn32         c_size;
	Unsgn8         *c_pixels;
	Unsgn32         c_modified;
	Unsgn32         c_cacheseq;
	Unsgn8          pad1[156];
	SHARED_RETAINED_DEVICE_INFO dev_info;
}               SHARED_RETAINED_INFO;


typedef struct shrx_client {
	Unsgn32         c_fd;
	Unsgn32         c_size;
	Unsgn8         *c_pixels;
	Unsgn32         c_modified;
	Unsgn32         c_cacheseq;
}               SHRX_CLIENT;





typedef struct shpx_entry_0 {
	Unsgn32         s_fd;
	Unsgn32         offset;
	Unsgn32         s_size;
}               SHPX_ENTRY_0;


typedef struct shpx_entry_1 {
	Sgn32           s_num_shpx;
	Unsgn32         s_dir_seq;
	Unsgn32         s_next_offset;
}               SHPX_ENTRY_1;


typedef struct shpx_entry {
	Unsgn32         xid;
	Unsgn32         offset;
	Unsgn32         size;
}               SHPX_ENTRY;


typedef union shpx_directory {
	SHPX_ENTRY_0    shpx_entry_0;
	SHPX_ENTRY_1    shpx_entry_1;
	SHPX_ENTRY      shpx_entry;
}               SHPX_DIRECTORY;


typedef struct shpx_client_entry {
	Unsgn32         cid;
	SHPX_DIRECTORY *shpx_directory;
	Unsgn32         fd;
	Unsgn32         size;
}               SHPX_CLIENT_ENTRY;



typedef struct shared_pixmap_info {
	Unsgn32         magic;
	Unsgn8          version;
	Unsgn8          obsolete;
	Unsgn8          device;
	Unsgn8          cached;
	Unsgn32         s_cacheseq;
	Unsgn32         s_modified;
	Unsgn32         data_offset;
	Unsgn32         device_offset;
	Sgn16           width;
	Sgn16           height;
	Unsgn32         linebytes;
	Unsgn32         s_fd;
	Unsgn32         s_size;
	Unsgn32         s_dir_index;
	SHPX_DIRECTORY *s_shpx_dir;
	Unsgn8         *s_pixels;
	Unsgn8          scr_name[32];
	Unsgn8          pad1[16];
	SHARED_RETAINED_DEVICE_INFO dev_info;
}               SHARED_PIXMAP_INFO;


typedef struct shpx_client {
	Unsgn32         c_fd;
	Unsgn32         c_size;
	Unsgn8         *c_pixels;
	Unsgn32         c_modified;
	Unsgn32         c_cacheseq;
	Unsgn32         c_dir_index;
	Unsgn32         c_dir_seq;
	SHPX_DIRECTORY *c_shpx_dir;
}               SHPX_CLIENT;













typedef struct wx_gt {
	char            gt_buf_pg[8];
	char            gt_nfcs;
	char            gt_fcs[4];
	char            gt_buf_fcs[8];
	union {
		Unsgn32         c_32[2];
		Unsgn8          c_8[8];
	}               gt_fc_col;
}               GT;


typedef struct wx_egret {
	short           number_wids;
	short           start_wid;
	short           wid;
	char            buf_gids[2];
}               EGRET;

typedef struct wx_quadro {
	short           legocb;
	caddr_t         bufaddr[2];
}               QUADRO;

typedef struct wx_campus2 {
	short           campus2cb;
	short           xvalue;
	char            buf_pgids[4];
}               CAMPUS2;

typedef struct wx_dbinfo {
	short           number_buffers;
	short           read_buffer;
	short           write_buffer;
	short           display_buffer;
	off_t           wx_vrtctroff;
	Unsgn32         wx_vert_ctr;
	Unsgn32        *wx_cvrtcntr;
	Unsgn32        *wx_svrtcntr;
	Unsgn32         wx_db_token;
	Unsgn32         WID;
	Unsgn32         UNIQUE;
	union {
		struct wx_gt    hawk;
		struct wx_egret egret;
		struct wx_quadro quadro;
		struct wx_campus2 campus2;
		char            pad[128];
	}               device;
	Unsgn32         wx_db_swapint;
}               DBINFO;

typedef struct wx_winfo {

	unsigned long   w_flag;
	long            w_magic;
	long            w_version;
	WX_LOCKP_T      w_cunlockp;



	int             w_sinfofd;
	int             w_sdevfd;
	WX_LOCKP_T      w_slockp;
	int             w_srefcnt;


	char            w_devname[20];
	int             w_cinfofd;
	int             w_cdevfd;
	int             w_crefcnt;
	Unsgn32         w_cookie;
	Unsgn32         w_filesuffix;
	WX_LOCKP_T      w_clockp;


	ENTRY          *w_cclipptr;

	u_int           w_scliplen;



	POINT_B2D       w_org;
	POINT_B2D       w_dim;


	long            w_clipoff;

	long            w_shapeoff;

	long            w_clipseq;
	long            w_ccliplen;

	ENTRY          *w_sclipptr;

	u_long          filler[2];




	u_int           c_filesuffix;
	CURGINFO       *c_sinfo;
	CURGINFO       *c_cinfo;
	int             c_cfd;



	short           w_number_wids;
	short           w_start_wid;
	short           w_wid;
	short           w_wid_pad;



	struct {
		int             xleft, ytop;
		int             width, height;
	}               w_window_boundary;

	struct wx_dbinfo wx_dbuf;

	int             w_auxdevfd;
	char            w_auxdevname[20];
	short           w_auxdevid;
	short           w_auxserveronly;

	WX_LOCKP_T      w_sunlockp;
	int             w_extnd_seq;
	int             w_clientcnt;
	int             w_oldproto;
	int             w_locktype;

	struct wdev    *wdev;
	char           *w_srtndlink;

	u_int           w_chng_cnt;



	struct obj_hdr  w_shape_hdr;
	struct class_SHAPE w_shape;
	ENTRY           w_cliparray;
}               WXINFO;










typedef struct wx_client {
	WXINFO         *w_info;
	struct wx_client *w_next;
	caddr_t         w_client;
	int             w_clip_seq;
	int             w_extnd_seq;
	int             w_cinfofd;
	int             w_cdevfd;
	int             w_crefcnt;
	Unsgn32         w_cookie;
	WX_LOCKP_T      w_clockp;
	WX_LOCKP_T      w_cunlockp;
	ENTRY          *w_cclipptr;

	long            w_ccliplen;



	CURGINFO       *c_cinfo;
	int             c_cfd;
}               WXCLIENT;

typedef struct wx_winlist {
	WXINFO         *w_info;
	char           *clientp;
	struct wx_winlist *w_next;
	Unsgn32         w_cookie;
	int             w_refcnt;
}               WXWINLIST;





extern Unsgn32 *sh_wg_dummy;










extern caddr_t  sh_wg_wlist;








#ident	"@(#)sh_SCR.h	23.13 91/07/07 LIBSHAPES/INCLUDE/DI SMI"






#ident	"@(#)shape.h	23.6 91/07/07 LIBSHAPES/INCLUDE/DI SMI"






#ident	"@(#)fb_render.h	23.15 91/07/07 LIBSHAPES/INCLUDE/DI SMI"







#ident	"@(#)sh_SHAPE.h	23.6 91/07/07 LIBSHAPES/INCLUDE SMI"







#ident	"@(#)sh_CTX.h	23.13 91/11/28 LIBSHAPES/INCLUDE SMI"






#ident	"@(#)sh_CMAP.h	23.8 91/11/28 LIBSHAPES/INCLUDE SMI"






#ident	"@(#)shape.h	23.6 91/07/07 LIBSHAPES/INCLUDE/DI SMI"






#ident	"@(#)sh_ET.h	23.7 91/07/07 LIBSHAPES/INCLUDE/DI SMI"










typedef enum {
	ET_NEDGES,
	ET_START,
	ET_BOUND,
	ET_CUR,
	ET_LAST,
}               ET_attr;


typedef union {
	float           f;
	Sgn32           i;
}               EDGE_COORD;

typedef struct sh_poly_edge_table {
	Sgn8            direction;
	Unsgn8          edge_type;
	EDGE_COORD      xstart, ystart;
	EDGE_COORD      xend, yend;
	EDGE_COORD      wstart;
	EDGE_COORD      wend;
	union {
		struct {
			Sgn32           breserr;
			Sgn32           in1, in2, in3, in4;
		}               line_2d;
		struct {
			SHAPE           shape;
			ENTRY          *y_ptr;
			EDGE_COORD      x[2], y[2], w[2];
		}               curve_2d;
	}               edge;
	struct sh_poly_edge_table *nxt;
}               POLY_EDGE;

typedef struct et_blk {
	struct et_blk  *et_next;
	struct et_blk  *et_prev;
}              *ET_BLK;

struct class_ET {
#ident	"@(#)sh_ET.ah	23.2 91/07/07 LIBSHAPES/INCLUDE/DI SMI"






	ET_BLK          et_next;
	ET_BLK          et_this;
	short           ET_NEDGES;
	POLY_EDGE      *ET_START;
	POLY_EDGE      *ET_BOUND;
	POLY_EDGE      *ET_CUR;
	POLY_EDGE      *ET_LAST;
	POLY_EDGE      *et_end;
};






extern ET       sh_Static_Et();




























#ident	"@(#)stdio.h	1.2	90/03/29 SMI"



typedef long    fpos_t;














typedef struct {
	int             _cnt;
	unsigned char  *_ptr;
	unsigned char  *_base;
	unsigned char   _flag;
	unsigned char   _file;
}               FILE;

extern FILE     __iob[20];
extern FILE    *_lastbuf;
extern unsigned char *_bufendtab[];
extern unsigned char _sibuf[], _sobuf[];


extern int      remove(const char *);
extern int      rename(const char *, const char *);
extern FILE    *tmpfile(void);
extern char    *tmpnam(char *);
extern int      fclose(FILE *);
extern int      fflush(FILE *);
extern FILE    *fopen(const char *, const char *);
extern FILE    *freopen(const char *, const char *, FILE *);
extern void     setbuf(FILE *, char *);
extern int      setvbuf(FILE *, char *, int, size_t);

extern int      fprintf(FILE *, const char *,...);

extern int      fscanf(FILE *, const char *,...);

extern int      printf(const char *,...);

extern int      scanf(const char *,...);

extern int      sprintf(char *, const char *,...);

extern int      sscanf(const char *, const char *,...);
extern int      vfprintf(FILE *, const char *, void *);
extern int      vprintf(const char *, void *);
extern int      vsprintf(char *, const char *, void *);
extern int      fgetc(FILE *);
extern char    *fgets(char *, int, FILE *);
extern int      fputc(int, FILE *);
extern int      fputs(const char *, FILE *);
extern int      getc(FILE *);
extern int      getchar(void);
extern char    *gets(char *);
extern int      putc(int, FILE *);
extern int      putchar(int);
extern int      puts(const char *);
extern int      ungetc(int, FILE *);
extern size_t   fread(void *, size_t, size_t, FILE *);
#pragma	int_to_unsigned fread
extern size_t   fwrite(const void *, size_t, size_t, FILE *);
#pragma	int_to_unsigned fwrite
extern int      fgetpos(FILE *, fpos_t *);
extern int      fseek(FILE *, long, int);
extern int      fsetpos(FILE *, const fpos_t *);
extern long     ftell(FILE *);
extern void     rewind(FILE *);
extern void     clearerr(FILE *);
extern int      feof(FILE *);
extern int      ferror(FILE *);
extern void     perror(const char *);

extern int      __filbuf(FILE *);
extern int      __flsbuf(int, FILE *);




extern FILE    *fdopen(int, const char *);
extern char    *ctermid(char *);
extern int      fileno(FILE *);





extern FILE    *popen(const char *, const char *);
extern char    *cuserid(char *);
extern char    *tempnam(const char *, const char *);
extern int      getw(FILE *);
extern int      putw(int, FILE *);
extern int      pclose(FILE *);












#ident	"@(#)fcntl.h	1.2	90/03/28 SMI"
















#ident	"@(#)fcntl.h	1.4	89/11/09 SMI"

























typedef struct flock {
	short           l_type;
	short           l_whence;
	off_t           l_start;
	off_t           l_len;
	long            l_sysid;
	pid_t           l_pid;
	long            pad[4];
}               flock_t;











extern int      fcntl(int, int,...);
extern int      open(const char *, int,...);
extern int      creat(const char *, mode_t);




extern Sgn32    sh_imm_status;
extern Sgn32   *sh_imm_tec;
extern Sgn32   *sh_imm_mem;
extern CONTEXT  sh_imm_ctx;
extern RASTER   sh_imm_ras;

typedef struct {

	struct obj_hdr  et_hdr;
	struct class_ET et;


	CONTEXT         ctx;
	Unsgn8          curve_form, curve_order;
	POINT_B2D       org;
	Sgn32           xoff, yoff;
	POINT_B2H       pen;
	POINT_B2H       hol_move;
	Unsgn8          hol_close;
	Unsgn8          pipe_disp;
	Unsgn8          pipe_type;



	RND_FUNC        rnd_line;
	RND_FUNC        rnd_curve;
	RND_FUNC        rnd_pgon;
	RND_FUNC        rnd_shape;
	RND_FUNC        rnd_copy;
	RND_FUNC        rnd_glyph;
	PATH_FUNC       curve_pipe;
}               FBREND;


typedef struct {
	Unsgn32         col;
	Unsgn32         bcol;
	CTX_rop         rop;
	Unsgn32         disp;
	Unsgn32         plane_enable;
	Unsgn32         area_style;
	Unsgn32         fill_style;
	RASTER          fill_raster;
	POINT_B2D       fill_origin;
	Unsgn32         dash_idx;
	Unsgn32         dash_offset;
	fract          *dash_pat;
	Unsgn8          aa;
}               FBATTR;



extern FBREND   sh_fb_gc;


extern FBATTR   sh_fb_attrs;












#ident	"@(#)lg_SCR.h	1.8 92/07/09 SHAPES/CG6 SMI"







#ident	"@(#)tec.h	23.6 91/11/15 SHAPES/CG6 SMI"















































#ident	"@(#)fbc.h	23.8 91/07/24 SHAPES/CG6 SMI"









typedef struct FBC {



	Unsgn32         pad1;


	Unsgn32         fbc_MISC;


	Unsgn32         fbc_CLIPCHECK;
	Unsgn32         fbc_pad2;


	Sgn32           fbc_STATUS;
	Sgn32           fbc_DRAWSTATUS;
	Sgn32           fbc_BLITSTATUS;
	Unsgn32         fbc_FONT;
	Unsgn32         fbc_pad3[24];


	Unsgn32         fbc_X0, fbc_Y0;
	Unsgn32         fbc_pad4[2];
	Unsgn32         fbc_X1, fbc_Y1;
	Unsgn32         fbc_pad5[2];
	Unsgn32         fbc_X2, fbc_Y2;
	Unsgn32         fbc_pad6[2];
	Unsgn32         fbc_X3, fbc_Y3;
	Unsgn32         fbc_pad7[2];


	Unsgn32         fbc_RASTEROFFX, fbc_RASTEROFFY;
	Unsgn32         fbc_pad8[2];


	Unsgn32         fbc_AUTOINCX, fbc_AUTOINCY;
	Unsgn32         fbc_pad9[2];


	Unsgn32         fbc_CLIPMINX, fbc_CLIPMINY;
	Unsgn32         fbc_pad10[2];
	Unsgn32         fbc_CLIPMAXX, fbc_CLIPMAXY;
	Unsgn32         fbc_pad11[2];


	Unsgn32         fbc_FCOLOR;
	Unsgn32         fbc_BCOLOR;
	Unsgn32         fbc_RASTEROP;
	Unsgn32         fbc_PLANEMASK;
	Unsgn32         fbc_PIXELMASK;
	Unsgn32         fbc_pad12[2];
	Unsgn32         fbc_PATTALIGN;
	Unsgn32         fbc_PATTERN0;
	Unsgn32         fbc_PATTERN1;
	Unsgn32         fbc_PATTERN2;
	Unsgn32         fbc_PATTERN3;
	Unsgn32         fbc_PATTERN4;
	Unsgn32         fbc_PATTERN5;
	Unsgn32         fbc_PATTERN6;
	Unsgn32         fbc_PATTERN7;

	Unsgn32         fbc_pad13[432];


	Unsgn32         fbc_IPOINTABSX, fbc_IPOINTABSY;
	Unsgn32         fbc_pad14[2];
	Unsgn32         fbc_IPOINTRELX, fbc_IPOINTRELY;
	Unsgn32         fbc_pad15[10];

	Unsgn32         fbc_ILINEABSX, fbc_ILINEABSY;
	Unsgn32         fbc_pad16[2];
	Unsgn32         fbc_ILINERELX, fbc_ILINERELY;
	Unsgn32         fbc_pad17[10];

	Unsgn32         fbc_ITRIABSX, fbc_ITRIABSY;
	Unsgn32         fbc_pad18[2];
	Unsgn32         fbc_ITRIRELX, fbc_ITRIRELY;
	Unsgn32         fbc_pad19[10];

	Unsgn32         fbc_IQUADABSX, fbc_IQUADABSY;
	Unsgn32         fbc_pad20[2];
	Unsgn32         fbc_IQUADRELX, fbc_IQUADRELY;
	Unsgn32         fbc_pad21[10];

	Unsgn32         fbc_IRECTABSX, fbc_IRECTABSY;
	Unsgn32         fbc_pad22[2];
	Unsgn32         fbc_IRECTRELX, fbc_IRECTRELY;
	Unsgn32         fbc_pad23[442];




	Unsgn32         tec_MV_FORMAT;
	Sgn32           tec_CLIPCHKFMT;
	Unsgn32         tec_VDC_FORMAT;
	Unsgn32         tec_pad0;

	Unsgn32         tec_COMMAND1;
	Unsgn32         tec_COMMAND2;
	Unsgn32         tec_COMMAND3;
	Unsgn32         tec_COMMAND4;

	Unsgn32         tec_pad1[31];

	Unsgn32         tec_LSC_LINECOUNT;

	Unsgn32         tec_LSC_HSS;
	Unsgn32         tec_LSC_HSE;
	Unsgn32         tec_LSC_HDS;
	Unsgn32         tec_LSC_HSEDVS;
	Unsgn32         tec_LSC_HDE;

	Unsgn32         tec_lscpad0[3];

	Unsgn32         tec_LSC_VSS;
	Unsgn32         tec_LSC_VSE;
	Unsgn32         tec_LSC_VDS;
	Unsgn32         tec_LSC_VDE;

	Unsgn32         tec_lscpad1[12];


	Unsgn32         tec_DATA[64];

	Unsgn32         tec_pad2[384];


	Unsgn32         tec_IPOINTABSX;
	Unsgn32         tec_IPOINTABSY;
	Unsgn32         tec_IPOINTABSZ;
	Unsgn32         tec_IPOINTABSW;
	Unsgn32         tec_IPOINTRELX;
	Unsgn32         tec_IPOINTRELY;
	Unsgn32         tec_IPOINTRELZ;
	Unsgn32         tec_IPOINTRELW;
	Unsgn32         tec_pad3[8];

	Unsgn32         tec_ILINEABSX;
	Unsgn32         tec_ILINEABSY;
	Unsgn32         tec_ILINEABSZ;
	Unsgn32         tec_ILINEABSW;
	Unsgn32         tec_ILINERELX;
	Unsgn32         tec_ILINERELY;
	Unsgn32         tec_ILINERELZ;
	Unsgn32         tec_ILINERELW;
	Unsgn32         tec_pad4[8];

	Unsgn32         tec_ITRIABSX;
	Unsgn32         tec_ITRIABSY;
	Unsgn32         tec_ITRIABSZ;
	Unsgn32         tec_ITRIABSW;
	Unsgn32         tec_ITRIRELX;
	Unsgn32         tec_ITRIRELY;
	Unsgn32         tec_ITRIRELZ;
	Unsgn32         tec_ITRIRELW;
	Unsgn32         tec_pad5[8];

	Unsgn32         tec_IQUADABSX;
	Unsgn32         tec_IQUADABSY;
	Unsgn32         tec_IQUADABSZ;
	Unsgn32         tec_IQUADABSW;
	Unsgn32         tec_IQUADRELX;
	Unsgn32         tec_IQUADRELY;
	Unsgn32         tec_IQUADRELZ;
	Unsgn32         tec_IQUADRELW;
	Unsgn32         tec_pad15[8];

	Unsgn32         tec_IRECTABSX;
	Unsgn32         tec_IRECTABSY;
	Unsgn32         tec_IRECTABSZ;
	Unsgn32         tec_IRECTABSW;
	Unsgn32         tec_IRECTRELX;
	Unsgn32         tec_IRECTRELY;
	Unsgn32         tec_IRECTRELZ;
	Unsgn32         tec_IRECTRELW;
	Unsgn32         tec_pad6[56];


	Unsgn32         tec_BPOINTABSX;
	Unsgn32         tec_BPOINTABSY;
	Unsgn32         tec_BPOINTABSZ;
	Unsgn32         tec_BPOINTABSW;
	Unsgn32         tec_BPOINTRELX;
	Unsgn32         tec_BPOINTRELY;
	Unsgn32         tec_BPOINTRELZ;
	Unsgn32         tec_BPOINTRELW;
	Unsgn32         tec_pad7[8];

	Unsgn32         tec_BLINEABSX;
	Unsgn32         tec_BLINEABSY;
	Unsgn32         tec_BLINEABSZ;
	Unsgn32         tec_BLINEABSW;
	Unsgn32         tec_BLINERELX;
	Unsgn32         tec_BLINERELY;
	Unsgn32         tec_BLINERELZ;
	Unsgn32         tec_BLINERELW;
	Unsgn32         tec_pad8[8];

	Unsgn32         tec_BTRIABSX;
	Unsgn32         tec_BTRIABSY;
	Unsgn32         tec_BTRIABSZ;
	Unsgn32         tec_BTRIABSW;
	Unsgn32         tec_BTRIRELX;
	Unsgn32         tec_BTRIRELY;
	Unsgn32         tec_BTRIRELZ;
	Unsgn32         tec_BTRIRELW;
	Unsgn32         tec_pad9[8];

	Unsgn32         tec_BQUADABSX;
	Unsgn32         tec_BQUADABSY;
	Unsgn32         tec_BQUADABSZ;
	Unsgn32         tec_BQUADABSW;
	Unsgn32         tec_BQUADRELX;
	Unsgn32         tec_BQUADRELY;
	Unsgn32         tec_BQUADRELZ;
	Unsgn32         tec_BQUADRELW;
	Unsgn32         tec_pad16[8];

	Unsgn32         tec_BRECTABSX;
	Unsgn32         tec_BRECTABSY;
	Unsgn32         tec_BRECTABSZ;
	Unsgn32         tec_BRECTABSW;
	Unsgn32         tec_BRECTRELX;
	Unsgn32         tec_BRECTRELY;
	Unsgn32         tec_BRECTRELZ;
	Unsgn32         tec_BRECTRELW;
	Unsgn32         tec_pad10[56];



	float           tec_FPOINTABSX;
	float           tec_FPOINTABSY;
	float           tec_FPOINTABSZ;
	float           tec_FPOINTABSW;
	float           tec_FPOINTRELX;
	float           tec_FPOINTRELY;
	float           tec_FPOINTRELZ;
	float           tec_FPOINTRELW;
	Unsgn32         tec_pad11[8];

	Unsgn32         tec_FLINEABSX;
	Unsgn32         tec_FLINEABSY;
	Unsgn32         tec_FLINEABSZ;
	Unsgn32         tec_FLINEABSW;
	Unsgn32         tec_FLINERELX;
	Unsgn32         tec_FLINERELY;
	Unsgn32         tec_FLINERELZ;
	Unsgn32         tec_FLINERELW;
	Unsgn32         tec_pad12[8];

	Unsgn32         tec_FTRIABSX;
	Unsgn32         tec_FTRIABSY;
	Unsgn32         tec_FTRIABSZ;
	Unsgn32         tec_FTRIABSW;
	Unsgn32         tec_FTRIRELX;
	Unsgn32         tec_FTRIRELY;
	Unsgn32         tec_FTRIRELZ;
	Unsgn32         tec_FTRIRELW;
	Unsgn32         tec_pad13[8];

	Unsgn32         tec_FQUADABSX;
	Unsgn32         tec_FQUADABSY;
	Unsgn32         tec_FQUADABSZ;
	Unsgn32         tec_FQUADABSW;
	Unsgn32         tec_FQUADRELX;
	Unsgn32         tec_FQUADRELY;
	Unsgn32         tec_FQUADRELZ;
	Unsgn32         tec_FQUADRELW;

	Unsgn32         tec_FRECTABSX;
	Unsgn32         tec_FRECTABSY;
	Unsgn32         tec_FRECTABSZ;
	Unsgn32         tec_FRECTABSW;
	Unsgn32         tec_FRECTRELX;
	Unsgn32         tec_FRECTRELY;
	Unsgn32         tec_FRECTRELZ;
	Unsgn32         tec_FRECTRELW;
	Unsgn32         tec_pad14[56];


}              *FBC_PTR;





































#ident	"@(#)dac.h	23.2 91/07/07 SHAPES/CG6 SMI"





typedef struct dac {
	Unsgn32         dac_ADDR;
	Unsgn32         dac_PALETTE;
	Unsgn32         dac_REGISTER;
	Unsgn32         dac_OVERLAY;
}               LEGO_DAC;

typedef LEGO_DAC *DAC_PTR;




#ident	"@(#)hwc.h	23.3 91/07/07 SHAPES/CG6 SMI"







typedef struct FHC {
	Sgn32           fhc_CONFIG;
	Unsgn32         fhc_pad0[1023];


	Unsgn32         thc_CONFIG;
	Unsgn32         thc_pad1[511];


	Unsgn32         thc_HS;
	Unsgn32         thc_HSDVB;
	Unsgn32         thc_HD;
	Unsgn32         thc_VS;
	Unsgn32         thc_VD;
	Unsgn32         thc_REFRESH;
	Unsgn32         thc_MISC;
	Unsgn32         thc_pad2[56];
	Unsgn32         thc_ADDRESS;


	Unsgn32         thc_CURSORA[32];
	Unsgn32         thc_CURSORB[32];
}               LEGO_FHC;

typedef LEGO_FHC *FHC_PTR;


typedef struct THC {
	Sgn32           fhc_CONFIG;
	Unsgn32         fhc_pad0[1023];


	Unsgn32         thc_CONFIG;
	Unsgn32         thc_pad1[511];


	Unsgn32         thc_HS;
	Unsgn32         thc_HSDVB;
	Unsgn32         thc_HD;
	Unsgn32         thc_VS;
	Unsgn32         thc_VD;
	Unsgn32         thc_REFRESH;
	Unsgn32         thc_MISC;
	Unsgn32         thc_pad2[56];
	Unsgn32         thc_ADDRESS;


	Unsgn32         thc_CURSORA[32];
	Unsgn32         thc_CURSORB[32];
}               LEGO_THC;

typedef LEGO_THC *THC_PTR;








typedef struct sh_rache_item {
	RASTER          cached_ras;
	RASTER          ras_parent;
}               RACHE_ITEM;

typedef struct sh_rache_info {
	Sgn32           rache_count, rache_xmin, rache_ymin;
	Unsgn32         rache_width, rache_height, rache_max_dim;
	Unsgn32         rache_index, rache_bit_index;
	Unsgn32         rache_min_index, rache_max_index;
	Unsgn16         rache_mask[64];
	Unsgn16         rache_alloc_tbl[128];
	RACHE_ITEM      rache_list[256];
}               RACHE;


struct class_LGSCR {
#ident	"@(#)lg_SCR.ah	1.6 92/07/09 SHAPES/CG6 SMI"






#ident	"@(#)sh_SCR.ah	23.11 91/07/07 LIBSHAPES/INCLUDE/DI SMI"






	Unsgn8          SCR_NAME[20];
	Unsgn8          SCR_PHYS_DEV;
	Unsgn8          SCR_VIRT_DEV;
	Unsgn8          SCR_DEPTH;
	Unsgn8          scr_depth_index;
	Unsgn16         SCR_CMAP_SIZE;
	Unsgn16         SCR_LINEBYTES;
	Unsgn16         SCR_WIDTH;
	Unsgn16         SCR_HEIGHT;
	Unsgn16         SCR_ACCESSABLE_WIDTH;
	Unsgn16         SCR_ACCESSABLE_HEIGHT;
	int             SCR_DEV_FD;
	int             SCR_WIN_FD;
	Unsgn32         SCR_MAX_PLANE_MASK;
	Unsgn32         SCR_NUMBER_OF_CLIENTS;
	Sgn32           SCR_DB_RAS_COUNT;
	Unsgn8         *SCR_RAS_START;
	CMAP           *SCR_CMAPS;
	Unsgn8          SCR_NUM_HWCMAPS;
	PATH_FUNC      *SCR_PATH_FUN;
	RND_FUNC       *SCR_STROKE_FUN;
	RND_FUNC       *SCR_DASH_FUN;
	RND_FUNC       *SCR_FILL_FUN;
	RND_FUNC       *SCR_COPY_FUN;
	RND_FUNC       *SCR_GLYPH_FUN;
	RND_FUNC       *SCR_TRANS_FUN;
	VISUAL_INFO     SCR_VISUAL_INFO;
	Unsgn8          SCR_VINDEX;
	struct class_SCR **SCR_PSCREENS;
	char           *SCR_PRIVATE;
	unsigned int    SCR_EXTERN_CURSOR:1;
	unsigned int    SCR_RACHE_ENABLED:1;
	unsigned int    SCR_RACHE_OFF:1;
	unsigned int    SCR_HAS_HDB:1;
	unsigned int    SCR_EXTCUR_IMAGE_LOCK:1;

	INT_FUNC       *SCR_EXTCUR_IMAGE_LOCK_FUN;

	unsigned char  *SCR_EXTCUR_IMAGE_LOCK_HANDLE;

	unsigned int    ras_ofs_on:1;
	unsigned int    ident_valid:1;
	unsigned int    visible_buffer:1;
	Unsgn8          type;
	Unsgn8          fbc_version;
	Sgn16           data_type;
	Unsgn8          mv_rend;
	Unsgn8          fast_fill;
	CONTEXT         ctx;
	FBC_PTR         lg_fbc;
	DAC_PTR         lg_dac;
	THC_PTR         lg_thc;
	FHC_PTR         lg_fhc;
	OBJ_KEY         trans_key;
	Unsgn32         trans_fmt;
	Unsgn32        *trans_x;
	Unsgn32        *trans_y;
	Unsgn32        *trans_z;
	Unsgn32        *trans_w;
	Unsgn32        *cursor;
	RACHE          *rache;
};

typedef struct class_LGSCR *LGSCR;



#ident	"@(#)ras.h	23.13 91/12/09 SHAPES/CG6 SMI"






#ident	"@(#)sh_SCR.h	23.13 91/07/07 LIBSHAPES/INCLUDE/DI SMI"



































typedef enum {
	L_FHC_CONFIG_BYTEORDR_SPARC,
	L_FHC_CONFIG_BYTEORDR_i386,
}               l_fhc_config_byteordr_t;

typedef enum {
	L_FHC_CONFIG_RES_1024,
	L_FHC_CONFIG_RES_1152,
	L_FHC_CONFIG_RES_1280,
	L_FHC_CONFIG_RES_1600,
}               l_fhc_config_res_t;

typedef enum {
	L_FHC_CONFIG_MODE_SPARC,
	L_FHC_CONFIG_MODE_mc680x0,
	L_FHC_CONFIG_MODE_i386,
}               l_fhc_config_mode_t;

typedef enum {
	L_FHC_CONFIG_TEST_0,
	L_FHC_CONFIG_TEST_1,
	L_FHC_CONFIG_TEST_2,
	L_FHC_CONFIG_TEST_4,
	L_FHC_CONFIG_TEST_8,
	L_FHC_CONFIG_TEST_16,
	L_FHC_CONFIG_TEST_32,
	L_FHC_CONFIG_TEST_64,
	L_FHC_CONFIG_TEST_128,
	L_FHC_CONFIG_TEST_256,
	L_FHC_CONFIG_TEST_512,
	L_FHC_CONFIG_TEST_1024,
	L_FHC_CONFIG_TEST_2048,
	L_FHC_CONFIG_TEST_4096,
	L_FHC_CONFIG_TEST_8192,
	L_FHC_CONFIG_TEST_16384,
}               l_fhc_config_test_t;

struct fhc_config {
	unsigned        l_fhc_config_fbid:8;
	unsigned        l_fhc_config_version:4;
	unsigned        l_fhc_config_fastrop:1;
	unsigned        l_fhc_config_row_cache:1;
	unsigned        l_fhc_config_src_cache:1;
	unsigned        l_fhc_config_dst_cache:1;
	unsigned        l_fhc_config_reset:1;
	unsigned:       1;
	l_fhc_config_byteordr_t l_fhc_config_byteordr:1;
	l_fhc_config_res_t l_fhc_config_res:2;
	l_fhc_config_mode_t l_fhc_config_mode:2;
	unsigned        l_fhc_config_mod_tests:1;
	l_fhc_config_test_t l_fhc_config_testy:4;
	l_fhc_config_test_t l_fhc_config_testx:4;
};

typedef union {
	Unsgn32         i;
	struct fhc_config s;
}               FHC_CONFIG;

typedef struct {
	Unsgn16         accessable_width;
	Unsgn16         accessable_height;
	Unsgn16         line_bytes;
	Unsgn16         hdb_capable;
	Unsgn16         vmsize;
	Unsgn16         pad0;
	Unsgn32         pad1;
}               GX_INFO;






















#ident	"@(#)rasRop.h	23.5 91/12/09 SHAPES/CG6 SMI"








































#ident	"@(#)ras_mac.h	23.7 91/07/07 SHAPES/CG6 SMI"


















































TEXTURE_SHAPE(dst_raster, attrs, shape)
	RASTER          dst_raster;
	FBATTR         *attrs;
	SHAPE           shape;
{
	RASTER          fill_raster = attrs->fill_raster;
	POINT_B2D      *fill_origin = (POINT_B2D *) (&attrs->fill_origin);
	ENTRY          *sptr, y_max;
	POINT_B2D       dst_left, dst_right, fill_map, fill, fill_strt;
	Sgn32           fill_height, fill_width;
	Sgn32           dst_base_x = dst_raster->ras_base.x;
	Sgn32           dst_base_y = dst_raster->ras_base.y;
	Sgn32           fill_base_x;
	Sgn32           fill_base_y;
	Sgn32           min_x, max_x, min_y, max_y;


	if (fill_raster) {
		fill_base_x = fill_raster->RAS_ORG.x - fill_raster->ras_base.x;
		fill_base_y = fill_raster->RAS_ORG.y - fill_raster->ras_base.y;

		if ((fill_raster->ras_depth_index == 0x01)
		    && ((attrs)->fill_style == 2))
			return (sh_mem_TXRS_8pg(dst_raster, attrs, shape));

	} else {
		sh_fatal_int(150, "");
		return (0);
	}

	if (!shape || (((SHAPE) (shape))->SHAPE_SIZE == 0))
		return (~0);
	sptr = (ENTRY *) shape;


	fill_width = (((RASTER) (fill_raster))->RAS_DIM.x);
	fill_height = (((RASTER) (fill_raster))->RAS_DIM.y);



	switch (fill_raster->ras_type_index) {
	case 3:
	case 1:
		min_x = (((RASTER) (fill_raster))->RAS_ORG.x);
		min_y = (((RASTER) (fill_raster))->RAS_ORG.y);
		max_x = (((SCREEN) (fill_raster->ras_screen))->SCR_WIDTH) - 1;
		max_y =
			(((SCREEN) (fill_raster->ras_screen))->SCR_ACCESSABLE_HEIGHT) - 1;
		if (min_x > 0)
			fill_base_x = min_x;
		if (min_y > 0)
			fill_base_y = min_y;
		if (fill_base_x + fill_width > max_x)
			fill_width = max_x - fill_base_x;
		if (fill_base_y + fill_height > max_y)
			fill_height = max_y - fill_base_y;
		break;

	case 2:
	case 0:
		fill_base_x = fill_base_y = 0;
		break;
	}

	if ((fill_width <= 0) || (fill_height <= 0)) {
		sh_fatal_int(152, "");
		return (0);
	} {
		extern CURSER   sh_cursor;
		extern Unsgn8   sh_cursor_is_visible;
		if ((sh_cursor_is_visible && dst_raster->RAS_CURSOR_OVERLAP && (dst_raster->ras_screen->SCR_DEV_FD == sh_cursor->CURS_RASTER->ras_screen->SCR_DEV_FD) && ((sh_cursor->curs_method == 0) || ((sh_cursor->curs_method == 4) && (dst_raster->RAS_MPG && (dst_raster->RAS_MPG->phys_planegroups & sh_cursor->curs_planegroups))))) && !((sh_cursor->CURS_ORG.y + sh_cursor->curs_dim.y < (shape->SHAPE_YMIN)) || (sh_cursor->CURS_ORG.y > (shape->SHAPE_YMAX))) && !((sh_cursor->CURS_ORG.x + sh_cursor->curs_dim.x < (shape->SHAPE_XMIN)) || (sh_cursor->CURS_ORG.x > (shape->SHAPE_XMAX))))
			(*(((((struct obj_hdr *) (sh_cursor)) - 1)->obj_func)[5])) (sh_cursor);
	};
	{
		extern CURSER   sh_cursor;
		extern Unsgn8   sh_cursor_is_visible;
		if (sh_cursor_is_visible && fill_raster->RAS_CURSOR_OVERLAP && (fill_raster->ras_screen->SCR_DEV_FD == sh_cursor->CURS_RASTER->ras_screen->SCR_DEV_FD) && ((sh_cursor->curs_method == 0) || (((sh_cursor->curs_method == 4) && fill_raster->RAS_MPG && (sh_cursor->curs_planegroups & fill_raster->RAS_MPG->phys_planegroups)))))
			(*(((((struct obj_hdr *) (sh_cursor)) - 1)->obj_func)[5])) (sh_cursor);
	};



	fill_map.x = ((*(struct FRACT_STRUCT *) & (fill_origin->x)).integer);
	if (fill_map.x <= 0)
		fill_map.x = -fill_map.x % fill_width;
	else
		fill_map.x = fill_width - (fill_map.x % fill_width);
	fill_map.y = ((*(struct FRACT_STRUCT *) & (fill_origin->y)).integer);
	if (fill_map.y <= 0)
		fill_map.y = -fill_map.y % fill_height;
	else
		fill_map.y = fill_height - (fill_map.y % fill_height);

	{
		register FBC_PTR fbc = (((LGSCR) (dst_raster->ras_screen))->lg_fbc);
		register Unsgn32 flb = fill_raster->RAS_LINEBYTES;
		Sgn32           fbc_stat = 0;
		Unsgn32         fbc_err = 0;
		Unsgn8         *fill_base_y_adr, *fill_strt_y_adr;
		Unsgn8         *fill_lft_adr, *fill_strt_adr;
		Sgn32           fpy = -32768;
		Unsgn32        *pat = &fbc->fbc_PATTERN0;
		Unsgn32         fw = fill_width;
		Unsgn32         fh = fill_height;
		Unsgn8         *od;
		Unsgn32         i, nd, td, isopt = 0;
		Sgn32           pax, pay;
		extern Unsgn32  sh_fbc_blit_rop[];
		extern Unsgn32  sh_fbc_18_copy_rop[];
		extern Unsgn32  sh_fbc_18_stipple_rop[]; {
			while (((((FBC_PTR) fbc)->fbc_STATUS) & (1 << 28)));
		}; {
			(((FBC_PTR) fbc)->fbc_FCOLOR = (attrs)->col);
		}; {
			(((FBC_PTR) fbc)->fbc_BCOLOR = (attrs)->bcol);
		}; {
			Sgn32           tx = dst_raster->RAS_ORG.x - dst_raster->ras_base.x;
			Sgn32           ty = dst_raster->RAS_ORG.y - dst_raster->ras_base.y;
			fbc->fbc_CLIPCHECK = 0;
			if (tx > 0)
				fbc->fbc_CLIPMINX = tx;
			else
				fbc->fbc_CLIPMINX = 0;
			if (ty > 0)
				fbc->fbc_CLIPMINY = ty;
			else
				fbc->fbc_CLIPMINY = 0;
			tx += dst_raster->RAS_DIM.x;
			ty += dst_raster->RAS_DIM.y;
			if (tx > (Sgn32) dst_raster->ras_screen->SCR_ACCESSABLE_WIDTH)
				tx = dst_raster->ras_screen->SCR_ACCESSABLE_WIDTH;
			if (ty > (Sgn32) dst_raster->ras_screen->SCR_ACCESSABLE_HEIGHT)
				ty = dst_raster->ras_screen->SCR_ACCESSABLE_HEIGHT;
			fbc->fbc_CLIPMAXX = tx - 1;
			fbc->fbc_CLIPMAXY = ty - 1;
		}; {
			(((FBC_PTR) fbc)->fbc_PLANEMASK = (attrs)->plane_enable);
		};
		if (fill_raster->ras_depth_index == 0)
			(((FBC_PTR) fbc)->fbc_MISC = (((Unsgn32) 0x0010AAC0) | ((Unsgn32) 0x00800000) | (Unsgn32) (2 << 17)));
		else
			(((FBC_PTR) fbc)->fbc_MISC = (((Unsgn32) 0x0010AAC0) | ((Unsgn32) 0x00800000) | (Unsgn32) (1 << 17))); {
			if ((((SCREEN) (dst_raster->ras_screen))->SCR_DB_RAS_COUNT) > 0) {
				if ((((RASTER) (dst_raster))->RAS_DOUBLE_BUFFERED)) {
					if (((dst_raster)->ras_infop != sh_wg_dummy)) {
						if (((WXINFO *) (dst_raster)->ras_infop)->wx_dbuf.write_buffer != (((RASTER) (dst_raster))->RAS_BUFFER))
							((void) (((((struct obj_hdr *) (dst_raster)) - 1)->obj_func)[3]) ((RASTER) (dst_raster), RAS_BUFFER, ((WXINFO *) (dst_raster)->ras_infop)->wx_dbuf.write_buffer));
					} if ((((RASTER) (dst_raster))->RAS_BUFFER) == 0)
						(((FBC_PTR) fbc)->fbc_MISC = ((Unsgn32) 0x00401600));
					else
						(((FBC_PTR) fbc)->fbc_MISC = ((Unsgn32) 0x00402900));
				} else {
					if ((((SCREEN) (dst_raster->ras_screen))->SCR_DB_RAS_COUNT) > 1) {
						if ((((LGSCR) (dst_raster->ras_screen))->visible_buffer) == 0) {
							dst_raster->RAS_DATA = dst_raster->ras_screen->SCR_RAS_START + 0x00400000;
							(((FBC_PTR) fbc)->fbc_MISC = ((Unsgn32) 0x00401600));
						} else {
							dst_raster->RAS_DATA = dst_raster->ras_screen->SCR_RAS_START + 0x00600000;
							(((FBC_PTR) fbc)->fbc_MISC = ((Unsgn32) 0x00402900));
						}
					} else
						(((FBC_PTR) fbc)->fbc_MISC = ((Unsgn32) 0x00001500));
				}
			} else {
				if ((((SCREEN) (dst_raster->ras_screen))->SCR_HAS_HDB)) {
					dst_raster->RAS_DATA = dst_raster->ras_screen->SCR_RAS_START;
					(((FBC_PTR) fbc)->fbc_MISC = ((Unsgn32) 0x00001600));
				}
			}
			};;
			if (fill_raster->ras_depth_index == 0) {
				if (fw == 32) {
					(((FBC_PTR) fbc)->fbc_AUTOINCX = 32);
					(((FBC_PTR) fbc)->fbc_AUTOINCY = 0);
				} else {
					(((FBC_PTR) fbc)->fbc_AUTOINCX = 0);
					(((FBC_PTR) fbc)->fbc_AUTOINCY = 1);
				} if ((fh == 2) || (fh == 4) || (fh == 8) || (fh == 16)) {
					od = (Unsgn8 *) fill_raster->RAS_DATA;
					switch (fw) {
					case 2:
						isopt = ~0;
						for (i = 0; i < fh; i += 2) {
							nd = *od;
							od = (Unsgn8 *) (Unsgn32) od + flb;
							nd &= 0xC0;
							nd |= (nd >> 2);
							nd |= (nd >> 4);
							nd |= (nd << 8);
							td = *od;
							od = (Unsgn8 *) (Unsgn32) od + flb;
							td &= 0xC0;
							td |= (td >> 2);
							td |= (td >> 4);
							td |= (td << 8);
							*pat++ = (nd << 16) | td;
						} break;
					case 4:
						isopt = ~0;
						for (i = 0; i < fh; i += 2) {
							nd = *od;
							od = (Unsgn8 *) (Unsgn32) od + flb;
							nd &= 0xF0;
							nd |= (nd >> 4);
							nd |= (nd << 8);
							td = *od;
							od = (Unsgn8 *) (Unsgn32) od + flb;
							td &= 0xF0;
							td |= (td >> 4);
							td |= (td << 8);
							*pat++ = (nd << 16) | td;
						} break;
					case 8:
						isopt = ~0;
						for (i = 0; i < fh; i += 2) {
							nd = *od;
							od = (Unsgn8 *) (Unsgn32) od + flb;
							nd |= (nd << 8);
							td = *od;
							od = (Unsgn8 *) (Unsgn32) od + flb;
							td |= (td << 8);
							*pat++ = (nd << 16) | td;
						} break;
					case 16:
						isopt = ~0;
						for (i = 0; i < fh; i += 2) {
							nd = *(Unsgn16 *) od << 16;
							od = (Unsgn8 *) (Unsgn32) od + flb;
							nd |= *(Unsgn16 *) od;
							od = (Unsgn8 *) (Unsgn32) od + flb;
							*pat++ = nd;
						} break;
					default:
						break;
					}
				} if ((attrs)->fill_style == 3)
					i = sh_fbc_18_stipple_rop[(Unsgn32) (attrs)->rop] | ((Unsgn32) 0xE9800000);
				else
					i = sh_fbc_18_copy_rop[(Unsgn32) (attrs)->rop] | ((Unsgn32) 0xE9800000);
				if (isopt) {
					i |= ((Unsgn32) 0x0C000000);
					pax = fill_map.x - (((RASTER) (dst_raster))->RAS_ORG.x);
					if (pax <= 0) {
						pax = -pax % fw;
						if (pax)
							pax = fw - pax;
					} else
						pax = pax % fw;
					pay = fill_map.y - (((RASTER) (dst_raster))->RAS_ORG.y);
					if (pay <= 0) {
						pay = -pay % fh;
						if (pay)
							pay = fh - pay;
					} else
						pay = pay % fh;
					fbc->fbc_PATTALIGN = (pax << 16) | pay;
					switch (fh) {
					case 2:
						*pat++ = fbc->fbc_PATTERN0;
					case 4:
						*pat++ = fbc->fbc_PATTERN0;
						*pat++ = fbc->fbc_PATTERN1;
					case 8:
						*pat++ = fbc->fbc_PATTERN0;
						*pat++ = fbc->fbc_PATTERN1;
						*pat++ = fbc->fbc_PATTERN2;
						*pat++ = fbc->fbc_PATTERN3;
					default:
						break;
					}
				} {
					(((FBC_PTR) fbc)->fbc_RASTEROP = i);
				};
			} else {
				(((FBC_PTR) fbc)->fbc_AUTOINCX = 4);
				(((FBC_PTR) fbc)->fbc_AUTOINCY = 0); {
					(((FBC_PTR) fbc)->fbc_RASTEROP = sh_fbc_blit_rop[(Unsgn32) (attrs)->rop] | ((Unsgn32) 0xE9800000));
				};
			} fill_base_y_adr = (Unsgn8 *) ((Unsgn32) fill_raster->RAS_DATA + (Unsgn32) ((Unsgn16) fill_base_y * (Unsgn16) flb));;

			;

			sptr = ((((SHAPE) (shape))->SHAPE_SIZE > (6 * sizeof(Sgn16))) ? ((ENTRY *) ((SHAPE) (shape))->sh_data.obj) : (&((SHAPE) (shape))->SHAPE_YMIN));

			switch ((dst_raster->ras_depth_index << 0x02)
				| fill_raster->ras_depth_index) {
			case (0x01 << 0x02) | 0:
				{

					if (isopt) {
						while ((dst_left.y = dst_right.y = *sptr++) != (-32768)) {
							dst_left.y -= dst_base_y;
							dst_right.y -= dst_base_y;
							y_max = *sptr++ - dst_base_y;
							--y_max;
							while ((dst_left.x = *sptr++) != (-32767)) {
								dst_left.x -= dst_base_x;
								dst_right.x = *(sptr++) - 1 - dst_base_x;
								do {
									((((FBC_PTR) fbc)->fbc_IRECTABSY = (dst_left.y)), (((FBC_PTR) fbc)->fbc_IRECTABSX = (dst_left.x)));
									((((FBC_PTR) fbc)->fbc_IRECTABSY = (y_max)), (((FBC_PTR) fbc)->fbc_IRECTABSX = (dst_right.x))); {
										if ((fbc_stat = (((FBC_PTR) fbc)->fbc_DRAWSTATUS)) < 0) {
											while (fbc_stat & (1 << 29))
												fbc_stat = (((FBC_PTR) fbc)->fbc_DRAWSTATUS);
											if (fbc_stat < 0)
												++fbc_err;
										}
									};
								} while (0);
							}
						}
					} else {
						while ((dst_left.y = dst_right.y = *sptr++) != (-32768)) {
							dst_right.y -= dst_base_y;
							y_max = *sptr++ - dst_base_y;
							fill.y = (fill_map.y + dst_left.y -
								  (((RASTER) (dst_raster))->RAS_ORG.y)) % fill_height;
							fill_strt.y = fill_base_y + fill.y;
							dst_left.y -= dst_base_y;
							if (++fpy == fill_strt.y) {
								fill_strt_y_adr = (Unsgn8 *) ((Unsgn32) fill_strt_y_adr + flb);
							} else {
								fpy = fill_strt.y;
								fill_strt_y_adr = (Unsgn8 *) ((Unsgn32) fill_raster->RAS_DATA + (Unsgn32) ((Unsgn16) fill_strt.y * (Unsgn16) flb));
							};
							while ((dst_left.x = *sptr++) != (-32767)) {
								dst_right.x = *(sptr++) - 1 - dst_base_x;
								fill.x = (fill_map.x + dst_left.x -
									  (((RASTER) (dst_raster))->RAS_ORG.x)) % fill_width;
								fill_strt.x = fill_base_x + fill.x;
								dst_left.x -= dst_base_x;
								fill_lft_adr = (Unsgn8 *) ((Unsgn32) fill_strt_y_adr + (fill_base_x >> 3));
								fill_strt_adr = (Unsgn8 *) ((Unsgn32) fill_strt_y_adr + (fill_strt.x >> 3));
								if (fw == 32) {{
										register Sgn32  dcnt,
										                n,
										                rdl,
										                rfl;
										register Unsgn32 fpxls;
										register Unsgn32 *fi = (Unsgn32 *) ((Unsgn32) fill_lft_adr & ~3L);
										Unsgn32        *fti = (Unsgn32 *) ((Unsgn32) fill_base_y_adr & ~3L);
										Sgn32           cnt = (dst_right.x - dst_left.x) >> 5;
										Sgn32           cury = dst_left.y;
										Unsgn32         rclp = dst_left.x + 31;
										(((FBC_PTR) fbc)->fbc_CLIPMINX = dst_left.x);
										(((FBC_PTR) fbc)->fbc_CLIPMAXX = dst_right.x);
										if (rclp > dst_right.x)
											rclp = dst_right.x;
										rdl = y_max - dst_left.y;
										rfl = fh - fill.y;
										while (rdl) {
											n = (rdl < rfl) ? rdl : rfl;
											rdl -= n;
											while (--n >= 0) {
												fpxls = *fi;
												if (fill.x > 0) {
													fpxls <<= fill.x;
													fpxls |= (*fi >> (32 - fill.x));
												} (((FBC_PTR) fbc)->fbc_Y0 = cury++);
												(((FBC_PTR) fbc)->fbc_X0 = dst_left.x);
												(((FBC_PTR) fbc)->fbc_X1 = rclp);
												dcnt = cnt;
												while (dcnt >= 4) {
													(((FBC_PTR) fbc)->fbc_FONT = fpxls);
													(((FBC_PTR) fbc)->fbc_FONT = fpxls);
													(((FBC_PTR) fbc)->fbc_FONT = fpxls);
													(((FBC_PTR) fbc)->fbc_FONT = fpxls);
													dcnt -= 4;
												} while (dcnt-- >= 0) {
													(((FBC_PTR) fbc)->fbc_FONT = fpxls);
												} fi = (Unsgn32 *) ((Unsgn8 *) fi + flb);
											} fi = fti;
											rfl = fh;
										}
								};
								} else {{
										register Unsgn32 *fi = (Unsgn32 *) ((Unsgn32) fill_strt_adr & ~3L);
										Unsgn32        *fti = (Unsgn32 *) (((Unsgn32) fill_base_y_adr + (fill_strt.x >> 3)) & ~3L);
										Unsgn32        *fill_lft_int = (Unsgn32 *) ((Unsgn32) fill_lft_adr & ~3L);
										Unsgn32        *fill_strt_int;
										register Sgn32  fill_cnt = fill_width - (fill.x & ~31);
										register Sgn32  n,
										                rdl,
										                rfl;
										register Sgn32  lpxl,
										                npxl,
										                rclp;
										Unsgn32         fill_lft_skew;
										Sgn32           lclp;
										fill_lft_skew = fill_base_x & 0x1F;
										fill_strt_int = fi;
										lpxl = dst_left.x - (fill_strt.x & 0x1F);
										lclp = dst_left.x;
										(((FBC_PTR) fbc)->fbc_CLIPMINX = lclp);
										(((FBC_PTR) fbc)->fbc_CLIPMAXX = dst_right.x);
										while (lpxl <= dst_right.x) {
											if (fill_cnt > 32)
												rclp = lpxl + 31;
											else
												rclp = lpxl + fill_cnt - 1;
											if (rclp > dst_right.x)
												rclp = dst_right.x;
											if (rclp >= lclp) {
												(((FBC_PTR) fbc)->fbc_Y0 = dst_left.y);
												(((FBC_PTR) fbc)->fbc_X0 = lpxl);
												(((FBC_PTR) fbc)->fbc_X1 = rclp);
												rdl = y_max - dst_left.y;
												rfl = fh - fill.y;
												while (rdl) {
													n = (rdl < rfl) ? rdl : rfl;
													rdl -= n;
													while (--n >= 0) {
														(((FBC_PTR) fbc)->fbc_FONT = *fi);
														fi = (Unsgn32 *) ((Unsgn8 *) fi + flb);
													} fi = fti;
													rfl = fh;
												}
											} if (fill_cnt < 32)
												npxl = lpxl + fill_cnt;
											else
												npxl = lpxl + 32;
											fill_cnt -= (npxl - lpxl);
											lpxl = npxl;
											if (fill_cnt > 0) {
												fti++;
												fi = ++fill_strt_int;
											} else {
												fti = (Unsgn32 *) fill_base_y_adr;
												fill_strt_int = fill_lft_int;
												fi = fill_strt_int;
												fill_cnt = fill_width;
												if (fill_lft_skew) {
													lclp = lpxl;
													(((FBC_PTR) fbc)->fbc_CLIPMINX = lclp);
													lpxl -= fill_lft_skew;
												}
											}
										}
								};
								};
								;
							}
						}
					}
				}
				break;

			case (0x01 << 0x02) | 0x01:
				{
					while ((dst_left.y = dst_right.y = *sptr++) != (-32768)) {
						dst_right.y -= dst_base_y;
						y_max = *sptr++ - dst_base_y;
						fill.y = (fill_map.y + dst_left.y -
							  (((RASTER) (dst_raster))->RAS_ORG.y)) % fill_height;
						fill_strt.y = fill_base_y + fill.y;
						dst_left.y -= dst_base_y;
						if (++fpy == fill_strt.y) {
							fill_strt_y_adr = (Unsgn8 *) ((Unsgn32) fill_strt_y_adr + flb);
						} else {
							fpy = fill_strt.y;
							fill_strt_y_adr = (Unsgn8 *) ((Unsgn32) fill_raster->RAS_DATA + (Unsgn32) ((Unsgn16) fill_strt.y * (Unsgn16) flb));
						};
						while ((dst_left.x = *sptr++) != (-32767)) {
							dst_right.x = *(sptr++) - 1 - dst_base_x;
							fill.x = (fill_map.x + dst_left.x -
								  (((RASTER) (dst_raster))->RAS_ORG.x)) % fill_width;
							fill_strt.x = fill_base_x + fill.x;
							dst_left.x -= dst_base_x;
							fill_lft_adr = (Unsgn8 *) ((Unsgn32) fill_strt_y_adr + fill_base_x);
							fill_strt_adr = (Unsgn8 *) ((Unsgn32) fill_strt_y_adr + fill_strt.x); {
								register Sgn32  cnt,
								                dlta;
								register Sgn32  n,
								                rdl,
								                rfl;
								register Sgn32  lpxl,
								                rclp;
								Sgn32           cury = dst_left.y;
								(((FBC_PTR) fbc)->fbc_CLIPMINX = dst_left.x);
								(((FBC_PTR) fbc)->fbc_CLIPMAXX = dst_right.x);
								rdl = y_max - dst_left.y;
								rfl = fh - fill.y;
								if ((fill_height < 17) && ((fill_width == 2) || (fill_width == 4))) {
									register Unsgn8 *fa = fill_strt_adr;
									Unsgn8         *fta = (Unsgn8 *) ((Unsgn32) fill_base_y_adr + fill_strt.x);
									Unsgn8         *fla = fill_lft_adr;
									Unsgn8         *fsa = fa;
									register Unsgn32 fi;
									Sgn32           i,
									                scnt = (dst_right.x - dst_left.x) >> 2;
									union {
										Unsgn32         pxls;
										Unsgn8          pxl[4];
									}               f[17];
									rclp = dst_left.x + 3;
									if (rclp > dst_right.x)
										rclp = dst_right.x;
									for (i = fh; i > 0; i--) {
										dlta = fill_width - fill.x;
										for (fi = 0; fi < 4; fi++) {
											f[rfl].pxl[fi] = *fa++;
											if (--dlta <= 0) {
												dlta = fill_width;
												fa = fla;
											}
										} if (--rfl == 0) {
											fla = fta - fill.x;
											fsa = fta;
											fa = fsa;
											rfl = fh;
										} else {
											fla = (Unsgn8 *) ((Unsgn32) fla + flb);
											fsa = (Unsgn8 *) ((Unsgn32) fsa + flb);
											fa = fsa;
										}
									} rfl = fh - fill.y;
									while (rdl) {
										n = (rdl < rfl) ? rdl : rfl;
										rdl -= n;
										while (--n >= 0) {
											fi = f[rfl].pxls;
											(((FBC_PTR) fbc)->fbc_Y0 = cury++);
											(((FBC_PTR) fbc)->fbc_X0 = dst_left.x);
											(((FBC_PTR) fbc)->fbc_X1 = rclp);
											cnt = scnt;
											while (cnt >= 4) {
												(((FBC_PTR) fbc)->fbc_FONT = fi);
												(((FBC_PTR) fbc)->fbc_FONT = fi);
												(((FBC_PTR) fbc)->fbc_FONT = fi);
												(((FBC_PTR) fbc)->fbc_FONT = fi);
												cnt -= 4;
											} while (cnt-- >= 0) {
												(((FBC_PTR) fbc)->fbc_FONT = fi);
											} if (--rfl == 0)
												rfl = fh;
										}
									}
								} else {
									register Unsgn32 *fi = (Unsgn32 *) ((Unsgn32) fill_strt_adr & ~3L);
									Unsgn32        *fti = (Unsgn32 *) (((Unsgn32) fill_base_y_adr + fill_strt.x) & ~3L);
									Unsgn32        *fli = (Unsgn32 *) ((Unsgn32) fill_lft_adr & ~3L);
									Unsgn32        *fsi = fi;
									Unsgn32         fls = fill_base_x & 0x3;
									while (rdl) {
										n = (rdl < rfl) ? rdl : rfl;
										rdl -= n;
										rfl -= n;
										while (--n >= 0) {
											cnt = fill_width - fill.x;
											lpxl = dst_left.x - (fill_strt.x & 0x3);
											dlta = 4 - (fill_strt.x & 0x3);
											if (cnt > 4) {
												rclp = lpxl + 3;
												if (rclp > dst_right.x)
													rclp = dst_right.x;
												(((FBC_PTR) fbc)->fbc_Y0 = cury++);
												(((FBC_PTR) fbc)->fbc_X0 = lpxl);
												(((FBC_PTR) fbc)->fbc_X1 = rclp);
											} else {
												rclp = dst_left.x + cnt - 1;
												if (dlta > cnt)
													dlta = cnt;
												if (rclp > dst_right.x)
													rclp = dst_right.x;
												(((FBC_PTR) fbc)->fbc_Y0 = cury++);
												(((FBC_PTR) fbc)->fbc_X0 = lpxl);
												(((FBC_PTR) fbc)->fbc_X1 = rclp);
												(((FBC_PTR) fbc)->fbc_FONT = *fi++);
												lpxl = dst_left.x + dlta;
												if ((cnt -= dlta) > 0) {
													rclp = lpxl + cnt - 1;
													if (rclp > dst_right.x)
														rclp = dst_right.x;
													(((FBC_PTR) fbc)->fbc_X0 = lpxl);
													(((FBC_PTR) fbc)->fbc_X1 = rclp);
													(((FBC_PTR) fbc)->fbc_FONT = *fi);
													lpxl += cnt;
												} fi = fli;
												cnt = fill_width;
												dlta = 4 - fls;
												rclp = lpxl + 3;
												if (cnt < 4)
													rclp = lpxl + cnt - 1;
												if (fls) {
													(((FBC_PTR) fbc)->fbc_CLIPMINX = lpxl);
													lpxl -= fls;
												} if (rclp > dst_right.x)
													rclp = dst_right.x;
												(((FBC_PTR) fbc)->fbc_X0 = lpxl);
												(((FBC_PTR) fbc)->fbc_X1 = rclp);
											} while (lpxl <= dst_right.x) {
												(((FBC_PTR) fbc)->fbc_FONT = *fi++);
												if ((cnt -= dlta) > 0) {
													lpxl += 4;
													rclp = lpxl + 3;
													if (cnt < 4) {
														dlta = cnt;
														rclp = lpxl + cnt - 1;
													} else
														dlta = 4;
												} else {
													lpxl += (cnt + dlta);
													fi = fli;
													cnt = fill_width;
													dlta = 4 - fls;
													rclp = lpxl + 3;
													if (cnt < 4)
														rclp = lpxl + cnt - 1;
													if (fls) {
														(((FBC_PTR) fbc)->fbc_CLIPMINX = lpxl);
														lpxl -= fls;
														if (cnt > 4)
															rclp = lpxl + 3;
													} if (rclp > dst_right.x)
														rclp = dst_right.x;
													(((FBC_PTR) fbc)->fbc_X0 = lpxl);
													(((FBC_PTR) fbc)->fbc_X1 = rclp);
												}
											} fsi = (Unsgn32 *) (((Unsgn32) fsi + flb) & ~3L);
											fli = (Unsgn32 *) (((Unsgn32) fli + flb) & ~3L);
											fi = fsi;
										} if (!rfl) {
											fi = fti;
											fsi = fi;
											fli = (Unsgn32 *) ((Unsgn32) fill_base_y_adr + fill_base_x & ~3L);
											rfl = fh;
										}
									}
								}
							};;
							;
						}
					}
				}
				break;

			default:
				sh_fatal_int(153, "");
				return (0);

			}

			{{
					while (((((FBC_PTR) fbc)->fbc_STATUS) & (1 << 28)));
			};
			if (fbc_err)
				sh_error_int(137, "");
				if (fill_raster->RAS_DEPTH == 1)
					(((FBC_PTR) fbc)->fbc_MISC = (((Unsgn32) 0x0010AAC0) | ((Unsgn32) 0x00800000) | (Unsgn32) (1 << 17)));
			}
	};

	return (~0);
}
#ident "acomp: (CDS) SPARCompilers 2.0 20 May 1992"
