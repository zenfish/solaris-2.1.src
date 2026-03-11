#ifdef HS_REV
#ifndef lint
static char SCCSID[] = "@(#)dig_program.c  June 1992 Copyr 1987 Sun Micro";
#endif
#endif
/******************************************************************************
*******************************************************************************
*  dig_program.c, June 1992, Sun Microsystems, Inc.
*******************************************************************************
*
* This file is a product of Sun Microsystems, Inc. and is provided for
* unrestricted use provided that this legend is included on all tape
* media and as a part of the software program in whole or part.
* Users may copy, modify or distribute this file at will.
*
* THIS FILE IS PROVIDED AS IS WITH NO WARRANTIES OF ANY KIND INCLUDING 
* THE WARRANTIES OF DESIGN, MERCHANTIBILITY AND FITNESS FOR A PARTICULAR
* PURPOSE, OR ARISING FROM A COURSE OF DEALING, USAGE OR TRADE PRACTICE.
*
* This file is provided with no support and without any obligation on the
* part of Sun Microsystems, Inc. to assist in its use, correction,
* modification or enhancement.
*
* SUN MICROSYSTEMS, INC. SHALL HAVE NO LIABILITY WITH RESPECT TO THE
* INFRINGEMENT OF COPYRIGHTS, TRADE SECRETS OR ANY PATENTS BY THIS FILE
* OR ANY PART THEREOF.
*
* In no event will Sun Microsystems, Inc. be liable for any lost revenue
* or profits or other special, indirect and consequential damages, even
* if Sun has been advised of the possibility of such damages.
*
* Sun Microsystems, Inc.
* 2550 Garcia Avenue
* Mountain View, California  94043
*
* Copyright (C) 1991 by Sun Microsystems. All rights reserved.
*
*******************************************************************************
******************************************************************************/

/* DIG Example
 *
 * Written By: Manoj Goyal and Mark Eglin
 * Date: 6/92
 */

/* System Includes */
#include <stdio.h>
#include <unistd.h>
#include <pwd.h>
#include <string.h>
#include <sys/systeminfo.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/param.h>

/* Desktop Includes */
#include <desktop/tt_c.h>	/* tooltalk header file */
#include <desktop/ce.h>		/* classing engine header file */

/* X Includes */
#include <X11/Intrinsic.h>
#include <X11/Shell.h>
#include <X11/Xatom.h>
#include <X11/StringDefs.h>

/* OLIT Includes */
#include <Xol/OpenLook.h>
#include <Xol/BulletinBo.h>
#include <Xol/DropTarget.h>	/* dragdrop header file */
#include <Xol/StaticText.h>
#include <Xol/RubberTile.h>
#include <Xol/ControlAre.h>

/* Function Declarations with prototypes for Ansi-C */
static void Syntax();
static void Interactive(Cardinal argc, String *argv);
static void BuildGUI();
static void SetFooter(String s);
static char *LoadFile(String filename, unsigned int *size);
static void ErrorMessage(String filename);
static void DropTargetCB(Widget w,XtPointer client_data,XtPointer call_data);
static Boolean ConvertSelection(Widget w,Atom *selection,Atom *target,
				Atom *type, XtPointer *value,
				unsigned long *length, int *format);
static void GetSelection(Widget w,XtPointer client_data,Atom *selection,
			 Atom *type,XtPointer value,unsigned long *length,
			 int *format);
static void InitTT();
static char *ExpandFilename(char *path, char *buf);
static Time gettime();

/* 
 * DIG Data file header structure. This struct is header information for all
 * data files specific to this sample program.
 */ 
typedef struct _dig_header
{
  int id;
} dig_header;

/* GUI Global Variables */
static XtAppContext context;     /* app context initialized by Xt calls */
static Display *display;	 /* server connection */
static Screen *screen;		 /* X screen number */
static Widget shell;		 /* toplevel shell window */
static Widget icon;		 /* bboard window for file icon display */
static Widget header;		 /* StaticText Widget for file drop info */
static Widget droptarget;	 /* drop widget, to accept DnD drops */
static Widget text;		 /* StaticText Widget for misc info */
static Widget footer;		 /* StaticText footer for action info */
static int visual_depth;         /* Depth of default visual */
static int visual_class;         /* Class of default visual */

/* General Global Variables */
static char *pname;		 /* program/application name */
static int interactive = 1;	 /* flag to check if print filter is invoked */
static int PAGEVIEW = False;	 /* flag to check if launching pageview */
static char *file_name;		 /* filename of dropped data file */
static char *file_data;		 /* file contents of dropped data file */
static unsigned int file_size;	 /* size of  data file dropped */
static char *file_icon;		 /* store full path to icon file */
static Pixmap file_pixmap;	 /* pixmap for file icon of dropped file */
static Atom *targets;		 /* list: target atoms supported by deskset */

/* 
 * Selection Masks defines:
 * the selection mask is set everytime we receive converted selection from
 * selection owner. When we receive a drop, we ask the selection owner or
 * the source a number of question (handshake protocol).  Each time the same
 * function is called.  We use this mask to see where we are in our question
 * mode.
 */
static unsigned long selection_mask;

#define SELECTION_CLEAR 	0
#define SELECTION_1		(1L<<0)
#define SELECTION_2		(1L<<1) 
#define SELECTION_3		(1L<<2)
#define SELECTION_4		(1L<<3) 
#define SELECTION_5		(1L<<4) 
#define SELECTION_6		(1L<<5) 
#define SELECTION_PASS_1	(SELECTION_1|SELECTION_2|SELECTION_3|SELECTION_4|SELECTION_5)
#define SELECTION_PASS_2        (SELECTION_PASS_1|SELECTION_6)

#define TEMPFILE "/tmp/file.pageview"
/*
 * These are the targets supported by SunDeskset.  Some are generic and 
 * published targets.  Some deskset has added.  It is a pretty complete list
 */
static char *target_types[] = {
"TARGETS","FILE_NAME","STRING","LENGTH","TEXT","_SUN_AVAILABLE_TYPES",
"_SUN_ALTERNATE_TRANSPORT_METHODS","_SUN_LOAD","_SUN_DATA_LABEL","_SUN_DRAGDROP_DONE",
"_SUN_SELECTION_END","NAME","_SUN_FILE_HOST_NAME","_SUN_ENUMERATION_COUNT"};

/*
 * we enumerate the targets above so that it is easy to reference them
 * in an array, etc.
 */
static enum { TARGETS, FILE_NAME, STRING, LENGTH, TEXT,AVAILABLE_TYPES,
ALTERNATE_TRANSPORT_METHODS, LOAD, DATA_LABEL, DRAGDROP_DONE, SELECTION_END, 
NAME, FILE_HOST_NAME, ENUMERATION_COUNT };

/* ToolTalk variables */

/* check to see if we were invoked by ttsession*/
static Boolean tooltalk = False;  
/* process id returned to us by ToolTalk at init time */
static char *procid = (char*)0;
/* session id returned to us by Tooltalk open connection */
static char *session;
/* current handler id.  This id is used to send message replies to sender */
static char *handler_id;
/* Number of launch retries. Sometime if the launch fails, try again */
static int launch_retries = 0;
/* 
 * invoke this application as a process give the ptype pattern.  The ptype
 * name is Sun_DeskSet_<application name>
 */
#define SUN_DESKSET		"Sun_DeskSet_"
/*
 * invoke application and sent object specific messages (ex: launch).  In
 * this case use receipt address as Sun_DeskSet_Object_<application name>
 */
#define SUN_DESKSET_OBJECT	"Sun_DeskSet_Object_"



/* Main DIG Program 
 *
 * The purpose of this demo program is To demonstrate the interaction of a
 * application program with the Sun OpenWindows Deskset.  This program 
 * uses Classing Engine, ToolTalk, DragNDrop APIs to communicate with 
 * several desktop applications such as FileManager, PrintTool, MailTool, and
 * Pageview.  It can be invoked in an Interactive and Filter mode. 
 *
 * The Interactive mode can be instantiated by tooltalk or by command line.
 * This mode allows the user to interact with a user interface
 * built using  OLIT.  It contains a DropTarget, File Icon, Title, File 
 * Information, and Status Footer.  When a drop occurs, the program updates 
 * its User Interface and displays the data in a Pageview.  When a drag 
 * occurs, the support code to handle data conversion is available to provide 
 * the correct input for most desktop applications (ie TextEditor).
 *  
 * The filter mode provides a way to process the data into ASCII form.
 * The program is invoked with the "-f filename" option.  The file is
 * loaded and converted to ascii and the written to filename 
 * "/tmp/dig_program.out". This filter mode is invoked by printtool when
 * it receives datafile.  Using the classing engine, the printtool figures
 * our the print method for the data file.
 */

