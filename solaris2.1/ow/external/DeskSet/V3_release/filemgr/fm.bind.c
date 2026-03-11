#ifndef lint
static char sccsid[]="@(#)fm.bind.c	4.7 31 Aug 1992 Copyright (c) 1987-1991 Sun Microsystems, Inc.";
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
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/param.h>		/* MAXPATHLEN */
#include <string.h>
#include <ctype.h>
#include <values.h>		/* MAXLONG */

#include <xview/xview.h>
#include <xview/canvas.h>
#include <xview/scrollbar.h>
#include <xview/svrimage.h>
#include <xview/panel.h>

#include "fm.h"
#include "fm.extern.h"
#include "tree.h"
#include "ds_colors.h"

#define DELIMITER	','	/* Field delimiter */
#define MAXMAGIC 	128	/* Maximum number of magic descriptions */
#define MAXCOLORMAPSIZE	255
#define GLYPH_WIDTH	32

#define EMAGIC		 EGET("Too many magic numbers\n")
#define EUNKNOWNMAGIC	 EGET("Unknown magic number %s\n")
#define ENOICON		 EGET("Must attach icon to rule entry \"%s\"\n")
#define EBADCOLOR	 EGET("Bad color: %s\n")
#define ENOMEMORY	 EGET("Out of memory\n")
#define DEF_OW_HOME     "/home/openwin"
#define BAD_ICON_XID    -1
#define BAD_COLOR_INDEX MAXLONG

#ifdef CE_DEBUG
#  	define DB(f)		FPRINTF(stderr,f)
#  	define DB1(f,a)		FPRINTF(stderr,f,a)
#  	define DB2(f,a,b)	FPRINTF(stderr,f,a,b)
#else /* not CE_DEBUG */
#  	define DB(f)
#  	define DB1(f,a)
#  	define DB2(f,a,b)
#endif CE_DEBUG

typedef struct CE_Struct {

  CE_NAMESPACE file_ns;		/* handle to file namespace */
  CE_ATTRIBUTE file_type;	/* handle to index to tns id (TYPE_NAME) */

  CE_NAMESPACE type_ns;		/* handle to type namespace */
  CE_ATTRIBUTE type_name;	/* handle to tns id (TYPE_NAME) */
  CE_ATTRIBUTE type_open;	/* handle to open method */
  CE_ATTRIBUTE type_print;	/* handle to print method */
  CE_ATTRIBUTE type_icon;	/* handle to icon full pathname */
  CE_ATTRIBUTE type_icon_mask;	/* handle to icon' mask full pathname */
  CE_ATTRIBUTE type_fgcolor;	/* handle to icon's foreground color */
  CE_ATTRIBUTE type_bgcolor;	/* handle to icon's background color */
  CE_ATTRIBUTE type_template;	/* handle to filename template */
  CE_ATTRIBUTE type_drop;	/* handle to drop method */
 
  CE_ENTRY generic_dir ;	/* handle to generic folder tns entry */
  CE_ENTRY generic_doc ;	/* handle to generic document tns entry */
  CE_ENTRY generic_app ;	/* handle to generic application tns entry */

  int running ;			/* handle to classing engine running? */
} CE_Object ;

typedef struct CE_Struct *CEO ;
static CEO ceo ;

/* 
 *  Structure to hold cache'd icon images in RB tree.  Many thanks
 *  to Nannette Simpson for her RB tree routines which are used here.
 */
typedef struct Image_Struct {
  WCHAR *name ;			/* filename of icon */
  Server_image image ;		/* image (or mask image) */
  int xid ;			/* xid of image */
  int hits ;			/* number of times image was accessed */
} Image_Object, *Image_Ptr ;

Rb_tree *IconTree = NULL ;		/* icon root */

Image_Ptr Gen_icon_image[FT_MAX_TYPES] = {	/* generic icon images */
  NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL
} ;

Image_Ptr Gen_icon_mask [FT_MAX_TYPES] = {	/* generic mask images */
  NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL
} ;

Image_Ptr Gen_list_image[FT_MAX_TYPES] = {	/* generic list icon images */
  NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL
} ;

Image_Ptr Gen_list_mask [FT_MAX_TYPES] = {	/* generic list mask images */
  NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL
} ;

extern char *ce_get_attribute(), *expand_filename() ;
extern Cms ds_cms_create();
extern unsigned long ds_cms_index(), ds_x_index();

static char *connect_with_ce P(()) ;

static Image_Ptr create_icon_entry     P((char *)) ;
static Image_Ptr get_generic_icon      P((int, int)) ;
static Image_Ptr get_generic_list_icon P((int, int)) ;
static Image_Ptr get_icon              P((File_Pane_Object *, int)) ;


/*
 *  Open a connection to the CE, and setup CE_Object struct fields.
 */
