#ident	"@(#)gtCpS.c 1.12 91/07/07 LIBSHAPES_DD_GT SMI"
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
#ident	"@(#)sh_SHAPE.h	23.6 91/07/07 LIBSHAPES/INCLUDE SMI"
#ident	"@(#)sh_mpg.h	1.11 91/07/07 LIBSHAPES/INCLUDE SMI"
#ident	"@(#)fb_render.h	23.15 91/07/07 LIBSHAPES/INCLUDE/DI SMI"
#ident	"@(#)sh_SHAPE.h	23.6 91/07/07 LIBSHAPES/INCLUDE SMI"
#ident	"@(#)sh_CTX.h	23.13 91/11/28 LIBSHAPES/INCLUDE SMI"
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
#ident	"@(#)shape.h	23.6 91/07/07 LIBSHAPES/INCLUDE/DI SMI"
typedef Sgn16   ENTRY;
typedef Unsgn16 UENTRY;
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
typedef unsigned int size_t;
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
#ident	"@(#)shape.h	23.6 91/07/07 LIBSHAPES/INCLUDE/DI SMI"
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
#ident	"@(#)mpg.h	1.5 92/02/26 LIBSHAPES/INCLUDE/DI SMI"
typedef unsigned int MPG_PLANEGROUPS;
struct mpg_info {
  MPG_PLANEGROUPS mpg_all_planes;
  MPG_PLANEGROUPS mpg_drawing_planes;
  MPG_PLANEGROUPS mpg_clipping_planes;
  MPG_PLANEGROUPS mpg_drawing_planegroup;
  struct mpg_planesnode *mpg_list;
};
enum mpg_plane_types {
  MPG_UNKNOWN = 0,
  MPG_DRAWABLE,
  MPG_CLIPPING,
  MPG_ENABLE,
  MPG_COMPOSITE
};
enum mpg_ops {
  MPG_NOP = 0,
  MPG_FILL,
  MPG_FILL_WID
};
struct mpg_planesnode {
  int             mpg_phys_planes;
  enum mpg_plane_types mpg_pgtype;
  enum mpg_ops    mpg_op;
  MPG_PLANEGROUPS mpg_pg;
  int             mpg_args[4];
  struct mpg_planesnode *mpg_next;
};
enum mpg_prep_type {
  MPG_PREP_ALL = 0,
  MPG_PREP_VIS_ONLY,
  MPG_PREP_CLIP_ONLY
};
#ident	"@(#)sh_win_grab.h	23.28 92/01/21 LIBSHAPES/INCLUDE SMI"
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
#ident	"@(#)shape.h	23.6 91/07/07 LIBSHAPES/INCLUDE/DI SMI"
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
#ident	"@(#)gt.h 1.26 92/05/07 LIBSHAPES_DD_GT SMI"
#ident	"@(#)gt.h	1.26 92/05/07 LIBSHAPES_DD_GT SMI"
typedef struct rp_host {
  u_int           rp_host_as_reg;
  u_int           rp_host_csr_reg;
}               rp_host;
typedef struct fbi_pfgo {
  u_int           fbi_pfgo_copy_dest_addr;
  u_int           fbi_pfgo_fill_dest_addr;
}               fbi_pfgo;
typedef struct fbi_reg {
  u_int           pad0[35];
  u_int           fbi_reg_vwclp_x;
  u_int           pad1[1];
  u_int           fbi_reg_vwclp_y;
  u_int           pad2[12];
  u_int           fbi_reg_fb_width;
  u_int           pad3[5];
  u_int           fbi_reg_il_test;
  u_int           pad4[72];
  u_int           fbi_reg_buf_sel;
  u_int           fbi_reg_stereo_cl;
  u_int           pad5[125];
  u_int           fbi_reg_cur_wid;
  u_int           fbi_reg_wid_ctrl;
  u_int           fbi_reg_wbc;
  u_int           fbi_reg_con_z;
  u_int           fbi_reg_z_ctrl;
  u_int           fbi_reg_i_wmask;
  u_int           fbi_reg_w_wmask;
  u_int           fbi_reg_b_mode;
  u_int           fbi_reg_b_wmask;
  u_int           fbi_reg_rop;
  u_int           pad6[3];
  u_int           fbi_reg_mpg;
  u_int           pad7[498];
  u_int           fbi_reg_s_mask;
  u_int           fbi_reg_fg_col;
  u_int           fbi_reg_bg_col;
  u_int           fbi_reg_s_trans;
  u_int           fbi_reg_dir_size;
  u_int           fbi_reg_copy_src;
}               fbi_reg;
typedef struct fbo_clut_ctrl {
  u_int           clut_csr0;
  u_int           clut_csr1;
}               fbo_clut_ctrl;
typedef struct H_fbo_clut8 {
  u_int           clut8_map[0x100];
}               H_fbo_clut8;
typedef struct H_fbo_clut24 {
  u_int           clut24_map[0x100];
}               H_fbo_clut24;
typedef struct H_fbo_clutfc {
  u_int           fcs0;
  u_int           fcs1;
  u_int           fcs2;
  u_int           fcs3;
}               H_fbo_clutfc;
typedef struct H_fbo_clut16 {
  u_char          clut12_map[0x4000];
}               H_fbo_clut12;
typedef struct fbo_clut_map {
  H_fbo_clut8     fbo_clut8[14];
  H_fbo_clut24    fbo_clut24;
  H_fbo_clutfc    fbo_clutfc;
  u_int           pad0[252];
  H_fbo_clut12    fbo_clut12;
}               fbo_clut_map;
typedef struct fbo_wlut_ctrl {
  u_int           wlut_csr0;
  u_int           wlut_csr1;
}               fbo_wlut_ctrl;
typedef struct H_fbo_wlut {
  u_char          wlut_map[0x1000];
}               H_fbo_wlut;
typedef struct fbo_wlut_map {
  struct H_fbo_wlut fbo_wlut[2];
}               fbo_wlut_map;
typedef struct fbo_screen_ctrl {
  u_int           pad0[8];
  u_int           fbo_videomode_0;
}               fbo_screen_ctrl;
typedef struct fbo_rgb_alpha {
  u_int           fbo_rgb_ramdac_addr;
  u_int           fbo_rgb_ramdac_gamma;
  u_int           fbo_rgb_ramdac_ctrl;
  u_int           fbo_rgb_ramdac_cursor;
  u_int           fbo_alpha_ramdac_addr;
  u_int           fbo_alpha_ramdac_gamma;
  u_int           fbo_alpha_ramdac_ctrl;
  u_int           fbo_alpha_ramdac_alpha;
}               fbo_rgb_alpha;
typedef struct fbo_ramdac_map {
  u_int           pad0[2];
  u_int           ramdac_red;
  u_int           pad1[3];
  u_int           ramdac_green;
  u_int           pad2[3];
  u_int           ramdac_blue;
  u_int           pad3[1];
  u_int           ramdac_addr_reg;
  u_int           ramdac_gamma_data_reg;
  u_int           pad4[1];
  u_int           ramdac_cursor_data_reg;
}               fbo_ramdac_map;
typedef struct fe_ctrl_sp {
  u_int           pad0;
  u_int           fe_hcr;
  u_int           fe_imr;
  u_int           fe_hisr;
  u_int           fe_fisr;
  u_int           fe_atu_syncr;
  u_int           fe_mdb_syncr;
  u_int           fe_hflag_0;
  u_int           fe_dflag_0;
  u_int           pad1[2];
  u_int           fe_test_reg;
  u_int           pad2[1076];
  u_int           fe_par;
  u_int           pad3[127];
  u_int           fe_lvl1index;
  u_int           fe_lvl1;
}               fe_ctrl_sp;
typedef struct fe_i860_sp {
  u_int           fe_hold;
  u_int           pad_0;
  u_int           feint_stat;
  u_int           pad_1;
  u_int           feint_msk;
  u_int           pad_2;
  u_int           lbdes;
  u_int           pad_3;
  u_int           lbseg;
  u_int           pad_4;
  u_int           feds;
  u_int           pad_5;
  u_int           diagdes;
  u_int           pad_6;
  u_int           misc_flg;
  u_int           pad_7;
  u_int           hoint_stat;
  u_int           pad_8;
  u_int           hoint_msk;
  u_int           pad_9;
  u_int           itmisc;
  u_int           pad_10;
  u_int           lb_err_addr;
}               fe_i860_sp;
typedef struct fe_page_1 {
  u_int           pad0[9];
  u_int           fe_hflag_1;
  u_int           fe_dflag_1;
  u_int           pad1[1141];
  u_int           fe_rootindex;
  u_int           fe_rootptp;
}               fe_page_1;
typedef struct fe_page_2 {
  u_int           pad[12];
  u_int           fe_hflag_2;
  u_int           fe_dflag_2;
}               fe_page_2;
typedef struct fe_page_3 {
  u_int           pad[14];
  u_int           fe_hflag_3;
  u_int           fe_dflag_3;
}               fe_page_3;
struct fb_clutalloc {
  unsigned int    index;
  unsigned int    flags;
  unsigned int    clutindex;
};
struct fb_clut {
  unsigned int    flags;
  int             index;
  int             offset;
  int             count;
  unsigned char  *red;
  unsigned char  *green;
  unsigned char  *blue;
};
struct fb_fcsalloc {
  int             index;
};
struct fb_vmback {
  caddr_t         vm_addr;
  int             vm_len;
};
struct fb_lightpenparam {
  int             pen_distance;
  int             pen_time;
};
struct fb_vmctl {
  u_int           vc_function;
  caddr_t         vc_addr;
  caddr_t         vc_len;
};
struct fb_setgamma {
  u_int           fbs_flag;
  float           fbs_gamma;
};
struct gt_version {
  int             gtv_ucode_major;
  int             gtv_ucode_minor;
  int             gtv_ucode_subminor;
  u_int           gtv_flags;
  int             gtv_reserved[4];
};
typedef int     Gt_plane_group;
typedef int     Gt_buffer;
typedef struct Gt_wlut_update Gt_wlut_update;
struct Gt_wlut_update {
  int             entry;
  unsigned        mask;
  Gt_buffer       image_buffer;
  Gt_buffer       overlay_buffer;
  Gt_plane_group  plane_group;
  int             clut;
  int             fast_clear_set;
};
typedef struct Gt_kernel_wlut_update Gt_kernel_wlut_update;
struct Gt_kernel_wlut_update {
  int             table;
  int             num_entries;
  Gt_wlut_update *upd;
};
typedef struct Gt_clut_update Gt_clut_update;
struct Gt_clut_update {
  int             table;
  int             start_entry;
  int             num_entries;
  unsigned       *colors;
};
typedef struct Hkvc_umcb Hkvc_umcb;
struct Hkvc_umcb {
  unsigned        magic;
  unsigned        version;
  unsigned        command;
  unsigned       *context;
  unsigned        state_list[8];
  unsigned        breakpoint_address;
  unsigned        reserved1[4];
  unsigned        gt_stopped;
  unsigned        status;
  unsigned        dpc;
  unsigned        errorcode;
  unsigned        trap_instruction;
  unsigned        gt_flags;
  unsigned        instruction_count;
  unsigned        reserved2[3];
};
struct gt_connect {
  Hkvc_umcb      *gt_pmsgblk;
  unsigned       *gt_puvcr;
  unsigned       *gt_psvcr;
};
typedef struct Hkvc_kmcb Hkvc_kmcb;
struct Hkvc_kmcb {
  unsigned        magic;
  unsigned        version;
  unsigned        command;
  Hkvc_umcb      *user_mcb;
  unsigned        wlut_image_bits;
  Gt_kernel_wlut_update *wlut_info;
  Gt_clut_update *clut_info;
  unsigned        light_pen_enable;
  unsigned        light_pen_distance;
  unsigned        light_pen_time;
  int             screen_width;
  int             screen_height;
  int             fb_width;
  unsigned       *print_buffer;
  unsigned       *notify_buffer;
  unsigned        reserved1[3];
  unsigned        gt_stopped;
  unsigned        status;
  unsigned        dpc;
  unsigned        errorcode;
  unsigned        trap_instruction;
  unsigned        vrt_count;
  unsigned        light_pen_hit_x;
  unsigned        light_pen_hit_y;
  unsigned        reserved2[4];
};
#ident	"@(#)hk_fb_regs.h 1.5 91/07/07 LIBSHAPES_DD_GT SMI"
#ident	"@(#)gt_access.h 1.5 91/07/07 LIBSHAPES_DD_GT SMI"
#ident	"@(#)osi.h	1.6 91/12/08"
extern void     osi_server_is_running(int up);
void            osi_server_message(unsigned int flags, const char *fmt,...);
void 
osi_server_shutdown(unsigned int flags, const char *reason,
		    const char *fromwhere);
