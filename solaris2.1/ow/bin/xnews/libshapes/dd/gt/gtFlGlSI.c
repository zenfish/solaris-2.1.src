#ident	"@(#)gtFlGlS.c 1.11 91/07/07 LIBSHAPES_DD_GT SMI"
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
#ident	"@(#)sh_glyph.h	23.5 92/02/18 LIBSHAPES/INCLUDE SMI"
typedef enum {
  GLYPH_TYPE,
  GLYPH_DEPTH,
  GLYPH_WIDTH,
  GLYPH_HEIGHT,
  GLYPH_SIZE,
  GLYPH_DATA,
  GLYPH_RASTER
}               GLYPH_attr;
typedef char    GLYPH_opt;
typedef struct sh_glyph {
  Unsgn8          gl_TYPE;
  Unsgn8          gl_empty;
  Unsgn16         gl_WIDTH;
  Unsgn16         gl_HEIGHT;
  Unsgn16         gl_LINEBYTES;
}              *GLYPH;
typedef struct {
  GLYPH           gr_glyph;
  Sgn16           gr_x, gr_y;
}               GLYPH_REF;
extern GLYPH 
sh_Create_Glyph();
extern void 
sh_Set_Glyph();
extern void 
sh_Destroy_Glyph();
extern int      sh_Get_Glyph_SIZE();
extern GLYPH    sh_Optimize_Glyph();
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
#ident	"@(#)sh_SHAPE.h	23.6 91/07/07 LIBSHAPES/INCLUDE SMI"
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
#ident	"@(#)gly_mac.h 1.13 91/07/07 LIBSHAPES_DD_GT SMI"
#ident	"@(#)gly_mac.h	1.13 91/07/07 LIBSHAPES_DD_GT SMI"
FILL_GLYPH_SHAPE(dst_raster, attrs, glyph_ref, gly_count, org, dim, opt, interclip)
  RASTER          dst_raster;
  FBATTR         *attrs;
  register GLYPH_REF *glyph_ref;
  register Sgn32  gly_count;
  POINT_B2D      *dim;
  Sgn32           opt;
  SHAPE           interclip;
{
  extern ENTRY   *sh_testband();
  register Sgn32  x, y;
  POINT_B2D       o, d;
  SHAPE           clip = &(dst_raster->ras_clip_shape);
  SHAPE           iclip;
  ENTRY          *sptr, *rectangle_above_band;
  Sgn32           y_max, last_x, last_y;
  POINT_B2D       dst_left, dst_right, ulc;
  register GLYPH  glyph;
  Sgn32           dst_base_x = dst_raster->ras_base.x;
  Sgn32           dst_base_y = dst_raster->ras_base.y;
  Sgn32           spans[4];
  Unsgn32         ignore_clip = 0;
  iclip = interclip ? interclip : clip;
  x = (((RASTER) (dst_raster))->RAS_ORG.x);
  y = (((RASTER) (dst_raster))->RAS_ORG.y);
  (((POINT_B2D *) & o)->t = 0, (((POINT_B2D *) & o)->x = x + ((((POINT_B2D *) org)->x) >> 16), ((POINT_B2D *) & o)->y = y + ((((POINT_B2D *) org)->y) >> 16), &o));
  (((POINT_B2D *) & d)->t = 0, (((POINT_B2D *) & d)->x = ((dim->x) >> 16), ((POINT_B2D *) & d)->y = ((dim->y) >> 16), &d));
  {
    Sgn32           gulx, guly, glrx, glry;
    Unsgn32         gbbulx, gbbuly, gbblrx, gbblry;
    Unsgn32         gshulx, gshuly, gshlrx = ~0, gshlry = ~0; {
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
	Unsgn32         arg = ((0x00000001));
	if (arg != gtsp->gt_stencil_transparancy_flag) {
	  (gtc->gt_fbi.regs.fbi_reg_s_trans = arg);
	  gtsp->gt_stencil_transparancy_flag = arg;
	}
      } while (0);;
      gbbulx = (o.x - dst_base_x >= 0) ? o.x - dst_base_x : 0;
      gbblrx = gbbulx + d.x - 1;
      gbbuly = (o.y - dst_base_y >= 0) ? o.y - dst_base_y : 0;
      gbblry = gbbuly + d.y - 1;;
      ;
      if ((((SHAPE) (iclip))->SHAPE_SIZE == (6 * sizeof(Sgn16)))
	  && (o.x >= iclip->SHAPE_XMIN) && (o.x + d.x < iclip->SHAPE_XMAX)
	  && (o.y >= iclip->SHAPE_YMIN) && (o.y + d.y < iclip->SHAPE_YMAX))
	ignore_clip++;
      if (!ignore_clip) {
	rectangle_above_band = sh_testband(iclip, o.y, o.y + d.y, spans);
	if (spans[0] >= spans[3]
	    || o.x >= spans[3]
	    || o.x + d.x <= spans[0])
	  goto done;
      }
      if (ignore_clip) {
	while (--gly_count >= 0) {
	  if (glyph = glyph_ref->gr_glyph) {
	    ulc.x = glyph_ref->gr_x + x;
	    ulc.y = glyph_ref->gr_y + y;
	    gulx = ulc.x - dst_base_x;
	    guly = ulc.y - dst_base_y;
	    glrx = gulx + glyph->gl_WIDTH - 1;
	    glry = guly + glyph->gl_HEIGHT - 1;;
	    if (glyph->gl_WIDTH <= 32) {
	      do {
		Unsgn32         arg = (((long) 0x80000000 >> ((int) (glyph->gl_WIDTH) - 1)));
		if (arg != gtsp->gt_stencil_write_mask) {
		  (gtc->gt_fbi.regs.fbi_reg_s_mask = arg);
		  gtsp->gt_stencil_write_mask = arg;
		}
	      } while (0); {
		register Unsgn32 *gaddr = (Unsgn32 *) ((Unsgn32) (glyph + 1) & ~3L);
		register Unsgn32 gw;
		register Sgn32  height = glyph->gl_HEIGHT;
		register Unsgn32 *daddr;
		Unsgn32         glb = glyph->gl_LINEBYTES;
		if (!0) {
		  daddr = gt_fb + ((guly) << (13 - 2)) + gulx;
		} else {
		  int             dst_y_offset;
		  if (glry > gshlry)
		    height -= glry - gshlry;
		  if (guly >= 0) {
		    dst_y_offset = ((guly) << (13 - 2));
		  } else {
		    height += guly;
		    dst_y_offset = 0;
		    if (height > 0) {
		      gaddr = (Unsgn32 *) ((Unsgn32) gaddr + (-guly * glb));
		      if ((Unsgn32) gaddr & 3) {
			switch (glb) {
			case 4:;
			  gaddr = (Unsgn32 *) ((Unsgn32) gaddr & ~3);
			  break;
			case 2:
			  gaddr = (Unsgn32 *) ((Unsgn32) gaddr & ~3);
			  gw = *gaddr++ << 16;
			  if (gulx < 0) {
			    gw <<= -gulx;
			    (*((Unsgn32 *) gt_fb) = gw);
			  } else {
			    daddr = gt_fb + gulx;
			    (*((Unsgn32 *) daddr) = gw);
			  } dst_y_offset = dlw;
			  height--;
			  break;
			case 1:{
			    int             todo = 4 - ((Unsgn32) gaddr & 3);
			    Unsgn8         *p;
			    int             nshift;
			    p = (Unsgn8 *) gaddr;
			    gaddr = (Unsgn32 *) ((Unsgn32) gaddr & ~3);
			    gaddr++;
			    if (todo > height)
			      todo = height;
			    if (gulx < 0) {
			      nshift = -gulx;;
			      daddr = gt_fb;
			    } else {
			      nshift = 0;
			      daddr = gt_fb + gulx;
			    } height -= todo;
			    dst_y_offset = (todo * dlw);
			    do {
			      do {
				(*((Unsgn8 *) daddr) = (*p++ << nshift));
				daddr += dlw;
			      } while (0);
			    } while (--todo > 0);
			    break;
			} default:
			  break;
			}
		      }
		    }
		  } if (gulx >= 0)
		    daddr = gt_fb + dst_y_offset + gulx;
		  else
		    daddr = gt_fb + dst_y_offset;
		} if (!(0) || (gulx >= 0)) {
		  switch (glb) {
		  case 4:
		    while (height >= 8) {
		      do {
			(*((Unsgn32 *) daddr) = (*gaddr++));
			daddr += dlw;
		      } while (0);
		      do {
			(*((Unsgn32 *) daddr) = (*gaddr++));
			daddr += dlw;
		      } while (0);
		      do {
			(*((Unsgn32 *) daddr) = (*gaddr++));
			daddr += dlw;
		      } while (0);
		      do {
			(*((Unsgn32 *) daddr) = (*gaddr++));
			daddr += dlw;
		      } while (0);
		      do {
			(*((Unsgn32 *) daddr) = (*gaddr++));
			daddr += dlw;
		      } while (0);
		      do {
			(*((Unsgn32 *) daddr) = (*gaddr++));
			daddr += dlw;
		      } while (0);
		      do {
			(*((Unsgn32 *) daddr) = (*gaddr++));
			daddr += dlw;
		      } while (0);
		      do {
			(*((Unsgn32 *) daddr) = (*gaddr++));
			daddr += dlw;
		      } while (0);
		      height -= 8;
		    } switch (height) {
		    case 7:
		      do {
			(*((Unsgn32 *) daddr) = (*gaddr++));
			daddr += dlw;
		      } while (0);
		    case 6:
		      do {
			(*((Unsgn32 *) daddr) = (*gaddr++));
			daddr += dlw;
		      } while (0);
		    case 5:
		      do {
			(*((Unsgn32 *) daddr) = (*gaddr++));
			daddr += dlw;
		      } while (0);
		    case 4:
		      do {
			(*((Unsgn32 *) daddr) = (*gaddr++));
			daddr += dlw;
		      } while (0);
		    case 3:
		      do {
			(*((Unsgn32 *) daddr) = (*gaddr++));
			daddr += dlw;
		      } while (0);
		    case 2:
		      do {
			(*((Unsgn32 *) daddr) = (*gaddr++));
			daddr += dlw;
		      } while (0);
		    case 1:
		      do {
			(*((Unsgn32 *) daddr) = (*gaddr++));
			daddr += dlw;
		      } while (0);
		    case 0:
		      break;
		    } break;
		  case 2:
		    while (height >= 8) {
		      gw = *gaddr++;
		      do {
			(*((Unsgn16 *) daddr) = (gw >> 16));
			daddr += dlw;
		      } while (0);
		      do {
			(*((Unsgn16 *) daddr) = (gw));
			daddr += dlw;
		      } while (0);
		      gw = *gaddr++;
		      do {
			(*((Unsgn16 *) daddr) = (gw >> 16));
			daddr += dlw;
		      } while (0);
		      do {
			(*((Unsgn16 *) daddr) = (gw));
			daddr += dlw;
		      } while (0);
		      gw = *gaddr++;
		      do {
			(*((Unsgn16 *) daddr) = (gw >> 16));
			daddr += dlw;
		      } while (0);
		      do {
			(*((Unsgn16 *) daddr) = (gw));
			daddr += dlw;
		      } while (0);
		      gw = *gaddr++;
		      do {
			(*((Unsgn16 *) daddr) = (gw >> 16));
			daddr += dlw;
		      } while (0);
		      do {
			(*((Unsgn16 *) daddr) = (gw));
			daddr += dlw;
		      } while (0);
		      height -= 8;
		    } switch (height >> 1) {
		    case 3:
		      gw = *gaddr++;
		      do {
			(*((Unsgn16 *) daddr) = (gw >> 16));
			daddr += dlw;
		      } while (0);
		      do {
			(*((Unsgn16 *) daddr) = (gw));
			daddr += dlw;
		      } while (0);
		    case 2:
		      gw = *gaddr++;
		      do {
			(*((Unsgn16 *) daddr) = (gw >> 16));
			daddr += dlw;
		      } while (0);
		      do {
			(*((Unsgn16 *) daddr) = (gw));
			daddr += dlw;
		      } while (0);
		    case 1:
		      gw = *gaddr++;
		      do {
			(*((Unsgn16 *) daddr) = (gw >> 16));
			daddr += dlw;
		      } while (0);
		      do {
			(*((Unsgn16 *) daddr) = (gw));
			daddr += dlw;
		      } while (0);
		    case 0:
		      break;
		    } if (height & 1)
		      do {
			(*((Unsgn16 *) daddr) = (*gaddr >> 16));
			daddr += dlw;
		      } while (0);
		    break;
		  case 1:
		    while (height >= 4) {
		      gw = *gaddr++;
		      do {
			(*((Unsgn8 *) daddr) = (gw >> 24));
			daddr += dlw;
		      } while (0);
		      do {
			(*((Unsgn8 *) daddr) = (gw >> 16));
			daddr += dlw;
		      } while (0);
		      do {
			(*((Unsgn8 *) daddr) = (gw >> 8));
			daddr += dlw;
		      } while (0);
		      do {
			(*((Unsgn8 *) daddr) = (gw));
			daddr += dlw;
		      } while (0);
		      height -= 4;
		    } if (height) {
		      gw = *gaddr++;
		      do {
			(*((Unsgn8 *) daddr) = (gw >> 24));
			daddr += dlw;
		      } while (0);
		      if (--height) {
			do {
			  (*((Unsgn8 *) daddr) = (gw >> 16));
			  daddr += dlw;
			} while (0);
			if (--height)
			  do {
			    (*((Unsgn8 *) daddr) = (gw >> 8));
			    daddr += dlw;
			  } while (0);
		      }
		    } break;
		  default:
		    break;
		  }
		} else {
		  int             ns = -gulx;
		  switch (glb) {
		  case 4:;
		    while (height-- > 0)
		      do {
			(*((Unsgn32 *) daddr) = (*gaddr++ << ns));
			daddr += dlw;
		      } while (0);
		    break;
		  case 2:;
		    while (height >= 2) {
		      gw = *gaddr++ << ns;
		      do {
			(*((Unsgn16 *) daddr) = (gw >> 16));
			daddr += dlw;
		      } while (0);
		      do {
			(*((Unsgn16 *) daddr) = (gw));
			daddr += dlw;
		      } while (0);
		      height -= 2;
		    } if (height) {
		      gw = *gaddr >> (16 - ns);
		      do {
			(*((Unsgn16 *) daddr) = (gw));
			daddr += dlw;
		      } while (0);
		    } break;
		  case 1:;
		    while (height >= 4) {
		      gw = *gaddr++ << ns;
		      do {
			(*((Unsgn8 *) daddr) = (gw >> 24));
			daddr += dlw;
		      } while (0);
		      do {
			(*((Unsgn8 *) daddr) = (gw >> 16));
			daddr += dlw;
		      } while (0);
		      do {
			(*((Unsgn8 *) daddr) = (gw >> 8));
			daddr += dlw;
		      } while (0);
		      do {
			(*((Unsgn8 *) daddr) = (gw));
			daddr += dlw;
		      } while (0);
		      height -= 4;
		    } if (height) {
		      gw = *gaddr++ << ns;
		      do {
			(*((Unsgn8 *) daddr) = (gw >> 24));
			daddr += dlw;
		      } while (0);
		      if (--height) {
			do {
			  (*((Unsgn8 *) daddr) = (gw >> 16));
			  daddr += dlw;
			} while (0);
			if (--height)
			  do {
			    (*((Unsgn8 *) daddr) = (gw >> 8));
			    daddr += dlw;
			  } while (0);
		      }
		    } break;
		  default:
		    break;
		  }
		}
	      };
	    } else {
	      do {
		Unsgn32         arg = (0xFFFFFFFF);
		if (arg != gtsp->gt_stencil_write_mask) {
		  (gtc->gt_fbi.regs.fbi_reg_s_mask = arg);
		  gtsp->gt_stencil_write_mask = arg;
		}
	      } while (0);
	      do {
		Unsgn32         temp;
		temp = ((gulx) & 0x000007FF) << 16;
		temp |= ((glrx) & 0x000007FF) << 0;
		if (gtsp->gt_view_clip_bounds_x != temp) {
		  (gtc->gt_fbi.regs.fbi_reg_vwclp_x = temp);
		  gtsp->gt_view_clip_bounds_x = temp;
		} temp = ((guly) & 0x000007FF) << 16;
		temp |= ((glry) & 0x000007FF) << 0;
		if (gtsp->gt_view_clip_bounds_y != temp) {
		  (gtc->gt_fbi.regs.fbi_reg_vwclp_y = temp);
		  gtsp->gt_view_clip_bounds_y = temp;
		}
	      } while (0); {
		register Unsgn32 *gaddr = (Unsgn32 *) ((Unsgn32) (glyph + 1) & ~3L);
		register Unsgn32 *nxt_gaddr;
		register Unsgn32 *dst_addr;
		register Unsgn32 *nxt_dst_addr;
		register Sgn32  dest_left_x = gulx;
		register Sgn32  dest_first_x;
		register Sgn32  glb = glyph->gl_LINEBYTES;
		register Sgn32  w;
		register Sgn32  height = glyph->gl_HEIGHT;
		register Sgn32  width = glyph->gl_WIDTH;;
		if (!0) {
		  dst_addr = gt_fb + ((guly) << (13 - 2));
		} else {
		  if (glry > gshlry)
		    height -= glry - gshlry;
		  if (guly >= 0) {
		    dst_addr = gt_fb + ((guly) << (13 - 2));
		  } else {
		    height += guly;
		    gaddr = (Unsgn32 *) ((Unsgn32) gaddr + (-guly * glb));
		    dst_addr = gt_fb;
		  } if (glrx > gshlrx)
		    width -= glrx - gshlrx;
		} while (height-- > 0) {
		  nxt_gaddr = (Unsgn32 *) ((Unsgn32) gaddr + glb);
		  nxt_dst_addr = dst_addr + dlw;
		  if ((w = ((Unsgn32) gaddr & 3)) > 0) {
		    gaddr = (Unsgn32 *) ((Unsgn32) gaddr & ~3L);
		    w <<= 3;
		    dest_first_x = dest_left_x - w;
		    w += width;
		  } else {
		    dest_first_x = dest_left_x;
		    w = width;
		  } if ((0) && (dest_first_x < 0)) {
		    Sgn32           nskip = -dest_first_x >> 5;
		    Unsgn32         src;
		    if (nskip > 0) {
		      gaddr += nskip;
		      dest_first_x += nskip << 5;
		      w -= nskip << 5;
		    } src = *gaddr++ << -dest_first_x;
		    (*((Unsgn32 *) dst_addr) = src);
		    dest_first_x += 32;
		    w -= 32;
		  } dst_addr += dest_first_x;
		  while (w > 0) {
		    do {
		      (*((Unsgn32 *) dst_addr) = (*gaddr++));
		      dst_addr += 32;
		    } while (0);
		    w -= 32;
		  } gaddr = nxt_gaddr;
		  dst_addr = nxt_dst_addr;
		}
	      };
	      do {
		Unsgn32         temp;
		temp = ((gbbulx) & 0x000007FF) << 16;
		temp |= ((gbblrx) & 0x000007FF) << 0;
		if (gtsp->gt_view_clip_bounds_x != temp) {
		  (gtc->gt_fbi.regs.fbi_reg_vwclp_x = temp);
		  gtsp->gt_view_clip_bounds_x = temp;
		} temp = ((gbbuly) & 0x000007FF) << 16;
		temp |= ((gbblry) & 0x000007FF) << 0;
		if (gtsp->gt_view_clip_bounds_y != temp) {
		  (gtc->gt_fbi.regs.fbi_reg_vwclp_y = temp);
		  gtsp->gt_view_clip_bounds_y = temp;
		}
	      } while (0);
	    };
	  }
	  glyph_ref++;
	}
	goto done;
      }
      while (--gly_count >= 0) {
	if (glyph = glyph_ref->gr_glyph) {
	  ulc.x = glyph_ref->gr_x + x;
	  ulc.y = glyph_ref->gr_y + y;
	  last_x = ulc.x + glyph->gl_WIDTH;
	  if (ulc.x < spans[1] || last_x > spans[2]) {
	    if (ulc.x >= spans[3] || last_x <= spans[0]) {
	      glyph_ref++;
	      continue;
	    }
	    sptr = rectangle_above_band;
	    last_y = ulc.y + glyph->gl_HEIGHT;
	    gulx = ulc.x - dst_base_x;
	    guly = ulc.y - dst_base_y;
	    glrx = gulx + glyph->gl_WIDTH - 1;
	    glry = guly + glyph->gl_HEIGHT - 1;;
	    while (*sptr != (-32768)) {
	      dst_left.y = *(sptr++);
	      if (dst_left.y < ulc.y)
		dst_left.y = ulc.y;
	      dst_right.y = dst_left.y;
	      y_max = *(sptr++);
	      if (y_max >= last_y)
		y_max = last_y;
	      if (dst_left.y >= last_y) {
		break;
	      }
	      gshuly = dst_left.y - dst_base_y;
	      gshlry = y_max - 1 - dst_base_y;;
	      while (*sptr != (-32767)) {
		dst_left.x = *(sptr++);
		dst_right.x = *(sptr++) - 1;
		if (dst_left.x < ulc.x)
		  dst_left.x = ulc.x;
		if (dst_right.x >= last_x)
		  dst_right.x = last_x;
		if ((dst_left.x < last_x) &&
		    (dst_left.x <= dst_right.x)) {
		  gshulx = dst_left.x - dst_base_x;
		  gshlrx = dst_right.x - dst_base_x;;
		  do {
		    Unsgn32         temp;
		    temp = ((gshulx) & 0x000007FF) << 16;
		    temp |= ((gshlrx) & 0x000007FF) << 0;
		    if (gtsp->gt_view_clip_bounds_x != temp) {
		      (gtc->gt_fbi.regs.fbi_reg_vwclp_x = temp);
		      gtsp->gt_view_clip_bounds_x = temp;
		    } temp = ((gshuly) & 0x000007FF) << 16;
		    temp |= ((gshlry) & 0x000007FF) << 0;
		    if (gtsp->gt_view_clip_bounds_y != temp) {
		      (gtc->gt_fbi.regs.fbi_reg_vwclp_y = temp);
		      gtsp->gt_view_clip_bounds_y = temp;
		    }
		  } while (0);
		  if (glyph->gl_WIDTH <= 32) {
		    do {
		      Unsgn32         arg = (((long) 0x80000000 >> ((int) (glyph->gl_WIDTH) - 1)));
		      if (arg != gtsp->gt_stencil_write_mask) {
			(gtc->gt_fbi.regs.fbi_reg_s_mask = arg);
			gtsp->gt_stencil_write_mask = arg;
		      }
		    } while (0); {
		      register Unsgn32 *gaddr = (Unsgn32 *) ((Unsgn32) (glyph + 1) & ~3L);
		      register Unsgn32 gw;
		      register Sgn32  height = glyph->gl_HEIGHT;
		      register Unsgn32 *daddr;
		      Unsgn32         glb = glyph->gl_LINEBYTES;
		      if (!1) {
			daddr = gt_fb + ((guly) << (13 - 2)) + gulx;
		      } else {
			int             dst_y_offset;
			if (glry > gshlry)
			  height -= glry - gshlry;
			if (guly >= 0) {
			  dst_y_offset = ((guly) << (13 - 2));
			} else {
			  height += guly;
			  dst_y_offset = 0;
			  if (height > 0) {
			    gaddr = (Unsgn32 *) ((Unsgn32) gaddr + (-guly * glb));
			    if ((Unsgn32) gaddr & 3) {
			      switch (glb) {
			      case 4:;
				gaddr = (Unsgn32 *) ((Unsgn32) gaddr & ~3);
				break;
			      case 2:
				gaddr = (Unsgn32 *) ((Unsgn32) gaddr & ~3);
				gw = *gaddr++ << 16;
				if (gulx < 0) {
				  gw <<= -gulx;
				  (*((Unsgn32 *) gt_fb) = gw);
				} else {
				  daddr = gt_fb + gulx;
				  (*((Unsgn32 *) daddr) = gw);
				} dst_y_offset = dlw;
				height--;
				break;
			      case 1:{
				  int             todo = 4 - ((Unsgn32) gaddr & 3);
				  Unsgn8         *p;
				  int             nshift;
				  p = (Unsgn8 *) gaddr;
				  gaddr = (Unsgn32 *) ((Unsgn32) gaddr & ~3);
				  gaddr++;
				  if (todo > height)
				    todo = height;
				  if (gulx < 0) {
				    nshift = -gulx;;
				    daddr = gt_fb;
				  } else {
				    nshift = 0;
				    daddr = gt_fb + gulx;
				  } height -= todo;
				  dst_y_offset = (todo * dlw);
				  do {
				    do {
				      (*((Unsgn8 *) daddr) = (*p++ << nshift));
				      daddr += dlw;
				    } while (0);
				  } while (--todo > 0);
				  break;
			      } default:
				break;
			      }
			    }
			  }
			} if (gulx >= 0)
			  daddr = gt_fb + dst_y_offset + gulx;
			else
			  daddr = gt_fb + dst_y_offset;
		      } if (!(1) || (gulx >= 0)) {
			switch (glb) {
			case 4:
			  while (height >= 8) {
			    do {
			      (*((Unsgn32 *) daddr) = (*gaddr++));
			      daddr += dlw;
			    } while (0);
			    do {
			      (*((Unsgn32 *) daddr) = (*gaddr++));
			      daddr += dlw;
			    } while (0);
			    do {
			      (*((Unsgn32 *) daddr) = (*gaddr++));
			      daddr += dlw;
			    } while (0);
			    do {
			      (*((Unsgn32 *) daddr) = (*gaddr++));
			      daddr += dlw;
			    } while (0);
			    do {
			      (*((Unsgn32 *) daddr) = (*gaddr++));
			      daddr += dlw;
			    } while (0);
			    do {
			      (*((Unsgn32 *) daddr) = (*gaddr++));
			      daddr += dlw;
			    } while (0);
			    do {
			      (*((Unsgn32 *) daddr) = (*gaddr++));
			      daddr += dlw;
			    } while (0);
			    do {
			      (*((Unsgn32 *) daddr) = (*gaddr++));
			      daddr += dlw;
			    } while (0);
			    height -= 8;
			  } switch (height) {
			  case 7:
			    do {
			      (*((Unsgn32 *) daddr) = (*gaddr++));
			      daddr += dlw;
			    } while (0);
			  case 6:
			    do {
			      (*((Unsgn32 *) daddr) = (*gaddr++));
			      daddr += dlw;
			    } while (0);
			  case 5:
			    do {
			      (*((Unsgn32 *) daddr) = (*gaddr++));
			      daddr += dlw;
			    } while (0);
			  case 4:
			    do {
			      (*((Unsgn32 *) daddr) = (*gaddr++));
			      daddr += dlw;
			    } while (0);
			  case 3:
			    do {
			      (*((Unsgn32 *) daddr) = (*gaddr++));
			      daddr += dlw;
			    } while (0);
			  case 2:
			    do {
			      (*((Unsgn32 *) daddr) = (*gaddr++));
			      daddr += dlw;
			    } while (0);
			  case 1:
			    do {
			      (*((Unsgn32 *) daddr) = (*gaddr++));
			      daddr += dlw;
			    } while (0);
			  case 0:
			    break;
			  } break;
			case 2:
			  while (height >= 8) {
			    gw = *gaddr++;
			    do {
			      (*((Unsgn16 *) daddr) = (gw >> 16));
			      daddr += dlw;
			    } while (0);
			    do {
			      (*((Unsgn16 *) daddr) = (gw));
			      daddr += dlw;
			    } while (0);
			    gw = *gaddr++;
			    do {
			      (*((Unsgn16 *) daddr) = (gw >> 16));
			      daddr += dlw;
			    } while (0);
			    do {
			      (*((Unsgn16 *) daddr) = (gw));
			      daddr += dlw;
			    } while (0);
			    gw = *gaddr++;
			    do {
			      (*((Unsgn16 *) daddr) = (gw >> 16));
			      daddr += dlw;
			    } while (0);
			    do {
			      (*((Unsgn16 *) daddr) = (gw));
			      daddr += dlw;
			    } while (0);
			    gw = *gaddr++;
			    do {
			      (*((Unsgn16 *) daddr) = (gw >> 16));
			      daddr += dlw;
			    } while (0);
			    do {
			      (*((Unsgn16 *) daddr) = (gw));
			      daddr += dlw;
			    } while (0);
			    height -= 8;
			  } switch (height >> 1) {
			  case 3:
			    gw = *gaddr++;
			    do {
			      (*((Unsgn16 *) daddr) = (gw >> 16));
			      daddr += dlw;
			    } while (0);
			    do {
			      (*((Unsgn16 *) daddr) = (gw));
			      daddr += dlw;
			    } while (0);
			  case 2:
			    gw = *gaddr++;
			    do {
			      (*((Unsgn16 *) daddr) = (gw >> 16));
			      daddr += dlw;
			    } while (0);
			    do {
			      (*((Unsgn16 *) daddr) = (gw));
			      daddr += dlw;
			    } while (0);
			  case 1:
			    gw = *gaddr++;
			    do {
			      (*((Unsgn16 *) daddr) = (gw >> 16));
			      daddr += dlw;
			    } while (0);
			    do {
			      (*((Unsgn16 *) daddr) = (gw));
			      daddr += dlw;
			    } while (0);
			  case 0:
			    break;
			  } if (height & 1)
			    do {
			      (*((Unsgn16 *) daddr) = (*gaddr >> 16));
			      daddr += dlw;
			    } while (0);
			  break;
			case 1:
			  while (height >= 4) {
			    gw = *gaddr++;
			    do {
			      (*((Unsgn8 *) daddr) = (gw >> 24));
			      daddr += dlw;
			    } while (0);
			    do {
			      (*((Unsgn8 *) daddr) = (gw >> 16));
			      daddr += dlw;
			    } while (0);
			    do {
			      (*((Unsgn8 *) daddr) = (gw >> 8));
			      daddr += dlw;
			    } while (0);
			    do {
			      (*((Unsgn8 *) daddr) = (gw));
			      daddr += dlw;
			    } while (0);
			    height -= 4;
			  } if (height) {
			    gw = *gaddr++;
			    do {
			      (*((Unsgn8 *) daddr) = (gw >> 24));
			      daddr += dlw;
			    } while (0);
			    if (--height) {
			      do {
				(*((Unsgn8 *) daddr) = (gw >> 16));
				daddr += dlw;
			      } while (0);
			      if (--height)
				do {
				  (*((Unsgn8 *) daddr) = (gw >> 8));
				  daddr += dlw;
				} while (0);
			    }
			  } break;
			default:
			  break;
			}
		      } else {
			int             ns = -gulx;
			switch (glb) {
			case 4:;
			  while (height-- > 0)
			    do {
			      (*((Unsgn32 *) daddr) = (*gaddr++ << ns));
			      daddr += dlw;
			    } while (0);
			  break;
			case 2:;
			  while (height >= 2) {
			    gw = *gaddr++ << ns;
			    do {
			      (*((Unsgn16 *) daddr) = (gw >> 16));
			      daddr += dlw;
			    } while (0);
			    do {
			      (*((Unsgn16 *) daddr) = (gw));
			      daddr += dlw;
			    } while (0);
			    height -= 2;
			  } if (height) {
			    gw = *gaddr >> (16 - ns);
			    do {
			      (*((Unsgn16 *) daddr) = (gw));
			      daddr += dlw;
			    } while (0);
			  } break;
			case 1:;
			  while (height >= 4) {
			    gw = *gaddr++ << ns;
			    do {
			      (*((Unsgn8 *) daddr) = (gw >> 24));
			      daddr += dlw;
			    } while (0);
			    do {
			      (*((Unsgn8 *) daddr) = (gw >> 16));
			      daddr += dlw;
			    } while (0);
			    do {
			      (*((Unsgn8 *) daddr) = (gw >> 8));
			      daddr += dlw;
			    } while (0);
			    do {
			      (*((Unsgn8 *) daddr) = (gw));
			      daddr += dlw;
			    } while (0);
			    height -= 4;
			  } if (height) {
			    gw = *gaddr++ << ns;
			    do {
			      (*((Unsgn8 *) daddr) = (gw >> 24));
			      daddr += dlw;
			    } while (0);
			    if (--height) {
			      do {
				(*((Unsgn8 *) daddr) = (gw >> 16));
				daddr += dlw;
			      } while (0);
			      if (--height)
				do {
				  (*((Unsgn8 *) daddr) = (gw >> 8));
				  daddr += dlw;
				} while (0);
			    }
			  } break;
			default:
			  break;
			}
		      }
		    };
		  } else {
		    do {
		      Unsgn32         arg = (0xFFFFFFFF);
		      if (arg != gtsp->gt_stencil_write_mask) {
			(gtc->gt_fbi.regs.fbi_reg_s_mask = arg);
			gtsp->gt_stencil_write_mask = arg;
		      }
		    } while (0); {
		      register Unsgn32 *gaddr = (Unsgn32 *) ((Unsgn32) (glyph + 1) & ~3L);
		      register Unsgn32 *nxt_gaddr;
		      register Unsgn32 *dst_addr;
		      register Unsgn32 *nxt_dst_addr;
		      register Sgn32  dest_left_x = gulx;
		      register Sgn32  dest_first_x;
		      register Sgn32  glb = glyph->gl_LINEBYTES;
		      register Sgn32  w;
		      register Sgn32  height = glyph->gl_HEIGHT;
		      register Sgn32  width = glyph->gl_WIDTH;;
		      if (!1) {
			dst_addr = gt_fb + ((guly) << (13 - 2));
		      } else {
			if (glry > gshlry)
			  height -= glry - gshlry;
			if (guly >= 0) {
			  dst_addr = gt_fb + ((guly) << (13 - 2));
			} else {
			  height += guly;
			  gaddr = (Unsgn32 *) ((Unsgn32) gaddr + (-guly * glb));
			  dst_addr = gt_fb;
			} if (glrx > gshlrx)
			  width -= glrx - gshlrx;
		      } while (height-- > 0) {
			nxt_gaddr = (Unsgn32 *) ((Unsgn32) gaddr + glb);
			nxt_dst_addr = dst_addr + dlw;
			if ((w = ((Unsgn32) gaddr & 3)) > 0) {
			  gaddr = (Unsgn32 *) ((Unsgn32) gaddr & ~3L);
			  w <<= 3;
			  dest_first_x = dest_left_x - w;
			  w += width;
			} else {
			  dest_first_x = dest_left_x;
			  w = width;
			} if ((1) && (dest_first_x < 0)) {
			  Sgn32           nskip = -dest_first_x >> 5;
			  Unsgn32         src;
			  if (nskip > 0) {
			    gaddr += nskip;
			    dest_first_x += nskip << 5;
			    w -= nskip << 5;
			  } src = *gaddr++ << -dest_first_x;
			  (*((Unsgn32 *) dst_addr) = src);
			  dest_first_x += 32;
			  w -= 32;
			} dst_addr += dest_first_x;
			while (w > 0) {
			  do {
			    (*((Unsgn32 *) dst_addr) = (*gaddr++));
			    dst_addr += 32;
			  } while (0);
			  w -= 32;
			} gaddr = nxt_gaddr;
			dst_addr = nxt_dst_addr;
		      }
		    };
		  };
		}
	      }
	      ++sptr;
	    }
	    do {
	      Unsgn32         temp;
	      temp = ((gbbulx) & 0x000007FF) << 16;
	      temp |= ((gbblrx) & 0x000007FF) << 0;
	      if (gtsp->gt_view_clip_bounds_x != temp) {
		(gtc->gt_fbi.regs.fbi_reg_vwclp_x = temp);
		gtsp->gt_view_clip_bounds_x = temp;
	      } temp = ((gbbuly) & 0x000007FF) << 16;
	      temp |= ((gbblry) & 0x000007FF) << 0;
	      if (gtsp->gt_view_clip_bounds_y != temp) {
		(gtc->gt_fbi.regs.fbi_reg_vwclp_y = temp);
		gtsp->gt_view_clip_bounds_y = temp;
	      }
	    } while (0);
	  } else {
	    gulx = ulc.x - dst_base_x;
	    guly = ulc.y - dst_base_y;
	    glrx = gulx + glyph->gl_WIDTH - 1;
	    glry = guly + glyph->gl_HEIGHT - 1;;
	    if (glyph->gl_WIDTH <= 32) {
	      do {
		Unsgn32         arg = (((long) 0x80000000 >> ((int) (glyph->gl_WIDTH) - 1)));
		if (arg != gtsp->gt_stencil_write_mask) {
		  (gtc->gt_fbi.regs.fbi_reg_s_mask = arg);
		  gtsp->gt_stencil_write_mask = arg;
		}
	      } while (0); {
		register Unsgn32 *gaddr = (Unsgn32 *) ((Unsgn32) (glyph + 1) & ~3L);
		register Unsgn32 gw;
		register Sgn32  height = glyph->gl_HEIGHT;
		register Unsgn32 *daddr;
		Unsgn32         glb = glyph->gl_LINEBYTES;
		if (!0) {
		  daddr = gt_fb + ((guly) << (13 - 2)) + gulx;
		} else {
		  int             dst_y_offset;
		  if (glry > gshlry)
		    height -= glry - gshlry;
		  if (guly >= 0) {
		    dst_y_offset = ((guly) << (13 - 2));
		  } else {
		    height += guly;
		    dst_y_offset = 0;
		    if (height > 0) {
		      gaddr = (Unsgn32 *) ((Unsgn32) gaddr + (-guly * glb));
		      if ((Unsgn32) gaddr & 3) {
			switch (glb) {
			case 4:;
			  gaddr = (Unsgn32 *) ((Unsgn32) gaddr & ~3);
			  break;
			case 2:
			  gaddr = (Unsgn32 *) ((Unsgn32) gaddr & ~3);
			  gw = *gaddr++ << 16;
			  if (gulx < 0) {
			    gw <<= -gulx;
			    (*((Unsgn32 *) gt_fb) = gw);
			  } else {
			    daddr = gt_fb + gulx;
			    (*((Unsgn32 *) daddr) = gw);
			  } dst_y_offset = dlw;
			  height--;
			  break;
			case 1:{
			    int             todo = 4 - ((Unsgn32) gaddr & 3);
			    Unsgn8         *p;
			    int             nshift;
			    p = (Unsgn8 *) gaddr;
			    gaddr = (Unsgn32 *) ((Unsgn32) gaddr & ~3);
			    gaddr++;
			    if (todo > height)
			      todo = height;
			    if (gulx < 0) {
			      nshift = -gulx;;
			      daddr = gt_fb;
			    } else {
			      nshift = 0;
			      daddr = gt_fb + gulx;
			    } height -= todo;
			    dst_y_offset = (todo * dlw);
			    do {
			      do {
				(*((Unsgn8 *) daddr) = (*p++ << nshift));
				daddr += dlw;
			      } while (0);
			    } while (--todo > 0);
			    break;
			} default:
			  break;
			}
		      }
		    }
		  } if (gulx >= 0)
		    daddr = gt_fb + dst_y_offset + gulx;
		  else
		    daddr = gt_fb + dst_y_offset;
		} if (!(0) || (gulx >= 0)) {
		  switch (glb) {
		  case 4:
		    while (height >= 8) {
		      do {
			(*((Unsgn32 *) daddr) = (*gaddr++));
			daddr += dlw;
		      } while (0);
		      do {
			(*((Unsgn32 *) daddr) = (*gaddr++));
			daddr += dlw;
		      } while (0);
		      do {
			(*((Unsgn32 *) daddr) = (*gaddr++));
			daddr += dlw;
		      } while (0);
		      do {
			(*((Unsgn32 *) daddr) = (*gaddr++));
			daddr += dlw;
		      } while (0);
		      do {
			(*((Unsgn32 *) daddr) = (*gaddr++));
			daddr += dlw;
		      } while (0);
		      do {
			(*((Unsgn32 *) daddr) = (*gaddr++));
			daddr += dlw;
		      } while (0);
		      do {
			(*((Unsgn32 *) daddr) = (*gaddr++));
			daddr += dlw;
		      } while (0);
		      do {
			(*((Unsgn32 *) daddr) = (*gaddr++));
			daddr += dlw;
		      } while (0);
		      height -= 8;
		    } switch (height) {
		    case 7:
		      do {
			(*((Unsgn32 *) daddr) = (*gaddr++));
			daddr += dlw;
		      } while (0);
		    case 6:
		      do {
			(*((Unsgn32 *) daddr) = (*gaddr++));
			daddr += dlw;
		      } while (0);
		    case 5:
		      do {
			(*((Unsgn32 *) daddr) = (*gaddr++));
			daddr += dlw;
		      } while (0);
		    case 4:
		      do {
			(*((Unsgn32 *) daddr) = (*gaddr++));
			daddr += dlw;
		      } while (0);
		    case 3:
		      do {
			(*((Unsgn32 *) daddr) = (*gaddr++));
			daddr += dlw;
		      } while (0);
		    case 2:
		      do {
			(*((Unsgn32 *) daddr) = (*gaddr++));
			daddr += dlw;
		      } while (0);
		    case 1:
		      do {
			(*((Unsgn32 *) daddr) = (*gaddr++));
			daddr += dlw;
		      } while (0);
		    case 0:
		      break;
		    } break;
		  case 2:
		    while (height >= 8) {
		      gw = *gaddr++;
		      do {
			(*((Unsgn16 *) daddr) = (gw >> 16));
			daddr += dlw;
		      } while (0);
		      do {
			(*((Unsgn16 *) daddr) = (gw));
			daddr += dlw;
		      } while (0);
		      gw = *gaddr++;
		      do {
			(*((Unsgn16 *) daddr) = (gw >> 16));
			daddr += dlw;
		      } while (0);
		      do {
			(*((Unsgn16 *) daddr) = (gw));
			daddr += dlw;
		      } while (0);
		      gw = *gaddr++;
		      do {
			(*((Unsgn16 *) daddr) = (gw >> 16));
			daddr += dlw;
		      } while (0);
		      do {
			(*((Unsgn16 *) daddr) = (gw));
			daddr += dlw;
		      } while (0);
		      gw = *gaddr++;
		      do {
			(*((Unsgn16 *) daddr) = (gw >> 16));
			daddr += dlw;
		      } while (0);
		      do {
			(*((Unsgn16 *) daddr) = (gw));
			daddr += dlw;
		      } while (0);
		      height -= 8;
		    } switch (height >> 1) {
		    case 3:
		      gw = *gaddr++;
		      do {
			(*((Unsgn16 *) daddr) = (gw >> 16));
			daddr += dlw;
		      } while (0);
		      do {
			(*((Unsgn16 *) daddr) = (gw));
			daddr += dlw;
		      } while (0);
		    case 2:
		      gw = *gaddr++;
		      do {
			(*((Unsgn16 *) daddr) = (gw >> 16));
			daddr += dlw;
		      } while (0);
		      do {
			(*((Unsgn16 *) daddr) = (gw));
			daddr += dlw;
		      } while (0);
		    case 1:
		      gw = *gaddr++;
		      do {
			(*((Unsgn16 *) daddr) = (gw >> 16));
			daddr += dlw;
		      } while (0);
		      do {
			(*((Unsgn16 *) daddr) = (gw));
			daddr += dlw;
		      } while (0);
		    case 0:
		      break;
		    } if (height & 1)
		      do {
			(*((Unsgn16 *) daddr) = (*gaddr >> 16));
			daddr += dlw;
		      } while (0);
		    break;
		  case 1:
		    while (height >= 4) {
		      gw = *gaddr++;
		      do {
			(*((Unsgn8 *) daddr) = (gw >> 24));
			daddr += dlw;
		      } while (0);
		      do {
			(*((Unsgn8 *) daddr) = (gw >> 16));
			daddr += dlw;
		      } while (0);
		      do {
			(*((Unsgn8 *) daddr) = (gw >> 8));
			daddr += dlw;
		      } while (0);
		      do {
			(*((Unsgn8 *) daddr) = (gw));
			daddr += dlw;
		      } while (0);
		      height -= 4;
		    } if (height) {
		      gw = *gaddr++;
		      do {
			(*((Unsgn8 *) daddr) = (gw >> 24));
			daddr += dlw;
		      } while (0);
		      if (--height) {
			do {
			  (*((Unsgn8 *) daddr) = (gw >> 16));
			  daddr += dlw;
			} while (0);
			if (--height)
			  do {
			    (*((Unsgn8 *) daddr) = (gw >> 8));
			    daddr += dlw;
			  } while (0);
		      }
		    } break;
		  default:
		    break;
		  }
		} else {
		  int             ns = -gulx;
		  switch (glb) {
		  case 4:;
		    while (height-- > 0)
		      do {
			(*((Unsgn32 *) daddr) = (*gaddr++ << ns));
			daddr += dlw;
		      } while (0);
		    break;
		  case 2:;
		    while (height >= 2) {
		      gw = *gaddr++ << ns;
		      do {
			(*((Unsgn16 *) daddr) = (gw >> 16));
			daddr += dlw;
		      } while (0);
		      do {
			(*((Unsgn16 *) daddr) = (gw));
			daddr += dlw;
		      } while (0);
		      height -= 2;
		    } if (height) {
		      gw = *gaddr >> (16 - ns);
		      do {
			(*((Unsgn16 *) daddr) = (gw));
			daddr += dlw;
		      } while (0);
		    } break;
		  case 1:;
		    while (height >= 4) {
		      gw = *gaddr++ << ns;
		      do {
			(*((Unsgn8 *) daddr) = (gw >> 24));
			daddr += dlw;
		      } while (0);
		      do {
			(*((Unsgn8 *) daddr) = (gw >> 16));
			daddr += dlw;
		      } while (0);
		      do {
			(*((Unsgn8 *) daddr) = (gw >> 8));
			daddr += dlw;
		      } while (0);
		      do {
			(*((Unsgn8 *) daddr) = (gw));
			daddr += dlw;
		      } while (0);
		      height -= 4;
		    } if (height) {
		      gw = *gaddr++ << ns;
		      do {
			(*((Unsgn8 *) daddr) = (gw >> 24));
			daddr += dlw;
		      } while (0);
		      if (--height) {
			do {
			  (*((Unsgn8 *) daddr) = (gw >> 16));
			  daddr += dlw;
			} while (0);
			if (--height)
			  do {
			    (*((Unsgn8 *) daddr) = (gw >> 8));
			    daddr += dlw;
			  } while (0);
		      }
		    } break;
		  default:
		    break;
		  }
		}
	      };
	    } else {
	      do {
		Unsgn32         arg = (0xFFFFFFFF);
		if (arg != gtsp->gt_stencil_write_mask) {
		  (gtc->gt_fbi.regs.fbi_reg_s_mask = arg);
		  gtsp->gt_stencil_write_mask = arg;
		}
	      } while (0);
	      do {
		Unsgn32         temp;
		temp = ((gulx) & 0x000007FF) << 16;
		temp |= ((glrx) & 0x000007FF) << 0;
		if (gtsp->gt_view_clip_bounds_x != temp) {
		  (gtc->gt_fbi.regs.fbi_reg_vwclp_x = temp);
		  gtsp->gt_view_clip_bounds_x = temp;
		} temp = ((guly) & 0x000007FF) << 16;
		temp |= ((glry) & 0x000007FF) << 0;
		if (gtsp->gt_view_clip_bounds_y != temp) {
		  (gtc->gt_fbi.regs.fbi_reg_vwclp_y = temp);
		  gtsp->gt_view_clip_bounds_y = temp;
		}
	      } while (0); {
		register Unsgn32 *gaddr = (Unsgn32 *) ((Unsgn32) (glyph + 1) & ~3L);
		register Unsgn32 *nxt_gaddr;
		register Unsgn32 *dst_addr;
		register Unsgn32 *nxt_dst_addr;
		register Sgn32  dest_left_x = gulx;
		register Sgn32  dest_first_x;
		register Sgn32  glb = glyph->gl_LINEBYTES;
		register Sgn32  w;
		register Sgn32  height = glyph->gl_HEIGHT;
		register Sgn32  width = glyph->gl_WIDTH;;
		if (!0) {
		  dst_addr = gt_fb + ((guly) << (13 - 2));
		} else {
		  if (glry > gshlry)
		    height -= glry - gshlry;
		  if (guly >= 0) {
		    dst_addr = gt_fb + ((guly) << (13 - 2));
		  } else {
		    height += guly;
		    gaddr = (Unsgn32 *) ((Unsgn32) gaddr + (-guly * glb));
		    dst_addr = gt_fb;
		  } if (glrx > gshlrx)
		    width -= glrx - gshlrx;
		} while (height-- > 0) {
		  nxt_gaddr = (Unsgn32 *) ((Unsgn32) gaddr + glb);
		  nxt_dst_addr = dst_addr + dlw;
		  if ((w = ((Unsgn32) gaddr & 3)) > 0) {
		    gaddr = (Unsgn32 *) ((Unsgn32) gaddr & ~3L);
		    w <<= 3;
		    dest_first_x = dest_left_x - w;
		    w += width;
		  } else {
		    dest_first_x = dest_left_x;
		    w = width;
		  } if ((0) && (dest_first_x < 0)) {
		    Sgn32           nskip = -dest_first_x >> 5;
		    Unsgn32         src;
		    if (nskip > 0) {
		      gaddr += nskip;
		      dest_first_x += nskip << 5;
		      w -= nskip << 5;
		    } src = *gaddr++ << -dest_first_x;
		    (*((Unsgn32 *) dst_addr) = src);
		    dest_first_x += 32;
		    w -= 32;
		  } dst_addr += dest_first_x;
		  while (w > 0) {
		    do {
		      (*((Unsgn32 *) dst_addr) = (*gaddr++));
		      dst_addr += 32;
		    } while (0);
		    w -= 32;
		  } gaddr = nxt_gaddr;
		  dst_addr = nxt_dst_addr;
		}
	      };
	      do {
		Unsgn32         temp;
		temp = ((gbbulx) & 0x000007FF) << 16;
		temp |= ((gbblrx) & 0x000007FF) << 0;
		if (gtsp->gt_view_clip_bounds_x != temp) {
		  (gtc->gt_fbi.regs.fbi_reg_vwclp_x = temp);
		  gtsp->gt_view_clip_bounds_x = temp;
		} temp = ((gbbuly) & 0x000007FF) << 16;
		temp |= ((gbblry) & 0x000007FF) << 0;
		if (gtsp->gt_view_clip_bounds_y != temp) {
		  (gtc->gt_fbi.regs.fbi_reg_vwclp_y = temp);
		  gtsp->gt_view_clip_bounds_y = temp;
		}
	      } while (0);
	    };
	  }
	}
	glyph_ref++;
      }
  done:
      do {
	Unsgn32         arg = (save_addr_space);
	if (arg != gtsp->gt_address_space) {
	  (gtc->gt_rp.regs.rp_host_as_reg = arg);
	  gtsp->gt_address_space = arg;
	}
      } while (0);
    };
  };
  return (~0);
}
#ident "acomp: (CDS) SPARCompilers 2.0 20 May 1992"
