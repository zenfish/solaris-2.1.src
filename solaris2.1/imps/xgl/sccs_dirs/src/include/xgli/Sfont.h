/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_SFONT_H
#define _XGLI_SFONT_H

#pragma ident	"@(#)Sfont.h	1.18	92/10/23 SMI"	/* SOURCE	*/

/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

// TODO    some of these are internal only???

#include "xgli/Object.h"
#include <string.h>

#define	XGL_PATH_SUBPATH_CHUNK	20
#define	XGL_PATH_VERTEX_CHUNK	 8
#define	XGL_PATH_CHUNK	 	50

#define XGL_WFONT_MAGIC_PLUS 	0x715
#define XGL_START_DISPATCH	0x100
#define XGL_START_PATH(_num_ch_)	(XGL_START_DISPATCH + 35 * _num_ch_)

#define XGL_BASE	0.0
#define XGL_CAP		100.0
#define XGL_HEIGHT	100.0
#define XGL_HALF	50.0

#define XGL_STROKE_HEADER (sizeof (Xgl_pt_type) + sizeof (int) + sizeof(int))

#define XGL_ZERO_TOLERANCE		(1.0e-30)
#define XGL_ZERO_MAG( s) \
    ((s) < XGL_ZERO_TOLERANCE)

#define TEXT_CHAR_TO_POLY( font, c, dp) \
    ((dp) = (font)->ch_data[c])

/*
 * Stroke Font structure for specific data
 */

typedef struct {
    int		n_pts;		/* number of points in the subpath */
    Xgl_pt_list	pts;		/* pointer to them */
    int		closed;		/* true if the subpath is closed */
} Xgl_subpath;

typedef struct {
    Xgl_pt_type		type;		/* type of vertices in this path */
    int			n_subpaths;	/* number of subpaths */
    int			n_vertices;	/* total number of vertices */
    Xgl_subpath		*subpaths;	/* array of subpaths */
} Xgl_spath;

typedef struct {
  int		magic;		/* magic number */
  char		name[72];	/* name of this font */
  Xgl_sgn32	default_char;
  Xgl_boolean	mono_spaced;	/* 1 = true, 0 = false */
  float		top,		/* extreme values */
		bottom,
		max_width;
  int		num_ch;		/* number of chars */
} Xgl_sfont_hdr;

typedef struct {
    float           center,	       /* center of the character */
                    right;	       /* right edge */
    long            offset;	       /* offset in the file of the character
					* description*/
} Xgl_sfont_dispatch;	

typedef struct {
    float           center,
                    right;
    Xgl_spath        strokes;
} Xgl_sfont_ch;

typedef struct {
// redun  char		name[72];
Xgl_sgn32	default_char;         // redundant, fix later
Xgl_sgn32	mono_spaced;         // redundant, fix later
  float		top,
		bottom,
		max_width;
  int		num_ch;
  Xgl_sfont_ch	**ch_data;
} Xgl_sfont_data;

typedef struct {
// redun    char	fname[128];		/* stroke font name */
// redun    Xgl_boolean	loaded;			/* is font loaded ? */
// redun    char	*comment;		/* */
    Xgl_sfont_data	*font;		/* Font info */
} Sfont_inst;

typedef struct {
    Xgl_pt_f2d	ll;
    Xgl_pt_f2d	ur;
} Xgl_rect;

typedef struct {
    Xgl_stext_align_horiz	hor;	/* horizontal component */
    Xgl_stext_align_vert	ver;	/* vertical component */
} Xgl_stextalign;

typedef struct {
    Xgl_pt_f3d	pt;		/* text point */
    Xgl_pt_f3d	dir[2];		/* direction vectors */
    int		length;		/* string length, including terminator! */
    char	*string;	/* text string */
} Xgl_stext3;

typedef struct {
    Xgl_pt_f2d		trans;
    Xgl_spath		*path;
} Xgl_stext_path_20;

typedef struct {
    Sfont_inst		*font[4];	/* text font for codeset 0-3*/
    Xgl_stext_precision	precision;	/* text precision */
    float		exp;	/* character expansion factor */
    float		space;	/* character space */
} Xgl_stextaggr;

typedef struct {	/* Cached text paths and attrs used to build them */
    Xgl_stext_path_20	*paths;	/* NULL if cache is invalid */
    Xgl_matrix_f3d	xform;
} Xgl_stext_cache;

typedef struct {
    Xgl_stext3		data;
    Xgl_stext_cache	cache;
} Xgl_stextobj;


typedef struct {
    Xgl_usgn32		type;
    Xgl_stextaggr	rend;
    float		height;
    float		slant_angle;
    Xgl_pt_f2d		up_vec;
    Xgl_stext_path	path;    // in 3.0, this is enumerated type
    Xgl_stextalign	align;
    Xgl_vdc_orientation	orient;
} Xgl_Att_stext;