static char *
connect_with_ce()
{
  extern int ce_begin() ;
  extern CE_NAMESPACE ce_get_namespace_id() ;
  extern CE_ATTRIBUTE ce_get_attribute_id() ;
  int errno = 0 ;

/* Establish a connection to the Classing Engine (CE) */

  if ( (errno = ce_begin(NULL)) != 0 ) {
    if ( errno == CE_ERR_WRONG_DATABASE_VERSION )
      return(EGET("Invalid CE database version")) ;
    else if ( errno == CE_ERR_ERROR_READING_DB )
      return(EGET("Unable to connect with the CE database")) ;
  }

/* file and type namespace handles */

  ceo->file_ns = ce_get_namespace_id("Files");
  if ( !ceo->file_ns )
    return(EGET("Unable to find the File namespace") );

  ceo->type_ns = ce_get_namespace_id("Types");
  if ( !ceo->type_ns )
    return(EGET("Unable to find the Type namespace") );
  

/* index to type_id handle */

  ceo->file_type = ce_get_attribute_id(ceo->file_ns, "FNS_TYPE");
  if ( !ceo->file_type )
    return(EGET("Unable to find the file type handle") );
  
/* type_name handle */

  ceo->type_name = ce_get_attribute_id( ceo->type_ns, "TYPE_NAME" );
  if ( !ceo->type_name )
    return(EGET("Unable to find the type name handle") );
 
/* open method handle */

  ceo->type_open = ce_get_attribute_id( ceo->type_ns, "TYPE_OPEN" );
  if ( !ceo->type_open )
    return(EGET("Unable to find the open method handle") );
 
/* icon pathname handle */

  ceo->type_icon = ce_get_attribute_id( ceo->type_ns, "TYPE_ICON" );
  if ( !ceo->type_icon )
    return(EGET("Unable to find the icon handle") );
 
/* icon mask pathname handle */

  ceo->type_icon_mask = ce_get_attribute_id( ceo->type_ns, "TYPE_ICON_MASK" );
  if ( !ceo->type_icon_mask )
    return(EGET("Unable to find the icon mask handle") );
 
/* icon foreground color handle */

  ceo->type_fgcolor = ce_get_attribute_id( ceo->type_ns, "TYPE_FGCOLOR" );
  if ( !ceo->type_fgcolor )
    return(EGET("Unable to find the foreground color handle") );
 
/* icon background color handle */

  ceo->type_bgcolor = ce_get_attribute_id( ceo->type_ns, "TYPE_BGCOLOR" );
  if ( !ceo->type_bgcolor )
    return(EGET("Unable to find the background color handle") );
 
/* print method handle */

  ceo->type_print = ce_get_attribute_id( ceo->type_ns, "TYPE_PRINT" );
  if ( !ceo->type_print )
    return(EGET("Unable to find the print method handle") );
 
/* file template handle */

  ceo->type_template = ce_get_attribute_id( ceo->type_ns, "TYPE_FILE_TEMPLATE" );
  if ( !ceo->type_template )
    return(EGET("Unable to find the template handle") );

/* generic folder tns handle */

  ceo->generic_dir = (CE_ENTRY) ce_get_entry(ceo->type_ns, 1, "default-dir");
  if ( !ceo->generic_dir )
    return(EGET("Unable to find the generic folder entry") );

/* generic document tns handle */

  ceo->generic_doc = (CE_ENTRY) ce_get_entry(ceo->type_ns, 1, "default-doc");
  if ( !ceo->generic_doc )
    return(EGET("Unable to find the generic document entry") );

/* generic application tns handle */

  ceo->generic_app = (CE_ENTRY) ce_get_entry(ceo->type_ns, 1, "default-app");
  if ( !ceo->generic_app )
    return(EGET("Unable to find the generic application entry") );

/* drop method handle */

  ceo->type_drop = ce_get_attribute_id( ceo->type_ns, "TYPE_DROP" );
  if ( !ceo->type_drop )
    return(EGET("Unable to find the drop method handle") );
 
  return(NULL) ;
}


/*
 *  Connect with the CE.
 */
int
init_ce(use_ce)
Boolean use_ce ;
{
  char *err_msg = NULL ;

  ceo = (CEO) LINT_CAST(calloc(1, sizeof(CE_Object))) ;
  if (use_ce == FALSE) ceo->running = FALSE ;
  else if ((err_msg = connect_with_ce()) != NULL)
    {  
      fm_msg(TRUE, "%s", err_msg) ;
      ceo->running = FALSE ;
    }  
  else ceo->running = TRUE ;
}


