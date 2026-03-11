#include <X11/Intrinsic.h>
#include <X11/StringDefs.h>
#include <Xol/OpenLook.h>
#include <Xol/StaticText.h>
#include "libXs.h"

#define XtRVerlevel "Verlevel"
void xs_cvt_str_to_verlevel();
typedef enum {
    LEVEL1,
    LEVEL2,
    LEVEL3,
    LEVEL4,
} verlevel;

typedef struct {
   Pixel    fg, bg;
   float    delay;
   verlevel  verbose;
   Position x, y;
} ApplicationData, *ApplicationDataPtr;

static XtResource resources[] = {
  { XtNforeground, XtCForeground, XtRPixel, sizeof (Pixel),
    XtOffset(ApplicationDataPtr, fg), XtRString, "Black"    },
  { XtNbackground, XtCBackground, XtRPixel, sizeof (Pixel),
    XtOffset(ApplicationDataPtr, bg), XtRString, "White"    },
  { "delay", "Delay", XtRFloat, sizeof (float),
    XtOffset(ApplicationDataPtr, delay), XtRString,"2.5"    },
  { "verbose", "Verbose", XtRVerlevel, sizeof (verlevel),
    XtOffset(ApplicationDataPtr,verbose), XtRString, "LEVEL4"},
  { XtNx, XtCX, XtRPosition, sizeof (Position),
    XtOffset(ApplicationDataPtr, x), XtRImmediate, (XtPointer) 25     },
  { XtNy, XtCY, XtRPosition, sizeof (Position),
    XtOffset(ApplicationDataPtr, y), XtRImmediate, (XtPointer) 33     },
  };

static XrmOptionDescRec options[] = { 
 {"-verbose", "*verbose", XrmoptionSepArg, NULL},
 {"-delay",   "*delay",   XrmoptionSepArg, NULL}
};

Widget toplevel;

main(argc, argv)
    int   argc;
    char *argv[];
 {
  Widget          msg_widget;
  int n;
  Arg        wargs[1];
  void dcb();
  ApplicationData data;

  toplevel = OlInitialize(argv[0],"Rmtest5",options,XtNumber(options),&argc,argv);
  /*
   *   Add the string to float type-converter.
   */
  XtAddConverter(XtRString, XtRVerlevel, xs_cvt_str_to_verlevel,
                 NULL, 0);
  /*
   *  Retrieve the resources.
   */
  XtGetApplicationResources(toplevel, &data, resources, 
                            XtNumber(resources), NULL, 0);
  /*
   * Print the result.
   */
  printf("fg = %d, bg = %d, delay = %f, verbose = %d, x = %d, y = %d\n", 
         data.fg, data.bg, data.delay, data.verbose,data.x, data.y);
  n = 0;
  XtSetArg(wargs[n], XtNstring, (XtArgVal) "MESSAGE"); n++;
  msg_widget = XtCreateManagedWidget("staticText", 
                                     staticTextWidgetClass,
                                     toplevel, wargs, n);
  OlRegisterDynamicCallback(dcb, &data);
  XtRealizeWidget(toplevel);
  XtMainLoop();
 }

void dcb(datap)
XtPointer datap;
{
    ApplicationDataPtr data = (ApplicationDataPtr)datap;

    printf("in dynamic callback\n");
  XtGetApplicationResources(toplevel, data, resources, 
                            XtNumber(resources), NULL, 0);
  printf("fg = %d, bg = %d, delay = %f, verbose = %d, x = %d, y = %d\n", 
         data->fg, data->bg, data->delay, data->verbose,data->x, data->y);
}

void xs_cvt_str_to_verlevel(args, nargs, fromVal, toVal)
     XrmValue    *args;
     int         *nargs;
     XrmValue    *fromVal, *toVal;
{
  static verlevel result;
  /*
   * Make sure the number of args is correct.
   */
  if (*nargs != 0)
   XtWarning("String to verlevel conversion needs no arguments");
  /*
   * Convert the string in the fromVal to a verlevel pt.
   */
   if(!strcmp(fromVal->addr, "LEVEL1"))
    result =  LEVEL1;
   else if(!strcmp(fromVal->addr, "LEVEL2"))
    result =  LEVEL2;
   else if(!strcmp(fromVal->addr, "LEVEL3"))
    result =  LEVEL3;
   else if(!strcmp(fromVal->addr, "LEVEL4"))
    result =  LEVEL4;
   else {
     XtStringConversionWarning((char *) fromVal->addr, "Verlevel");
     return;
    }
    /*
     * Make the toVal point to the result.
     */
    toVal->size = sizeof (verlevel); 
    toVal->addr = (XtPointer) &result; 
}