int main(int argc, char **argv)
{
  char *filename = NULL;
  char **argp = argv;

  /* Parse the program name */
  if(pname = strrchr(argv[0],'/'))
    pname++;
  else
    pname = argv[0];

  /* Parse the command line options */
  while(*argp)
    {
#ifdef DIG_DEBUG
       fprintf(stderr,"argv = %s\n",*argp);
#endif
       if(!strcmp(*argp,"-f"))   /* invoke the print filter */
         {
	    interactive = 0;      
	    argp++;
	    filename = *argp;
            break;
         }

       if(!strcmp(*argp,"-h")) /* invoke help on how to use the program */
         {
	    Syntax();
	    break;
         }
 
       if(!strcmp(*argp,"-tooltalk")) /* set global variable to show we are */
         {			      /* launched by tooltalk */
#ifdef DIG_DEBUG
            fprintf(stderr,"TOOLTALK option enabled\n");
#endif
            tooltalk = True;
	    break;
         }

       argp++;
    }

  if(interactive) /* Build the interface for interactive mode */
    {
      Interactive((Cardinal)argc,(String*)argv);
    }
  else            /* Load the data and write it to filename */
    {
      FILE *fp;

      fp = fopen("/tmp/dig_program.out","w");
      fprintf(fp,"Loading file: %s\n\nDATA:\n\n",filename);

      if(file_data = LoadFile(filename,&file_size))
	fprintf(fp,"%s\n",file_data);
      else
	fprintf(fp,"ERROR loading file\n");
	
      fclose(fp);
    }

  exit(0);
}

/*
 * This function is called at the time we initialize the tooltalk.  We need
 * to get this information so that we can send it to deskset application
 * we are launching.  All deskset application require locale, depth, and
 * visual.  We hard code the locale and get the other two here
 */
static void GetVisualInfo()
{
  register int i;
  XVisualInfo *vinfo;
  XVisualInfo vinfo_template;
  int nvinfo;
 
  /* get the depth and store it in global variable */
  visual_depth = DefaultDepthOfScreen(screen);

  vinfo_template.depth = visual_depth;
  vinfo = XGetVisualInfo(display,VisualDepthMask,&vinfo_template,&nvinfo);

  /* go through the list of visuals and store the default visual's class in 
   * the global variable.
   */
  for(i=0;i<nvinfo;i++)
    {
      if(vinfo[i].visual == DefaultVisualOfScreen(screen))
        {
          visual_class = vinfo[i].class;
          break;
        }
    }
 
#ifdef DIG_DEBUG
  fprintf(stderr,"LOCALE = %s, Depth = %d, Visual = %d\n",
         "C",visual_depth,visual_class);
#endif      
}

/*
 *  this function prints out the error message to stderr.  Invoked by
 *  other functions when error condition occurs.  It sets the error 
 *  in the footer static text of the program.
 */
static void ErrorMessage(String message)
{
  if(interactive)
    SetFooter(message);
  else
    fprintf(stderr,"ERROR: %s, %s\n",pname,message);
}

/*
 * This function loads the data file into buffer.  This 
 * function is called by main() in Filter Mode.  When printtool
 * asks for specific file to be converted to ascii, this function is called
 * to load the file.  The function loads file.  Checks the header to see
 * if it is our data file.  Then it stores size and returns file contents
 */
static char *LoadFile(String filename, unsigned int *size)
{
  struct stat st;
  int fd;
  char *data;
  int dsize,fsize;
  dig_header dh;

  /* Initialize size */
  *size = 0;
  
  if(!filename || !strlen(filename))
    return((char*)0);

  if(stat(filename,&st) == 0)
    fsize = st.st_size;
  else
    return((char*)0);

  if((fd = open(filename,O_RDONLY)) < 0)
    return((char*)0);

  /* read header from data file */
  read(fd,&dh,sizeof(dig_header));

  /* check to see if this is our application specific data file */
  if(dh.id != 666)
    {
      close(fd);
      return((char*)0);
    }

  data = (char*)malloc((fsize+1) * sizeof(char));

  dsize = read(fd,data,fsize);
  
  close(fd);

  data[fsize] = '\0'; 
  *size = dsize;

  return(data);
}

/*
 * This function demonstrates classing engine API.  When the application
 * receives drop.  It looks at the filename and queries the classing engine
 * to see if it a known type.  Once filetype is found, the function looks
 * for icon filename so that this file can be represented as a icon in the
 * application
 * The sequence of queries are:
 *	get file namespace and type namespace id handle
 *      get TYPE_ICON and FNS_TYPE id handle
 *	get table entry for FNS_TYPE using file namespace handle, filename, etc
 * 	get table entry for ICON_TYPE using FNS_TYPE in type namespace table
 *	get TYPE_ICON attribute from type namespace table
 *	refer to example classing engine database file
 *	the file pattern is stored in file namespace.  Once you get it
 *      you can goto type namespace for icon information.
 */
static char *GetFileIcon()
{
  char *filename;	/*  returns variable */
  /* two namespace handles: file namespace and type namespace */
  CE_NAMESPACE type_ns, file_ns;
  /* 
   * type_icon_attr = TYPE_ICON id
   * fns_type_attr = FNS_TYPE id
   * fns_type = FNS_TYPE entry for the filename dropped on application
   * icon_type = ICON_TYPE entry for the icon representing filename
   */
  CE_ATTRIBUTE type_icon_attr, fns_type_attr, fns_type, icon_type;
  /*
   * two table handles: file namespace table entry handle
   *			type namespace table entry handle
   */
  CE_ENTRY file_entry, type_entry;

  if(!file_name || !strlen(file_name) || file_size == 0)
    return((char*)0);

  /* initialize the classing engine.
   * Note: you should do this just once in the beginning.  We did this
   * just for the demo.  This operation takes a little while. 
   */
  if(ce_begin(0))
    {
      ErrorMessage("unable to initialize classing engine\n");
      ce_end();
      return((char*)0);
    }
	
  /* get the two namespace ids */
  file_ns = ce_get_namespace_id("Files");
  type_ns = ce_get_namespace_id("Types");

  if(!type_ns || !file_ns)
    {
      ErrorMessage("could not access TypeSpace or FileSpace");
      ce_end();
      return((char*)0);
    }
	
   /* get the attribute ids we are interested in.  Use this to get the
    * data from table entry
    */
  type_icon_attr = ce_get_attribute_id(type_ns, "TYPE_ICON");
  fns_type_attr =  ce_get_attribute_id(file_ns, "FNS_TYPE");

  if (!type_icon_attr || !fns_type_attr)
    {
      ErrorMessage("could not find FNS_ATTR in Files or TYPE_ICON in Types");
      ce_end();
      return((char*)0);
    }

  /* get matching table from file namespace for the given filename */
  if(!(file_entry = ce_get_entry(file_ns,3,file_name,file_data,file_size)))
    {
      ErrorMessage("No match in Files Namespace");
      ce_end();
      return((char*)0);
    }

  /* get entry from table for FNS_TYPE using file namespace */
  fns_type = ce_get_attribute(file_ns, file_entry, fns_type_attr);
  
  if(!(type_entry = ce_get_entry(type_ns, 1, fns_type)))
    {
      ErrorMessage("No match in Types Namespace");
      ce_end();
      return((char*)0);
    }

  /* based on the the fns_type, get the matching icon file using icon id */
  icon_type = ce_get_attribute(type_ns, type_entry, type_icon_attr);

#ifdef DIG_DEBUG
  fprintf(stderr,"Icon file is %s\n", icon_type);
#endif

  /* dup the icon file received into application variable filename */
  filename = XtNewString((char*)icon_type);

  /* close classing engine and allow for cleanup */
  ce_end();

  return (filename);
}