CE_ENTRY
get_tns_entry(fpo, name)
File_Pane_Object *fpo ;
char *name ;			/* filename */
{
  int fd;			/* File descriptor */
  char buf[512];		/* First n bytes of file */
  int bufsize;			/* how many chars we actually got */
  CE_ENTRY entry;
  char *fname;
  char *type;
  extern char *ce_get_attribute() ;

  if ( !ceo->running ) return(NULL) ;

  /* get the last component of the name */
  if ((fname = strrchr(name, '/')) != NULL)
    fname++;
  else
    fname = name;

  DB1("\nCE- checking filename = (%s)\n", fname ) ;

/*  
 *  Get the starting buffer of the file.  By opening, we have updated 
 *  the file's access time; we could reset this by remembering the access 
 *  time and restoring it with utime().  But, for efficiency's sake, we
 *  will avoid two extra syscalls on each file.  
 */

/*  If the CE buffer hasn't been allocated yet (ie. first time though), then
 *  make space for it.
 */

  if (Fm.cebuf == NULL)
    {
      if ((Fm.cebuf = (char *)
        LINT_CAST(fm_malloc((unsigned) Fm.ce_bufsize))) == NULL)
          return(NULL) ;
    }

/*
 *  Opening character special devices like /dev/console will hang your
 *  system, so check the type of file first!
 */

  bufsize = 0 ;
  if (Fm.ce_bufsize)
    {
      Fm.cebuf[0] = 0 ;
      if (fpo->type != FT_SYS && ((fd=open(name, 0)) != -1))
        {  
          bufsize = read(fd, Fm.cebuf, Fm.ce_bufsize) ;
          if (bufsize == -1) bufsize = 0 ;
          CLOSE(fd) ;
        }  
    }

  entry = (CE_ENTRY) ce_get_entry(ceo->file_ns, 3, fname, Fm.cebuf, bufsize) ;

  if (!entry) {
    DB("CE- no fns file entry found\n") ;
    return(NULL);
  }

  type = ce_get_attribute(ceo->file_ns, entry, ceo->file_type);
  if (! type) {
    DB("no fns type attribute found\n") ;
    return(NULL);
  }

  entry = (CE_ENTRY) ce_get_entry(ceo->type_ns, 1, type);

  DB1("CE- tns entry = %d\n", entry) ;
  return( entry ) ;
}


CE_ENTRY
get_tns_entry_by_bits(buf, bufsize)
char *buf;			/* bits to check */
int bufsize ;			/* length of bits */
{
  CE_ENTRY entry;
  char *type;
  extern char *ce_get_attribute() ;

  if ( !ceo->running ) return(NULL) ;

  DB1("\nCE- get_tns_entry_by_bits() bits = (%s)\n", buf ) ;

  if ( bufsize == 0 ) return(NULL) ;

  entry = (CE_ENTRY) ce_get_entry(ceo->file_ns, 3, "", buf, bufsize);

  if (!entry) {
    DB("CE- no fns file entry found\n") ;
    return(NULL);
  }

  type = ce_get_attribute(ceo->file_ns, entry, ceo->file_type);
  if (! type) {
    DB("no fns type attribute found\n") ;
    return(NULL);
  }

  entry = (CE_ENTRY) ce_get_entry(ceo->type_ns, 1, type);

  DB1("CE- tns entry = %d\n", entry) ;
  return( entry ) ;
}


/*
 *  Create a generic icon entry.
 */
void
create_generic_icon_entry(i, bits, mask_bits)
int i ;
unsigned short *bits ;
unsigned short *mask_bits ;
{
  Gen_icon_image[i] = (Image_Ptr) fm_malloc( sizeof(Image_Object) ) ;
  if ( !Gen_icon_image[i] ) 
    ERR_EXIT( EGET("Unable to create generic icon") ) ;

  Gen_icon_mask[i] = (Image_Ptr) fm_malloc( sizeof(Image_Object) ) ;
  if ( !Gen_icon_mask[i] ) 
    ERR_EXIT( EGET("Unable to create generic mask") ) ;

  Gen_icon_image[i]->image = xv_create(0, SERVER_IMAGE,
    XV_WIDTH, 		GLYPH_HEIGHT,
    XV_HEIGHT, 		GLYPH_HEIGHT,
    SERVER_IMAGE_BITS, 	bits,
    0) ;

  Gen_icon_mask[i]->image = xv_create(0, SERVER_IMAGE,
    XV_WIDTH, 		GLYPH_HEIGHT,
    XV_HEIGHT, 		GLYPH_HEIGHT,
    SERVER_IMAGE_BITS, 	mask_bits,
    0) ;

  Gen_icon_image[i]->xid = (int)xv_get(Gen_icon_image[i]->image, XV_XID) ;
  Gen_icon_mask[i]->xid = (int)xv_get(Gen_icon_mask[i]->image, XV_XID) ;

  Gen_icon_image[i]->name  = NULL ;	/* unused */
  Gen_icon_mask[i]->name  = NULL ;	/* unused */
}


