#ifndef lint
static char sccsid[]="@(#)fm.font.c	4.2 21 Nov 1991 Copyright 1987-1991 Sun Microsystem, Inc.";
#endif

/*
 *  Copyright (c) 1987-1991 Sun Microsystems, Inc.
 *  All Rights Reserved.
 *
 *  Sun considers its source code as an unpublished, proprietary
 *  trade secret, and it is available only under strict license
 *  provisions.  This copyright notice is placed here only to protect
 *  Sun in the event the source is deemed a published work.  Dissassembly,
 *  decompilation, or other means of reducing the object code to human
 *  readable form is prohibited by the license agreement under which
 *  this code is provided to the user or company in possession of this
 *  copy.
 *
 *  RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the
 *  Government is subject to restrictions as set forth in subparagraph
 *  (c)(1)(ii) of the Rights in Technical Data and Computer Software
 *  clause at DFARS 52.227-7013 and in similar clauses in the FAR and
 *  NASA FAR Supplement.
 */ 

#include <stdio.h>
#include <ctype.h>

#include <X11/Xlib.h>
#include <xview/xview.h>
#include <xview/font.h>
#include <xview/panel.h>
#include <xview/canvas.h>
#include <xview/scrollbar.h>
#include <xview/svrimage.h>

#include "fm.h"
#include "fm.extern.h"

#define  IOFFSIZE  128        /* Size of offset'ed image area. */

static unsigned short Doc_bits[] = {
#include "document.icon"
};
static unsigned short iDoc_bits[] = {
#include "documentI.icon"
};
static unsigned short Dir_bits[] = {
#include "folder.icon"
};
static unsigned short iDir_bits[] = {
#include "folderI.icon"
};
static unsigned short Dir_unexplored_bits[] = {
#include "folderunexpl.icon"
};
static unsigned short Ofldr_image[] = {
#include "openfolder.icon"
};
static unsigned short OfldrI_image[] = {
#include "openfolderI.icon"
};
static unsigned short App_bits[] = {
#include "application.icon"
};
static unsigned short iApp_bits[] = {
#include "applicationI.icon"
};
static unsigned short Sys_bits[] = {
#include "system.icon"
};
static unsigned short iSys_image[] = {
#include "systemI.icon"
};
static unsigned short Unknown_bits[] = {
#include "brokenlink.icon"
};
static unsigned short Lock_bits[] = {
#include "lock.icon"
};
static unsigned short Dir_lock_bits[] = {
#include "locktree.icon"
};

static unsigned short Dir_list_bits[] = {
#include "folder_list.icon"
};
static unsigned short Doc_list_bits[] = {
#include "doc_list.icon"
};
static unsigned short App_list_bits[] = {
#include "app_list.icon"
};
static unsigned short Sys_list_bits[] = {
#include "sys_list.icon"
};
static unsigned short Broken_list_bits[] = {
#include "broken_list.icon"
};

/* 
 * Inverted List icons 
 */
static unsigned short iDir_list_bits[] = {
#include "folder_listI.icon"
};
static unsigned short iDoc_list_bits[] = {
#include "doc_listI.icon"
};
static unsigned short iApp_list_bits[] = {
#include "app_listI.icon"
};
static unsigned short iSys_list_bits[] = {
#include "sys_listI.icon"
};

static Server_image Fm_list_image[3];  /* Used by the make_popup */

static unsigned short *ioffimage = NULL ;

Server_image Doc_si, Dir_si, App_si, Sys_si, Unknown_si, Lock_si ; 
Server_image Dir_list_si, Doc_list_si, App_list_si, Sys_list_si, Broken_list_si ;

/* 
 * Create and return a server image from a bitmap. 
 */
Server_image
server_image(image, size)  
unsigned short *image ;
int size;
{
  return((Server_image) xv_create(0, SERVER_IMAGE,
           XV_WIDTH, 		size,
           XV_HEIGHT, 		size,
           SERVER_IMAGE_BITS, 	image,
           0));
}