/*
 * This function is called from  UpdateInfo().  When the data file is dropped
 * application gathers all the information via selection svc using handshake
 * protocol.  Once everything is successful, the applications updates info
 * in GUI.  UpdateIcon() creates pixmap.  It then gets FileIcon from
 * classing engine, expands filename and then reads the bitmap file into pixmap.
 * After that it copies the bitmap to initialized pixmap. Lastly it generates
 * expose event to show it on the screen
 */
static void UpdateIcon()
{
  char *filename;
  char icon_file[256];
  unsigned int width,height;
  int x_hot,y_hot;
  Pixmap pixmap;
  GC gc;
  XGCValues gcv;
  Pixel fg,bg;

  XtVaGetValues(icon,XtNforeground,&fg,XtNbackground,&bg,NULL);

  gcv.function = GXcopy;
  gcv.foreground = bg;
  gcv.background = fg;

  gc = XtGetGC(icon,GCFunction|GCForeground|GCBackground,&gcv);

  /* create and initialize the pixmap */
  if(!file_pixmap)
    {
      file_pixmap = XCreatePixmap(display,XtWindow(icon),
				  (unsigned int)32,(unsigned int)32,
				  DefaultDepthOfScreen(screen));
      XFillRectangle(display,file_pixmap,gc,0,0,32,32);
      XtVaSetValues(icon,XtNbackgroundPixmap,file_pixmap,NULL);
    }

  /* get Icon File from classing engine */
  filename = GetFileIcon();

  if(file_icon)
    {
      XtFree(file_icon);
      file_icon = NULL;
    }

  /* filename may have Environment variables embedded; expand it to full 
   * pathname
   */
  if(filename)
    {
      ExpandFilename(filename,icon_file);

      file_icon = XtNewString(icon_file);

  /*
   * Hack!! Since we need the Icon File to be in Sun Icon format so that
   * mailtool etc can read it.  We created a bitmap file and stored in the
   * same location with .bitmap extension.  This is so that the X calls can read
   * the same icon file.  This call does the hack!!!
   */
      strcat(icon_file,".bitmap");

#ifdef DIG_DEBUG
  fprintf(stderr,"Reading Icon file is %s\n", icon_file);
#endif

      /* read the bitmap file */
      if(XReadBitmapFile(display,XtWindow(icon),icon_file,&width,&height,&pixmap,
		         &x_hot,&y_hot) == BitmapSuccess)
        { 
          gcv.foreground = fg;
          gcv.background = bg;

          gc = XtGetGC(icon,GCFunction|GCForeground|GCBackground,&gcv);

	  /* copy to to initialized pixmap */
          XCopyPlane(display,pixmap,file_pixmap,gc,0,0,32,32,0,0,1);
          XFreePixmap(display,pixmap);
        }
      else
        {
	  /* error: cleanup pixmap to be empty */
          XFillRectangle(display,file_pixmap,gc,0,0,32,32);
        }
    }
  else
    {
      /* error: cleanup pixmap to be empty */
      XFillRectangle(display,file_pixmap,gc,0,0,32,32);
    }

  /* generate expose event so that pixmap shows up */
  XClearArea(display,XtWindow(icon),0,0,32,32,True);
}

/* User Interface Section */

/* create some default resources for the application. Read in at initialize */
static String fallback_resources[] =
{
  "DIG*background: grey",
  "DIG*Info.background: white",
  "DIG.width: 400",
  "DIG.height: 300",
  NULL
};

#ifdef DIG_DEBUG

/* install Olit Error Handler */
static void DebugOlErrorHandler(String s)
{
  fprintf(stderr,"OpenLook Fatal Error:\n%s\n",s);
  abort();
}

/* install Xt Error Handler */
static void DebugXtErrorHandler(String s)
{
  fprintf(stderr,"XToolkit Fatal Error:\n%s\n",s);
  abort();
}

/* install Xlib Error Handler */
static int DebugXErrorHandler(Display *display,XErrorEvent *event)
{
  char msg[256];
  XGetErrorText(display,event->error_code,msg,256);
  fprintf(stderr,"Xlib Fatal Error:\n%s\n",msg);
  abort();
}

#endif /* DIG_DEBUG */

/*
 * This function is called by main().  Once the application determines
 * that it was invoked to bring itself up in GUI interactive mode, this
 * function is called to create the GUI.
 */
static void Interactive(Cardinal argc, String *argv)
{
  String classname = "DIG";
  Arg args[5];
  Cardinal n;
  
  /* Initialize the OLIT Toolkit */
  OlToolkitInitialize(NULL);

  n=0;
  XtSetArg(args[n],XtNallowShellResize,TRUE); n++;
 
  /* Open the connection to the X Display */
  shell = XtAppInitialize(&context,              /* Application Context */
		  classname,          		 /* Application class */
		  (XrmOptionDescList)NULL,       /* Xrm Option list */
			  0,                     /* Number of xrm options */
			  &argc,                 /* Command line arg count */
			  argv,                  /* Command line arguments */ 
			  (String*)fallback_resources, /* Fallback Resources */
			  (ArgList)args, n);            /* Args to shell */
			  
  display = XtDisplay(shell);
  screen = XtScreen(shell);
  
#ifdef DIG_DEBUG  
  /* DEBUGGING X Error Handlers are set here */
  OlSetErrorHandler(DebugOlErrorHandler);
  XtAppSetErrorHandler(context,DebugXtErrorHandler);
  XSetErrorHandler(DebugXErrorHandler);
#endif /* DIG_DEBUG */

  /* building GUI components */
  BuildGUI();

  /* Realize the application */
  XtRealizeWidget(shell);
  
  /* initialize tooltalk. Open tooltalk connection and join session */
  InitTT();

  /* event loop */
  XtAppMainLoop(context);

  /* drop out of tooltalk session */
  tt_session_quit(session);
  /* close tooltalk connection */
  tt_close();
}

/*
 * This function is called from Interactive(). This function builds the GUI
 * components that show up on the screen.
 */
static void BuildGUI()
{
  register int i;
  XrmValue source,dest;
  Widget container;
  Widget menubar;
  Widget control;

  /* rubberTile to manage all the children */
  container =  XtVaCreateManagedWidget("Container",
				       rubberTileWidgetClass,
				       shell,
				       XtNorientation,OL_VERTICAL,
				       NULL);

  /* another rubberTile to manage: drop site, icon display, and header */
  menubar = XtVaCreateManagedWidget("MenuBar",
				    rubberTileWidgetClass,
				    container,
				    XtNweight,0,
				    XtNorientation,OL_HORIZONTAL,
				    NULL);
  
  /* controlArea to manage icon display */
  control = XtVaCreateManagedWidget("Control",
				    controlAreaWidgetClass,
				    menubar,
				    XtNweight,0,
				    NULL);

  /* icon display is bulletinBoard with background pixmap set to icon */
  icon = XtVaCreateManagedWidget("Icon",
				 bulletinBoardWidgetClass,
				 control,
				 XtNlayout,OL_IGNORE,
				 XtNwidth,32,  /* Standard Icon size */
				 XtNheight,32, /* Standard Icon size */
				 NULL);
  
  /* header to show filename for the icon of datafile dropped */
  header = XtVaCreateManagedWidget("Header",
				   staticTextWidgetClass,
				   menubar,
				   XtNweight,1,
				   XtNstring,"",
				   XtNalignment,OL_LEFT,
				   XtNgravity, WestGravity,
				   XtNrecomputeSize,False,
				   NULL);

  /* controlarea to manage dropsite */
  control = XtVaCreateManagedWidget("Control",
				    controlAreaWidgetClass,
				    menubar,
				    XtNweight,0,
				    NULL);
 /* create drop site widget */
  droptarget = 
    XtVaCreateManagedWidget("DropTarget",
			    dropTargetWidgetClass,
			    control,
			    XtNfull,False,
		/* define different types of cursors during DnD lifecycle */
			    XtNdndPreviewHints,OlDnDSitePreviewDefaultSite,
			    XtNdndMoveCursor,
			    OlGetMoveDocDragCursor(shell),
			    XtNdndCopyCursor,
			    OlGetDupeDocDragCursor(shell),
			    XtNdndAcceptCursor,
			    OlGetDupeDocDropCursor(shell),
			    XtNdndRejectCursor,
			    OlGetDupeDocNoDropCursor(shell),
			    NULL);

  /* this callback is called when the drag occurs from application */
  XtAddCallback(droptarget,XtNownSelectionCallback,DropTargetCB,NULL);
  /* this callback is called when drop occurs on our application */
  XtAddCallback(droptarget,XtNdndTriggerCallback,DropTargetCB,NULL);

  /* Store the Target Atoms. Give the target list.  Convert target from
   * string to atom and store it in a array for selection handshake protocol
   */
  targets = (Atom *)XtMalloc(XtNumber(target_types) * sizeof(Atom));

#ifdef DIG_DEBUG
  fprintf(stderr,"Making a list of targets we need to support\n");
#endif


  for(i=0;i<XtNumber(target_types);i++)
    {
      source.size = strlen(target_types[i])+1;
      source.addr = target_types[i];
      dest.size = sizeof(Atom);
      dest.addr = (char *)&targets[i];
      XtConvertAndStore(droptarget,XtRString,&source,XtRAtom,&dest);
    }

  /* staticText to show miscellaneous information we choose */
  text = XtVaCreateManagedWidget("Info",
				 staticTextWidgetClass,
				 container,
				 XtNweight,1,
				 XtNwidth,400,
				 XtNheight,200,
				 XtNalignment,OL_LEFT,
				 XtNgravity, NorthWestGravity,
				 XtNwrap,False,
				 XtNrecomputeSize,False,
				 NULL);

  /* staticText to show any actions or errors in the footer area */
  footer = XtVaCreateManagedWidget("Footer",
				   staticTextWidgetClass,
				   container,
				   XtNweight,0,
				   XtNstring,"Ready...",
				   XtNalignment,OL_LEFT,
				   XtNgravity, WestGravity,
				   XtNwrap,False,
				   NULL);
}