/*
 *  Setup Gen_icon_image array with generic icons from statically
 *  included icons.
 */
int
init_generic_icons()
{
  static unsigned short folder_bits[] = {
#	include "folder.icon"
  } ;
  static unsigned short folder_mask_bits[] = {
#	include "folderI.icon"
  } ;

  static unsigned short document_bits[] = {
#	include "document.icon"
  } ;
  static unsigned short document_mask_bits[] = {
#	include "documentI.icon"
  } ;

  static unsigned short application_bits[] = {
#	include "application.icon"
  } ;
  static unsigned short application_mask_bits[] = {
#	include "applicationI.icon"
  } ;

  static unsigned short system_bits[] = {
#	include "system.icon"
  } ;
  static unsigned short system_mask_bits[] = {
#	include "systemI.icon"
  } ;

  static unsigned short broken_link_bits[] = {
#	include "brokenlink.icon"
  } ;
  static unsigned short broken_link_mask_bits[] = {
#	include "applicationI.icon"
  } ;

  static unsigned short folder_unexpl_bits[] = {
#	include "folderunexpl.icon"
  } ;
  static unsigned short folder_unexpl_mask_bits[] = {
#	include "folderunexpl.mask.icon"
  } ;

  static unsigned short folder_open_bits[] = {
#	include "openfolder.icon"
  } ;
  static unsigned short folder_open_mask_bits[] = {
#	include "openfolderI.icon"
  } ;

  create_generic_icon_entry( FT_DIR,       
                             folder_bits, folder_mask_bits ) ;
  create_generic_icon_entry( FT_DOC,
                             document_bits, document_mask_bits ) ;
  create_generic_icon_entry( FT_APP,
                             application_bits, application_mask_bits ) ;
  create_generic_icon_entry( FT_SYS,
                             system_bits, system_mask_bits ) ;
  create_generic_icon_entry( FT_BAD_LINK,
                             broken_link_bits, broken_link_mask_bits ) ;
  create_generic_icon_entry( FT_DIR_UNEXPLORED,
                             folder_unexpl_bits, folder_unexpl_mask_bits ) ;
  create_generic_icon_entry( FT_DIR_OPEN,
                             folder_open_bits, folder_open_mask_bits ) ;
}


/*
 *  Return generic icon
 */
static Image_Ptr
get_generic_icon( type, mask )
BYTE type ;
Boolean mask ;			/* get the mask */
{
  if (type == FT_UNCHECKED) type = FT_DOC ;

  if ( !Gen_icon_image[0] ) init_generic_icons() ;

  DB1("CE- using generic %sicon\n", ( mask ? "mask " : "" ) ) ;

  if ( mask )
    return( Gen_icon_mask[type] ) ;
  else
    return( Gen_icon_image[type] ) ;
}


/*
 *  Return generic icon's image
 */
Server_image
get_generic_icon_image( type, mask )
BYTE type ;
Boolean mask ;			/* get the mask xid? */
{
  Image_Ptr ip = get_generic_icon(type, mask) ;
  return( ip->image ) ;
}


/*
 *  Create a generic list icon entry.
 */
void
create_generic_list_icon_entry(i, bits, mask_bits)
int i ;
unsigned short *bits ;
unsigned short *mask_bits ;
{
  Gen_list_image[i] = (Image_Ptr) fm_malloc( sizeof(Image_Object) ) ;
  if ( !Gen_list_image[i] ) 
    ERR_EXIT( EGET("Unable to create generic icon") ) ;

  Gen_list_mask[i] = (Image_Ptr) fm_malloc( sizeof(Image_Object) ) ;
  if ( !Gen_list_mask[i] ) 
    ERR_EXIT( EGET("Unable to create generic mask") ) ;

  Gen_list_image[i]->image = xv_create(0, SERVER_IMAGE,
    XV_WIDTH, 		16,
    XV_HEIGHT, 		16,
    SERVER_IMAGE_BITS, 	bits,
    0) ;

  Gen_list_mask[i]->image = xv_create(0, SERVER_IMAGE,
    XV_WIDTH, 		16,
    XV_HEIGHT, 		16,
    SERVER_IMAGE_BITS, 	mask_bits,
    0) ;

  Gen_list_image[i]->xid  = (int)xv_get(Gen_list_image[i]->image, XV_XID) ;
  Gen_list_mask[i]->xid   = (int)xv_get(Gen_list_mask[i]->image, XV_XID) ;

  Gen_list_image[i]->name = NULL ;	/* unused */
  Gen_list_mask[i]->name  = NULL ;	/* unused */

  Gen_list_image[i]->hits = 0 ;
  Gen_list_mask[i]->hits  = 0 ;
}


