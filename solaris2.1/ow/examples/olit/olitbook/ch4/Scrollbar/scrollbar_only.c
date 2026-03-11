/**********************************************************
 * abbrevmenubutton.c: Test the AbbrevMenuButton widget.
 **********************************************************/
#include <X11/Intrinsic.h>
#include <X11/StringDefs.h>
#include <Xol/OpenLook.h>
#include <Xol/ControlAre.h>
#include <Xol/OblongButt.h>
#include <Xol/Scrollbar.h>

main(argc, argv)
int     argc;
char   *argv[];
{
  Widget  toplevel, control, scrollbar, menu_pane,
          oblong[5];
  int i, n;
  Arg wargs[2];

  /*
   * Initialize Intrinsics
   */
  toplevel = OlInitialize(argv[0],"Scrollbar",NULL,0,&argc,argv);
  /*
   * Create the control area widget.
   */
  n = 0;
  control = XtCreateManagedWidget("control", 
				  controlAreaWidgetClass, 
                                  toplevel, wargs, n);
  /*
   * Create scrollbar widget.
   */
  n = 0;
  scrollbar = XtCreateManagedWidget("Scrollbar", 
				     scrollbarWidgetClass,
                                     control, wargs, n);
  /*
   * Realize all widgets and enter the event loop.
   */
  XtRealizeWidget(toplevel);
  XtMainLoop();
}