/*
 * function called by ErrorMessage() to set error string in the footer 
 * staticText
 */
static void SetFooter(String s)
{
  XtVaSetValues(footer,XtNstring,s ? s : "",NULL);
}

/*
 * This function is called from GetTextSelection().  Once all the information
 * is received from selection handshake protocol.  This fucntion is called
 * to use the information to update GUI to reflect it
 */
static void UpdateInfo()
{
  char buf[1024];

  /* show the icon corresponding to the data file just dropped */
  UpdateIcon();

  /* File Info */
  buf[0] = '\0';

  /* show filename, filesize, and file_icon location in staticText as 
   * misc info
   */
  if(file_name && file_size)
    {
      sprintf(buf,"File: %s\nSize: %d bytes\nIcon: %s\n",
              file_name?file_name:"",file_size,file_icon?file_icon:"");
      SetFooter("Ready...");
    }

  XtVaSetValues(text,XtNstring,buf,NULL);
}

/*
 * ToolTalk Functions 
 */

/*
 * This function is called by all ToolTalk related functions.  When ever
 * we need to compose a message, we pass in the type of message to be
 * created and the adressee of the the application and return the composed
 * message back.
 */

static Tt_message CreateMessage(char *type,char *handler)
{
  Tt_message msg;
  char *otype;

  msg = tt_message_create();

  if(handler)

/* if we know the handler let the address be of this type */
    tt_message_address_set(msg, TT_OBJECT);
  else
/* otherwise we give ttsession the handler id and it will send the message */
    tt_message_address_set(msg, TT_HANDLER);

/* message class is request, not observe, so send it to someone who can 
 * respond 
 */
  tt_message_class_set(msg, TT_REQUEST);

  tt_message_scope_set(msg, TT_SESSION);

  tt_message_session_set(msg, session);

  tt_message_disposition_set(msg, TT_START);

  tt_message_op_set(msg, type);

/* if departing and we have a handler set object type in the message */
  if(strcmp(type,"departing") && handler != (char*)0)
    {
       otype = (char*)malloc(strlen(SUN_DESKSET_OBJECT) + strlen(handler) + 1);
       sprintf(otype,"%s%s",SUN_DESKSET_OBJECT,handler);
       tt_message_otype_set(msg,otype);
    }

  return msg;
}

/*
 * This function is called from GetTextSelection().  When we get some data:
 * either form DnD or from being launched by tooltalk, we use selections
 * to retrieve data from the source.  Once the handshake is done, we launch
 * pageview and show the data.  The launch of pageview is done by ToolTalk.
 */
static void LaunchPageView()
{
  Boolean status;
  Tt_message	msg;
	
  SetFooter("Launching Pageview...");
  PAGEVIEW=True;
#ifdef DIG_DEBUG
  printf("Pageview variable is set\n");
#endif

  /* Create a message of type launch */
  msg = CreateMessage("launch","pageview");

  /* Set the 3 arguments required by all deskset apps */
  tt_message_arg_add(msg,TT_IN,"string","C");
  tt_message_arg_add(msg,TT_IN,"int", (char *)visual_depth);
  tt_message_arg_add(msg,TT_IN,"int", (char *)visual_class);

  /* send and destroy the message */
  tt_message_send(msg);

  tt_message_destroy(msg);
}

/* 
 * This function is called from Receive Message.  Once we receive a reply
 * from someone we sent message to (ie a TT_HANNDLED), we need to follow up
 * with them.  This function handles all replies...
 */
static void HandleReply(Tt_message msg)
{
  register int i;
  char *s,*name;
  int state;
  char buf[256];
  Atom atom;
  Tt_message rmsg;

  name = tt_message_op(msg);  		/* name of the message */
  state = tt_message_state(msg);	/* state of the message */
  
  if(strcmp(name,"launch") == 0)	/* reply to our launch message */
    {
       switch(state)
         {
           case TT_FAILED:
	   case TT_REJECTED:
              /* Launch Failed */
              SetFooter("Launch Failed!");
              tt_message_destroy(msg);
              return;

           case	TT_STARTED:	/* notice that ttsession is starting app */
#ifdef DIG_DEBUG
             fprintf(stderr,"HandleReply: TT_STARTED launch\n");
#endif
	     return;
         }
	
      /* if we get here, it means the application launched successfully */

      s = tt_message_handler(msg); 	/* get the handler of message sender */

      if(handler_id)
        XtFree(handler_id);
      handler_id = XtNewString(s);     /* save the copy since TT will free it */


      /*  
       * now that the application is launched we need to send it
       * data.  So we send  a dispatch_data message and stuff the data
       * in a selection
       */ 

      /* get a unused selection atom.  the template is for atom is shown
       * below.  Once you get the atom, use it to communicate data. Own
       * the selection.  After this our convert proc used for DnD can 
       * handle the requests of remote application
       */
      for(i=0;;i++)
	{
	  Time Ctime;
	  if (tooltalk)
	  {
		Ctime = gettime();
	  }
	  else
		Ctime = XtLastTimestampProcessed(display);

	  sprintf(buf,"DIG_ATOM_%d",i);
          atom = XInternAtom(display,buf,False);
          if(XtOwnSelection(shell,atom,
		    Ctime,
		    ConvertSelection,
		    (XtLoseSelectionProc)0,
		    (XtSelectionDoneProc)0))
	    	break;
        }

       /* get the name of atom.  send it to remote app via tooltalk message */
       name = XGetAtomName(display,atom);

#ifdef DIG_DEBUG
       fprintf(stderr,"HandleReply: Launched, Selection Atom = %s\n",name);
#endif

       /* create a message of type dispatch_data */
       rmsg = CreateMessage("dispatch_data",NULL);

       /* tell tooltalk to send the message to the provided handler_id */
       tt_message_handler_set(rmsg,handler_id);

       tt_message_address_set(rmsg,TT_HANDLER);
	
       /* set the selection name as an argument to tooltalk message */
       tt_message_arg_add(rmsg,TT_IN,"string",name);
 
       /* send and destroy message */
       tt_message_send(rmsg);
       tt_message_destroy(rmsg);

       XFree(name);
       /* send a move message so that pageview can display itself*/
       rmsg = CreateMessage("move",NULL);
       tt_message_handler_set(rmsg,handler_id);
       tt_message_address_set(rmsg,TT_HANDLER);
       tt_message_arg_add(rmsg, TT_IN, "int", (int) 50);
       tt_message_arg_add(rmsg, TT_IN, "int", (int) 50);
       tt_message_arg_add(rmsg, TT_IN, "int", (int) 100);
       tt_message_arg_add(rmsg, TT_IN, "int", (int) 100);
       tt_message_arg_add(rmsg, TT_IN, "int", (int) 4);
       tt_message_send(rmsg);
       tt_message_destroy(rmsg);
    }

  else if(strcmp(name,"dispatch_data") == 0)  /* reply to dispatch_data 
						 message */
    {
       if(PAGEVIEW)
       {
	 PAGEVIEW=False;
         launch_retries = 0;
         SetFooter("");
	 return;
       }
#ifdef DIG_DEBUG
       fprintf(stderr,"HandleReply: dispatch_data\n");
#endif
       switch(state)
         {
           case TT_FAILED:
	   case TT_REJECTED:
             SetFooter("Dispatch Failed!");
             break;
           default:
             SetFooter("");
             break;
         }

       /* regardless of failure or success, send a expose message */
       rmsg = CreateMessage("expose",NULL);

       /* let the tooltalk know that you want message delivered to specified
        * handler_id
        */
       tt_message_handler_set(rmsg,handler_id);

       tt_message_address_set(rmsg,TT_HANDLER);

       /* send and destroy message */
       tt_message_send(rmsg);

       tt_message_destroy(rmsg);
    }

  else if(strcmp(name,"expose") == 0)   /* reply to expose message */
    {
#ifdef DIG_DEBUG
       fprintf(stderr,"HandleReply: expose\n");
#endif
       switch(state)
         {
	   /* if the expose fails, we will try to launch once again.  There
            * could be bug in tooltalk.  We found this from deskset source
	    * code.  We also noticed that sometimes expose does fail and this
	    * resolves it.
	    */
           case TT_FAILED:
	   case TT_REJECTED:
             tt_message_destroy(msg);
             if (PAGEVIEW)
             { 
	       PAGEVIEW=False;
#ifdef DIG_DEBUG
  printf("Pageview variable is set to False\n");
#endif
             }
	     else
	     {
               launch_retries++; 
               if(launch_retries == 1)
                 LaunchPageView();
               return; 
	     }
             break;
           default:
             break;
         }

      /* if we get here, the expose was successfull. We just get out of
       * the function by destroying the message 
       */
      launch_retries = 0;
      SetFooter("");
    }

  tt_message_destroy(msg);
}