/*
 *  Setup Generic_list_icon array with generic icons from statically
 *  included icons.
 */
int
init_generic_list_icons()
{
  static unsigned short folder_bits[] = {
#	include "folder_list.icon"
  } ;
  static unsigned short folder_mask_bits[] = {
#	include "folder_listI.icon"
  } ;

  static unsigned short document_bits[] = {
#	include "doc_list.icon"
  } ;
  static unsigned short document_mask_bits[] = {
#	include "doc_listI.icon"
  } ;

  static unsigned short application_bits[] = {
#	include "app_list.icon"
  } ;
  static unsigned short application_mask_bits[] = {
#	include "app_listI.icon"
  } ;

  static unsigned short system_bits[] = {
#	include "sys_list.icon"	
  } ;
  static unsigned short system_mask_bits[] = {
#	include "sys_listI.icon"	
  } ;

  static unsigned short broken_link_bits[] = {
#	include "broken_list.icon"
  } ;
  static unsigned short broken_link_mask_bits[] = {
#	include "app_listI.icon"		/* XXX create mask */
  } ;

  static unsigned short folder_unexpl_bits[] = {
#	include "folder_list.icon"		/* XXX create new one */
  } ;
  static unsigned short folder_unexpl_mask_bits[] = {
#	include "folder_listI.icon"		/* XXX create mask */
  } ;

  static unsigned short folder_open_bits[] = {
#	include "folder_list.icon"		/* XXX create new one */
  } ;
  static unsigned short folder_open_mask_bits[] = {
#	include "folder_listI.icon"		/* XXX create new one */
  } ;

  create_generic_list_icon_entry( FT_DIR,       
                                  folder_bits, folder_mask_bits ) ;
  create_generic_list_icon_entry( FT_DOC,
                                  document_bits, document_mask_bits ) ;
  create_generic_list_icon_entry( FT_APP,
                                  application_bits, application_mask_bits ) ;
  create_generic_list_icon_entry( FT_SYS,
                                  system_bits, system_mask_bits ) ;
  create_generic_list_icon_entry( FT_BAD_LINK,
                                  broken_link_bits, broken_link_mask_bits ) ;
  create_generic_list_icon_entry( FT_DIR_UNEXPLORED,
                                  folder_unexpl_bits, folder_unexpl_mask_bits ) ;
  create_generic_list_icon_entry( FT_DIR_OPEN,
                                  folder_open_bits, folder_open_mask_bits ) ;
}


/*
 *  Return generic list icon
 */
static Image_Ptr
get_generic_list_icon( type, mask )
BYTE type ;
Boolean mask ;			/* get the mask */
{
  if ( type == FT_UNCHECKED )
    ERR_EXIT(EGET("Unchecked file in get_generic_list_icon()\n") ) ;

  if ( !Gen_list_image[0] ) init_generic_list_icons() ;

  DB1("CE- using generic %sicon\n", ( mask ? "mask " : "" ) ) ;

  if ( mask )
    return( Gen_list_mask[type] ) ;
  else
    return( Gen_list_image[type] ) ;
}


/*
 *  Return generic icon's image
 */
Server_image
get_generic_list_icon_image( type, mask )
BYTE type ;
Boolean mask ;			/* get the mask xid? */
{
  Image_Ptr ip = get_generic_list_icon(type, mask) ;
  return( ip->image ) ;
}


/*
 *  Return generic icon's image
 */
Server_image
get_generic_list_icon_xid( type, mask )
BYTE type ;
Boolean mask ;			/* get the mask xid? */
{
  Image_Ptr ip = get_generic_list_icon(type, mask) ;
  return( ip->xid ) ;
}


/*
 *  Get the given attribute value from the CE
 */
char *
get_tns_attr(entry, attr)
CE_ENTRY entry ;
CE_ATTRIBUTE attr ;
{
  char *str = NULL ;

  if ( ceo->running && entry && attr ) 
    str = (char *)ce_get_attribute(ceo->type_ns, entry, attr);

  return( str ) ;
}


/*
 *  Comparison function for RB tree (icon cache)
 */
Comparison
compare_str (key,data)
char *key;
register caddr_t data;
{
  int result = strcmp(key, (char *)((Image_Ptr)data)->name) ;

  if ( result == 0 )
    return (equal) ;
  else if ( result < 0 )
    return (less) ;
  else
    return (greater) ;
}
 

/*
 *  Data return function for RB tree (icon cache)
 */
caddr_t
get_icon_name (data)
caddr_t data;
{
  return ((caddr_t) (((Image_Ptr) data)->name));
}


/*
 *  Create an icon entry
 */