Boolean
create_server_images()
{
  Doc_si         = server_image(Doc_bits,     GLYPH_WIDTH);
  Dir_si         = server_image(Dir_bits,     GLYPH_WIDTH);
  App_si         = server_image(App_bits,     GLYPH_WIDTH);
  Sys_si         = server_image(Sys_bits,     GLYPH_WIDTH);
  Unknown_si     = server_image(Unknown_bits, GLYPH_WIDTH);
  Lock_si        = server_image(Lock_bits,    GLYPH_WIDTH);

  Dir_list_si    = server_image(Dir_list_bits,    16);
  Doc_list_si    = server_image(Doc_list_bits,    16);
  App_list_si    = server_image(App_list_bits,    16);
  Sys_list_si    = server_image(Sys_list_bits,    16);
  Broken_list_si = server_image(Broken_list_bits, 16);

  if ( ! ( Doc_si && Dir_si && App_si && Sys_si && Unknown_si && Lock_si &&
           Dir_list_si && Doc_list_si && App_list_si && Sys_list_si &&
           Broken_list_si )
     )
  {
    fm_msg(TRUE, EGET("Unable to create server images")) ;
    Doc_si = NULL ;
    return(FALSE) ;
  }
  else
    return(TRUE) ;
}


unsigned short *
ioff(buf, offset)   /* Provide valid buffer space for offset images. */
unsigned short *buf ;
int offset ;
{
  if (ioffimage != NULL) FREE((char *) ioffimage) ;
  ioffimage = (unsigned short *) malloc(IOFFSIZE) ;
  memset((char *) ioffimage, 0, IOFFSIZE) ;
  MEMCPY((char *) ioffimage, (char *) buf, IOFFSIZE - (2 * offset)) ;
  return(ioffimage) ;
}


int
fm_init_font()
{
  extern Drawable tsv_xid[] ;   /* Xids for tree folder server images. */
  register int i;    /* Index */
  char s[2];
  register XFontStruct  *f_info;

  /* Calculate individual font widths */

  Fm.filev.font = (Xv_Font ) xv_get(Fm.frame[0], XV_FONT);
  f_info = (XFontStruct *)xv_get(Fm.filev.font, FONT_INFO);
  /* save for global use */
  Fm.filev.pix_font = (Pixfont *)xv_get(Fm.filev.font, FONT_PIXFONT);

  s[1] = NULL;
  for ( i = ' '; i <= '~'; i++ )
  {
    *s = i;
    if (f_info->per_char)  
    {
        Fm.filev.font_width[i-' '] = f_info->per_char[i - f_info->min_char_or_byte2].width;
    }
    else  
    {
        Fm.filev.font_width[i-' '] = f_info->min_bounds.width;
    }
  }
  Fm.filev.font_size.x = Fm.filev.font_width['m'-' '];  /* Widest character */
  Fm.filev.font_size.y = (int) xv_get(Fm.filev.font, FONT_DEFAULT_CHAR_HEIGHT);
  Fm.fixed_font = (Fm.filev.font_width['m'-' '] == Fm.filev.font_width['i'-' ']);

  Fm.filev.icon[FT_DOC]    = server_xid(Doc_bits, GLYPH_HEIGHT);
  Fm.filev.icon[FT_APP] = server_xid(App_bits, GLYPH_HEIGHT);
  Fm.filev.icon[FT_SYS]      = server_xid(Sys_bits, GLYPH_HEIGHT);
  Fm.filev.icon[FT_BAD_LINK]  = server_xid(Unknown_bits, GLYPH_HEIGHT);
  Fm.filev.icon[FT_DIR]      = server_xid(Dir_bits, GLYPH_HEIGHT);
  Fm.filev.icon[FT_DIR_OPEN]  = server_xid(Ofldr_image, GLYPH_HEIGHT);

  Fm.treev.icon[FT_DIR]            = server_xid(ioff(&Dir_bits[12], 12), GLYPH_HEIGHT);
  Fm.treev.icon[FT_DIR_OPEN]       = server_xid(ioff(&Ofldr_image[12], 12), GLYPH_HEIGHT);
  Fm.treev.icon[FT_DIR_UNEXPLORED] = server_xid(ioff(&Dir_unexplored_bits[12], 12), GLYPH_HEIGHT);
 
  Fm.filev.mask[FT_DOC]  = server_xid(iDoc_bits, GLYPH_HEIGHT);
  Fm.filev.mask[FT_DIR]    = server_xid(iDir_bits, GLYPH_HEIGHT);
  Fm.filev.mask[FT_APP] = server_xid(iApp_bits, GLYPH_HEIGHT);
  Fm.filev.mask[FT_SYS]    = server_xid(iSys_image, GLYPH_HEIGHT);
  Fm.filev.mask[FT_BAD_LINK] = server_xid(iApp_bits, GLYPH_HEIGHT);
  Fm.filev.mask[FT_DIR_OPEN] = server_xid(OfldrI_image, GLYPH_HEIGHT);

  Fm.treev.mask[FT_DIR]      = server_xid(ioff(&iDir_bits[12], 12),
                                          GLYPH_HEIGHT);
  Fm.treev.mask[FT_DIR_OPEN] = server_xid(ioff(&OfldrI_image[12], 12),
                                          GLYPH_HEIGHT);
  FREE(ioffimage) ;

  Fm.treev.mask[FT_DIR_UNEXPLORED] = Fm.treev.mask[FT_DIR];

  Fm_list_image[FT_DIR] = server_image(Dir_list_bits, 16);
  Fm_list_image[FT_DOC] = server_image(Doc_list_bits, 16);
  Fm_list_image[FT_APP] = server_image(App_list_bits, 16);

  Fm.filev.list_icon[FT_DIR] = server_xid(Dir_list_bits, 16);
  Fm.filev.list_icon[FT_DOC] = server_xid(Doc_list_bits, 16);
  Fm.filev.list_icon[FT_APP] = server_xid(App_list_bits, 16);
  Fm.filev.list_icon[FT_SYS] = server_xid(Sys_list_bits, 16);
  Fm.filev.list_icon[FT_BAD_LINK] = server_xid(Broken_list_bits, 16);

  Fm.filev.list_mask[FT_DIR] = server_xid(iDir_list_bits, 16);
  Fm.filev.list_mask[FT_DOC] = server_xid(iDoc_list_bits, 16);
  Fm.filev.list_mask[FT_APP] = server_xid(iApp_list_bits, 16);
  Fm.filev.list_mask[FT_SYS] = server_xid(iSys_list_bits, 16);
  Fm.filev.list_mask[FT_BAD_LINK] = Fm.filev.list_mask[FT_APP];
  Fm.treev.lock = server_xid(Dir_lock_bits, GLYPH_HEIGHT);
  Fm.filev.lock = (Pixrect *)Lock_si;

/*  To cut down on the amount of code that has to be changed to incorporate
 *  dynamicaly resizable tree folder icons, these lines have been added.
 *
 *  NOTE: This should all be tidied up after sundae.
 */

  Fm.treev.icon[FT_DIR]       = tsv_xid[(int) BASICICON] ;
  Fm.treev.icon[FT_DIR_OPEN]   = tsv_xid[(int) OPENICON] ;
  Fm.treev.icon[FT_DIR_UNEXPLORED] = tsv_xid[(int) UNEXPICON] ;
 
  Fm.treev.mask[FT_DIR]       = tsv_xid[(int) BASICMASK] ;
  Fm.treev.mask[FT_DIR_OPEN]   = tsv_xid[(int) OPENMASK] ;
  Fm.treev.mask[FT_DIR_UNEXPLORED] = tsv_xid[(int) UNEXPMASK] ;
}


