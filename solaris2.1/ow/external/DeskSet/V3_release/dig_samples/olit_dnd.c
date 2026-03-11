#include <X11/Intrinsic.h>
#include <X11/StringDefs.h>
#include <X11/Shell.h>
#include <Xol/OpenLook.h>
#include <Xol/ControlAre.h>
#include <Xol/DrawArea.h>
#include <Xol/TextEdit.h>
#include <Xol/Form.h>
#include <Xol/ScrolledWi.h>
#include <Xol/Caption.h>
#include <Xol/TextField.h>
#include <Xol/OlDnDVCX.h>
#include <X11/Xatom.h> 

#define  COLORNAME "red"


Widget	toplevel,form,controlarea,text_caption,textfield,
                           drawarea,scrolledwin,textedit;

Atom	FILE_NAME ;

static void ResizeCB(), ExposeCB();
static Boolean PreviewNotify(), TriggerNotify();
static void SelectionCallback();
static void FileSelectionCallback();
static Pixel ConvertColorToPixel();

OlDnDDropSiteID  dropsiteID = (OlDnDDropSiteID)NULL;


main(argc,argv)
int	argc;
char	argv[];
{
	toplevel = OlInitialize(argv[0], "Test", NULL,
					0, &argc, argv);

        FILE_NAME = XInternAtom(XtDisplay(toplevel), "FILE_NAME", False);

	form = XtVaCreateManagedWidget("form",
					formWidgetClass,
					toplevel,
					NULL);

	controlarea = XtVaCreateManagedWidget("ca",
					controlAreaWidgetClass,
					form,
					NULL);
	
	text_caption = XtVaCreateManagedWidget("Caption",
					captionWidgetClass,
					controlarea,
					XtNlabel, (XtArgVal)"Filename:",
					NULL);

        textfield = XtVaCreateManagedWidget("textfield",
					textFieldWidgetClass,
					text_caption,
					XtNmaximumSize, (XtArgVal)30,
					NULL);

        drawarea = XtVaCreateManagedWidget("drawarea",
					drawAreaWidgetClass,
					form,
					XtNheight, (XtArgVal) 40,
					XtNwidth, (XtArgVal) 60,
                                        XtNxRefWidget, (XtArgVal)controlarea,
					XtNxAddWidth, True,
  					NULL); 

        XtAddCallback(drawarea, XtNexposeCallback, ExposeCB, (XtPointer)NULL);
        XtAddCallback(drawarea, XtNresizeCallback, ResizeCB, (XtPointer)NULL);


 	scrolledwin = XtVaCreateManagedWidget("scrolledwin",
				        scrolledWindowWidgetClass,
					form,
					XtNviewWidth, (XtArgVal)200,
				 	XtNviewHeight,(XtArgVal)200,
                                        XtNyRefWidget, (XtArgVal)controlarea,
					XtNyAddHeight, (XtArgVal) True,
					XtNforceVerticalSB,(XtArgVal)True,
					NULL);

	textedit = XtVaCreateManagedWidget("textedit",
					textEditWidgetClass,
					scrolledwin,
				        XtNheight,(XtArgVal) 300,
					XtNwidth,(XtArgVal) 300,
					NULL);		

	
	XtRealizeWidget(toplevel);
	XtMainLoop();
}

/* 
  Expose Callback
*/

static void
ExposeCB(widget, closure, calldata)
Widget widget;
caddr_t	closure;
OlExposeCallbackStruct	*calldata;
{
	Dimension  width, height;
        static  GC   gc;
        static Boolean REGISTERED = False;
        static Boolean GOTGC = False;
	Window	win = XtWindow(widget);
	Display *display = XtDisplay(widget);

	XtVaGetValues(widget, XtNwidth,	&width,
			      XtNheight, &height,
			      NULL);

       	/*
	   If this is the first time realized, register 
           the draw_area as the drop site
        */

	if(XtIsRealized(widget) && ! REGISTERED) {
		OlDnDSiteRect	rect;

		rect.x = rect.y = 0;
		rect.width = (unsigned int)width;
		rect.height = (unsigned int)height;
		
		dropsiteID = OlDnDRegisterWidgetDropSite(drawarea,
				OlDnDSitePreviewEnterLeave,
	 			&rect,
				1, TriggerNotify, PreviewNotify,
				NULL);
		REGISTERED = TRUE;
       }
        /*
           If this is the first time 
           create a GC
        */ 
	
  	if(!GOTGC)
        {
		static String colorname = COLORNAME;
		Pixel	pixel;
		XGCValues values;
		XtGCMask  mask;
     	
                pixel = ConvertColorToPixel(widget,colorname);
 		mask = (XtGCMask) (GCForeground | GCLineWidth);
		values.foreground = pixel;
		values.line_width = 2;	
		gc = XtGetGC(widget,mask,&values);
                GOTGC = True;
        }

	XClearArea(display,win,0,0,width,height,False);
	XDrawRectangle(display,win,gc,0,0,width,height);
	XDrawLine(display,win,gc,0,0,width,height);
	XDrawLine(display,win,gc,width,0,0,height);	
}