static Image_Ptr
create_icon_entry(file)
char *file ;
{
  Image_Ptr node = NULL ;
  char iconpath[MAXPATHLEN];
  char errmsg[200];

  node = (Image_Ptr) fm_malloc( sizeof(Image_Object) ) ;
  if ( !node ) ERR_EXIT( EGET("Unable to alloc icon tree entry") ) ;

/* XXX: saving the unexpanded pathname.  May cause problems later */ 
  node->name = (WCHAR *)strdup(file) ;

/*  Expand any environment variables in the icon pathname */
  ds_expand_pathname(file, iconpath) ;

  node->image = (Server_image) icon_load_svrim(iconpath, errmsg);
  if ( !node->image )
  {
/* Keep bad entry so next attempt to get it will be stopped */
    FPRINTF(stderr, EGET("filemgr: %s"), errmsg) ;
    node->xid = BAD_ICON_XID ;
  }
  else
    node->xid = (int) xv_get(node->image, XV_XID) ;

  node->hits = 0 ;	/* save for performance comparisons, incr later */

  return(node) ;
}


/*
 *  Get the file's icon struct ptr
 */
static Image_Ptr
get_icon(fpo, mask)
File_Pane_Object *fpo ;
Boolean mask ;			/* get the mask xid? */
{
  char *iconfile = NULL ;
  Image_Ptr ip = NULL ;

  DB2("\nCE- getting %sicon for %s\n", (mask ? "mask " : "" ), fpo->name ) ;

  /* If file is a bad link, show the broken link icon */
  if ( fpo->type == FT_BAD_LINK )
    return( get_generic_icon( fpo->type, mask ) ) ;

  /* Try to get the icon's image from the cache first.  If this fails,
   * then get the generic icon for this file's type.
   */
  iconfile = get_tns_attr(fpo->tns_entry,
                          (mask ? ceo->type_icon_mask : ceo->type_icon) );

  if ( !iconfile )
  {
    CE_ENTRY entry = NULL ;

/* XXX -- need to add FT_BADLINK, etc. to CE */
    if      ( fpo->type == FT_DIR ) entry = ceo->generic_dir ;
    else if ( fpo->type == FT_APP ) entry = ceo->generic_app ;
    else if ( fpo->type == FT_DOC ) entry = ceo->generic_doc ;

    DB1("CE- no tns %siconfile found\n", ( mask ? "mask " : "" ) ) ;
    if ( entry )
      iconfile = get_tns_attr(entry,
                              (mask ? ceo->type_icon_mask : ceo->type_icon) );
    if ( !iconfile )
      DB1("CE- no generic tns %siconfile found\n", ( mask ? "mask " : "" ) ) ;
  }

  if ( iconfile )
  {
    ip = (Image_Ptr)rb_lookup(IconTree, (caddr_t)iconfile) ;
    if ( !ip )
    {
      ip = create_icon_entry(iconfile) ;
      rb_insert(IconTree, (caddr_t)ip, (caddr_t)iconfile) ;
    }
    DB2("CE- using cache entry, icon=%s, hits=%d\n", ip->name, ++ip->hits) ;
  }

  if ( !ip || ip->xid == BAD_ICON_XID )
    ip = get_generic_icon( fpo->type, mask ) ;
  
  return( ip ) ;
}


/*
 *  Get the generic type's icon image xid.
 */
int
get_generic_icon_xid(type, mask)
BYTE type ;
Boolean mask ;			/* get the mask xid? */
{
  Image_Ptr ip = get_generic_icon(type, mask) ;
  return( ip->xid ) ;
}


/*
 *  Get the file's icon image xid.
 */
int
get_icon_xid(fpo, mask)
File_Pane_Object *fpo ;
Boolean mask ;			/* get the mask xid? */
{
  Image_Ptr ip = get_icon(fpo, mask) ;
  return( ip->xid ) ;
}


/*
 *  Get the file's icon image.
 */
Server_image
get_icon_server_image(fpo, mask)
File_Pane_Object *fpo ;
Boolean mask ;			/* get the mask xid? */
{
  Image_Ptr ip = get_icon(fpo, mask) ;
  return( ip->image ) ;
}


/*
 *  Get the file's open method
 */
char *
get_open_method(fpo)
File_Pane_Object *fpo ;
{
  char *method = NULL ;
  extern char *get_default_open_method() ;

  /* Get the icon's open method from the CE.  If this fails,
   * then use the default open method defined in the tool props.
   */
  method = get_tns_attr(fpo->tns_entry, ceo->type_open) ;
  if ( !method )
  {
    DB("CE- no tns open method found\n") ;
    method = get_default_open_method( fpo, FALSE ) ;
  }

  return( method ) ;
}


/*
 *  Get the file's print method
 */
