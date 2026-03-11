/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident   "@(#)Sfont.cc 1.26     92/10/27 SMI"

// TODO  do I need all of these?
#include <string.h>
#include "xgli/SysState.h"
#include "xgli/Sfont.h"
#include "xgli/SfontUtil.h"
#include "xgli/utils.h"
#include <sys/file.h>

#include "xgl/xgl.h"
#include "xgli/Context.h"
#include "xgli/Context2d.h"
#include "xgli/Context3d.h"
#include <math.h>

// TODO : error processing : add the messages, handle cleanup after
// errors properly

#define MY_XGLI_FREE(p) {delete(p);(p)=NULL;}
#define MY_MALLOC(thing)   new (thing)
#define MY_MALLOC_ARRAY(thing, howmany) new thing[(howmany)]


char * getPathname(char *fname, XglSysState* sys_st) {
   const char *pathname ;  // directory part of name 
   char       *cptr;       // character pointr with no constraints
   int        pathlen;     // length of directory part of name
   char       *filename;   // full file name
   int len;

   // Return a full path to "fname" and possibly test for existence of
   // the file.
   
   // Assuming a system state exists
   
   pathname = sys_st->getSfontDirectory();
   
   if ((!pathname) || (! (pathlen = strlen(pathname)))) 
   {
      TRACE("getPathname  pathname is NULL or zero length");
      return(NULL);
   }

   if (pathname[pathlen-1] != '/') pathlen++; // pathname should end with slash
   
   /* see if the full pathname  is too big for the file system */
   len=1+pathlen+strlen(fname);

   // filename = new char[len];  // malloc  allocate memory for filename
   filename = (char *)MY_MALLOC_ARRAY(char,len);  // malloc allocate memory 
                                                  // for filename
   if (!filename) {
       XGLI_DI_ERROR((XglSysState *)NULL, "di-1", XGL_SFONT, NULL, NULL);
       return NULL;
   }
   // built the true file name from the directory name and fname
   strcpy(filename, pathname);
   cptr = &filename[strlen(filename)]; // cptr points past end of filename  
   if (*(cptr-1) != '/')  { *cptr = '/'; cptr++; }
   strcpy(cptr, fname);

   return (filename);
}




void XglSfont::setName(char * newname)
{
   int len;

   TRACE("XglSfont::setName()");

   len = strlen(newname);
   if (name) MY_XGLI_FREE(name);
   name = (char *)MY_MALLOC_ARRAY(char, len+1);
   if (!name) {
       XGLI_DI_ERROR((XglSysState *)NULL, "di-1", XGL_SFONT, NULL, NULL);
       return;
   }
   strcpy(name, newname);
   setComment(name); // comment mirrors name

   // build up the full path name
   fullname = getPathname(name, getSysState());
}



XglSfont::XglSfont(XglSysState* sys_st, Xgl_obj_desc* desc) : 
    XglObject(sys_st) {

   TRACE("XglSfont::XglSfont");

   objType = XGL_SFONT;
   
   //
   // Initialize Sfont specific attributes
   //
   comment      = NULL;
   defaultChar  = 0;
   isMonoSpaced = FALSE;
   name         = NULL;
   fullname     = NULL;
   sfont_data   = NULL;
   loaded       = FALSE;
   
   // if name is a non-null, non-empty string, try to load it
   if (desc->sfont_name && desc->sfont_name[0] != '\0')  {
      
      // name is intended to be the name with no directory path 
      setName(desc->sfont_name);
      
      // load the font
      loadSfont(fullname);

      if (!loaded) {
	  XGLI_DI_ERROR((XglSysState *)NULL, "di-5", XGL_SFONT, 
			desc->sfont_name, NULL);
      }
   } else {
       TRACE("XglSfont::XglSfont not trying to load font file");
   }

   TRACE("XglSfont::XglSfont   (leaving)");

}

XglSfont::~XglSfont() {
   TRACE("XglSfont::~XglSfont");   

   // Get rid of locally allocated memory
   MY_XGLI_FREE(comment);  
   MY_XGLI_FREE(name);    
   MY_XGLI_FREE(fullname);

   if (sfont_data) delete_sfont_data(sfont_data);
}

// external functions map to API