static void
ResizeCB()
{
}

static Pixel
ConvertColorToPixel(widget,colorname)
Widget 	widget;
String  colorname;
{
 	XrmValue  src,dst;
	Pixel	color;
	
	src.size = strlen(colorname) + 1;
	src.addr = colorname;
	dst.size = strlen(colorname) + 1;
        dst.addr = (caddr_t) &color;

        if( !XtConvertAndStore(widget, XtRString, &src, XtRPixel, &dst))
		return(NULL);
	return(color);
}

static Boolean
TriggerNotify(wid,win,x,y,selection,timestamp,dropsite,operation, send_done,closure)
Widget  wid;
Window  win;
Position x,y;
Atom    selection;
Time    timestamp;
OlDnDDropSiteID  dropsite;
OlDnDTriggerOperation operation;
Boolean   send_done;
XtPointer closure;
{
	Dimension  width, height;
        static  GC   gc;
	Display *display = XtDisplay(wid);
	Pixel	pixel;
	XGCValues values;
	XtGCMask  mask;
     	
        pixel = ConvertColorToPixel(wid,"Red");
        mask = (XtGCMask) (GCForeground | GCLineWidth);
        values.foreground = pixel;
        values.line_width = 2;	
	gc = XtGetGC(wid,mask,&values);

	XtVaGetValues(drawarea, XtNwidth,	&width,
			      XtNheight, &height,
			      NULL);

	XClearArea(display,win,0,0,width,height,False);
	XClearArea(display,win,0,0,width,height,False);
	XDrawRectangle(display,win,gc,0,0,width,height);
	XDrawLine(display,win,gc,0,0,width,height);
	XDrawLine(display,win,gc,width,0,0,height);	
  

        XtGetSelectionValue(wid,selection,FILE_NAME, 
			FileSelectionCallback, send_done, timestamp); 
        XtGetSelectionValue(wid,selection,XA_STRING, 
			SelectionCallback, send_done, timestamp); 
}

static void
FileSelectionCallback(wid,client_data,selection,type,value,length,format)
Widget	wid;
XtPointer	client_data;
Atom	*selection;
Atom 	*type;
XtPointer	value;
unsigned long 	*length;
int	*format;
{
	char *str;
	if((*length) != 0)
        {
          XtVaGetValues(drawarea,
			XtNuserData,   &str,
			NULL);
        printf("File_name_atom \n");	
        str = (char *) malloc(sizeof(char) * strlen(value));
	strcpy(str,value);
	XtVaSetValues(textfield,
			XtNstring, (XtArgVal) str,
			NULL);
        free(str);
        }
        else {  
	XtVaSetValues(textfield,
			XtNstring, "",
			NULL);
        }

}	


static void
SelectionCallback(wid,client_data,selection,type,value,length,format)
Widget	wid;
XtPointer	client_data;
Atom	*selection;
Atom 	*type;
XtPointer	value;
unsigned long 	*length;
int	*format;
{
	char *str;
	printf("The length is %d \n", *length);
	if((*length) != 0)
        {
          XtVaGetValues(drawarea,
			XtNuserData,   &str,
			NULL);
        str = (char *) malloc(sizeof(char) * strlen(value));
	strcpy(str,value);
	XtVaSetValues(textedit,
			XtNsource, (XtArgVal) str,
			NULL);
	free(str);
        }
	
}


static Boolean
PreviewNotify(wid,win,x,y,eventtype,timestamp,drop_site,closure)
Widget  wid;
Window  win;
Position x,y;
int     eventtype;
Time    timestamp;
OlDnDDropSiteID	drop_site;
XtPointer closure;
{
	Dimension  width, height;
        static  GC   gc;
	Display *display = XtDisplay(wid);
	Pixel	pixel;
	XGCValues values;
	XtGCMask  mask;
     	
        pixel = ConvertColorToPixel(wid,"Blue");
        mask = (XtGCMask) (GCForeground | GCLineWidth);
        values.foreground = pixel;
        values.line_width = 2;	
	gc = XtGetGC(wid,mask,&values);

	XtVaGetValues(drawarea, XtNwidth,	&width,
			      XtNheight, &height,
			      NULL);

	if(eventtype == EnterNotify) {
		printf("Entering Drop Site\n");
		XClearArea(display,win,0,0,width,height,False);
		XDrawRectangle(display,win,gc,0,0,width,height);
		XDrawLine(display,win,gc,0,0,width,height);
		XDrawLine(display,win,gc,width,0,0,height);	
        }
	else if( eventtype == LeaveNotify) {
		printf("Leaving Drop Site\n");
	        pixel = ConvertColorToPixel(wid,"Red");
       	        mask = (XtGCMask) (GCForeground | GCLineWidth);
	        values.foreground = pixel;
		values.line_width = 2;	
		gc = XtGetGC(wid,mask,&values);
		XClearArea(display,win,0,0,width,height,False);
		XDrawRectangle(display,win,gc,0,0,width,height);
		XDrawLine(display,win,gc,0,0,width,height);
		XDrawLine(display,win,gc,width,0,0,height);	
       }
	else 
		printf("Unkown preview event\n");
}