int
server_xid(image, size)    /* Create server image from bitmap */
  unsigned short *image;
  int size;
{
  Server_image si;

  if ((si = xv_create(0, SERVER_IMAGE,
    XV_WIDTH, size,
    XV_HEIGHT, size,
    SERVER_IMAGE_BITS, image,
    0)) == NULL)
  {
    fm_msg(TRUE, EGET("Cannot create server image")) ;
    EXIT_UI_STUDY();            /* for usability studies */
    exit(1);
  }

  return((int)xv_get(si, XV_XID));
}


Server_image
fm_image(type, icon)      /* Return file type's pixrect */
  SBYTE type;
  Boolean icon;      /* Return large icon? */
{
  if ( !Doc_si || !create_server_images() )
    return(NULL) ;

  switch (type)
  {
    case FT_DIR:
      return(icon ? Dir_si : Dir_list_si);
    case FT_DOC:
      return(icon ? Doc_si : Doc_list_si);
    case FT_APP:
      return(icon ? App_si : App_list_si);
    case FT_SYS:
      return(icon ? Sys_si : Sys_list_si);
    default:
      return(icon ? Unknown_si : Broken_list_si);
  }
}


Server_image
fm_server_image(type)     /* Return file type's server image */
      SBYTE type;
{
  switch (type)
  {
    case FT_DIR:
      return(Fm_list_image[FT_DIR]);
    case FT_DOC:
      return(Fm_list_image[FT_DOC]);
    case FT_APP:
      return(Fm_list_image[FT_APP]);
  }
  return(NULL);
}