void            _osi_server_debug(char *fmt,...);
typedef struct {
  union {
    rp_host         regs;
    u_char          rp_pad[0x2000];
  }               gt_rp;
  union {
    fbi_pfgo        regs;
    u_char          fbi_go_pad[0x2000];
  }               gt_fbi_go;
  union {
    fbi_reg         regs;
    u_char          fbi_pad[0x2000];
  }               gt_fbi;
  union {
    fe_i860_sp      regs;
    u_char          fbi_pad[0x2000];
  }               gt_fe_i860;
}               GT_ctrl_regs;
typedef struct {
  GT_ctrl_regs    gt_cregs;
  Unsgn8          gt_fb[0x1000000];
}               GT_device;
extern Unsgn32  gt_dummy_extern;
extern int      screen_to_raster_offset[];
#ident	"@(#)gtRas.h 1.32 91/07/07 LIBSHAPES_DD_GT SMI"
#ident	"@(#)hk_fb_regs.h 1.5 91/07/07 LIBSHAPES_DD_GT SMI"
static char     gt_pg_to_screen[] = {
  8,
  8,
  8,
  8,
  5,
  5,
  4,
  0,
  2,
  2,
  2,
  2,
  2,
  2,
  5,
  5,
  2,
  2,
  2,
  2,
  2,
  2,
  5,
  5,
  3,
  1,
  2,
  2,
  2,
  2,
  6,
  7,
  8,
  8,
  2,
  2,
  2,
  2,
  2,
  2,
  5,
  5,
  2,
  2,
  5
};
static unsigned int gt_pg_to_phys_planes[] = {
  1 << 0,
  1 << 1,
  1 << 2,
  1 << 3,
  1 << 4,
  1 << 5,
  1 << 6,
  1 << 7,
  1 << 8,
  1 << 9,
  1 << 10,
  1 << 11,
  1 << 12,
  1 << 13,
  1 << 14,
  1 << 15,
  1 << 16,
  1 << 17,
  1 << 18,
  1 << 19,
  1 << 20,
  1 << 21,
  1 << 22,
  1 << 23,
  1 << 24,
  1 << 25,
  1 << 26,
  1 << 27,
  1 << 28,
  1 << 29,
  1 << 30,
  (unsigned int) 1 << 31,
  1 << 0 | 1 << 2,
  1 << 1 | 1 << 3,
  1 << 8 | 1 << 16,
  1 << 9 | 1 << 17,
  1 << 10 | 1 << 18,
  1 << 11 | 1 << 19,
  1 << 12 | 1 << 20,
  1 << 13 | 1 << 21,
  1 << 14 | 1 << 22,
  1 << 15 | 1 << 23,
  1 << 26 | 1 << 28,
  1 << 27 | 1 << 29,
  1 << 4 | 5
};
static char     gt_pg_to_chan[] = {
  0,
  0,
  0,
  0,
  0,
  0,
  0,
  0,
  0x00000003,
  0x00000003,
  0x00000002,
  0x00000002,
  0x00000001,
  0x00000001,
  0,
  0,
  0x00000003,
  0x00000003,
  0x00000002,
  0x00000002,
  0x00000001,
  0x00000001,
  0,
  0,
  0,
  0,
  0x00000000,
  0x00000000,
  0x00000000,
  0x00000000,
  0,
  0,
  0,
  0,
  0x00000003,
  0x00000003,
  0x00000002,
  0x00000002,
  0x00000001,
  0x00000001,
  0,
  0,
  0x00000000,
  0x00000000,
  0
};
struct gt_mpg_info {
  unsigned int    hw_clip:1;
  unsigned int    z_buf:1;
  unsigned int    unique_mpg_info:1;
  unsigned int    number_fcs:3;
  unsigned int    stereo:1;
  char            fcs[4];
};
struct gt_scr_private {
  short           monitor;
  struct mpg_info gt_8_soft_info[8];
  struct mpg_info gt_8_hard_info[8];
  struct mpg_info gt_24_soft_info[2];
  struct mpg_info gt_24_hard_info[2];
  struct mpg_info gt_32_A_info[1];
  struct mpg_info gt_32_B_info[1];
  WID             wid_8_soft;
  WID             wid_8_hard;
  WID             wid_24_soft;
  WID             wid_24_hard;
  short           gt_nbits_hard_wid;
  short           gt_num_hard_wid;
  short           gt_num_soft_wid;
  short           server_only;
  Unsgn32         mb_ras_count;
  short           gt_hw_timeout;
  short           gt_fe_froozen;
  Unsgn32         gt_address_space;
  Unsgn32         gt_buffer_select;
  Unsgn32         gt_stereo_control;
  Unsgn32         gt_fast_clear_set;
  Unsgn32         gt_byte_mode_chan_select;
  Unsgn32         gt_byte_mode_write_mask;
  Unsgn32         gt_image_write_mask;
  Unsgn32         gt_foreground_color;
  Unsgn32         gt_background_color;
  Unsgn32         gt_rop;
  Unsgn32         gt_window_write_mask;
  Unsgn32         gt_view_clip_bounds_x;
  Unsgn32         gt_view_clip_bounds_y;
  Unsgn32         gt_stencil_write_mask;
  Unsgn32         gt_stencil_transparancy_flag;
};
#ident	"@(#)ras_mac.h 1.17 92/04/15 LIBSHAPES_DD_GT SMI"
#ident	"@(#)rasRop.h 1.20 92/04/15 LIBSHAPES_DD_GT SMI"
static Unsgn8   copy_buffer[8192];
COPY_SHAPE(dst_raster, attrs, shape, src_raster, offset)
  RASTER          dst_raster;
  FBATTR         *attrs;
  SHAPE           shape;
  RASTER          src_raster;
  POINT_B2D      *offset;
{
  ENTRY          *sptr, *first_sptr, *first_x_sptr, *last_x_sptr;
  Unsgn32         tb_draw_dir = 1;
  Unsgn32         lr_draw_dir = 1;
  POINT_B2D       src;
  POINT_B2D       dst_left, dst_right;
  POINT_B2D       dst_offset;
  Sgn32           sh_sbx = src_raster->ras_base.x;
  Sgn32           sh_sby = src_raster->ras_base.y;
  Sgn32           sh_dbx = dst_raster->ras_base.x;
  Sgn32           sh_dby = dst_raster->ras_base.y;
  Sgn32           dst_frst_y = -32768;
  Unsgn32         size_x, size_y;
  if (!shape || (((SHAPE) (shape))->SHAPE_SIZE == 0))
    return;
  sptr = (ENTRY *) shape;
  if (!attrs->plane_enable)
    return;
  if ((src_raster->ras_depth_index != 0) &&
      (src_raster->ras_screen != dst_raster->ras_screen)) {
    if (dst_raster->ras_depth_index == 0x01) {
      extern void     sh_mem_CPRS_8_d();
      sh_mem_CPRS_8_d(dst_raster, attrs, shape, src_raster, offset);
    } else {
      extern void     sh_mem_CPRS_32_d();
      sh_mem_CPRS_32_d(dst_raster, attrs, shape, src_raster, offset);
    }
    return;
  }
  dst_offset.x = ((offset->x) >> 16);
  dst_offset.y = ((offset->y) >> 16);
  {
    extern CURSER   sh_cursor;
    extern Unsgn8   sh_cursor_is_visible;
    if ((sh_cursor_is_visible && dst_raster->RAS_CURSOR_OVERLAP && (dst_raster->ras_screen->SCR_DEV_FD == sh_cursor->CURS_RASTER->ras_screen->SCR_DEV_FD) && ((sh_cursor->curs_method == 0) || ((sh_cursor->curs_method == 4) && (dst_raster->RAS_MPG && (dst_raster->RAS_MPG->phys_planegroups & sh_cursor->curs_planegroups))))) && !((sh_cursor->CURS_ORG.y + sh_cursor->curs_dim.y < (shape->SHAPE_YMIN)) || (sh_cursor->CURS_ORG.y > (shape->SHAPE_YMAX))) && !((sh_cursor->CURS_ORG.x + sh_cursor->curs_dim.x < (shape->SHAPE_XMIN)) || (sh_cursor->CURS_ORG.x > (shape->SHAPE_XMAX))))
      (*(((((struct obj_hdr *) (sh_cursor)) - 1)->obj_func)[5])) (sh_cursor);
  };
  {
    extern CURSER   sh_cursor;
    extern Unsgn8   sh_cursor_is_visible;
    if ((sh_cursor_is_visible && src_raster->RAS_CURSOR_OVERLAP && (src_raster->ras_screen->SCR_DEV_FD == sh_cursor->CURS_RASTER->ras_screen->SCR_DEV_FD) && ((sh_cursor->curs_method == 0) || ((sh_cursor->curs_method == 4) && (src_raster->RAS_MPG && (src_raster->RAS_MPG->phys_planegroups & sh_cursor->curs_planegroups))))) && !((sh_cursor->CURS_ORG.y + sh_cursor->curs_dim.y < (shape->SHAPE_YMIN - dst_offset.y)) || (sh_cursor->CURS_ORG.y > (shape->SHAPE_YMAX - dst_offset.y))) && !((sh_cursor->CURS_ORG.x + sh_cursor->curs_dim.x < (shape->SHAPE_XMIN - dst_offset.x)) || (sh_cursor->CURS_ORG.x > (shape->SHAPE_XMAX - dst_offset.x))))
      (*(((((struct obj_hdr *) (sh_cursor)) - 1)->obj_func)[5])) (sh_cursor);
  };
  if (src_raster->ras_depth_index == 0) {
    Unsgn32        *src_y_adr = 0;
    Unsgn32        *dst_y_adr = 0;
    {
      register RASTER sh_src_ras = src_raster;
      register Unsgn32 *sh_src_data;
      register Unsgn32 *sh_dst_data; {
	GT_ctrl_regs   *gtc;
	Unsgn32        *gt_fb;
	int             plane_group;
	int             save_addr_space;
	Unsgn32         dlw = 8192 >> 2;
	struct gt_scr_private *gtsp;
	gtsp = (struct gt_scr_private *) dst_raster->ras_screen->SCR_PRIVATE;
	if ((((RASTER) (dst_raster))->RAS_DEPTH) == 8) {
	  gtc = (&(((GT_device *) ((int) ((int) (dst_raster->RAS_DATA) - (0x00400000)) - ((((((((0x0 + 0x80000) + 0x2000) + 0x4000) + 0x2000) + 0x2000) + 0x2000) + 0x2000) - (((0x0 + 0x80000) + 0x2000) + 0x4000))))->gt_cregs));
	  gt_fb = ((Unsgn32 *) ((int) (((int) dst_raster->RAS_DATA) & ~3) - (0x00400000)));
	  save_addr_space = 0x00000003;
	  plane_group = 0x00000000;
	} else {
	  gtc = (&(((GT_device *) ((int) (dst_raster->RAS_DATA) - ((((((((0x0 + 0x80000) + 0x2000) + 0x4000) + 0x2000) + 0x2000) + 0x2000) + 0x2000) - (((0x0 + 0x80000) + 0x2000) + 0x4000))))->gt_cregs));
	  gt_fb = ((Unsgn32 *) (((int) dst_raster->RAS_DATA) & ~3));
	  save_addr_space = (0x00000007 & gtsp->gt_address_space);
	  plane_group = save_addr_space & 3;
	}
	do {
	  Unsgn32         arg = (plane_group);
	  if (arg != gtsp->gt_address_space) {
	    (gtc->gt_rp.regs.rp_host_as_reg = arg);
	    gtsp->gt_address_space = arg;
	  }
	} while (0);;
	do {
	  Unsgn32         arg = (0xffffffff);
	  if (arg != gtsp->gt_stencil_write_mask) {
	    (gtc->gt_fbi.regs.fbi_reg_s_mask = arg);
	    gtsp->gt_stencil_write_mask = arg;
	  }
	} while (0);
	do {
	  Unsgn32         arg = ((0x00000000));
	  if (arg != gtsp->gt_stencil_transparancy_flag) {
	    (gtc->gt_fbi.regs.fbi_reg_s_trans = arg);
	    gtsp->gt_stencil_transparancy_flag = arg;
	  }
	} while (0);;
	sptr = ((((SHAPE) (shape))->SHAPE_SIZE > (6 * sizeof(Sgn16))) ? ((ENTRY *) ((SHAPE) (shape))->sh_data.obj) : (&((SHAPE) (shape))->SHAPE_YMIN));
	while ((dst_left.y = *sptr++) != (-32768)) {
	  dst_right.y = *sptr++;
	  src.y = dst_left.y - dst_offset.y;
	  if (++dst_frst_y == dst_left.y) {
	    src_y_adr = (Unsgn32 *) ((Unsgn32) src_y_adr
			     + src_raster->RAS_LINEBYTES);
	    dst_y_adr = dst_y_adr + dlw;
	  } else {
	    dst_frst_y = dst_left.y;
	    src_y_adr = (Unsgn32 *) ((Unsgn32) (src_raster->RAS_DATA)
		   + (Unsgn32) ((Unsgn16) (src.y - sh_sby)
		  * (Unsgn16) src_raster->RAS_LINEBYTES));
	    dst_y_adr = gt_fb
	      + (Unsgn32) ((Unsgn16) (dst_frst_y - sh_dby)
			   * dlw);
	  }
	  while ((dst_left.x = *sptr++) != (-32767)) {
	    dst_right.x = *(sptr++);
	    src.x = dst_left.x - dst_offset.x;
	    do {
	      sh_src_data = src_y_adr + (Unsgn32) (((src.x) - sh_sbx) >> 5);
	      sh_dst_data = dst_y_adr + (Unsgn32) ((dst_left.x) - sh_dbx); {
		register Unsgn32 *nxt_src_data;
		register Unsgn32 *nxt_dst_data;
		register Sgn32  odd_cnt, dcnt;
		Sgn32           height = ((((dst_right.y) - sh_dby)) - (((dst_left.y) - sh_dby)));
		Sgn32           width = ((((dst_right.x) - sh_dbx)) - (((dst_left.x) - sh_dbx)));
		Unsgn32         slb = (Unsgn32) (sh_src_ras->RAS_LINEBYTES);
		Sgn32           cnt;
		Sgn32           dst_first_x = ((dst_left.x) - sh_dbx);
		do {
		  Unsgn32         temp;
		  temp = ((((dst_left.x) - sh_dbx)) & 0x000007FF) << 16;
		  temp |= ((((dst_right.x) - sh_dbx) - 1) & 0x000007FF) << 0;
		  if (gtsp->gt_view_clip_bounds_x != temp) {
		    (gtc->gt_fbi.regs.fbi_reg_vwclp_x = temp);
		    gtsp->gt_view_clip_bounds_x = temp;
		  } temp = ((((dst_left.y) - sh_dby)) & 0x000007FF) << 16;
		  temp |= ((((dst_right.y) - sh_dby) - 1) & 0x000007FF) << 0;
		  if (gtsp->gt_view_clip_bounds_y != temp) {
		    (gtc->gt_fbi.regs.fbi_reg_vwclp_y = temp);
		    gtsp->gt_view_clip_bounds_y = temp;
		  }
		} while (0);
		if ((odd_cnt = ((((Unsgn32) sh_src_data) & 3) << 3) + ((((src.x) - sh_sbx)) & 31)) > 0) {
		  sh_src_data = (Unsgn32 *) ((Unsgn32) sh_src_data & ~3L);
		  sh_dst_data -= odd_cnt;
		  dst_first_x -= odd_cnt;
		} cnt = odd_cnt + width;
		while (height-- > 0) {
		  nxt_src_data = (Unsgn32 *) ((Unsgn32) sh_src_data + slb);
		  nxt_dst_data = sh_dst_data + dlw;
		  dcnt = cnt;
		  if (dst_first_x < 0) {
		    Unsgn32         stencil = *sh_src_data++;
		    Unsgn32        *pD = sh_dst_data + (-dst_first_x);;;
		    (*((Unsgn32 *) pD) = stencil << odd_cnt);
		    sh_dst_data += 32;
		    dcnt -= 32;
		  } while (dcnt >= 128) {
		    do {
		      (*((Unsgn32 *) sh_dst_data) = (*sh_src_data++));
		      sh_dst_data += 32;
		    } while (0);
		    do {
		      (*((Unsgn32 *) sh_dst_data) = (*sh_src_data++));
		      sh_dst_data += 32;
		    } while (0);
		    do {
		      (*((Unsgn32 *) sh_dst_data) = (*sh_src_data++));
		      sh_dst_data += 32;
		    } while (0);
		    do {
		      (*((Unsgn32 *) sh_dst_data) = (*sh_src_data++));
		      sh_dst_data += 32;
		    } while (0);
		    dcnt -= 128;
		  } while (dcnt > 0) {
		    do {
		      (*((Unsgn32 *) sh_dst_data) = (*sh_src_data++));
		      sh_dst_data += 32;
		    } while (0);
		    dcnt -= 32;
		  } sh_src_data = nxt_src_data;
		  sh_dst_data = nxt_dst_data;
		}
	      };
	    } while (0);
	  }
	}
	do {
	  Unsgn32         arg = (save_addr_space);
	  if (arg != gtsp->gt_address_space) {
	    (gtc->gt_rp.regs.rp_host_as_reg = arg);
	    gtsp->gt_address_space = arg;
	  }
	} while (0);
      };
    };
    return;
  }
  if (src_raster->ras_depth_index != dst_raster->ras_depth_index) {
    sh_fatal_int(140, "");
    return;
  } {
    struct gt_scr_private *gtsp;
    GT_ctrl_regs   *gtc;
    int             src_plane_group;
    int             dst_plane_group;
    int             stereo_mode_mono_raster;
    gtsp = (struct gt_scr_private *) dst_raster->ras_screen->SCR_PRIVATE;
    stereo_mode_mono_raster = ((gtsp->monitor == 0x3) && ((0x00000003 & gtsp->gt_stereo_control) == 0x00000000));
    if ((((RASTER) (dst_raster))->RAS_DEPTH) == 8) {
      gtc = (&(((GT_device *) ((int) ((int) (dst_raster->RAS_DATA) - (0x00400000)) - ((((((((0x0 + 0x80000) + 0x2000) + 0x4000) + 0x2000) + 0x2000) + 0x2000) + 0x2000) - (((0x0 + 0x80000) + 0x2000) + 0x4000))))->gt_cregs));
      src_plane_group = (0x00000000 >> 22);
    } else {
      gtc = (&(((GT_device *) ((int) (dst_raster->RAS_DATA) - ((((((((0x0 + 0x80000) + 0x2000) + 0x4000) + 0x2000) + 0x2000) + 0x2000) + 0x2000) - (((0x0 + 0x80000) + 0x2000) + 0x4000))))->gt_cregs));
      src_plane_group = (0x00000007 & gtsp->gt_address_space) & (0x00C00000 >> 22);
    } dst_plane_group = src_plane_group;;
    src.x = shape->SHAPE_XMIN - dst_offset.x;
    src.y = shape->SHAPE_YMIN - dst_offset.y;
    size_x = shape->SHAPE_XMAX - shape->SHAPE_XMIN;
    size_y = shape->SHAPE_YMAX - shape->SHAPE_YMIN;
    if ((shape->SHAPE_YMIN > src.y
	 ? (src.y + size_y >= shape->SHAPE_YMIN)
	 : (shape->SHAPE_YMIN + size_y >= src.y))
	&& (shape->SHAPE_XMIN > src.x
	    ? (src.x + size_x >= shape->SHAPE_XMIN)
	    : (shape->SHAPE_XMIN + size_x >= src.x))) {
      if (shape->SHAPE_YMIN > src.y)
	tb_draw_dir = 0;
      if (shape->SHAPE_XMIN > src.x)
	lr_draw_dir = 0;
    }
    if (dst_plane_group == (0x00000000 >> 22)) {
      WXINFO         *src_info = (WXINFO *) (((src_raster)->ras_infop != sh_wg_dummy) ? ((WXINFO *) (src_raster)->ras_infop) : 0);
      WXINFO         *dst_info = (WXINFO *) (((dst_raster)->ras_infop != sh_wg_dummy) ? ((WXINFO *) (dst_raster)->ras_infop) : 0);
      MPG             src_mpg = ((((RASTER) (src_raster))->RAS_MPG));
      MPG             dst_mpg = ((((RASTER) (dst_raster))->RAS_MPG));
      int             src_buf = ((src_mpg->plane_group + (src_info ? src_info->wx_dbuf.read_buffer : src_mpg->read_buffer)) & 1);
      int             dst_buf = ((dst_mpg->plane_group + (dst_info ? dst_info->wx_dbuf.write_buffer : dst_mpg->write_buffer)) & 1);
      int             use_memory = 0;
      if (src_buf != dst_buf) {
	if (attrs->rop == (0x0C)) {
	  do {
	    Unsgn32         arg = (src_buf);
	    Unsgn32         temp;
	    temp = gtsp->gt_buffer_select;
	    if (arg == 1)
	      temp |= 0x00000004;
	    else
	      temp &= ~0x00000004;
	    if (temp != gtsp->gt_buffer_select) {
	      (gtc->gt_fbi.regs.fbi_reg_buf_sel = temp);
	      gtsp->gt_buffer_select = temp;
	    }
	  } while (0);
	} else {
	  use_memory = 1;
	}
      }
      if (dst_raster->RAS_DEPTH == 8) {
	int             src_chan = (!src_mpg->read_buffer ? gt_pg_to_chan[dst_mpg->plane_group] : dst_mpg->flavor == 0 ? src_mpg->read_buffer / 2 : 3 - src_mpg->read_buffer / 2);
	int             dst_chan = (!dst_mpg->write_buffer ? gt_pg_to_chan[dst_mpg->plane_group] : dst_mpg->flavor == 0 ? dst_mpg->write_buffer / 2 : 3 - dst_mpg->write_buffer / 2);
	if (use_memory || (dst_chan != src_chan)) {
	  sptr = ((((SHAPE) (shape))->SHAPE_SIZE > (6 * sizeof(Sgn16))) ? ((ENTRY *) ((SHAPE) (shape))->sh_data.obj) : (&((SHAPE) (shape))->SHAPE_YMIN));
	  while ((dst_left.y = *sptr++) != (-32768)) {
	    dst_right.y = *sptr++;
	    src.y = dst_left.y - dst_offset.y;
	    while ((dst_left.x = *sptr++) != (-32767)) {
	      dst_right.x = *(sptr++);
	      src.x = dst_left.x - dst_offset.x;
	      do {
		int             width = (dst_right.x - sh_dbx) - (dst_left.x - sh_dbx);
		int             height = (dst_right.y - sh_dbx) - (dst_left.y - sh_dbx);
		Unsgn8         *src_line, *dst_line,
		               *buf_line;
		int             j;
		src_line = src_raster->RAS_DATA + ((src.y - sh_sbx) << (13 - 2)) + (src.x - sh_sbx);
		dst_line = dst_raster->RAS_DATA + ((dst_left.y - sh_dbx) << (13 - 2)) + (dst_left.x - sh_dbx);
		buf_line = copy_buffer + (src.x - sh_sbx);
		for (j = 0; j < height; j++) {
		  do {
		    Unsgn32         arg = (src_chan);
		    if (arg != gtsp->gt_byte_mode_chan_select) {
		      (gtc->gt_fbi.regs.fbi_reg_b_mode = arg);
		      gtsp->gt_byte_mode_chan_select = arg;
		    }
		  } while (0);
		  do {
		    Unsgn32         arg = (src_buf);
		    Unsgn32         temp;
		    if (arg == 1)
		      temp = 0x00000002 | 0x00000004;
		    else if (arg == 0)
		      temp = 0x00000001;
		    else
		      temp = 0;
		    if (temp != gtsp->gt_buffer_select) {
		      (gtc->gt_fbi.regs.fbi_reg_buf_sel = temp);
		      gtsp->gt_buffer_select = temp;
		    }
		  } while (0);
		  xnewscopy((char *) buf_line, (char *) src_line, width);
		  do {
		    Unsgn32         arg = (dst_chan);
		    if (arg != gtsp->gt_byte_mode_chan_select) {
		      (gtc->gt_fbi.regs.fbi_reg_b_mode = arg);
		      gtsp->gt_byte_mode_chan_select = arg;
		    }
		  } while (0);
		  do {
		    Unsgn32         arg = (dst_buf);
		    Unsgn32         temp;
		    if (arg == 1)
		      temp = 0x00000002 | 0x00000004;
		    else if (arg == 0)
		      temp = 0x00000001;
		    else
		      temp = 0;
		    if (temp != gtsp->gt_buffer_select) {
		      (gtc->gt_fbi.regs.fbi_reg_buf_sel = temp);
		      gtsp->gt_buffer_select = temp;
		    }
		  } while (0);
		  xnewscopy((char *) dst_line, (char *) buf_line, width);
		  src_line += src_raster->RAS_LINEBYTES;
		  dst_line += dst_raster->RAS_LINEBYTES;
		}
	      } while (0);
	    }
	  }
	  return;
	}
      } else if (use_memory) {
	sptr = ((((SHAPE) (shape))->SHAPE_SIZE > (6 * sizeof(Sgn16))) ? ((ENTRY *) ((SHAPE) (shape))->sh_data.obj) : (&((SHAPE) (shape))->SHAPE_YMIN));
	while ((dst_left.y = *sptr++) != (-32768)) {
	  dst_right.y = *sptr++;
	  src.y = dst_left.y - dst_offset.y;
	  while ((dst_left.x = *sptr++) != (-32767)) {
	    dst_right.x = *(sptr++);
	    src.x = dst_left.x - dst_offset.x;
	    do {
	      int             width = (dst_right.x - sh_dbx) - (dst_left.x - sh_dbx);
	      int             height = (dst_right.y - sh_dbx) - (dst_left.y - sh_dbx);
	      Unsgn8         *srcl, *dstl, *bufl;
	      int             slb = src_raster->RAS_LINEBYTES;
	      int             dlb = dst_raster->RAS_LINEBYTES;
	      int             j;
	      srcl = src_raster->RAS_DATA + (src.y - sh_sbx) * slb + ((src.x - sh_sbx) << 2);
	      dstl = dst_raster->RAS_DATA + (dst_left.y - sh_dbx) * dlb + ((dst_left.x - sh_dbx) << 2);
	      bufl = copy_buffer + ((src.x - sh_sbx) << 2);
	      width <<= 2;
	      for (j = 0; j < height; j++) {
		do {
		  Unsgn32         arg = (src_buf);
		  Unsgn32         temp;
		  if (arg == 1)
		    temp = 0x00000002 | 0x00000004;
		  else if (arg == 0)
		    temp = 0x00000001;
		  else
		    temp = 0;
		  if (temp != gtsp->gt_buffer_select) {
		    (gtc->gt_fbi.regs.fbi_reg_buf_sel = temp);
		    gtsp->gt_buffer_select = temp;
		  }
		} while (0);
		xnewscopy((char *) bufl, (char *) srcl, width);
		do {
		  Unsgn32         arg = (dst_buf);
		  Unsgn32         temp;
		  if (arg == 1)
		    temp = 0x00000002 | 0x00000004;
		  else if (arg == 0)
		    temp = 0x00000001;
		  else
		    temp = 0;
		  if (temp != gtsp->gt_buffer_select) {
		    (gtc->gt_fbi.regs.fbi_reg_buf_sel = temp);
		    gtsp->gt_buffer_select = temp;
		  }
		} while (0);
		xnewscopy((char *) dstl, (char *) bufl, width);
		srcl += slb;
		dstl += dlb;
	      }
	    } while (0);
	  }
	}
	return;
      }
    }
    first_sptr = sptr = ((((SHAPE) (shape))->SHAPE_SIZE > (6 * sizeof(Sgn16))) ? ((ENTRY *) ((SHAPE) (shape))->sh_data.obj) : (&((SHAPE) (shape))->SHAPE_YMIN));
    if (tb_draw_dir) {
      if (lr_draw_dir) {
	while ((dst_left.y = *sptr++) != (-32768)) {
	  dst_right.y = *sptr++;
	  first_x_sptr = sptr;
	  src.y = dst_left.y - dst_offset.y;
	  while ((dst_left.x = *sptr++) != (-32767)) {
	    dst_right.x = *(sptr++);
	    src.x = dst_left.x - dst_offset.x;
	    if (!stereo_mode_mono_raster) {
	      do {
		Unsgn32         dir;
		Unsgn32         sulx = (src.x - sh_sbx);
		Unsgn32         suly = (src.y - sh_sbx);
		Unsgn32         dulx = (dst_left.x - sh_dbx);
		Unsgn32         duly = (dst_left.y - sh_dbx);
		Unsgn32         dlrx = (dst_right.x - sh_dbx);
		Unsgn32         dlry = (dst_right.y - sh_dbx);
		Unsgn32         w;
		Unsgn32         h;
		Unsgn32         extra;
		w = dlrx - dulx;
		h = dlry - duly;
		extra = w % 15;
		if (extra) {
		  extra = 15 - extra;
		  w += extra;
		} if ((duly) > (suly)) {
		  dir = 0x80000000;
		} else if ((duly) < (suly)) {
		  dir = 0;
		} else if ((dulx) > (sulx)) {
		  dir = 0x80000000;
		} else {
		  dir = 0;
		}
		do {
		  Unsgn32         temp;
		  temp = (dulx & 0x000007FF) << 16;
		  temp |= (dlrx - 1 & 0x000007FF) << 0;
		  if (gtsp->gt_view_clip_bounds_x != temp) {
		    (gtc->gt_fbi.regs.fbi_reg_vwclp_x = temp);
		    gtsp->gt_view_clip_bounds_x = temp;
		  }
		} while (0);
		do {
		  (gtc->gt_fe_i860.regs.fe_hold = 0x1);
		} while (0);
		do {
		  Unsgn32         temp;
		  (gtc->gt_rp.regs.rp_host_csr_reg = 0x00000010);
		  temp = (gtc->gt_fbi.regs.fbi_reg_i_wmask);
		} while (0);
		do {
		  Unsgn32         temp;
		  temp = (h) << 11;
		  temp &= 0x003FF800;
		  temp |= (w) & 0x000007FF;
		  temp |= (dir) & 0x80000000;
		  (gtc->gt_fbi.regs.fbi_reg_dir_size = temp);
		} while (0);
		if (dir == 0) {
		  do {
		    Unsgn32         temp;
		    temp = (suly) << 11;
		    temp &= 0x003FF800;
		    temp |= (sulx) & 0x000007FF;
		    temp |= ((src_plane_group) << 22) & 0x00C00000;
		    (gtc->gt_fbi.regs.fbi_reg_copy_src = temp);
		  } while (0);
		  do {
		    int             spin;
		    int             cnt = 0;
		    if ((gtc->gt_fe_i860.regs.fe_hold) & 0x2) {
		      gtsp->gt_fe_froozen = 0;
		    } else
		      while (!gtsp->gt_fe_froozen && !((gtc->gt_fe_i860.regs.fe_hold) & 0x2)) {
			for (spin = 0; spin < cnt; spin++) {
			  gt_dummy_extern = spin;
			} if (cnt++ > 2000) {
			  sleep(1);
			  if (cnt > 2000 + gtsp->gt_hw_timeout) {
			    gtsp->gt_fe_froozen = 1;
			    osi_server_message(0x0003, "GT hardware timeout (front end)", "gt_wait_fe_hold_ack");
			  }
			}
		      }
		  } while (0);
		  do {
		    Unsgn32         temp;
		    temp = (duly) << 11;
		    temp &= 0x003FF800;
		    temp |= (dulx) & 0x000007FF;
		    temp |= ((dst_plane_group) << 22) & 0x00C00000;
		    (gtc->gt_fbi_go.regs.fbi_pfgo_copy_dest_addr = temp);
		  } while (0);
		} else {
		  do {
		    Unsgn32         temp;
		    temp = (suly + h - 1) << 11;
		    temp &= 0x003FF800;
		    temp |= (sulx + w - 1) & 0x000007FF;
		    temp |= ((src_plane_group) << 22) & 0x00C00000;
		    (gtc->gt_fbi.regs.fbi_reg_copy_src = temp);
		  } while (0);
		  do {
		    int             spin;
		    int             cnt = 0;
		    if ((gtc->gt_fe_i860.regs.fe_hold) & 0x2) {
		      gtsp->gt_fe_froozen = 0;
		    } else
		      while (!gtsp->gt_fe_froozen && !((gtc->gt_fe_i860.regs.fe_hold) & 0x2)) {
			for (spin = 0; spin < cnt; spin++) {
			  gt_dummy_extern = spin;
			} if (cnt++ > 2000) {
			  sleep(1);
			  if (cnt > 2000 + gtsp->gt_hw_timeout) {
			    gtsp->gt_fe_froozen = 1;
			    osi_server_message(0x0003, "GT hardware timeout (front end)", "gt_wait_fe_hold_ack");
			  }
			}
		      }
		  } while (0);
		  do {
		    Unsgn32         temp;
		    temp = (dlry - 1) << 11;
		    temp &= 0x003FF800;
		    temp |= (dlrx + extra - 1) & 0x000007FF;
		    temp |= ((dst_plane_group) << 22) & 0x00C00000;
		    (gtc->gt_fbi_go.regs.fbi_pfgo_copy_dest_addr = temp);
		  } while (0);
		}
		do {
		  (gtc->gt_rp.regs.rp_host_csr_reg = 0);
		} while (0);
		do {
		  int             spin;
		  int             cnt = 0;
		  while ((gtc->gt_rp.regs.rp_host_csr_reg) & 0x00000040) {
		    for (spin = 0; spin < cnt; spin++) {
		      gt_dummy_extern = spin;
		    } if (cnt++ > 2000) {
		      sleep(1);
		      if (cnt > 2000 + gtsp->gt_hw_timeout) {
			osi_server_shutdown(0x0003, "GT hardware timeout (pixel formatter)", "gt_wait_for_pixel_formatter");
		      }
		    }
		  }
		} while (0);
		do {
		  if (!gtsp->gt_fe_froozen)
		    (gtc->gt_fe_i860.regs.fe_hold = 0);
		} while (0);
	      } while (0);
	    } else {
	      do {
		do {
		  Unsgn32         arg = (0x00000001 | 0x00000000);
		  if (arg != gtsp->gt_stereo_control) {
		    (gtc->gt_fbi.regs.fbi_reg_stereo_cl = arg);
		    gtsp->gt_stereo_control = arg;
		  }
		} while (0);
		do {
		  Unsgn32         dir;
		  Unsgn32         sulx = (src.x - sh_sbx);
		  Unsgn32         suly = (src.y - sh_sbx);
		  Unsgn32         dulx = (dst_left.x - sh_dbx);
		  Unsgn32         duly = (dst_left.y - sh_dbx);
		  Unsgn32         dlrx = (dst_right.x - sh_dbx);
		  Unsgn32         dlry = (dst_right.y - sh_dbx);
		  Unsgn32         w;
		  Unsgn32         h;
		  Unsgn32         extra;
		  w = dlrx - dulx;
		  h = dlry - duly;
		  extra = w % 15;
		  if (extra) {
		    extra = 15 - extra;
		    w += extra;
		  } if ((duly) > (suly)) {
		    dir = 0x80000000;
		  } else if ((duly) < (suly)) {
		    dir = 0;
		  } else if ((dulx) > (sulx)) {
		    dir = 0x80000000;
		  } else {
		    dir = 0;
		  }
		  do {
		    Unsgn32         temp;
		    temp = (dulx & 0x000007FF) << 16;
		    temp |= (dlrx - 1 & 0x000007FF) << 0;
		    if (gtsp->gt_view_clip_bounds_x != temp) {
		      (gtc->gt_fbi.regs.fbi_reg_vwclp_x = temp);
		      gtsp->gt_view_clip_bounds_x = temp;
		    }
		  } while (0);
		  do {
		    (gtc->gt_fe_i860.regs.fe_hold = 0x1);
		  } while (0);
		  do {
		    Unsgn32         temp;
		    (gtc->gt_rp.regs.rp_host_csr_reg = 0x00000010);
		    temp = (gtc->gt_fbi.regs.fbi_reg_i_wmask);
		  } while (0);
		  do {
		    Unsgn32         temp;
		    temp = (h) << 11;
		    temp &= 0x003FF800;
		    temp |= (w) & 0x000007FF;
		    temp |= (dir) & 0x80000000;
		    (gtc->gt_fbi.regs.fbi_reg_dir_size = temp);
		  } while (0);
		  if (dir == 0) {
		    do {
		      Unsgn32         temp;
		      temp = (suly) << 11;
		      temp &= 0x003FF800;
		      temp |= (sulx) & 0x000007FF;
		      temp |= ((src_plane_group) << 22) & 0x00C00000;
		      (gtc->gt_fbi.regs.fbi_reg_copy_src = temp);
		    } while (0);
		    do {
		      int             spin;
		      int             cnt = 0;
		      if ((gtc->gt_fe_i860.regs.fe_hold) & 0x2) {
			gtsp->gt_fe_froozen = 0;
		      } else
			while (!gtsp->gt_fe_froozen && !((gtc->gt_fe_i860.regs.fe_hold) & 0x2)) {
			  for (spin = 0; spin < cnt; spin++) {
			    gt_dummy_extern = spin;
			  } if (cnt++ > 2000) {
			    sleep(1);
			    if (cnt > 2000 + gtsp->gt_hw_timeout) {
			      gtsp->gt_fe_froozen = 1;
			      osi_server_message(0x0003, "GT hardware timeout (front end)", "gt_wait_fe_hold_ack");
			    }
			  }
			}
		    } while (0);
		    do {
		      Unsgn32         temp;
		      temp = (duly) << 11;
		      temp &= 0x003FF800;
		      temp |= (dulx) & 0x000007FF;
		      temp |= ((dst_plane_group) << 22) & 0x00C00000;
		      (gtc->gt_fbi_go.regs.fbi_pfgo_copy_dest_addr = temp);
		    } while (0);
		  } else {
		    do {
		      Unsgn32         temp;
		      temp = (suly + h - 1) << 11;
		      temp &= 0x003FF800;
		      temp |= (sulx + w - 1) & 0x000007FF;
		      temp |= ((src_plane_group) << 22) & 0x00C00000;
		      (gtc->gt_fbi.regs.fbi_reg_copy_src = temp);
		    } while (0);
		    do {
		      int             spin;
		      int             cnt = 0;
		      if ((gtc->gt_fe_i860.regs.fe_hold) & 0x2) {
			gtsp->gt_fe_froozen = 0;
		      } else
			while (!gtsp->gt_fe_froozen && !((gtc->gt_fe_i860.regs.fe_hold) & 0x2)) {
			  for (spin = 0; spin < cnt; spin++) {
			    gt_dummy_extern = spin;
			  } if (cnt++ > 2000) {
			    sleep(1);
			    if (cnt > 2000 + gtsp->gt_hw_timeout) {
			      gtsp->gt_fe_froozen = 1;
			      osi_server_message(0x0003, "GT hardware timeout (front end)", "gt_wait_fe_hold_ack");
			    }
			  }
			}
		    } while (0);
		    do {
		      Unsgn32         temp;
		      temp = (dlry - 1) << 11;
		      temp &= 0x003FF800;
		      temp |= (dlrx + extra - 1) & 0x000007FF;
		      temp |= ((dst_plane_group) << 22) & 0x00C00000;
		      (gtc->gt_fbi_go.regs.fbi_pfgo_copy_dest_addr = temp);
		    } while (0);
		  }
		  do {
		    (gtc->gt_rp.regs.rp_host_csr_reg = 0);
		  } while (0);
		  do {
		    int             spin;
		    int             cnt = 0;
		    while ((gtc->gt_rp.regs.rp_host_csr_reg) & 0x00000040) {
		      for (spin = 0; spin < cnt; spin++) {
			gt_dummy_extern = spin;
		      } if (cnt++ > 2000) {
			sleep(1);
			if (cnt > 2000 + gtsp->gt_hw_timeout) {
			  osi_server_shutdown(0x0003, "GT hardware timeout (pixel formatter)", "gt_wait_for_pixel_formatter");
			}
		      }
		    }
		  } while (0);
		  do {
		    if (!gtsp->gt_fe_froozen)
		      (gtc->gt_fe_i860.regs.fe_hold = 0);
		  } while (0);
		} while (0);
		do {
		  Unsgn32         arg = (0x00000001 | 0x00000002);
		  if (arg != gtsp->gt_stereo_control) {
		    (gtc->gt_fbi.regs.fbi_reg_stereo_cl = arg);
		    gtsp->gt_stereo_control = arg;
		  }
		} while (0);
		do {
		  Unsgn32         dir;
		  Unsgn32         sulx = (src.x - sh_sbx);
		  Unsgn32         suly = (src.y - sh_sbx);
		  Unsgn32         dulx = (dst_left.x - sh_dbx);
		  Unsgn32         duly = (dst_left.y - sh_dbx);
		  Unsgn32         dlrx = (dst_right.x - sh_dbx);
		  Unsgn32         dlry = (dst_right.y - sh_dbx);
		  Unsgn32         w;
		  Unsgn32         h;
		  Unsgn32         extra;
		  w = dlrx - dulx;
		  h = dlry - duly;
		  extra = w % 15;
		  if (extra) {
		    extra = 15 - extra;
		    w += extra;
		  } if ((duly) > (suly)) {
		    dir = 0x80000000;
		  } else if ((duly) < (suly)) {
		    dir = 0;
		  } else if ((dulx) > (sulx)) {
		    dir = 0x80000000;
		  } else {
		    dir = 0;
		  }
		  do {
		    Unsgn32         temp;
		    temp = (dulx & 0x000007FF) << 16;
		    temp |= (dlrx - 1 & 0x000007FF) << 0;
		    if (gtsp->gt_view_clip_bounds_x != temp) {
		      (gtc->gt_fbi.regs.fbi_reg_vwclp_x = temp);
		      gtsp->gt_view_clip_bounds_x = temp;
		    }
		  } while (0);
		  do {
		    (gtc->gt_fe_i860.regs.fe_hold = 0x1);
		  } while (0);
		  do {
		    Unsgn32         temp;
		    (gtc->gt_rp.regs.rp_host_csr_reg = 0x00000010);
		    temp = (gtc->gt_fbi.regs.fbi_reg_i_wmask);
		  } while (0);
		  do {
		    Unsgn32         temp;
		    temp = (h) << 11;
		    temp &= 0x003FF800;
		    temp |= (w) & 0x000007FF;
		    temp |= (dir) & 0x80000000;
		    (gtc->gt_fbi.regs.fbi_reg_dir_size = temp);
		  } while (0);
		  if (dir == 0) {
		    do {
		      Unsgn32         temp;
		      temp = (suly) << 11;
		      temp &= 0x003FF800;
		      temp |= (sulx) & 0x000007FF;
		      temp |= ((src_plane_group) << 22) & 0x00C00000;
		      (gtc->gt_fbi.regs.fbi_reg_copy_src = temp);
		    } while (0);
		    do {
		      int             spin;
		      int             cnt = 0;
		      if ((gtc->gt_fe_i860.regs.fe_hold) & 0x2) {
			gtsp->gt_fe_froozen = 0;
		      } else
			while (!gtsp->gt_fe_froozen && !((gtc->gt_fe_i860.regs.fe_hold) & 0x2)) {
			  for (spin = 0; spin < cnt; spin++) {
			    gt_dummy_extern = spin;
			  } if (cnt++ > 2000) {
			    sleep(1);
			    if (cnt > 2000 + gtsp->gt_hw_timeout) {
			      gtsp->gt_fe_froozen = 1;
			      osi_server_message(0x0003, "GT hardware timeout (front end)", "gt_wait_fe_hold_ack");
			    }
			  }
			}
		    } while (0);
		    do {
		      Unsgn32         temp;
		      temp = (duly) << 11;
		      temp &= 0x003FF800;
		      temp |= (dulx) & 0x000007FF;
		      temp |= ((dst_plane_group) << 22) & 0x00C00000;
		      (gtc->gt_fbi_go.regs.fbi_pfgo_copy_dest_addr = temp);
		    } while (0);
		  } else {
		    do {
		      Unsgn32         temp;
		      temp = (suly + h - 1) << 11;
		      temp &= 0x003FF800;
		      temp |= (sulx + w - 1) & 0x000007FF;
		      temp |= ((src_plane_group) << 22) & 0x00C00000;
		      (gtc->gt_fbi.regs.fbi_reg_copy_src = temp);
		    } while (0);
		    do {
		      int             spin;
		      int             cnt = 0;
		      if ((gtc->gt_fe_i860.regs.fe_hold) & 0x2) {
			gtsp->gt_fe_froozen = 0;
		      } else
			while (!gtsp->gt_fe_froozen && !((gtc->gt_fe_i860.regs.fe_hold) & 0x2)) {
			  for (spin = 0; spin < cnt; spin++) {
			    gt_dummy_extern = spin;
			  } if (cnt++ > 2000) {
			    sleep(1);
			    if (cnt > 2000 + gtsp->gt_hw_timeout) {
			      gtsp->gt_fe_froozen = 1;
			      osi_server_message(0x0003, "GT hardware timeout (front end)", "gt_wait_fe_hold_ack");
			    }
			  }
			}
		    } while (0);
		    do {
		      Unsgn32         temp;
		      temp = (dlry - 1) << 11;
		      temp &= 0x003FF800;
		      temp |= (dlrx + extra - 1) & 0x000007FF;
		      temp |= ((dst_plane_group) << 22) & 0x00C00000;
		      (gtc->gt_fbi_go.regs.fbi_pfgo_copy_dest_addr = temp);
		    } while (0);
		  }
		  do {
		    (gtc->gt_rp.regs.rp_host_csr_reg = 0);
		  } while (0);
		  do {
		    int             spin;
		    int             cnt = 0;
		    while ((gtc->gt_rp.regs.rp_host_csr_reg) & 0x00000040) {
		      for (spin = 0; spin < cnt; spin++) {
			gt_dummy_extern = spin;
		      } if (cnt++ > 2000) {
			sleep(1);
			if (cnt > 2000 + gtsp->gt_hw_timeout) {
			  osi_server_shutdown(0x0003, "GT hardware timeout (pixel formatter)", "gt_wait_for_pixel_formatter");
			}
		      }
		    }
		  } while (0);
		  do {
		    if (!gtsp->gt_fe_froozen)
		      (gtc->gt_fe_i860.regs.fe_hold = 0);
		  } while (0);
		} while (0);
		do {
		  Unsgn32         arg = (0x00000000);
		  if (arg != gtsp->gt_stereo_control) {
		    (gtc->gt_fbi.regs.fbi_reg_stereo_cl = arg);
		    gtsp->gt_stereo_control = arg;
		  }
		} while (0);
	      } while (0);
	    };
	  }
	}
      } else {
	while ((dst_left.y = *sptr++) != (-32768)) {
	  dst_right.y = *sptr++;
	  first_x_sptr = sptr;
	  src.y = dst_left.y - dst_offset.y;
	  while (*(++sptr) != (-32767));
	  last_x_sptr = sptr;
	  while (sptr > first_x_sptr) {
	    dst_right.x = *(--sptr);
	    dst_left.x = *(--sptr);
	    src.x = dst_left.x - dst_offset.x;
	    src.y = dst_left.y - dst_offset.y;
	    if (!stereo_mode_mono_raster) {
	      do {
		Unsgn32         dir;
		Unsgn32         sulx = (src.x - sh_sbx);
		Unsgn32         suly = (src.y - sh_sbx);
		Unsgn32         dulx = (dst_left.x - sh_dbx);
		Unsgn32         duly = (dst_left.y - sh_dbx);
		Unsgn32         dlrx = (dst_right.x - sh_dbx);
		Unsgn32         dlry = (dst_right.y - sh_dbx);
		Unsgn32         w;
		Unsgn32         h;
		Unsgn32         extra;
		w = dlrx - dulx;
		h = dlry - duly;
		extra = w % 15;
		if (extra) {
		  extra = 15 - extra;
		  w += extra;
		} if ((duly) > (suly)) {
		  dir = 0x80000000;
		} else if ((duly) < (suly)) {
		  dir = 0;
		} else if ((dulx) > (sulx)) {
		  dir = 0x80000000;
		} else {
		  dir = 0;
		}
		do {
		  Unsgn32         temp;
		  temp = (dulx & 0x000007FF) << 16;
		  temp |= (dlrx - 1 & 0x000007FF) << 0;
		  if (gtsp->gt_view_clip_bounds_x != temp) {
		    (gtc->gt_fbi.regs.fbi_reg_vwclp_x = temp);
		    gtsp->gt_view_clip_bounds_x = temp;
		  }
		} while (0);
		do {
		  (gtc->gt_fe_i860.regs.fe_hold = 0x1);
		} while (0);
		do {
		  Unsgn32         temp;
		  (gtc->gt_rp.regs.rp_host_csr_reg = 0x00000010);
		  temp = (gtc->gt_fbi.regs.fbi_reg_i_wmask);
		} while (0);
		do {
		  Unsgn32         temp;
		  temp = (h) << 11;
		  temp &= 0x003FF800;
		  temp |= (w) & 0x000007FF;
		  temp |= (dir) & 0x80000000;
		  (gtc->gt_fbi.regs.fbi_reg_dir_size = temp);
		} while (0);
		if (dir == 0) {
		  do {
		    Unsgn32         temp;
		    temp = (suly) << 11;
		    temp &= 0x003FF800;
		    temp |= (sulx) & 0x000007FF;
		    temp |= ((src_plane_group) << 22) & 0x00C00000;
		    (gtc->gt_fbi.regs.fbi_reg_copy_src = temp);
		  } while (0);
		  do {
		    int             spin;
		    int             cnt = 0;
		    if ((gtc->gt_fe_i860.regs.fe_hold) & 0x2) {
		      gtsp->gt_fe_froozen = 0;
		    } else
		      while (!gtsp->gt_fe_froozen && !((gtc->gt_fe_i860.regs.fe_hold) & 0x2)) {
			for (spin = 0; spin < cnt; spin++) {
			  gt_dummy_extern = spin;
			} if (cnt++ > 2000) {
			  sleep(1);
			  if (cnt > 2000 + gtsp->gt_hw_timeout) {
			    gtsp->gt_fe_froozen = 1;
			    osi_server_message(0x0003, "GT hardware timeout (front end)", "gt_wait_fe_hold_ack");
			  }
			}
		      }
		  } while (0);
		  do {
		    Unsgn32         temp;
		    temp = (duly) << 11;
		    temp &= 0x003FF800;
		    temp |= (dulx) & 0x000007FF;
		    temp |= ((dst_plane_group) << 22) & 0x00C00000;
		    (gtc->gt_fbi_go.regs.fbi_pfgo_copy_dest_addr = temp);
		  } while (0);
		} else {
		  do {
		    Unsgn32         temp;
		    temp = (suly + h - 1) << 11;
		    temp &= 0x003FF800;
		    temp |= (sulx + w - 1) & 0x000007FF;
		    temp |= ((src_plane_group) << 22) & 0x00C00000;
		    (gtc->gt_fbi.regs.fbi_reg_copy_src = temp);
		  } while (0);
		  do {
		    int             spin;
		    int             cnt = 0;
		    if ((gtc->gt_fe_i860.regs.fe_hold) & 0x2) {
		      gtsp->gt_fe_froozen = 0;
		    } else
		      while (!gtsp->gt_fe_froozen && !((gtc->gt_fe_i860.regs.fe_hold) & 0x2)) {
			for (spin = 0; spin < cnt; spin++) {
			  gt_dummy_extern = spin;
			} if (cnt++ > 2000) {
			  sleep(1);
			  if (cnt > 2000 + gtsp->gt_hw_timeout) {
			    gtsp->gt_fe_froozen = 1;
			    osi_server_message(0x0003, "GT hardware timeout (front end)", "gt_wait_fe_hold_ack");
			  }
			}
		      }
		  } while (0);
		  do {
		    Unsgn32         temp;
		    temp = (dlry - 1) << 11;
		    temp &= 0x003FF800;
		    temp |= (dlrx + extra - 1) & 0x000007FF;
		    temp |= ((dst_plane_group) << 22) & 0x00C00000;
		    (gtc->gt_fbi_go.regs.fbi_pfgo_copy_dest_addr = temp);
		  } while (0);
		}
		do {
		  (gtc->gt_rp.regs.rp_host_csr_reg = 0);
		} while (0);
		do {
		  int             spin;
		  int             cnt = 0;
		  while ((gtc->gt_rp.regs.rp_host_csr_reg) & 0x00000040) {
		    for (spin = 0; spin < cnt; spin++) {
		      gt_dummy_extern = spin;
		    } if (cnt++ > 2000) {
		      sleep(1);
		      if (cnt > 2000 + gtsp->gt_hw_timeout) {
			osi_server_shutdown(0x0003, "GT hardware timeout (pixel formatter)", "gt_wait_for_pixel_formatter");
		      }
		    }
		  }
		} while (0);
		do {
		  if (!gtsp->gt_fe_froozen)
		    (gtc->gt_fe_i860.regs.fe_hold = 0);
		} while (0);
	      } while (0);
	    } else {
	      do {
		do {
		  Unsgn32         arg = (0x00000001 | 0x00000000);
		  if (arg != gtsp->gt_stereo_control) {
		    (gtc->gt_fbi.regs.fbi_reg_stereo_cl = arg);
		    gtsp->gt_stereo_control = arg;
		  }
		} while (0);
		do {
		  Unsgn32         dir;
		  Unsgn32         sulx = (src.x - sh_sbx);
		  Unsgn32         suly = (src.y - sh_sbx);
		  Unsgn32         dulx = (dst_left.x - sh_dbx);
		  Unsgn32         duly = (dst_left.y - sh_dbx);
		  Unsgn32         dlrx = (dst_right.x - sh_dbx);
		  Unsgn32         dlry = (dst_right.y - sh_dbx);
		  Unsgn32         w;
		  Unsgn32         h;
		  Unsgn32         extra;
		  w = dlrx - dulx;
		  h = dlry - duly;
		  extra = w % 15;
		  if (extra) {
		    extra = 15 - extra;
		    w += extra;
		  } if ((duly) > (suly)) {
		    dir = 0x80000000;
		  } else if ((duly) < (suly)) {
		    dir = 0;
		  } else if ((dulx) > (sulx)) {
		    dir = 0x80000000;
		  } else {
		    dir = 0;
		  }
		  do {
		    Unsgn32         temp;
		    temp = (dulx & 0x000007FF) << 16;
		    temp |= (dlrx - 1 & 0x000007FF) << 0;
		    if (gtsp->gt_view_clip_bounds_x != temp) {
		      (gtc->gt_fbi.regs.fbi_reg_vwclp_x = temp);
		      gtsp->gt_view_clip_bounds_x = temp;
		    }
		  } while (0);
		  do {
		    (gtc->gt_fe_i860.regs.fe_hold = 0x1);
		  } while (0);
		  do {
		    Unsgn32         temp;
		    (gtc->gt_rp.regs.rp_host_csr_reg = 0x00000010);
		    temp = (gtc->gt_fbi.regs.fbi_reg_i_wmask);
		  } while (0);
		  do {
		    Unsgn32         temp;
		    temp = (h) << 11;
		    temp &= 0x003FF800;
		    temp |= (w) & 0x000007FF;
		    temp |= (dir) & 0x80000000;
		    (gtc->gt_fbi.regs.fbi_reg_dir_size = temp);
		  } while (0);
		  if (dir == 0) {
		    do {
		      Unsgn32         temp;
		      temp = (suly) << 11;
		      temp &= 0x003FF800;
		      temp |= (sulx) & 0x000007FF;
		      temp |= ((src_plane_group) << 22) & 0x00C00000;
		      (gtc->gt_fbi.regs.fbi_reg_copy_src = temp);
		    } while (0);
		    do {
		      int             spin;
		      int             cnt = 0;
		      if ((gtc->gt_fe_i860.regs.fe_hold) & 0x2) {
			gtsp->gt_fe_froozen = 0;
		      } else
			while (!gtsp->gt_fe_froozen && !((gtc->gt_fe_i860.regs.fe_hold) & 0x2)) {
			  for (spin = 0; spin < cnt; spin++) {
			    gt_dummy_extern = spin;
			  } if (cnt++ > 2000) {
			    sleep(1);
			    if (cnt > 2000 + gtsp->gt_hw_timeout) {
			      gtsp->gt_fe_froozen = 1;
			      osi_server_message(0x0003, "GT hardware timeout (front end)", "gt_wait_fe_hold_ack");
			    }
			  }
			}
		    } while (0);
		    do {
		      Unsgn32         temp;
		      temp = (duly) << 11;
		      temp &= 0x003FF800;
		      temp |= (dulx) & 0x000007FF;
		      temp |= ((dst_plane_group) << 22) & 0x00C00000;
		      (gtc->gt_fbi_go.regs.fbi_pfgo_copy_dest_addr = temp);
		    } while (0);
		  } else {
		    do {
		      Unsgn32         temp;
		      temp = (suly + h - 1) << 11;
		      temp &= 0x003FF800;
		      temp |= (sulx + w - 1) & 0x000007FF;
		      temp |= ((src_plane_group) << 22) & 0x00C00000;
		      (gtc->gt_fbi.regs.fbi_reg_copy_src = temp);
		    } while (0);
		    do {
		      int             spin;
		      int             cnt = 0;
		      if ((gtc->gt_fe_i860.regs.fe_hold) & 0x2) {
			gtsp->gt_fe_froozen = 0;
		      } else
			while (!gtsp->gt_fe_froozen && !((gtc->gt_fe_i860.regs.fe_hold) & 0x2)) {
			  for (spin = 0; spin < cnt; spin++) {
			    gt_dummy_extern = spin;
			  } if (cnt++ > 2000) {
			    sleep(1);
			    if (cnt > 2000 + gtsp->gt_hw_timeout) {
			      gtsp->gt_fe_froozen = 1;
			      osi_server_message(0x0003, "GT hardware timeout (front end)", "gt_wait_fe_hold_ack");
			    }
			  }
			}
		    } while (0);
		    do {
		      Unsgn32         temp;
		      temp = (dlry - 1) << 11;
		      temp &= 0x003FF800;
		      temp |= (dlrx + extra - 1) & 0x000007FF;
		      temp |= ((dst_plane_group) << 22) & 0x00C00000;
		      (gtc->gt_fbi_go.regs.fbi_pfgo_copy_dest_addr = temp);
		    } while (0);
		  }
		  do {
		    (gtc->gt_rp.regs.rp_host_csr_reg = 0);
		  } while (0);
		  do {
		    int             spin;
		    int             cnt = 0;
		    while ((gtc->gt_rp.regs.rp_host_csr_reg) & 0x00000040) {
		      for (spin = 0; spin < cnt; spin++) {
			gt_dummy_extern = spin;
		      } if (cnt++ > 2000) {
			sleep(1);
			if (cnt > 2000 + gtsp->gt_hw_timeout) {
			  osi_server_shutdown(0x0003, "GT hardware timeout (pixel formatter)", "gt_wait_for_pixel_formatter");
			}
		      }
		    }
		  } while (0);
		  do {
		    if (!gtsp->gt_fe_froozen)
		      (gtc->gt_fe_i860.regs.fe_hold = 0);
		  } while (0);
		} while (0);
		do {
		  Unsgn32         arg = (0x00000001 | 0x00000002);
		  if (arg != gtsp->gt_stereo_control) {
		    (gtc->gt_fbi.regs.fbi_reg_stereo_cl = arg);
		    gtsp->gt_stereo_control = arg;
		  }
		} while (0);
		do {
		  Unsgn32         dir;
		  Unsgn32         sulx = (src.x - sh_sbx);
		  Unsgn32         suly = (src.y - sh_sbx);
		  Unsgn32         dulx = (dst_left.x - sh_dbx);
		  Unsgn32         duly = (dst_left.y - sh_dbx);
		  Unsgn32         dlrx = (dst_right.x - sh_dbx);
		  Unsgn32         dlry = (dst_right.y - sh_dbx);
		  Unsgn32         w;
		  Unsgn32         h;
		  Unsgn32         extra;
		  w = dlrx - dulx;
		  h = dlry - duly;
		  extra = w % 15;
		  if (extra) {
		    extra = 15 - extra;
		    w += extra;
		  } if ((duly) > (suly)) {
		    dir = 0x80000000;
		  } else if ((duly) < (suly)) {
		    dir = 0;
		  } else if ((dulx) > (sulx)) {
		    dir = 0x80000000;
		  } else {
		    dir = 0;
		  }
		  do {
		    Unsgn32         temp;
		    temp = (dulx & 0x000007FF) << 16;
		    temp |= (dlrx - 1 & 0x000007FF) << 0;
		    if (gtsp->gt_view_clip_bounds_x != temp) {
		      (gtc->gt_fbi.regs.fbi_reg_vwclp_x = temp);
		      gtsp->gt_view_clip_bounds_x = temp;
		    }
		  } while (0);
		  do {
		    (gtc->gt_fe_i860.regs.fe_hold = 0x1);
		  } while (0);
		  do {
		    Unsgn32         temp;
		    (gtc->gt_rp.regs.rp_host_csr_reg = 0x00000010);
		    temp = (gtc->gt_fbi.regs.fbi_reg_i_wmask);
		  } while (0);
		  do {
		    Unsgn32         temp;
		    temp = (h) << 11;
		    temp &= 0x003FF800;
		    temp |= (w) & 0x000007FF;
		    temp |= (dir) & 0x80000000;
		    (gtc->gt_fbi.regs.fbi_reg_dir_size = temp);
		  } while (0);
		  if (dir == 0) {
		    do {
		      Unsgn32         temp;
		      temp = (suly) << 11;
		      temp &= 0x003FF800;
		      temp |= (sulx) & 0x000007FF;
		      temp |= ((src_plane_group) << 22) & 0x00C00000;
		      (gtc->gt_fbi.regs.fbi_reg_copy_src = temp);
		    } while (0);
		    do {
		      int             spin;
		      int             cnt = 0;
		      if ((gtc->gt_fe_i860.regs.fe_hold) & 0x2) {
			gtsp->gt_fe_froozen = 0;
		      } else
			while (!gtsp->gt_fe_froozen && !((gtc->gt_fe_i860.regs.fe_hold) & 0x2)) {
			  for (spin = 0; spin < cnt; spin++) {
			    gt_dummy_extern = spin;
			  } if (cnt++ > 2000) {
			    sleep(1);
			    if (cnt > 2000 + gtsp->gt_hw_timeout) {
			      gtsp->gt_fe_froozen = 1;
			      osi_server_message(0x0003, "GT hardware timeout (front end)", "gt_wait_fe_hold_ack");
			    }
			  }
			}
		    } while (0);
		    do {
		      Unsgn32         temp;
		      temp = (duly) << 11;
		      temp &= 0x003FF800;
		      temp |= (dulx) & 0x000007FF;
		      temp |= ((dst_plane_group) << 22) & 0x00C00000;
		      (gtc->gt_fbi_go.regs.fbi_pfgo_copy_dest_addr = temp);
		    } while (0);
		  } else {
		    do {
		      Unsgn32         temp;
		      temp = (suly + h - 1) << 11;
		      temp &= 0x003FF800;
		      temp |= (sulx + w - 1) & 0x000007FF;
		      temp |= ((src_plane_group) << 22) & 0x00C00000;
		      (gtc->gt_fbi.regs.fbi_reg_copy_src = temp);
		    } while (0);
		    do {
		      int             spin;
		      int             cnt = 0;
		      if ((gtc->gt_fe_i860.regs.fe_hold) & 0x2) {
			gtsp->gt_fe_froozen = 0;
		      } else
			while (!gtsp->gt_fe_froozen && !((gtc->gt_fe_i860.regs.fe_hold) & 0x2)) {
			  for (spin = 0; spin < cnt; spin++) {
			    gt_dummy_extern = spin;
			  } if (cnt++ > 2000) {
			    sleep(1);
			    if (cnt > 2000 + gtsp->gt_hw_timeout) {
			      gtsp->gt_fe_froozen = 1;
			      osi_server_message(0x0003, "GT hardware timeout (front end)", "gt_wait_fe_hold_ack");
			    }
			  }
			}
		    } while (0);
		    do {
		      Unsgn32         temp;
		      temp = (dlry - 1) << 11;
		      temp &= 0x003FF800;
		      temp |= (dlrx + extra - 1) & 0x000007FF;
		      temp |= ((dst_plane_group) << 22) & 0x00C00000;
		      (gtc->gt_fbi_go.regs.fbi_pfgo_copy_dest_addr = temp);
		    } while (0);
		  }
		  do {
		    (gtc->gt_rp.regs.rp_host_csr_reg = 0);
		  } while (0);
		  do {
		    int             spin;
		    int             cnt = 0;
		    while ((gtc->gt_rp.regs.rp_host_csr_reg) & 0x00000040) {
		      for (spin = 0; spin < cnt; spin++) {
			gt_dummy_extern = spin;
		      } if (cnt++ > 2000) {
			sleep(1);
			if (cnt > 2000 + gtsp->gt_hw_timeout) {
			  osi_server_shutdown(0x0003, "GT hardware timeout (pixel formatter)", "gt_wait_for_pixel_formatter");
			}
		      }
		    }
		  } while (0);
		  do {
		    if (!gtsp->gt_fe_froozen)
		      (gtc->gt_fe_i860.regs.fe_hold = 0);
		  } while (0);
		} while (0);
		do {
		  Unsgn32         arg = (0x00000000);
		  if (arg != gtsp->gt_stereo_control) {
		    (gtc->gt_fbi.regs.fbi_reg_stereo_cl = arg);
		    gtsp->gt_stereo_control = arg;
		  }
		} while (0);
	      } while (0);
	    };
	  }
	  sptr = ++last_x_sptr;
	}
      }
    } else {
      while (*(++sptr) != (-32768));
      if (lr_draw_dir == 1) {
	while (sptr > first_sptr) {
	  last_x_sptr = --sptr;
	  while ((--sptr >= first_sptr) && (*sptr != (-32767)));
	  dst_left.y = *(++sptr);
	  dst_right.y = *(++sptr);
	  first_x_sptr = ++sptr;
	  while (*sptr != (-32767)) {
	    dst_left.x = *(sptr++);
	    dst_right.x = *(sptr++);
	    src.x = dst_left.x - dst_offset.x;
	    src.y = dst_left.y - dst_offset.y;
	    if (!stereo_mode_mono_raster) {
	      do {
		Unsgn32         dir;
		Unsgn32         sulx = (src.x - sh_sbx);
		Unsgn32         suly = (src.y - sh_sbx);
		Unsgn32         dulx = (dst_left.x - sh_dbx);
		Unsgn32         duly = (dst_left.y - sh_dbx);
		Unsgn32         dlrx = (dst_right.x - sh_dbx);
		Unsgn32         dlry = (dst_right.y - sh_dbx);
		Unsgn32         w;
		Unsgn32         h;
		Unsgn32         extra;
		w = dlrx - dulx;
		h = dlry - duly;
		extra = w % 15;
		if (extra) {
		  extra = 15 - extra;
		  w += extra;
		} if ((duly) > (suly)) {
		  dir = 0x80000000;
		} else if ((duly) < (suly)) {
		  dir = 0;
		} else if ((dulx) > (sulx)) {
		  dir = 0x80000000;
		} else {
		  dir = 0;
		}
		do {
		  Unsgn32         temp;
		  temp = (dulx & 0x000007FF) << 16;
		  temp |= (dlrx - 1 & 0x000007FF) << 0;
		  if (gtsp->gt_view_clip_bounds_x != temp) {
		    (gtc->gt_fbi.regs.fbi_reg_vwclp_x = temp);
		    gtsp->gt_view_clip_bounds_x = temp;
		  }
		} while (0);
		do {
		  (gtc->gt_fe_i860.regs.fe_hold = 0x1);
		} while (0);
		do {
		  Unsgn32         temp;
		  (gtc->gt_rp.regs.rp_host_csr_reg = 0x00000010);
		  temp = (gtc->gt_fbi.regs.fbi_reg_i_wmask);
		} while (0);
		do {
		  Unsgn32         temp;
		  temp = (h) << 11;
		  temp &= 0x003FF800;
		  temp |= (w) & 0x000007FF;
		  temp |= (dir) & 0x80000000;
		  (gtc->gt_fbi.regs.fbi_reg_dir_size = temp);
		} while (0);
		if (dir == 0) {
		  do {
		    Unsgn32         temp;
		    temp = (suly) << 11;
		    temp &= 0x003FF800;
		    temp |= (sulx) & 0x000007FF;
		    temp |= ((src_plane_group) << 22) & 0x00C00000;
		    (gtc->gt_fbi.regs.fbi_reg_copy_src = temp);
		  } while (0);
		  do {
		    int             spin;
		    int             cnt = 0;
		    if ((gtc->gt_fe_i860.regs.fe_hold) & 0x2) {
		      gtsp->gt_fe_froozen = 0;
		    } else
		      while (!gtsp->gt_fe_froozen && !((gtc->gt_fe_i860.regs.fe_hold) & 0x2)) {
			for (spin = 0; spin < cnt; spin++) {
			  gt_dummy_extern = spin;
			} if (cnt++ > 2000) {
			  sleep(1);
			  if (cnt > 2000 + gtsp->gt_hw_timeout) {
			    gtsp->gt_fe_froozen = 1;
			    osi_server_message(0x0003, "GT hardware timeout (front end)", "gt_wait_fe_hold_ack");
			  }
			}
		      }
		  } while (0);
		  do {
		    Unsgn32         temp;
		    temp = (duly) << 11;
		    temp &= 0x003FF800;
		    temp |= (dulx) & 0x000007FF;
		    temp |= ((dst_plane_group) << 22) & 0x00C00000;
		    (gtc->gt_fbi_go.regs.fbi_pfgo_copy_dest_addr = temp);
		  } while (0);
		} else {
		  do {
		    Unsgn32         temp;
		    temp = (suly + h - 1) << 11;
		    temp &= 0x003FF800;
		    temp |= (sulx + w - 1) & 0x000007FF;
		    temp |= ((src_plane_group) << 22) & 0x00C00000;
		    (gtc->gt_fbi.regs.fbi_reg_copy_src = temp);
		  } while (0);
		  do {
		    int             spin;
		    int             cnt = 0;
		    if ((gtc->gt_fe_i860.regs.fe_hold) & 0x2) {
		      gtsp->gt_fe_froozen = 0;
		    } else
		      while (!gtsp->gt_fe_froozen && !((gtc->gt_fe_i860.regs.fe_hold) & 0x2)) {
			for (spin = 0; spin < cnt; spin++) {
			  gt_dummy_extern = spin;
			} if (cnt++ > 2000) {
			  sleep(1);
			  if (cnt > 2000 + gtsp->gt_hw_timeout) {
			    gtsp->gt_fe_froozen = 1;
			    osi_server_message(0x0003, "GT hardware timeout (front end)", "gt_wait_fe_hold_ack");
			  }
			}
		      }
		  } while (0);
		  do {
		    Unsgn32         temp;
		    temp = (dlry - 1) << 11;
		    temp &= 0x003FF800;
		    temp |= (dlrx + extra - 1) & 0x000007FF;
		    temp |= ((dst_plane_group) << 22) & 0x00C00000;
		    (gtc->gt_fbi_go.regs.fbi_pfgo_copy_dest_addr = temp);
		  } while (0);
		}
		do {
		  (gtc->gt_rp.regs.rp_host_csr_reg = 0);
		} while (0);
		do {
		  int             spin;
		  int             cnt = 0;
		  while ((gtc->gt_rp.regs.rp_host_csr_reg) & 0x00000040) {
		    for (spin = 0; spin < cnt; spin++) {
		      gt_dummy_extern = spin;
		    } if (cnt++ > 2000) {
		      sleep(1);
		      if (cnt > 2000 + gtsp->gt_hw_timeout) {
			osi_server_shutdown(0x0003, "GT hardware timeout (pixel formatter)", "gt_wait_for_pixel_formatter");
		      }
		    }
		  }
		} while (0);
		do {
		  if (!gtsp->gt_fe_froozen)
		    (gtc->gt_fe_i860.regs.fe_hold = 0);
		} while (0);
	      } while (0);
	    } else {
	      do {
		do {
		  Unsgn32         arg = (0x00000001 | 0x00000000);
		  if (arg != gtsp->gt_stereo_control) {
		    (gtc->gt_fbi.regs.fbi_reg_stereo_cl = arg);
		    gtsp->gt_stereo_control = arg;
		  }
		} while (0);
		do {
		  Unsgn32         dir;
		  Unsgn32         sulx = (src.x - sh_sbx);
		  Unsgn32         suly = (src.y - sh_sbx);
		  Unsgn32         dulx = (dst_left.x - sh_dbx);
		  Unsgn32         duly = (dst_left.y - sh_dbx);
		  Unsgn32         dlrx = (dst_right.x - sh_dbx);
		  Unsgn32         dlry = (dst_right.y - sh_dbx);
		  Unsgn32         w;
		  Unsgn32         h;
		  Unsgn32         extra;
		  w = dlrx - dulx;
		  h = dlry - duly;
		  extra = w % 15;
		  if (extra) {
		    extra = 15 - extra;
		    w += extra;
		  } if ((duly) > (suly)) {
		    dir = 0x80000000;
		  } else if ((duly) < (suly)) {
		    dir = 0;
		  } else if ((dulx) > (sulx)) {
		    dir = 0x80000000;
		  } else {
		    dir = 0;
		  }
		  do {
		    Unsgn32         temp;
		    temp = (dulx & 0x000007FF) << 16;
		    temp |= (dlrx - 1 & 0x000007FF) << 0;
		    if (gtsp->gt_view_clip_bounds_x != temp) {
		      (gtc->gt_fbi.regs.fbi_reg_vwclp_x = temp);
		      gtsp->gt_view_clip_bounds_x = temp;
		    }
		  } while (0);
		  do {
		    (gtc->gt_fe_i860.regs.fe_hold = 0x1);
		  } while (0);
		  do {
		    Unsgn32         temp;
		    (gtc->gt_rp.regs.rp_host_csr_reg = 0x00000010);
		    temp = (gtc->gt_fbi.regs.fbi_reg_i_wmask);
		  } while (0);
		  do {
		    Unsgn32         temp;
		    temp = (h) << 11;
		    temp &= 0x003FF800;
		    temp |= (w) & 0x000007FF;
		    temp |= (dir) & 0x80000000;
		    (gtc->gt_fbi.regs.fbi_reg_dir_size = temp);
		  } while (0);
		  if (dir == 0) {
		    do {
		      Unsgn32         temp;
		      temp = (suly) << 11;
		      temp &= 0x003FF800;
		      temp |= (sulx) & 0x000007FF;
		      temp |= ((src_plane_group) << 22) & 0x00C00000;
		      (gtc->gt_fbi.regs.fbi_reg_copy_src = temp);
		    } while (0);
		    do {
		      int             spin;
		      int             cnt = 0;
		      if ((gtc->gt_fe_i860.regs.fe_hold) & 0x2) {
			gtsp->gt_fe_froozen = 0;
		      } else
			while (!gtsp->gt_fe_froozen && !((gtc->gt_fe_i860.regs.fe_hold) & 0x2)) {
			  for (spin = 0; spin < cnt; spin++) {
			    gt_dummy_extern = spin;
			  } if (cnt++ > 2000) {
			    sleep(1);
			    if (cnt > 2000 + gtsp->gt_hw_timeout) {
			      gtsp->gt_fe_froozen = 1;
			      osi_server_message(0x0003, "GT hardware timeout (front end)", "gt_wait_fe_hold_ack");
			    }
			  }
			}
		    } while (0);
		    do {
		      Unsgn32         temp;
		      temp = (duly) << 11;
		      temp &= 0x003FF800;
		      temp |= (dulx) & 0x000007FF;
		      temp |= ((dst_plane_group) << 22) & 0x00C00000;
		      (gtc->gt_fbi_go.regs.fbi_pfgo_copy_dest_addr = temp);
		    } while (0);
		  } else {
		    do {
		      Unsgn32         temp;
		      temp = (suly + h - 1) << 11;
		      temp &= 0x003FF800;
		      temp |= (sulx + w - 1) & 0x000007FF;
		      temp |= ((src_plane_group) << 22) & 0x00C00000;
		      (gtc->gt_fbi.regs.fbi_reg_copy_src = temp);
		    } while (0);
		    do {
		      int             spin;
		      int             cnt = 0;
		      if ((gtc->gt_fe_i860.regs.fe_hold) & 0x2) {
			gtsp->gt_fe_froozen = 0;
		      } else
			while (!gtsp->gt_fe_froozen && !((gtc->gt_fe_i860.regs.fe_hold) & 0x2)) {
			  for (spin = 0; spin < cnt; spin++) {
			    gt_dummy_extern = spin;
			  } if (cnt++ > 2000) {
			    sleep(1);
			    if (cnt > 2000 + gtsp->gt_hw_timeout) {
			      gtsp->gt_fe_froozen = 1;
			      osi_server_message(0x0003, "GT hardware timeout (front end)", "gt_wait_fe_hold_ack");
			    }
			  }
			}
		    } while (0);
		    do {
		      Unsgn32         temp;
		      temp = (dlry - 1) << 11;
		      temp &= 0x003FF800;
		      temp |= (dlrx + extra - 1) & 0x000007FF;
		      temp |= ((dst_plane_group) << 22) & 0x00C00000;
		      (gtc->gt_fbi_go.regs.fbi_pfgo_copy_dest_addr = temp);
		    } while (0);
		  }
		  do {
		    (gtc->gt_rp.regs.rp_host_csr_reg = 0);
		  } while (0);
		  do {
		    int             spin;
		    int             cnt = 0;
		    while ((gtc->gt_rp.regs.rp_host_csr_reg) & 0x00000040) {
		      for (spin = 0; spin < cnt; spin++) {
			gt_dummy_extern = spin;
		      } if (cnt++ > 2000) {
			sleep(1);
			if (cnt > 2000 + gtsp->gt_hw_timeout) {
			  osi_server_shutdown(0x0003, "GT hardware timeout (pixel formatter)", "gt_wait_for_pixel_formatter");
			}
		      }
		    }
		  } while (0);
		  do {
		    if (!gtsp->gt_fe_froozen)
		      (gtc->gt_fe_i860.regs.fe_hold = 0);
		  } while (0);
		} while (0);
		do {
		  Unsgn32         arg = (0x00000001 | 0x00000002);
		  if (arg != gtsp->gt_stereo_control) {
		    (gtc->gt_fbi.regs.fbi_reg_stereo_cl = arg);
		    gtsp->gt_stereo_control = arg;
		  }
		} while (0);
		do {
		  Unsgn32         dir;
		  Unsgn32         sulx = (src.x - sh_sbx);
		  Unsgn32         suly = (src.y - sh_sbx);
		  Unsgn32         dulx = (dst_left.x - sh_dbx);
		  Unsgn32         duly = (dst_left.y - sh_dbx);
		  Unsgn32         dlrx = (dst_right.x - sh_dbx);
		  Unsgn32         dlry = (dst_right.y - sh_dbx);
		  Unsgn32         w;
		  Unsgn32         h;
		  Unsgn32         extra;
		  w = dlrx - dulx;
		  h = dlry - duly;
		  extra = w % 15;
		  if (extra) {
		    extra = 15 - extra;
		    w += extra;
		  } if ((duly) > (suly)) {
		    dir = 0x80000000;
		  } else if ((duly) < (suly)) {
		    dir = 0;
		  } else if ((dulx) > (sulx)) {
		    dir = 0x80000000;
		  } else {
		    dir = 0;
		  }
		  do {
		    Unsgn32         temp;
		    temp = (dulx & 0x000007FF) << 16;
		    temp |= (dlrx - 1 & 0x000007FF) << 0;
		    if (gtsp->gt_view_clip_bounds_x != temp) {
		      (gtc->gt_fbi.regs.fbi_reg_vwclp_x = temp);
		      gtsp->gt_view_clip_bounds_x = temp;
		    }
		  } while (0);
		  do {
		    (gtc->gt_fe_i860.regs.fe_hold = 0x1);
		  } while (0);
		  do {
		    Unsgn32         temp;
		    (gtc->gt_rp.regs.rp_host_csr_reg = 0x00000010);
		    temp = (gtc->gt_fbi.regs.fbi_reg_i_wmask);
		  } while (0);
		  do {
		    Unsgn32         temp;
		    temp = (h) << 11;
		    temp &= 0x003FF800;
		    temp |= (w) & 0x000007FF;
		    temp |= (dir) & 0x80000000;
		    (gtc->gt_fbi.regs.fbi_reg_dir_size = temp);
		  } while (0);
		  if (dir == 0) {
		    do {
		      Unsgn32         temp;
		      temp = (suly) << 11;
		      temp &= 0x003FF800;
		      temp |= (sulx) & 0x000007FF;
		      temp |= ((src_plane_group) << 22) & 0x00C00000;
		      (gtc->gt_fbi.regs.fbi_reg_copy_src = temp);
		    } while (0);
		    do {
		      int             spin;
		      int             cnt = 0;
		      if ((gtc->gt_fe_i860.regs.fe_hold) & 0x2) {
			gtsp->gt_fe_froozen = 0;
		      } else
			while (!gtsp->gt_fe_froozen && !((gtc->gt_fe_i860.regs.fe_hold) & 0x2)) {
			  for (spin = 0; spin < cnt; spin++) {
			    gt_dummy_extern = spin;
			  } if (cnt++ > 2000) {
			    sleep(1);
			    if (cnt > 2000 + gtsp->gt_hw_timeout) {
			      gtsp->gt_fe_froozen = 1;
			      osi_server_message(0x0003, "GT hardware timeout (front end)", "gt_wait_fe_hold_ack");
			    }
			  }
			}
		    } while (0);
		    do {
		      Unsgn32         temp;
		      temp = (duly) << 11;
		      temp &= 0x003FF800;
		      temp |= (dulx) & 0x000007FF;
		      temp |= ((dst_plane_group) << 22) & 0x00C00000;
		      (gtc->gt_fbi_go.regs.fbi_pfgo_copy_dest_addr = temp);
		    } while (0);
		  } else {
		    do {
		      Unsgn32         temp;
		      temp = (suly + h - 1) << 11;
		      temp &= 0x003FF800;
		      temp |= (sulx + w - 1) & 0x000007FF;
		      temp |= ((src_plane_group) << 22) & 0x00C00000;
		      (gtc->gt_fbi.regs.fbi_reg_copy_src = temp);
		    } while (0);
		    do {
		      int             spin;
		      int             cnt = 0;
		      if ((gtc->gt_fe_i860.regs.fe_hold) & 0x2) {
			gtsp->gt_fe_froozen = 0;
		      } else
			while (!gtsp->gt_fe_froozen && !((gtc->gt_fe_i860.regs.fe_hold) & 0x2)) {
			  for (spin = 0; spin < cnt; spin++) {
			    gt_dummy_extern = spin;
			  } if (cnt++ > 2000) {
			    sleep(1);
			    if (cnt > 2000 + gtsp->gt_hw_timeout) {
			      gtsp->gt_fe_froozen = 1;
			      osi_server_message(0x0003, "GT hardware timeout (front end)", "gt_wait_fe_hold_ack");
			    }
			  }
			}
		    } while (0);
		    do {
		      Unsgn32         temp;
		      temp = (dlry - 1) << 11;
		      temp &= 0x003FF800;
		      temp |= (dlrx + extra - 1) & 0x000007FF;
		      temp |= ((dst_plane_group) << 22) & 0x00C00000;
		      (gtc->gt_fbi_go.regs.fbi_pfgo_copy_dest_addr = temp);
		    } while (0);
		  }
		  do {
		    (gtc->gt_rp.regs.rp_host_csr_reg = 0);
		  } while (0);
		  do {
		    int             spin;
		    int             cnt = 0;
		    while ((gtc->gt_rp.regs.rp_host_csr_reg) & 0x00000040) {
		      for (spin = 0; spin < cnt; spin++) {
			gt_dummy_extern = spin;
		      } if (cnt++ > 2000) {
			sleep(1);
			if (cnt > 2000 + gtsp->gt_hw_timeout) {
			  osi_server_shutdown(0x0003, "GT hardware timeout (pixel formatter)", "gt_wait_for_pixel_formatter");
			}
		      }
		    }
		  } while (0);
		  do {
		    if (!gtsp->gt_fe_froozen)
		      (gtc->gt_fe_i860.regs.fe_hold = 0);
		  } while (0);
		} while (0);
		do {
		  Unsgn32         arg = (0x00000000);
		  if (arg != gtsp->gt_stereo_control) {
		    (gtc->gt_fbi.regs.fbi_reg_stereo_cl = arg);
		    gtsp->gt_stereo_control = arg;
		  }
		} while (0);
	      } while (0);
	    };
	  }
	  sptr = first_x_sptr - 3;
	}
      } else {
	while (sptr > first_sptr) {
	  last_x_sptr = --sptr;
	  while ((--sptr >= first_sptr) && (*sptr != (-32767)));
	  dst_left.y = *(++sptr);
	  dst_right.y = *(++sptr);
	  first_x_sptr = ++sptr;
	  sptr = last_x_sptr;
	  while (sptr > first_x_sptr) {
	    dst_right.x = *(--sptr);
	    dst_left.x = *(--sptr);
	    src.x = dst_left.x - dst_offset.x;
	    src.y = dst_left.y - dst_offset.y;
	    if (!stereo_mode_mono_raster) {
	      do {
		Unsgn32         dir;
		Unsgn32         sulx = (src.x - sh_sbx);
		Unsgn32         suly = (src.y - sh_sbx);
		Unsgn32         dulx = (dst_left.x - sh_dbx);
		Unsgn32         duly = (dst_left.y - sh_dbx);
		Unsgn32         dlrx = (dst_right.x - sh_dbx);
		Unsgn32         dlry = (dst_right.y - sh_dbx);
		Unsgn32         w;
		Unsgn32         h;
		Unsgn32         extra;
		w = dlrx - dulx;
		h = dlry - duly;
		extra = w % 15;
		if (extra) {
		  extra = 15 - extra;
		  w += extra;
		} if ((duly) > (suly)) {
		  dir = 0x80000000;
		} else if ((duly) < (suly)) {
		  dir = 0;
		} else if ((dulx) > (sulx)) {
		  dir = 0x80000000;
		} else {
		  dir = 0;
		}
		do {
		  Unsgn32         temp;
		  temp = (dulx & 0x000007FF) << 16;
		  temp |= (dlrx - 1 & 0x000007FF) << 0;
		  if (gtsp->gt_view_clip_bounds_x != temp) {
		    (gtc->gt_fbi.regs.fbi_reg_vwclp_x = temp);
		    gtsp->gt_view_clip_bounds_x = temp;
		  }
		} while (0);
		do {
		  (gtc->gt_fe_i860.regs.fe_hold = 0x1);
		} while (0);
		do {
		  Unsgn32         temp;
		  (gtc->gt_rp.regs.rp_host_csr_reg = 0x00000010);
		  temp = (gtc->gt_fbi.regs.fbi_reg_i_wmask);
		} while (0);
		do {
		  Unsgn32         temp;
		  temp = (h) << 11;
		  temp &= 0x003FF800;
		  temp |= (w) & 0x000007FF;
		  temp |= (dir) & 0x80000000;
		  (gtc->gt_fbi.regs.fbi_reg_dir_size = temp);
		} while (0);
		if (dir == 0) {
		  do {
		    Unsgn32         temp;
		    temp = (suly) << 11;
		    temp &= 0x003FF800;
		    temp |= (sulx) & 0x000007FF;
		    temp |= ((src_plane_group) << 22) & 0x00C00000;
		    (gtc->gt_fbi.regs.fbi_reg_copy_src = temp);
		  } while (0);
		  do {
		    int             spin;
		    int             cnt = 0;
		    if ((gtc->gt_fe_i860.regs.fe_hold) & 0x2) {
		      gtsp->gt_fe_froozen = 0;
		    } else
		      while (!gtsp->gt_fe_froozen && !((gtc->gt_fe_i860.regs.fe_hold) & 0x2)) {
			for (spin = 0; spin < cnt; spin++) {
			  gt_dummy_extern = spin;
			} if (cnt++ > 2000) {
			  sleep(1);
			  if (cnt > 2000 + gtsp->gt_hw_timeout) {
			    gtsp->gt_fe_froozen = 1;
			    osi_server_message(0x0003, "GT hardware timeout (front end)", "gt_wait_fe_hold_ack");
			  }
			}
		      }
		  } while (0);
		  do {
		    Unsgn32         temp;
		    temp = (duly) << 11;
		    temp &= 0x003FF800;
		    temp |= (dulx) & 0x000007FF;
		    temp |= ((dst_plane_group) << 22) & 0x00C00000;
		    (gtc->gt_fbi_go.regs.fbi_pfgo_copy_dest_addr = temp);
		  } while (0);
		} else {
		  do {
		    Unsgn32         temp;
		    temp = (suly + h - 1) << 11;
		    temp &= 0x003FF800;
		    temp |= (sulx + w - 1) & 0x000007FF;
		    temp |= ((src_plane_group) << 22) & 0x00C00000;
		    (gtc->gt_fbi.regs.fbi_reg_copy_src = temp);
		  } while (0);
		  do {
		    int             spin;
		    int             cnt = 0;
		    if ((gtc->gt_fe_i860.regs.fe_hold) & 0x2) {
		      gtsp->gt_fe_froozen = 0;
		    } else
		      while (!gtsp->gt_fe_froozen && !((gtc->gt_fe_i860.regs.fe_hold) & 0x2)) {
			for (spin = 0; spin < cnt; spin++) {
			  gt_dummy_extern = spin;
			} if (cnt++ > 2000) {
			  sleep(1);
			  if (cnt > 2000 + gtsp->gt_hw_timeout) {
			    gtsp->gt_fe_froozen = 1;
			    osi_server_message(0x0003, "GT hardware timeout (front end)", "gt_wait_fe_hold_ack");
			  }
			}
		      }
		  } while (0);
		  do {
		    Unsgn32         temp;
		    temp = (dlry - 1) << 11;
		    temp &= 0x003FF800;
		    temp |= (dlrx + extra - 1) & 0x000007FF;
		    temp |= ((dst_plane_group) << 22) & 0x00C00000;
		    (gtc->gt_fbi_go.regs.fbi_pfgo_copy_dest_addr = temp);
		  } while (0);
		}
		do {
		  (gtc->gt_rp.regs.rp_host_csr_reg = 0);
		} while (0);
		do {
		  int             spin;
		  int             cnt = 0;
		  while ((gtc->gt_rp.regs.rp_host_csr_reg) & 0x00000040) {
		    for (spin = 0; spin < cnt; spin++) {
		      gt_dummy_extern = spin;
		    } if (cnt++ > 2000) {
		      sleep(1);
		      if (cnt > 2000 + gtsp->gt_hw_timeout) {
			osi_server_shutdown(0x0003, "GT hardware timeout (pixel formatter)", "gt_wait_for_pixel_formatter");
		      }
		    }
		  }
		} while (0);
		do {
		  if (!gtsp->gt_fe_froozen)
		    (gtc->gt_fe_i860.regs.fe_hold = 0);
		} while (0);
	      } while (0);
	    } else {
	      do {
		do {
		  Unsgn32         arg = (0x00000001 | 0x00000000);
		  if (arg != gtsp->gt_stereo_control) {
		    (gtc->gt_fbi.regs.fbi_reg_stereo_cl = arg);
		    gtsp->gt_stereo_control = arg;
		  }
		} while (0);
		do {
		  Unsgn32         dir;
		  Unsgn32         sulx = (src.x - sh_sbx);
		  Unsgn32         suly = (src.y - sh_sbx);
		  Unsgn32         dulx = (dst_left.x - sh_dbx);
		  Unsgn32         duly = (dst_left.y - sh_dbx);
		  Unsgn32         dlrx = (dst_right.x - sh_dbx);
		  Unsgn32         dlry = (dst_right.y - sh_dbx);
		  Unsgn32         w;
		  Unsgn32         h;
		  Unsgn32         extra;
		  w = dlrx - dulx;
		  h = dlry - duly;
		  extra = w % 15;
		  if (extra) {
		    extra = 15 - extra;
		    w += extra;
		  } if ((duly) > (suly)) {
		    dir = 0x80000000;
		  } else if ((duly) < (suly)) {
		    dir = 0;
		  } else if ((dulx) > (sulx)) {
		    dir = 0x80000000;
		  } else {
		    dir = 0;
		  }
		  do {
		    Unsgn32         temp;
		    temp = (dulx & 0x000007FF) << 16;
		    temp |= (dlrx - 1 & 0x000007FF) << 0;
		    if (gtsp->gt_view_clip_bounds_x != temp) {
		      (gtc->gt_fbi.regs.fbi_reg_vwclp_x = temp);
		      gtsp->gt_view_clip_bounds_x = temp;
		    }
		  } while (0);
		  do {
		    (gtc->gt_fe_i860.regs.fe_hold = 0x1);
		  } while (0);
		  do {
		    Unsgn32         temp;
		    (gtc->gt_rp.regs.rp_host_csr_reg = 0x00000010);
		    temp = (gtc->gt_fbi.regs.fbi_reg_i_wmask);
		  } while (0);
		  do {
		    Unsgn32         temp;
		    temp = (h) << 11;
		    temp &= 0x003FF800;
		    temp |= (w) & 0x000007FF;
		    temp |= (dir) & 0x80000000;
		    (gtc->gt_fbi.regs.fbi_reg_dir_size = temp);
		  } while (0);
		  if (dir == 0) {
		    do {
		      Unsgn32         temp;
		      temp = (suly) << 11;
		      temp &= 0x003FF800;
		      temp |= (sulx) & 0x000007FF;
		      temp |= ((src_plane_group) << 22) & 0x00C00000;
		      (gtc->gt_fbi.regs.fbi_reg_copy_src = temp);
		    } while (0);
		    do {
		      int             spin;
		      int             cnt = 0;
		      if ((gtc->gt_fe_i860.regs.fe_hold) & 0x2) {
			gtsp->gt_fe_froozen = 0;
		      } else
			while (!gtsp->gt_fe_froozen && !((gtc->gt_fe_i860.regs.fe_hold) & 0x2)) {
			  for (spin = 0; spin < cnt; spin++) {
			    gt_dummy_extern = spin;
			  } if (cnt++ > 2000) {
			    sleep(1);
			    if (cnt > 2000 + gtsp->gt_hw_timeout) {
			      gtsp->gt_fe_froozen = 1;
			      osi_server_message(0x0003, "GT hardware timeout (front end)", "gt_wait_fe_hold_ack");
			    }
			  }
			}
		    } while (0);
		    do {
		      Unsgn32         temp;
		      temp = (duly) << 11;
		      temp &= 0x003FF800;
		      temp |= (dulx) & 0x000007FF;
		      temp |= ((dst_plane_group) << 22) & 0x00C00000;
		      (gtc->gt_fbi_go.regs.fbi_pfgo_copy_dest_addr = temp);
		    } while (0);
		  } else {
		    do {
		      Unsgn32         temp;
		      temp = (suly + h - 1) << 11;
		      temp &= 0x003FF800;
		      temp |= (sulx + w - 1) & 0x000007FF;
		      temp |= ((src_plane_group) << 22) & 0x00C00000;
		      (gtc->gt_fbi.regs.fbi_reg_copy_src = temp);
		    } while (0);
		    do {
		      int             spin;
		      int             cnt = 0;
		      if ((gtc->gt_fe_i860.regs.fe_hold) & 0x2) {
			gtsp->gt_fe_froozen = 0;
		      } else
			while (!gtsp->gt_fe_froozen && !((gtc->gt_fe_i860.regs.fe_hold) & 0x2)) {
			  for (spin = 0; spin < cnt; spin++) {
			    gt_dummy_extern = spin;
			  } if (cnt++ > 2000) {
			    sleep(1);
			    if (cnt > 2000 + gtsp->gt_hw_timeout) {
			      gtsp->gt_fe_froozen = 1;
			      osi_server_message(0x0003, "GT hardware timeout (front end)", "gt_wait_fe_hold_ack");
			    }
			  }
			}
		    } while (0);
		    do {
		      Unsgn32         temp;
		      temp = (dlry - 1) << 11;
		      temp &= 0x003FF800;
		      temp |= (dlrx + extra - 1) & 0x000007FF;
		      temp |= ((dst_plane_group) << 22) & 0x00C00000;
		      (gtc->gt_fbi_go.regs.fbi_pfgo_copy_dest_addr = temp);
		    } while (0);
		  }
		  do {
		    (gtc->gt_rp.regs.rp_host_csr_reg = 0);
		  } while (0);
		  do {
		    int             spin;
		    int             cnt = 0;
		    while ((gtc->gt_rp.regs.rp_host_csr_reg) & 0x00000040) {
		      for (spin = 0; spin < cnt; spin++) {
			gt_dummy_extern = spin;
		      } if (cnt++ > 2000) {
			sleep(1);
			if (cnt > 2000 + gtsp->gt_hw_timeout) {
			  osi_server_shutdown(0x0003, "GT hardware timeout (pixel formatter)", "gt_wait_for_pixel_formatter");
			}
		      }
		    }
		  } while (0);
		  do {
		    if (!gtsp->gt_fe_froozen)
		      (gtc->gt_fe_i860.regs.fe_hold = 0);
		  } while (0);
		} while (0);
		do {
		  Unsgn32         arg = (0x00000001 | 0x00000002);
		  if (arg != gtsp->gt_stereo_control) {
		    (gtc->gt_fbi.regs.fbi_reg_stereo_cl = arg);
		    gtsp->gt_stereo_control = arg;
		  }
		} while (0);
		do {
		  Unsgn32         dir;
		  Unsgn32         sulx = (src.x - sh_sbx);
		  Unsgn32         suly = (src.y - sh_sbx);
		  Unsgn32         dulx = (dst_left.x - sh_dbx);
		  Unsgn32         duly = (dst_left.y - sh_dbx);
		  Unsgn32         dlrx = (dst_right.x - sh_dbx);
		  Unsgn32         dlry = (dst_right.y - sh_dbx);
		  Unsgn32         w;
		  Unsgn32         h;
		  Unsgn32         extra;
		  w = dlrx - dulx;
		  h = dlry - duly;
		  extra = w % 15;
		  if (extra) {
		    extra = 15 - extra;
		    w += extra;
		  } if ((duly) > (suly)) {
		    dir = 0x80000000;
		  } else if ((duly) < (suly)) {
		    dir = 0;
		  } else if ((dulx) > (sulx)) {
		    dir = 0x80000000;
		  } else {
		    dir = 0;
		  }
		  do {
		    Unsgn32         temp;
		    temp = (dulx & 0x000007FF) << 16;
		    temp |= (dlrx - 1 & 0x000007FF) << 0;
		    if (gtsp->gt_view_clip_bounds_x != temp) {
		      (gtc->gt_fbi.regs.fbi_reg_vwclp_x = temp);
		      gtsp->gt_view_clip_bounds_x = temp;
		    }
		  } while (0);
		  do {
		    (gtc->gt_fe_i860.regs.fe_hold = 0x1);
		  } while (0);
		  do {
		    Unsgn32         temp;
		    (gtc->gt_rp.regs.rp_host_csr_reg = 0x00000010);
		    temp = (gtc->gt_fbi.regs.fbi_reg_i_wmask);
		  } while (0);
		  do {
		    Unsgn32         temp;
		    temp = (h) << 11;
		    temp &= 0x003FF800;
		    temp |= (w) & 0x000007FF;
		    temp |= (dir) & 0x80000000;
		    (gtc->gt_fbi.regs.fbi_reg_dir_size = temp);
		  } while (0);
		  if (dir == 0) {
		    do {
		      Unsgn32         temp;
		      temp = (suly) << 11;
		      temp &= 0x003FF800;
		      temp |= (sulx) & 0x000007FF;
		      temp |= ((src_plane_group) << 22) & 0x00C00000;
		      (gtc->gt_fbi.regs.fbi_reg_copy_src = temp);
		    } while (0);
		    do {
		      int             spin;
		      int             cnt = 0;
		      if ((gtc->gt_fe_i860.regs.fe_hold) & 0x2) {
			gtsp->gt_fe_froozen = 0;
		      } else
			while (!gtsp->gt_fe_froozen && !((gtc->gt_fe_i860.regs.fe_hold) & 0x2)) {
			  for (spin = 0; spin < cnt; spin++) {
			    gt_dummy_extern = spin;
			  } if (cnt++ > 2000) {
			    sleep(1);
			    if (cnt > 2000 + gtsp->gt_hw_timeout) {
			      gtsp->gt_fe_froozen = 1;
			      osi_server_message(0x0003, "GT hardware timeout (front end)", "gt_wait_fe_hold_ack");
			    }
			  }
			}
		    } while (0);
		    do {
		      Unsgn32         temp;
		      temp = (duly) << 11;
		      temp &= 0x003FF800;
		      temp |= (dulx) & 0x000007FF;
		      temp |= ((dst_plane_group) << 22) & 0x00C00000;
		      (gtc->gt_fbi_go.regs.fbi_pfgo_copy_dest_addr = temp);
		    } while (0);
		  } else {
		    do {
		      Unsgn32         temp;
		      temp = (suly + h - 1) << 11;
		      temp &= 0x003FF800;
		      temp |= (sulx + w - 1) & 0x000007FF;
		      temp |= ((src_plane_group) << 22) & 0x00C00000;
		      (gtc->gt_fbi.regs.fbi_reg_copy_src = temp);
		    } while (0);
		    do {
		      int             spin;
		      int             cnt = 0;
		      if ((gtc->gt_fe_i860.regs.fe_hold) & 0x2) {
			gtsp->gt_fe_froozen = 0;
		      } else
			while (!gtsp->gt_fe_froozen && !((gtc->gt_fe_i860.regs.fe_hold) & 0x2)) {
			  for (spin = 0; spin < cnt; spin++) {
			    gt_dummy_extern = spin;
			  } if (cnt++ > 2000) {
			    sleep(1);
			    if (cnt > 2000 + gtsp->gt_hw_timeout) {
			      gtsp->gt_fe_froozen = 1;
			      osi_server_message(0x0003, "GT hardware timeout (front end)", "gt_wait_fe_hold_ack");
			    }
			  }
			}
		    } while (0);
		    do {
		      Unsgn32         temp;
		      temp = (dlry - 1) << 11;
		      temp &= 0x003FF800;
		      temp |= (dlrx + extra - 1) & 0x000007FF;
		      temp |= ((dst_plane_group) << 22) & 0x00C00000;
		      (gtc->gt_fbi_go.regs.fbi_pfgo_copy_dest_addr = temp);
		    } while (0);
		  }
		  do {
		    (gtc->gt_rp.regs.rp_host_csr_reg = 0);
		  } while (0);
		  do {
		    int             spin;
		    int             cnt = 0;
		    while ((gtc->gt_rp.regs.rp_host_csr_reg) & 0x00000040) {
		      for (spin = 0; spin < cnt; spin++) {
			gt_dummy_extern = spin;
		      } if (cnt++ > 2000) {
			sleep(1);
			if (cnt > 2000 + gtsp->gt_hw_timeout) {
			  osi_server_shutdown(0x0003, "GT hardware timeout (pixel formatter)", "gt_wait_for_pixel_formatter");
			}
		      }
		    }
		  } while (0);
		  do {
		    if (!gtsp->gt_fe_froozen)
		      (gtc->gt_fe_i860.regs.fe_hold = 0);
		  } while (0);
		} while (0);
		do {
		  Unsgn32         arg = (0x00000000);
		  if (arg != gtsp->gt_stereo_control) {
		    (gtc->gt_fbi.regs.fbi_reg_stereo_cl = arg);
		    gtsp->gt_stereo_control = arg;
		  }
		} while (0);
	      } while (0);
	    };
	  }
	  sptr = first_x_sptr - 2;
	}
      }
    }
  };
  return;
}
#ident "acomp: (CDS) SPARCompilers 2.0 20 May 1992"
