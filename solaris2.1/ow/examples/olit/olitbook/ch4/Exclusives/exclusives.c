/**********************************************************
 * abbrev.c: Demonstrate the AbbrevMenuButton widget.
 **********************************************************/
#include <X11/Intrinsic.h>
#include <X11/StringDefs.h>
#include <Xol/OpenLook.h>
#include <Xol/ControlAre.h>
#include <Xol/MenuButton.h>
#include <Xol/AbbrevMenu.h>
#include <Xol/OblongButt.h>
#include <Xol/StaticText.h>

char *co_name[]    = { "Mexico", "US", "Canada" };
char *mexico[]     = { "BajaNorte", "BajaSur", "General" };
char *us[]         = { "Eastern", "Central", "Mountain",
                       "Pacific" };
char *canada[]     = { "Newfoundland", "Atlantic", "Eastern", 
                       "Central", "Mountain", "Pacific" };
char **countries[] = { mexico, us, canada };
int country_count[]= { 3, 4, 6 };
Widget preview;

main(argc, argv)
int     argc;
char   *argv[];
{
  Widget  toplevel, con, abbrevmb, main_mp, gmtbutton,
          mbuttons[3], country_mp[3], buttons[3][6], label;
  int i, j, n;
  Arg wargs[2];
  Widget addMB(), addOB();
  void menuCB();

  toplevel = OlInitialize(argv[0], "Abbrev", NULL, 0, &argc, argv);
  con = XtCreateManagedWidget("control", controlAreaWidgetClass, 
                              toplevel, NULL, 0);
  /*
   * Create statictext widget.
   */
  n = 0;
  XtSetArg(wargs[n], XtNstring, "Time Zone:"); n++;
  label = XtCreateManagedWidget("TZ", staticTextWidgetClass,
                                con, wargs, n);
  /*
   * Create AbbrevMenuButton widget.
   */
  abbrevmb = XtCreateManagedWidget("file", 
                                   abbrevMenuButtonWidgetClass,
                                   con, NULL, 0);
  n = 0;
  XtSetArg(wargs[n], XtNmenuPane, &main_mp); n++;
  XtGetValues(abbrevmb, wargs, n);
  /*
   * Create the statictext widget that will act as preview widget
   */
  n = 0;
  XtSetArg(wargs[n], XtNstring, "BajaNorte"); n++;
  preview = XtCreateManagedWidget("prev", staticTextWidgetClass,
                                  con, wargs, n);
  n = 0;
  XtSetArg(wargs[n], XtNpreviewWidget, preview); n++;
  XtSetValues(abbrevmb, wargs, n);
  /*
   * Create menubutton widget.
   */
  gmtbutton = addOB(main_mp, "GMT");
  XtAddCallback(gmtbutton, XtNselect, menuCB, "GMT");
  for(i=0;i<3;i++) {
    mbuttons[i] = addMB(main_mp, co_name[i], &country_mp[i]);
    for(j=0;j<country_count[i];j++) {
      buttons[i][j] = addOB(country_mp[i], countries[i][j]);
      XtAddCallback(buttons[i][j], XtNselect, menuCB,
                    countries[i][j]);
    }
  }
  /*
   * Realize all widgets and enter the event loop.
   */
  XtRealizeWidget(toplevel);
  XtMainLoop();
}

Widget
addMB(parent, name, newmenupane)
  Widget parent;
  char *name;
  Widget *newmenupane;
{
  int n;
  Arg wargs[2];
  Widget newwid;

  newwid = XtCreateManagedWidget(name, menuButtonWidgetClass,
                                 parent, wargs, 0);
  n = 0;
  XtSetArg(wargs[n], XtNmenuPane, newmenupane); n++;
  XtGetValues(newwid, wargs, n);
  return(newwid);
}

Widget
addOB(parent, name)
  Widget parent;
  char *name;
{
  int n;
  Widget newwid;

  newwid = XtCreateManagedWidget(name, oblongButtonWidgetClass,
                                 parent, NULL, 0);
  return(newwid);
}

void
menuCB(w, client_data, call_data)
  Widget w;
  XtPointer client_data, call_data;
{
  Arg warg[1];
 
  XtSetArg(warg[0], XtNstring, client_data);
  XtSetValues(preview, warg, 1);
}