/*
 * This function is installed by using XtAppAddInput call.  This installs
 * the following function to read any input from tooltalk.  So when we
 * receive any message, this function is called.  We look at the message 
 * and find out if it a  reply to our message or someone sent us a new
 * message that we need to respond to...
 */
static void ReceiveMessage(client_data,fd,id)
     XtPointer client_data;
     int *fd;
     XtInputId *id;
{
  Tt_message msg;
  char *name;
  
  /* get the message from tooltalk */
  msg = tt_message_receive();
  
  switch(tt_message_state(msg))
    {
      case TT_SENT:		/* someone sent us a new message */
        break;
     
      case TT_HANDLE:
      case TT_STARTED:
      case TT_FAILED:
      case TT_REJECTED:		/* someone sent us a reply to our message */
         HandleReply(msg);
         return;

      case TT_CREATED:
      case TT_QUEUED:		/* something else happened, destroy message */
      default:
         tt_message_destroy(msg);
         return;
    }

  /* if someone sent us a message we analyze the message here */

  name = tt_message_op(msg); 

  if(strcmp(name,"launch") == 0)  /* if some sent us launch message, reply to */
				  /* it so that they can send us data */
    {
#ifdef DIG_DEBUG
       fprintf(stderr,"SENT: launch\n");
#endif
       tt_message_reply(msg);
    }
  else if(strcmp(name,"status") == 0)  /* sent us status, just reply to it */
    {
#ifdef DIG_DEBUG
       fprintf(stderr,"SENT: status\n");
#endif
       tt_message_reply(msg);
    }

  /* we got data as a result of the reply to the launch message */
  else if(strcmp(name,"dispatch_data") == 0)
    {
      char *sel_name;
      Atom selection;
      static Atom sun_targets[5];

      /* get the name of selection by which we will get data */
      sel_name = (char*)tt_message_arg_val(msg,0);
      
      /* get the atom */
      selection = OlInternAtom(display,sel_name);

#ifdef DIG_DEBUG
      fprintf(stderr,"SENT: dispatch_data, selection = %s\n",sel_name);
#endif

      /* now we will do the same sequence as in DnD.  We will request for
       * some selection targets to be converted by selection owner.  We will
       * install the same selection function as one for DnD.
       */
      sun_targets[0] = targets[TARGETS];
      sun_targets[1] = targets[FILE_HOST_NAME];
      sun_targets[2] = targets[NAME];
      sun_targets[3] = targets[FILE_NAME];
      sun_targets[4] = targets[DATA_LABEL];

      selection_mask = SELECTION_CLEAR;

      /* Set the target atom array as the client_data so we can tell
       * which atom GetSelection is being called for.
       */

      /*
       * Note: gettime() is a hack.  When we are launched by tooltalk, we 
       * do not have a timestamp.  XtLastTimestampProcessed() does not return
       * anything useful.  We get nothing from selection svc.  So we looked
       * at the xview code and put in our pseudo algorithm to generate event
       * and then get timestamp from it.  gettime() incorporates the hack !!
       * It will need to be enhanced using select call..
       */
      XtGetSelectionValues(droptarget,selection,sun_targets,5,
                           GetSelection,
                           (XtPointer*)sun_targets,
		           gettime());

      /* after handling the data, we just respond to the message */
      tt_message_reply(msg);
    }
      
/* 
 * for: move, hide, quit, expose, retrieve_data, departing, we simply reply
 * to the message.  We have put them here for completeness sake.  You may 
 * want to take actions based on these messages...
 */
  else if(strcmp(name,"move") == 0)
    {
#ifdef DIG_DEBUG
       fprintf(stderr,"SENT: status\n");
#endif
      tt_message_reply(msg);
    }
  else if(strcmp(name,"hide") == 0)
    {
#ifdef DIG_DEBUG
       fprintf(stderr,"SENT: hide\n");
#endif
      tt_message_reply(msg);
    }
  else if(strcmp(name,"quit") == 0)
    {
#ifdef DIG_DEBUG
       fprintf(stderr,"SENT: quit\n");
#endif
      tt_message_reply(msg);
    }
  else if(strcmp(name,"expose") == 0)
    {
#ifdef DIG_DEBUG
       fprintf(stderr,"SENT: expose\n");
#endif
      tt_message_reply(msg);
    }
  else if(strcmp(name,"retrive_data") == 0)
    {
#ifdef DIG_DEBUG
       fprintf(stderr,"SENT: retrive_data\n");
#endif
      tt_message_reply(msg);
    }
  else if(strcmp(name,"departing") == 0)
    {
#ifdef DIG_DEBUG
       fprintf(stderr,"SENT: departing\n");
#endif
      tt_message_reply(msg);
    }

  tt_message_destroy(msg);
}

/*
 * this function is called from Interactive(). Before we go into
 * event loop we want to initialize tooltalk.  We need this when 
 * we are launched by someone or if we need to launch another app
 */
static void InitTT()
{
  register int i;
  Tt_message msg;
  Tt_pattern pattern;
  int fd;
  char *server;
  char *type;
  Tt_status status;

  /* since we are only looking at session scope and not the filescope, 
   * we get the display or server from env variable
   */
  server = (char*)getenv("DISPLAY");

  /* we then use it to get a session id */
  session = tt_X_session(server);

  /* set this session as the default session for all our tooltalk comm. */
  tt_default_session_set(session);

  /* get process id from tooltalk */
  procid = tt_open();

  if((status = tt_ptr_error(procid)) != TT_OK)
    {
      fprintf(stderr,"FATAL ERROR: ToolTalk Initialization\n");
      exit(0);
    }

  /* if we are launched by tooltalk, declare the ptype for this application */
  if(tooltalk)
    {
       type = (char*)malloc(strlen(SUN_DESKSET) + strlen(pname) + 1);
       sprintf(type,"%s%s",SUN_DESKSET,pname);

       if((status = tt_ptype_declare(type)) != TT_OK)
         {
            fprintf(stderr,"FATAL ERROR: ToolTalk PTYPE declare\n");
            exit(0);
         }
    }

  /* Join the session */
  tt_session_join(session);

  /* Get the default visual information.  This is needed when we launch other
   * deskset tools
   */
  GetVisualInfo();

  /* if we are launched using tooltalk, call receive message and tell it
   * get the launch message and respond to it.
   */
  if(tooltalk)
    ReceiveMessage(NULL,NULL,0);

  /* Set the tooltalk file descriptor as an alternate input source */
  fd = tt_fd();
  /* set the read mask on this fd and call ReceiveMessage function */
  XtAppAddInput(context,fd,XtInputReadMask,ReceiveMessage,session);
}