char *
get_print_method(fpo)
File_Pane_Object *fpo ;
{
  char *method = NULL ;
  extern char *get_default_print_method() ;

  /* Get the icon's open method from the CE.  If this fails,
   * then use the default open method defined in the tool props.
   */
  method = get_tns_attr(fpo->tns_entry, ceo->type_print) ;
  if ( !method )
  {
    DB("CE- no tns print method found\n") ;
    method = get_default_print_method() ;
  }

  return( method ) ;
}


/*
 *  Get the default file's fg color
 */
XPixel
convert_color_string(s)
char *s ;
{
  XPixel cms_index, x_index = DS_NULL_CMS_INDEX ;
  Xv_Singlecolor color ;
  int r, g, b ;

  if ( sscanf( s, "%d %d %d", &r, &g, &b ) == 3 ) 
  {
    color.red   = (u_char)r ;
    color.green = (u_char)g ;
    color.blue  = (u_char)b ;
    cms_index = (XPixel)ds_cms_index( Fm.cms, &color ) ;
    x_index = (XPixel)ds_x_index( cms_index ) ;
  }

  return( x_index ) ;
}


/*
 *  Get the default file's fg color index
 */
XPixel
get_default_fg_index(type)
int type ;
{
  XPixel fg = DS_NULL_CMS_INDEX;

  if ( Fm.color )
  {
    CE_ENTRY entry = NULL ;
    char *str = NULL ;

    if      ( type == FT_APP ) entry = ceo->generic_app ;
    else if ( type == FT_DOC ) entry = ceo->generic_doc ;
    else                       entry = ceo->generic_dir ;

    str = get_tns_attr(entry, ceo->type_fgcolor) ;
    if ( str )
    {
      fg = convert_color_string(str) ;
      DB1("CE- default foreground color = %s", str) ;
      DB1(", index = %d\n", fg) ;
    }
    else
    {
      DB("CE- no generic tns foreground color found\n") ;
      fg = (XPixel)xv_get(Fm.cms, CMS_FOREGROUND_PIXEL) ;
    }
  }

  if ( fg == DS_NULL_CMS_INDEX )
    fg = (XPixel)xv_get( (Cms)xv_get(Fm.frame[FM_WIN], WIN_CMS), 
                         CMS_FOREGROUND_PIXEL ) ;

  return( fg ) ;
}


/*
 *  Get the file's fg color index
 */
XPixel
get_fg_index(fpo)
File_Pane_Object *fpo ;
{
  XPixel index = DS_NULL_CMS_INDEX ;
  char *str = NULL ;

  /* Get the icon's foreground color from the CE.  If this fails,
   * then use the default colors.
   */
  if ( Fm.color )
  {
    str = get_tns_attr(fpo->tns_entry, ceo->type_fgcolor) ;
    if ( !str )
      DB("CE- no tns foreground color found\n") ;
    else
    {
      index = convert_color_string(str) ;
      DB1("CE- foreground color = %s", str) ;
      DB1(", index = %d\n", index) ;
    }
  }

  if ( index == DS_NULL_CMS_INDEX )
    index = get_default_fg_index( fpo->type ) ;

  return( index ) ;
}


/*
 *  Get the default file's bg color index
 */
XPixel
get_default_bg_index(type)
int type ;
{
  XPixel bg = DS_NULL_CMS_INDEX;

  if ( Fm.color )
  {
    CE_ENTRY entry = NULL ;
    char *str = NULL ;

    if      ( type == FT_APP ) entry = ceo->generic_app ;
    else if ( type == FT_DOC ) entry = ceo->generic_doc ;
    else                       entry = ceo->generic_dir ;

    str = get_tns_attr(entry, ceo->type_bgcolor) ;
    if ( str )
    {
      bg = convert_color_string(str) ;
      DB1("CE- default background color = %s", str) ;
      DB1(", index = %d\n", bg) ;
    }
    else
    {
      DB("CE- no generic tns background color found\n") ;
      bg = (XPixel)xv_get(Fm.cms, CMS_BACKGROUND_PIXEL) ;
    }
  }

  if ( bg == DS_NULL_CMS_INDEX )
    bg = (XPixel)xv_get( (Cms)xv_get(Fm.frame[FM_WIN], WIN_CMS), 
                         CMS_BACKGROUND_PIXEL ) ;

  return( bg ) ;
}


/*
 *  Get the file's bg color index
 */
XPixel
get_bg_index(fpo)
File_Pane_Object *fpo ;
{
  XPixel index = DS_NULL_CMS_INDEX ;
  char *str = NULL ;

  /* Get the icon's background color from the CE.  If this fails,
   * then use the default colors.
   */
  if ( Fm.color )
  {
    str = get_tns_attr(fpo->tns_entry, ceo->type_bgcolor) ;
    if ( !str )
      DB("CE- no tns background color found\n") ;
    else
    {
      index = convert_color_string(str) ;
      DB1("CE- background color = %s", str) ;
      DB1(", index = %d\n", index) ;
    }
  }

  if ( index == DS_NULL_CMS_INDEX )
    index = get_default_bg_index( fpo->type ) ;

  return( index ) ;
}


