#include <X11/Intrinsic.h>
#include <X11/StringDefs.h>
#include <Xol/OpenLook.h>
#include <Xol/StaticText.h>
#include "libXs.h"

typedef struct {
   Pixel    fg, bg;
   float    delay;
   Boolean  verbose;
   Position x, y;
} ApplicationData, *ApplicationDataPtr;

static XtResource resources[] = {
{ XtNforeground, XtCForeground, XtRPixel, sizeof (Pixel),
  XtOffset(ApplicationDataPtr, fg), XtRString, "Black"     },
{ XtNbackground, XtCBackground, XtRPixel, sizeof (Pixel),
  XtOffset(ApplicationDataPtr, bg), XtRString, "White"     },
{ "delay", "Delay", XtRInt, sizeof (int),
  XtOffset(ApplicationDataPtr, delay),
  XtRImmediate, (XtPointer) 2},
{ "verbose", "Verbose", XtRBoolean, sizeof (Boolean),
  XtOffset(ApplicationDataPtr, verbose), XtRString, "FALSE"},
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

  toplevel = OlInitialize(argv[0],"Rmtest6",options,XtNumber(options),&argc,argv);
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
  OlRegisterDynamicCallback(dcb, &data);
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