/* DragNDrop and Selection Svc related functions are here */

/*
 * ConvertSelection function is called when the destination of DragNDrop
 * asks you to convert selection atoms.  The handshake is done by destination
 * asking for some type of data by passing in the appropriate atom.  This 
 * function is called to provide the information for destination by looking
 * at the atom and giving specific information.  This function is registered
 * by application when we source the drag.  The first thing we do is own
 * selection using OlDnDOwnSelection().  As a parameter we pass this function
 * to be called by selection svc for providing request to destination site.
 * the function is just a set of if conditions.  We have supported all
 * the targets here for your reference.  You may choose to support a partial
 * list of targets in your own app.
 */

static Boolean ConvertSelection(Widget w,Atom *selection,Atom *target,
				Atom *type, XtPointer *value,
				unsigned long *length, int *format)
{

#ifdef DIG_DEBUG
      printf("ConvertSelection: Target = %s\n",XGetAtomName(display,*target));
#endif

  /* destination asked us to convert on TARGETS.  We need to provide a list
   * of targets we support by filling in passed parameters
   */
  if(*target == targets[TARGETS])
    {    
      register int i;
      Atom *target_list = (Atom*)XtMalloc(XtNumber(target_types)*sizeof(Atom));

#ifdef DIG_DEBUG
      printf("ConvertSelection Target = TARGETS\n");
#endif

      /* put the list of targets we support in a array and assign to value */
      for(i=0;i<XtNumber(target_types);i++)
	target_list[i] = targets[i];

      *type = XA_ATOM;
      *value = (XtPointer)target_list;
      *length = (unsigned long)XtNumber(target_types);
      *format = 32;
      return TRUE;
    }

  /* destination asked us to convert on FILE_NAME.  We need to provide the
   * filename of the data we have just dropped on destination.  Destination
   * looked at the target list and knows we support FILE_NAME
   */
  if(*target == targets[FILE_NAME]) 
    { 
      String filename;
      unsigned long size;

      if(!file_name || !(size = strlen(file_name)))
	return FALSE;

      if (PAGEVIEW)
      {
	 int fd;
#ifdef DIG_DEBUG
      printf("ConvertSelection Target = FILE_NAME = %s\n",TEMPFILE);
#endif
	 fd = open(TEMPFILE, O_RDWR);
	 write(fd, file_data+sizeof(dig_header), 
		file_size - sizeof(dig_header));
	 close(fd);

         *type = XA_STRING;
         *length = strlen(TEMPFILE) + 1;
         *value = (XtPointer)XtNewString(TEMPFILE);
         *format = 8;
      }
      else
      {
#ifdef DIG_DEBUG
      printf("ConvertSelection Target = FILE_NAME = %s\n",file_name);
#endif
         filename = XtNewString(file_name);
         *type = XA_STRING;
         *length = size+1;
         *value = (XtPointer)filename;
         *format = 8;
      }
      return TRUE;
  }
  /* destination asked us to convert on STRING.  We need to provide the
   * data in ascii form we just dropped on destination.  Destination
   * looked at the target list and knows we support STRING type
   */
  else if(*target == targets[STRING])
    { 
      char *data;
      size_t size;

#ifdef DIG_DEBUG
      printf("ConvertSelection Target = STRING\n");
#endif

      if(file_size > 0)
	{
          data = (char*)XtMalloc(file_size*sizeof(char));
          size = file_size - sizeof(dig_header); 
          memcpy(data,file_data+sizeof(dig_header),size);

	  *type = XA_STRING;
	  *length = (unsigned long)size;
	  *value = (XtPointer)data;   /* Ascii data */
	  *format = 8;
	  return TRUE;
	}
      else
	return FALSE;
    }
  /* destination asked us to convert on TEXT.  We need to provide the
   * data in our native form we just dropped on destination.  Destination
   * looked at the target list and knows we support TEXT type.  This allows for
   * applications to transmit data in their internal representation.
   * note that mailtool accepts type TEXT but some xview applications including
   * toolkit do not understand TEXT atom so you may have to use STRING type.
   */
  else if(*target == targets[TEXT])
    { 
      char *data;

#ifdef DIG_DEBUG
      printf("ConvertSelection Target = TEXT\n");
#endif

      if(file_size > 0)
	{
          data = (char*)XtMalloc(file_size*sizeof(char));
	  memcpy(data,file_data,(size_t)file_size);
	  if (PAGEVIEW)
	  {
      	    size_t size;
            size = file_size - sizeof(dig_header); 
            memcpy(data,file_data+sizeof(dig_header),size);
	    *type = XA_STRING;
	    *length = (unsigned long)size;
	    *value = (XtPointer)data;   /* Ascii data */
	    *format = 8;
	  }
	  else
	  {
	    memcpy(data,file_data,(size_t)file_size);
	    *type = XA_STRING;
	    *length = (unsigned long)file_size;
	    *value = (XtPointer)data;   /* Binary data */
	    *format = 8;
          }
	    return TRUE;
	}
      else
	return FALSE;
    }

  /* destination asked us to convert on FILE_HOST_NAME.  We need to provide the
   * hostname where the file resides to destination.  Destination
   * looked at the target list and knows we support FILE_HOST_NAME type
   */
  else if(*target == targets[FILE_HOST_NAME])
    { 
      char hostname[256];
#ifdef DIG_DEBUG
      printf("ConvertSelection Target = HOST_NAME\n");
#endif
      if(sysinfo(SI_HOSTNAME,hostname,256) > 0)
        {
           *type = XA_STRING;
           *length = (unsigned long)strlen(hostname);
           *value = (XtPointer)XtNewString(hostname);
           *format = 8;
           return TRUE;
        }
      else
        return FALSE;
    }

  /* destination asked us to convert on AVAILABLE_TYPES.  We need to provide the
   * various file types we support to destination.  Destination
   * looked at the target list and knows we support AVAILABLE_TYPES.  This
   * lets destination ask us for file type that it feels comfortable handling.
   */
  else if(*target == targets[AVAILABLE_TYPES])
    { 
      Atom *atoms;

#ifdef DIG_DEBUG
      printf("ConvertSelection Target = AVAILABLE_TYPES\n");
#endif
      atoms = (Atom*)XtMalloc(sizeof(Atom));
      atoms[0] = targets[TEXT];
      *type = XA_ATOM;
      *length = (unsigned long)1;
      *value = (XtPointer)atoms;
      *format = 32;
      return TRUE;
    }

  /* destination asked us to convert on NAME.  We need to provide
   * our application name to destination.  Destination
   * looked at the target list and knows we support NAME.
   */
  else if(*target == targets[NAME])
    { 
#ifdef DIG_DEBUG
      printf("ConvertSelection Target = NAME\n");
#endif
      *type = XA_STRING;
      *length = (unsigned long)strlen(pname);
      *value = (XtPointer)XtNewString(pname);
      *format = 8;
      return TRUE;
    }

  /* destination asked us to convert on ENUMERATION_COUNT.  We need to provide 
   * number of selections we are sending to destination.  Destination
   * looked at the target list and knows we support NAME.  This is used by
   * mailtool to send DnD multiple mail attachments.  We only support 1 
   */
  else if(*target == targets[ENUMERATION_COUNT])
    { 
      int *buffer;
      
#ifdef DIG_DEBUG
      printf("ConvertSelection Target = ENUMERATION_COUNT\n");
#endif

      buffer = (int*) XtMalloc(sizeof(int));
      *buffer = 1;
      *type = XA_INTEGER;
      *length = (unsigned long)1;
      *value = (XtPointer)buffer;
      *format = 32;
      return TRUE;
    }

  /* destination asked us to convert on LENGTH.  We need to provide
   * size of data we have dropped on destination.  Destination
   * looked at the target list and knows we support LENGTH.
   */
  else if(*target == targets[LENGTH])
    { 
      int *buffer;
      
#ifdef DIG_DEBUG
      printf("ConvertSelection Target = LENGTH\n");
#endif

      buffer = (int*) XtMalloc(sizeof(int));
      *buffer = (int)file_size;
      *type = XA_INTEGER;
      *length = (unsigned long)1;
      *value = (XtPointer)buffer;
      *format = 32;
      return TRUE;
    }

  /* destination asked us to convert on DRAGDONE_DONE and SELECTION_END.  
   * This is tell us that destination has received information correctly.  The
   * destination does not expect anything.  You can do some clean up at this
   * point or delete contents of DnD if the operation was a move. Destination
   * looked at the target list and knows we support these atoms.
   */
  else if(*target == targets[DRAGDROP_DONE] ||
          *target == targets[SELECTION_END])
    { 
#ifdef DIG_DEBUG
      printf("ConvertSelection Target = DRAGDROP/SELECTION DONE\n");
#endif
      *type = OlInternAtom(display,"NULL");
      *length = 0;
      *value = (XtPointer)0;
      *format = 32;
      return TRUE;
    }

  /* we return FALSE if we do not support request atom since we can not do
   * any converts on it.
   */
  return FALSE;
} 