/*
 *  Get the file's default type name entry
 */
char *
get_default_type_name(type)
int type ;
{
  char *str = NULL ;
  CE_ENTRY entry = NULL ;

/* XXX -- need to add FT_BADLINK, etc. to CE */
  if      ( type == FT_DIR ) entry = ceo->generic_dir ;
  else if ( type == FT_APP ) entry = ceo->generic_app ;
  else                       entry = ceo->generic_doc ;

  str = get_tns_attr(entry, ceo->type_name) ;
  if ( !str )
    DB("CE- no default tns type name found\n") ;

  return( str ) ;
}


/*
 *  Get the file's type name entry
 */
char *
get_type_name(fpo)
File_Pane_Object *fpo ;
{
  char *str = NULL ;

  str = get_tns_attr(fpo->tns_entry, ceo->type_name) ;
  if ( !str )
    DB("CE- no tns type name found\n") ;

  return( str ) ;
}


/*
 *  Get the default file's drop method
 */
char *
get_default_drop_method(type)
int type ;
{
  CE_ENTRY entry = NULL ;
  char *str = NULL ;

/* XXX -- need to add FT_BADLINK, etc. to CE */
  if      ( type == FT_DIR ) entry = ceo->generic_dir ;
  else if ( type == FT_APP ) entry = ceo->generic_app ;
  else                       entry = ceo->generic_doc ;

  str = get_tns_attr(entry, ceo->type_drop) ;
  if ( !str )
    DB("CE- no default tns drop method found\n") ;

  return( str ) ;
}


/*
 *  Get the file's drop method
 */
char *
get_drop_method(fpo)
File_Pane_Object *fpo ;
{
  char *str = NULL ;

  str = get_tns_attr(fpo->tns_entry, ceo->type_drop) ;
  if ( !str )
  {
    DB("CE- no tns drop method found\n") ;
    str = get_default_drop_method( fpo->type ) ;
  }

  return( str ) ;
}


/*
 * Execute a given file's drop method
 */
Boolean
exec_drop_method(src, destdir, dest, drop_method, copy)
char *src ;			/* dragged object's filename */
char *destdir ;			/* destination pathname of current dir */
char *dest ;			/* destination file we are over */
char *drop_method ;		/* drop method to execute */
Boolean copy ;			/* copy or move the file? */
{
  FILE *fp, *pp ;		/* file and pipe ptrs */
  char buf[XFER_BUFSIZ] ;  	/* dummy buffer to hold char strings */
  int count ;			/* number of bytes read */

  SPRINTF(buf, "%s/%s", destdir, dest) ;
  if ( !strcmp(src, buf) )
  {
    fm_msg(TRUE, EGET("Ignoring drag and drop on same object") ) ; 
    return FALSE ;
  }

  fp = fopen(src, "r") ;	/* open src file */
  if ( !fp )
  {
    fm_msg(TRUE, EGET("Unable to read source file '%s'"), src) ; 
    return FALSE ;
  }

  /* setup drop method for pipe */
  STRCPY(buf, drop_method) ;
  expand_filename(buf, dest) ;

  pp = popen(buf, "w") ;	/* open pipe to output file to */
  if ( !pp )
  {
    fm_msg(TRUE, EGET("Unable to start dnd filter '%s' for %s"), 
           buf, dest ) ; 
    if ( fp ) fclose(fp) ;
    return FALSE ;
  }

  /* send bits */
  while ( (count = fread(buf, 1, XFER_BUFSIZ, fp)) != NULL )
    fwrite(buf, 1, count, pp) ;

  /* close file and pipe */
  (void)fclose(fp) ;
  (void)pclose(pp) ;

  /* Remove old object if a not a copy operation */
  if ( !copy )
    UNLINK(src) ;

  /* XXX overkill -- we do not have an easy way to erase inverted
   * image, so we are using an expensive routine to do it.  Need to
   * find some way other than draw_ith() to invert a file pane item.
   */
  display_all_folders(FM_BUILD_FOLDER, destdir) ;
  return TRUE ;
}


/*
 *  Get the file's file template
 */
char *
get_file_template(fpo, filename)
File_Pane_Object *fpo ;
char *filename ;
{
  char *str = NULL ;

  filename[0] = NULL ;

  str = get_tns_attr(fpo->tns_entry, ceo->type_template) ;
  if ( !str )
  {
    DB("CE- no tns file template found\n") ;
    strcpy(filename, "NoName%t") ;
  }
  else
    strcpy(filename, str) ;

  return( filename ) ;
}