Xgl_usgn32 XglSfont::getDefaultCharacter() {
   if (!loaded) {   // load the font if it wasn't loaded 
      loadSfont(fullname); 
      if (!loaded)  {
	  XGLI_DI_ERROR((XglSysState *) NULL, "di-5", XGL_SFONT, NULL, NULL);
	  return 0;
      }
   }
   return defaultChar;
}




// private 
XglSfont::loadSfont(char *fname) {
    FILE                          *fp ; 
    Xgl_sfont_hdr                 header;
    Xgl_sfont_dispatch            *table;
    Xgl_sfont_data                *font_handle;
    register Xgl_sgn32            i;
    register Xgl_sfont_ch         **ch_font;
    register Xgl_sfont_dispatch   *tblptr;
    char                          *newfname;
    int len;
    typedef struct Xgl_sfont_ch *Xgl_sfont_string; 
   
    TRACE("\n*************XglSfont::loadSfont()");
  
    // fname SHOULD be the XglSfont's fullname member

    loaded = FALSE; // if everything goes well, loaded = TRUE 
   
    // try to load the font name as they specified it,
    // then with ".font" added to the name, then with ".phont" added
    if ((fp = fopen(fname, "r")) == NULL)   {
        // couldn't open file name, try adding ".font" or ".phont" to the name
        len = 1 + strlen(fname) + 6;  // 6 = strlen(".phont")
	newfname = (char *)MY_MALLOC_ARRAY(char, len );  
	if (!newfname) {
	    XGLI_DI_ERROR((XglSysState *)NULL, "di-1", XGL_SFONT, NULL, NULL); 
	    return 0;
	}
	strcpy(newfname, fname);
	strcat(newfname, ".font");
      
	if ((fp = fopen(newfname, "r")) == NULL)   {
	    strcpy(newfname, fname);
	    strcat(newfname, ".phont");
	 
	    // try old style font description file name  "*.phont"
	    if ((fp = fopen(newfname, "r")) == NULL) { 
	        // couldn't find font name in any style 
	        // as a last resort, try the same routine with the XglSfont's 
	        // fullname mamber, which *should* be fname
	        if (strcmp(fname, fullname))   {
		    delete newfname;
		    len = 1 + strlen(fullname) + 6;  // 6 = strlen(".phont")
		    newfname = (char *)MY_MALLOC_ARRAY(char, len ); 
		    if (!newfname) {
		        XGLI_DI_ERROR((XglSysState *)NULL, "di-1", XGL_SFONT, 
				      NULL, NULL); 
			return 0;
		    }
		    strcpy(newfname, fullname);
		    strcat(newfname, ".font");
      
		    if ((fp = fopen(newfname, "r")) == NULL) {
		        strcpy(newfname, fullname);
			strcat(newfname, ".phont");
		  
			// try old style font description file name  "*.phont"
			fp = fopen(newfname, "r");
		    }
		}
		if (fp == NULL)  {
		    XGLI_DI_ERROR((XglSysState *) NULL, "di-5", XGL_SFONT,
				  fname, NULL);
		    MY_XGLI_FREE( newfname ); 
		    return 0;
		}
	    }
	}
	MY_XGLI_FREE( newfname ); 
    }
    // read in the header, verify the magic number .  IF the magic number
    // is 0x715 then it is a new format file, and the header has fields
    // containing the num of characters in the font and the maximum width.
    // Old format files are not recognised.

    tblptr = NULL;  
    if (fread((char *)&header, sizeof (header), 1, fp) != 1)  {
        XGLI_DI_ERROR((XglSysState *) NULL, "di-23", XGL_SFONT, NULL, NULL); 
	return 0;
    }

    if (header.magic != XGL_WFONT_MAGIC_PLUS)  {
        XGLI_DI_ERROR((XglSysState *) NULL, "di-28", XGL_SFONT, NULL, NULL); 
	return 0;
    }

   /* now we are in business */

   font_handle = (Xgl_sfont_data *)MY_MALLOC( Xgl_sfont_data ) ;  
   
   if (font_handle == NULL) {
       XGLI_DI_ERROR((XglSysState *)NULL, "di-1", XGL_SFONT, NULL, NULL);
       return 0;
   }

   isMonoSpaced = header.mono_spaced;
   font_handle->mono_spaced = isMonoSpaced; // redundant info

   font_handle->top = header.top;
   font_handle->bottom = header.bottom;
   font_handle->max_width = header.max_width;
   font_handle->num_ch = header.num_ch;
   
   defaultChar = header.default_char;
   font_handle->default_char = defaultChar; // redundant

   // sanity check
   if (defaultChar > font_handle->num_ch)
   {
      XGLI_DI_ERROR((XglSysState *) NULL, "di-2", XGL_SFONT, 
		    "XglSfont::loadSfont()", NULL); 
      return 0;
   }
   
   
   // move to beginning of font description (past header) (?)
   (void) fseek(fp, (Xgl_usgn32) XGL_START_DISPATCH, L_SET);

   /*
    * read in the distable font_handle, use the offset to see if the
    * character is defined or not.  The strokes are defined in PHIGS
    * style. The "center" of the character is not the physical center
    * It is the center defined by the font designer. The actual center
    * is half the "right" value.
    */
   
   table = (Xgl_sfont_dispatch *)MY_MALLOC_ARRAY(Xgl_sfont_dispatch ,
						 font_handle->num_ch); 
   if (!table) {
       XGLI_DI_ERROR((XglSysState *)NULL, "di-1", XGL_SFONT, NULL, NULL);
       delete_sfont_data (font_handle); 
       return 0;
   }

   if (fread((char *)table, sizeof (Xgl_sfont_dispatch),
	     font_handle->num_ch, fp) != font_handle->num_ch) {
       XGLI_DI_ERROR((XglSysState *)NULL, "di-1", XGL_SFONT, NULL, NULL);
       delete_sfont_data( font_handle ); // free     
       MY_XGLI_FREE ( table ); // free 
       return 0;
   }

   font_handle->ch_data = (Xgl_sfont_string *)
      MY_MALLOC_ARRAY(Xgl_sfont_string,font_handle->num_ch); 

   if (!font_handle->ch_data) {
       XGLI_DI_ERROR((XglSysState *)NULL, "di-1", XGL_SFONT, NULL, NULL);
      delete_sfont_data( font_handle ); 
      MY_XGLI_FREE ( table ); 
      return 0;
   }

   /* initialization */
   ch_font = font_handle->ch_data;
   for (i = 0; i < font_handle->num_ch; i++) *ch_font++ = NULL;       
   
   for (i = 0, ch_font = font_handle->ch_data, tblptr = table;
	i < font_handle->num_ch; i++, ch_font++, tblptr++) {
       if (tblptr->offset != 0) {
	   *ch_font = (Xgl_sfont_ch *)MY_MALLOC (Xgl_sfont_ch); 
	
	   if (*ch_font == NULL) goto disaster;
	   (*ch_font)->strokes.subpaths = NULL;
	   (*ch_font)->center = table[i].center;
	   (*ch_font)->right  = table[i].right;
       } 
   }
   
   for (i = 0, ch_font = font_handle->ch_data, tblptr = table;
	i < font_handle->num_ch; i++, ch_font++, tblptr++) {
      if (*ch_font == NULL)
	 continue;
      (void) fseek(fp, tblptr->offset, L_SET);
      if (fread((char *)&(*ch_font)->strokes, XGL_STROKE_HEADER, 1, fp) != 1)
	 goto disaster;
      if ((*ch_font)->strokes.n_subpaths <= 0)
	 continue;
      if (get_stroke(&(*ch_font)->strokes, fp))
	 goto disaster;
   }

   /* store the font's maximum width in the handle */
   font_handle->max_width = header.max_width;
   if (font_handle->num_ch <= 128) 
      font_handle->num_ch = 0;
   (void) fclose(fp);
   if (table)  MY_XGLI_FREE(table);  
   sfont_data = font_handle;    // store in object
   sfont_inst.font = sfont_data;
   loaded = TRUE;
   return 1;  
   
 disaster:
   fclose(fp);
   if (table) MY_XGLI_FREE( table );  // free 
   table = NULL;
   xgli_wfont_unload(font_handle);
   XGLI_DI_ERROR((XglSysState *) NULL, "di-5", XGL_SFONT, NULL, NULL); 
   return 0;
}



