/*
 * This function is registered when you source a drag and you have to OWN
 * selection.  Here you are told about state of drag and drop.  You can use
 * this to do cleanup or keep state information.
 */
static void TransactionState(Widget w,Atom selection,
			     OlDnDTransactionState state,Time timestamp,
			     XtPointer client_data)
{
  switch (state) 
    {
    case OlDnDTransactionDone:
    case OlDnDTransactionRequestorError:
    case OlDnDTransactionRequestorWindowDeath:
    /* some sort of failure occured or we are done, give up selection we own.
     * Note: we could have done the disowning of selection when we got
     * SELECTION_END, but we chose to do it here...
     */
      OlDnDDisownSelection(w,
			   selection, 
                           XtLastTimestampProcessed(XtDisplay(w)));
      OlDnDFreeTransientAtom(w,selection);
      break;
    case OlDnDTransactionBegins:
    case OlDnDTransactionEnds:
      break;
    }
}

/*
 * This function is called when we receive a drop.  Once we get a drop 
 * we ask for source to give us information.  When we ask the source for
 * text/data delivery we register this function with selection service to 
 * receive and handle text
 */
static void GetTextSelection(Widget w,XtPointer client_data,Atom *selection,
			     Atom *type,XtPointer value,unsigned long *length,
			     int *format)
{
  Boolean launch = True;
  Time Ctime;

#ifdef DIG_DEBUG
  printf("GetTextSelection  Length = %d\n",*length);
  if(*type)
    printf("\tTarget[%d] = %s\n",*type,XGetAtomName(XtDisplay(w),*type));
#endif


  /* Cleanup old data */
  if(file_data)
    {
      XtFree(file_data);
      file_data = (char*)0;
      file_size = 0;
    }

  /* if data we received has non zero length then store data and size in
   * our global variables.  Also set the dropsite to full so that we can 
   * source drag from it.
   */
  if(*length)
    {
      dig_header dh;

      /* Set the new file data */
      file_data = value;
      file_size = (unsigned int) *length;

     /* check to see if this is our application specific data file */
     memcpy(&dh,file_data,sizeof(dig_header));
     if(dh.id != 666)  /* if not our application datafile, do cleanup */
       {
         XtFree(file_data);
         file_data = (char*)0;
         file_size = 0;
         if(file_name)
           {
             XtFree(file_name);
             file_name = (char*)0;
           }
         launch = False;
         /* Deactivate the DropTarget for Drag's */
         XtVaSetValues(droptarget,XtNfull,False,NULL);
         SetFooter("Invalid File Type");
       }
     else
      /* Activate the DropTarget for Drag's */
      XtVaSetValues(droptarget,XtNfull,True,NULL);
    }
  /* received empty file, just do cleanup and deactivate dropsite */
  else
    {
      if(file_name)
	{
	  XtFree(file_name);
	  file_name = (char*)0;
        }
      /* Deactivate the DropTarget for Drag's */
      XtVaSetValues(droptarget,XtNfull,False,NULL);
      launch = False;
    }

  /*
   * we have received the text.  Let the source know that we are done
   * so that it can do clean up and disown its selection
   */
  if(tooltalk)
    {
    Ctime = gettime();
    }
  else
    Ctime = XtLastTimestampProcessed(XtDisplay(w));
  XtGetSelectionValue(w,
                      *selection,
                      targets[DRAGDROP_DONE],
		      GetSelection,
	              (XtPointer)targets[DRAGDROP_DONE],
		      Ctime);
  XtGetSelectionValue(w,
                      *selection,
                      targets[SELECTION_END],
		      GetSelection,
	              (XtPointer)targets[SELECTION_END],
		      Ctime);

  /* Update the GUI information.  We have received a drop and we have
   * all the information so lets update our GUI to reflect this. 
   */
  UpdateInfo();

  /* Now that we have the file information and we have updated the GUI, we
   * need to launch PageView to show this file.  We did this to show tooltalk
   * lauching scheme and also to demonstrate how you can leverage other
   * applications on desktop rather than doing it yourself
   */
  if(launch)
    LaunchPageView();
}

/*
 * This function is registered in DropTargetCB.  The function is registerd
 * by calling on XtGetSelectionValue(s).  Once we get the drop, we need
 * to ask questions from the source so we can handle the drop.  We do this
 * by asking the source to convert of atoms we have requested. We ask a
 * a number of questions using XtGetSelectionValues(). Questions are 
 * asked by sending an array of atoms on which the source can respond.
 * When we ask the questions, we also register the function to handle the
 * answers from source.  This functions is the handler.  Since the answers
 * can be in any sequence we use a mask to tell where we are.  This function
 * is called each time we get a new answer
 */
static void GetSelection(Widget w,XtPointer client_data,Atom *selection,
			 Atom *type,XtPointer value,unsigned long *length,
			 int *format)
{
  register int i;
  Boolean error = False;
  Atom target = (Atom)client_data;

  /* if we get an answer for our DRAGDONE_DONE and SELECTION_END we just
   * we end our session. We free data and call OlDnDDragNDropDone().
   * Note: we call this OlDnDDragNDropDone() when invoked by tooltalk
   * and twice during DnD, but seems like to hurt, so we'll just keep it 
   * here
   */
  if(target == targets[DRAGDROP_DONE] || target == targets[SELECTION_END])
    {
      if (tooltalk)
      {
      	if(value)
		XtFree(value);
      	return;
      }
      else
      {
      	OlDnDDragNDropDone(w,
		         *selection, 
		         XtLastTimestampProcessed(XtDisplay(w)),
		         NULL,NULL);
      	if(value)
		XtFree(value);
      	return;
     }
   }
  /* we are asking some questions that we do not need answers of.  This is
   * just to show you how to ask questions and receive answers.  We will just
   * print out the answers here to demonstrate it.
   */


  /* if we get answer to our request for TARGETS, just print out all the
   * targets to stdout and set the mask to indicate that we received our answer
   */ 
  if(target == targets[TARGETS])
    {
      Atom *target_atoms = (Atom*)value;
      Boolean found = False;

      for(i=0;i<*length;i++)
        printf("\tTarget[%d] = %s\n",i,XGetAtomName(XtDisplay(w),target_atoms[i]));

      selection_mask |= SELECTION_1;

      /* Since we handle only Type STRING and TEXT, we need to see if source
       * support these.  We do this by looking at the list of targets we 
       * received.
       */
      for(i=0;i<*length;i++)
	{
          if(target_atoms[i] == targets[STRING] ||
             target_atoms[i] == targets[TEXT])
            {
              found = True;
              break;
            }
        }

      if(!found)
	error = True;
    }

  /* if we get answer to our request for TARGETS, just print out all the
   * targets to stdout and set the mask to indicate that we received our answer
   */ 
  else if(target == targets[FILE_HOST_NAME])
    {
      selection_mask |= SELECTION_2;
      if (value)
      	 printf("HOST_NAME = %s\n",(char*)value);
    }
  else if(target == targets[NAME])
    {
      selection_mask |= SELECTION_3;
      if (value)
         printf("NAME = %s\n",(char*)value);
    }
  else if(target == targets[FILE_NAME])
    {
      /* Stuff the filename away */
      if(file_name)
	XtFree(file_name);
      file_name = *length ? (char*)XtNewString((char*)value) : (char*)0;
      selection_mask |= SELECTION_4;
      if (value)
        printf("FILE_NAME = %s\n",(char*)value);
    }

  /* 
   * we are really interested in FILE_NAME.  Since Mailtool chooses to send
   * the filename using DATA_LABEL, we have to ask for this target as well.
   * we check to see if filename was received earlier by checking selection
   * mask corresponding to FILE_NAME.  If not set it.
   */
  else if(target == targets[DATA_LABEL])
    {
      /* Stuff the filename away */
      if(!file_name && selection_mask & SELECTION_4)
      	file_name = *length ? (char*)XtNewString((char*)value) : (char*)0;
      selection_mask |= SELECTION_5;
      if (value)
        printf("FILE_NAME = %s\n",(char*)value);
    }
  else if(target == targets[LOAD])
    {
      selection_mask |= SELECTION_6;
      printf("LOAD\n");
    }

  /*
   * We got through First set of questions. We need to ask for LOAD to 
   * be converted.  This will tell the owner of selection that we are ready
   * to load data
   */ 
  if(selection_mask == SELECTION_PASS_1)
    {
       /* this is the hack to get the right timestamp if we are invoked by
        * tootalk
        */
       Time Ctime;
       if (tooltalk)
        {
	Ctime = gettime();
	}
       else
	Ctime = XtLastTimestampProcessed(XtDisplay(w));

       XtGetSelectionValue(w,
                           *selection,
			   targets[LOAD],
			   GetSelection,
			   (XtPointer)targets[LOAD],
			   Ctime);
    }
  /* if we get to pass through to Second pass, we will ask the owner of
   * selection to send data so that we can load it.  We ask for selection
   * TEXT to be converted since we can handle it.  We also ask selection
   * service to let us know this by calling GetTextSelection()
   */
  else if(selection_mask == SELECTION_PASS_2)
   {
       /* this is the hack to get the right timestamp if we are invoked by
        * tootalk
        */
       Time Ctime;
       if (tooltalk)
        {
	Ctime = gettime();
	}
       else
	Ctime = XtLastTimestampProcessed(XtDisplay(w));

       /* Ask for the data */
       XtGetSelectionValue(w,
                           *selection,
			   targets[TEXT],
			   GetTextSelection,
			   (XtPointer)NULL,
			   Ctime);
   }

  if(value)
    XtFree(value);

  /* if we encounted error, just end DnD */
  if(error)
    {
      OlDnDDragNDropDone(w,
       		         *selection, 
		         XtLastTimestampProcessed(XtDisplay(w)),
		         NULL,NULL);
    }
}