typedef Xgl_stext_path_20 Xgl_Text_path;

typedef struct { /* font extent built from active cs/font pairs */
    float       top,
                bottom,
                width;
} Xgl_Meta_font;

typedef enum {
    XGL_STEXT,
    XGL_STEXT3
} Xgl_stexttype;









/**** Macros ****/


/****
 * Name:	TX_FONT_DATA
 * Synopsis:	Searches font_list & retrieves font info
 *
 ****/

/* TODO: make this search something other than linear. */
#define TX_FONT_DATA( _id, _cs, _hndl) \
    { \
	for ( (_hndl) = Xgli_sfont_list; (_hndl)->fname; (_hndl)++ ) { \
	    if (( (_hndl)->font_num == (_id) ) \
                 && ((_hndl)->charset_num == (_cs)) ) \
		break; \
	} \
	if ( !(_hndl)->fname ) \
	    (_hndl) = NULL; \
    }

/****
 * Name:	TX_FONT_NAME
 * Synopsis:	Searches font_list for specific font name
 *
 ****/

#define TX_FONT_NAME( _fname, _hndl) \
    { \
	for ( (_hndl) = Xgli_sfont_list; (_hndl)->fname; (_hndl)++) \
	    if ( !strncmp( (_hndl)->fname, _fname, strlen((_fname)) ) ) \
	        break; \
	if ( !(_hndl)->fname ) \
	    (_hndl) = NULL; \
    }






//******************************************************************
//
//     XglSfont Class    definition
//
//******************************************************************

class XglSfont : public XglObject {

    // XglSysState is a friend because it should be the only
    // creator of a 3D context.
    friend XglSysState;

public:

  ////////////////////////////////////
  // External Functions: Map to API //
  ////////////////////////////////////

  //~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

    /////////////////////
    // Get() functions //
    /////////////////////

    // TODO: ALL function body NOT defined yet!!!
    char*            getComment() const;
    Xgl_usgn32       getDefaultCharacter();
    Xgl_boolean      getIsMonoSpaced() const;
    char*            getName() const;
    Xgl_boolean      getIsFontLoaded() const;
    Xgl_sfont_data*  getSfontData();
    Sfont_inst*  getSfontInst();
    /////////////////////
    // Set() functions //
    /////////////////////

    void         setDefaultCharacter(Xgl_usgn32);
    void         setFontData(Xgl_sfont_data *);
    void         setMonoSpaced(Xgl_boolean);
    void         setName(char *);
    void         setComment(char *);
    int          loadSfont(char *);
  //~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

private:
    // The creation of a Context can be done only by the
    // friend XglSysState
    XglSfont(XglSysState*, Xgl_obj_desc*);

    // The destruction can be done only by the object itself
    //     see XglObject::destroy()
    virtual ~XglSfont();

  //
  // Attributes
  //

    char         *comment;          // gettable-only
    Xgl_usgn32   defaultChar;
    Xgl_boolean  isMonoSpaced;
    char         *name;             // gettable-only

    // added by mark hall  data for the font description
    char         *fullname;
    Xgl_sfont_data *sfont_data;  // 4 font definitions
    Sfont_inst   sfont_inst;    // don't ask - artifact

  //
  // Cached Data
  //
    Xgl_boolean  loaded;

  //
  // Internal Functions
  //

};


inline void XglSfont::setComment(char * newcomment)
{
   TRACE("XglSfont::setComment");
   //if (comment) MY_XGLI_FREE(comment);       /* free */
   if (comment) delete(comment);       /* free */
      
   comment= new char[strlen(newcomment)+1];  /* malloc */
   if (!comment) 
   {
      // TODO error report
   }
   strcpy(comment, newcomment);
}


inline char* XglSfont::getComment() const {    return comment; }

inline Xgl_sfont_data * XglSfont::getSfontData() {    return sfont_data; }

inline Sfont_inst * XglSfont::getSfontInst() {    return &sfont_inst; }

inline Xgl_boolean XglSfont::getIsMonoSpaced() const {  return isMonoSpaced; }

inline Xgl_boolean XglSfont::getIsFontLoaded() const {    return loaded; }

inline char* XglSfont::getName() const  {   return name; }

inline void XglSfont::setMonoSpaced(Xgl_boolean value){ isMonoSpaced  = value;}

inline void XglSfont::setDefaultCharacter(Xgl_usgn32 def_char) 
{ 
   defaultChar = def_char; 
}



// declare here to avoid having to load xgli/SfontUtil.h for a single function
extern void delete_sfont_data(Xgl_sfont_data *);

inline void XglSfont::setFontData(Xgl_sfont_data *newdata)
{
   if (sfont_data) delete_sfont_data(sfont_data);  // free, but should we?
   sfont_data = newdata;
   sfont_inst.font = sfont_data;
}








//
// Internal Functions
//

#include "xgli/PlManager.h"




#endif  /* _XGLI_SFONT_H */