/* 
 * This function is registered in the callback functions defined in BuildGUI()
 * The function checks to see if the callback was called because there is a 
 * drag.  If so then we own the selection we just created.  If this function
 * is called because there was a drop, then we get the selection passed to
 * us and ask a series of questions we need answered. The answers should be
 * delivered to GetSelection() function.
 */
static void DropTargetCB(Widget w,XtPointer client_data,XtPointer call_data)
{
  OlDropTargetCallbackStruct *cd = (OlDropTargetCallbackStruct *)call_data;

  switch (cd->reason)
    {
    case OL_REASON_DND_OWNSELECTION: /* case when we do a drag */
      {
        /* allocate and own selection.  Register a convert proc */
	Atom atom = OlDnDAllocTransientAtom(cd->widget);
	XtVaSetValues(cd->widget,XtNselectionAtom,atom,NULL);
	OlDnDOwnSelection(cd->widget,atom,cd->time,
			  ConvertSelection,
			  (XtLoseSelectionProc)NULL, 
			  (XtSelectionDoneProc)NULL,
			  TransactionState,
			  NULL);
      }
      break;
    case OL_REASON_DND_TRIGGER: /* case when we detect a drop */
      {
	/* put into an array a series of questions in the form of atoms
         * that source understands.  Then ask selection to deliver the
         * questions.  We also register a function to handle the answers
         */
	static Atom sun_targets[5];
	sun_targets[0] = targets[TARGETS];
	sun_targets[1] = targets[FILE_HOST_NAME];
	sun_targets[2] = targets[NAME];
	sun_targets[3] = targets[FILE_NAME];
	sun_targets[4] = targets[DATA_LABEL];
        selection_mask = SELECTION_CLEAR;     /* Clear the selection mask */
        /* Set the target atom array as the client_data so we can tell
	 * which atom GetSelection is being called for.
         */
	XtGetSelectionValues(cd->widget,cd->selection,sun_targets,5,
			     GetSelection,(XtPointer*)sun_targets,cd->time);
      }
      break;
    default:
      break;
    }
}

/*
 * This function is called everytime we need a timestamp for selection svc
 * if we are invoked by tooltalk.  This function tries to generate an event
 * by setting a property on the window.  It then gets the time and returns
 * to the calling function.  This is a hack that may have to modified to be
 * more robust.  Maybe use select call if we dont get a reasonable timestamp.
 */
Time gettime()
{
      XEvent event;
      XWindowAttributes winAttr;
      Display *display = XtDisplay(shell);
      Window win = XtWindow(shell);
      Atom property = XInternAtom(display, "XXX", FALSE);
  
      /* get window attributes.  If we have not set the Property Mask before
       * go ahead and set it.
       */
      XGetWindowAttributes(display, win, &winAttr);
      if (!(winAttr.your_event_mask & PropertyChangeMask))
        {
	XSelectInput(display, win, 
		winAttr.your_event_mask | PropertyChangeMask);
        }

      /* change the property on our window.  this will give us an event */
      XChangeProperty(display, win, property, property,
		8, PropModeAppend, (unsigned char *)NULL, 0);

      /* wait till you find an event.  */
      do {
	XWindowEvent(display, win, PropertyChangeMask, &event);
      } while (((XPropertyEvent *)&event)->atom != property);

      if (!(winAttr.your_event_mask & PropertyChangeMask))
	XSelectInput(display, win, winAttr.your_event_mask);

#ifdef DIG_DEBUG
    fprintf(stderr, "time received = %d\n",((XPropertyEvent *)&event)->time);
#endif
      /* return the timestamp */
      return(((XPropertyEvent *)&event)->time);
}

/*
 * This function is called from UpdateIcon().  The function takes in filename
 * and expands the file to full Unix path.  It then stores it in a char arrray
 * passed in by reference
 */
static char *ExpandFilename(char *path, char *buf)
{
	register char *p, *b_p, *e_p;	/* String pointers */
	char *save_p;			/* Point in path before env var */
	char env[255];			/* Environment variable expansion */
	struct passwd *pw;		/* Password file entry */

	p = path;
	if (*p == '~') 		/* expand '~' in the path */
	{
		p++;
		if (*p && *p != '/')
		{
			/* Somebody else's home directory? */
			if (b_p = strchr(p, '/'))
				*b_p = '\0';
			if (pw = getpwnam(p)) {
				(void) strcpy(buf, pw->pw_dir);
			} else {
				*buf = '~';
				(void) strcpy(buf + 1, p);
			}

			if (b_p)  {
				*b_p = '/';
				p = b_p;
			} else
				return;

		}
		else
			(void) strcpy(buf, (char *) getenv("HOME"));
		b_p = buf + strlen(buf);
	}
	else
		b_p = buf;

	while (*p)	/* expand and $vars in the string to full path */
		if (*p == '$')
		{
			/* Expand environment variable */
			save_p = p;
			e_p = env;
			p++;
			while ((isalnum(*p) || *p == '_') && e_p - env < 255)
				*e_p++ = *p++;
			*e_p = NULL;
			if (e_p = (char *) getenv(env))
				while (*e_p)
					*b_p++ = *e_p++;
			else
			{
				p = save_p;
				*b_p++ = *p++;
			}
		}
		else 
			*b_p++ = *p++;
	*b_p = NULL;
}

/*
 * This function is called if the appication is invoked with incorrect 
 * parameters.  The function is called from main()
 */
static void Syntax()
{
  fprintf(stderr,"\n");
  fprintf(stderr,"Usage: %s [-f] [-h]\n",pname);
  fprintf(stderr,"\n");
  fprintf(stderr,"Options           Arguments              Description\n");
  fprintf(stderr,"**********************************************************************\n");
  fprintf(stderr,"\n");
  fprintf(stderr," -f               filename          Filter File\n");
  fprintf(stderr," -h                                 Help\n");
  fprintf(stderr," -tooltalk                          tooltalk\n");
  fprintf(stderr,"\n");
  exit(1);
}
