/******************************************************************************
 * coloredit.c: A simple color editor.
 *
 *         From:
 *                   The X Window System, 
 *            Programming and Applications with Xt
 *                   OPEN LOOK Edition
 *         by
 *              Douglas Young & John Pew
 *              Prentice Hall, 1991
 *
 *              Example described on pages: ??
 *
 *
 *  Copyright 1989 by Prentice Hall
 *  All Rights Reserved
 *
 * This code is based on the OPEN LOOK Intrinsics Toolkit (OLIT) and 
 * the X Window System
 *
 * Permission to use, copy, modify, and distribute this software for 
 * any purpose and without fee is hereby granted, provided that the above
 * copyright notice appear in all copies and that both the copyright notice
 * and this permission notice appear in supporting documentation.
 *
 * Prentice Hall and the authors disclaim all warranties with regard to 
 * this software, including all implied warranties of merchantability and 
 * fitness.
 * In no event shall Prentice Hall or the authors be liable for any special,
 * indirect or consequential damages or any damages whatsoever resulting from 
 * loss of use, data or profits, whether in an action of contract, negligence 
 * or other tortious action, arising out of or in connection with the use 
 * or performance of this software.
 *
 * OPEN LOOK is a trademark of UNIX System Laboratories.
 * X Window System is a trademark of the Massachusetts Institute of Technology
 ****************************************************************************/

#include "coloredit.h"

main(argc, argv)
  int    argc;
  char  *argv[];
{
  Widget    toplevel, sliders, form;
  Colormap  def_colormap;
  XColor    Colors[MAXCOLORS];
  int       i;
 /*
  * Initialize the Intrinsics and save pointer to the display.
  */
  toplevel = OlInitialize(argv[0], "Coloredit", NULL, 0,
                          &argc, argv);
  dpy = XtDisplay(toplevel);
  /*
   * Determine the number of colors to be edited.
   */
  ncolors = DisplayCells(dpy, DefaultScreen(dpy));
  if(ncolors > MAXCOLORS) ncolors = MAXCOLORS;
  /* 
   * Create a base Form widget to hold everything.
   */
  form = XtCreateManagedWidget("base",formWidgetClass, 
                               toplevel, NULL, 0);
  display_color = XtCreateManagedWidget("display", staticTextWidgetClass,
					form, NULL, 0);
  /* 
   * Create a grid of buttons, one for each 
   * color to be edited.
   */
  create_color_bar(form);
  /*
   * Create a Form widget containing three Sliders,
   * and three StaticTexts, one for each color component.
   */
  sliders = XtCreateManagedWidget("sliderpanel", 
                                  formWidgetClass, 
                                  form, NULL, 0);
  red_text     = make_text("redtext", sliders);
  red_slider   = make_slider("red", sliders, 
                             red_slider_moved);
  green_text   = make_text("greentext", sliders);
  green_slider = make_slider("green", sliders, 
                             green_slider_moved);
  blue_text    = make_text("bluetext", sliders);
  blue_slider  = make_slider("blue",  sliders,
                             blue_slider_moved);
  /*
   * Get the ID of the default colormap.
   */
  def_colormap = DefaultColormap(dpy, DefaultScreen(dpy));
  for( i = 0; i < ncolors; i++ ) {
    Colors[i].pixel = i;
    Colors[i].flags = DoRed|DoGreen|DoBlue;
  }
  XQueryColors(dpy, def_colormap, Colors, ncolors);
  my_colormap = XCreateColormap(dpy, DefaultRootWindow(dpy), 
                       DefaultVisual(dpy, DefaultScreen(dpy)),
                       AllocAll);
  XStoreColors(dpy, my_colormap, Colors, ncolors);
  /*
   * Initialize the pixel member of the global color struct
   * To the first editable color cell.
   */
  current_color.pixel = 0;

  XtRealizeWidget(toplevel);

  XSetWindowColormap(dpy, XtWindow(toplevel), my_colormap);

  XtMainLoop();
}

Widget
make_slider(name, parent, callback) 
  char  *name;
  Widget parent;
  void (*callback)();
{
  Widget  w;
  int     n;
  Arg     wargs[10];
  /*
   * Create a Slider widget.
   */
  n = 0;
  XtSetArg(wargs[n], XtNsliderMin, 0); n++;
  XtSetArg(wargs[n], XtNsliderMax, 65535); n++;

  w = XtVaCreateManagedWidget(name, sliderWidgetClass, parent, 
		    XtNsliderMin, (XtArgVal) 0,
		    XtNsliderMax, (XtArgVal) 65535,
		    XtVaTypedArg, XtNbackground, XtRString,
		    name, strlen(name)+1,
		    NULL);
  /*
   * Add callbacks to be invoked when the slider moves.
   */
  XtAddCallback(w, XtNsliderMoved, callback,NULL);

  return (w);
}

Widget
make_text(name, parent) 
  char  *name;
  Widget parent;
{
  Widget  w;
  int     n;
  Arg     wargs[10];
  /*
   * Create a StaticText widget.
   */
  n = 0;
  XtSetArg(wargs[n], XtNstring, "0"); n++;
  w = XtCreateManagedWidget(name, staticTextWidgetClass, 
                            parent, wargs, n);
  return (w);
}

Widget
create_color_bar(parent)
  Widget parent;
{
  Widget      panel;
  WidgetList  colors;
  int         i, n;
  char        name[10];
  Arg         wargs[10];
  colors = (WidgetList) XtMalloc( DISPLAYCOUNT * sizeof(Widget));
  
  /*
   * Create the ControlArea manager to hold all 
   * color buttons.
   */
  n = 0;
  panel = XtCreateManagedWidget("colorpanel",
                                controlAreaWidgetClass,
                                parent, wargs, n);
  /* 
   * Create DISPLAYCOUNT widgets. Use the relative color 
   * cell number as the name of each color. Add an
   * event handler for each cell with the color 
   * index as client_data.
   */
  for(i=0;i<DISPLAYCOUNT;i++){
    n = 0;
    XtSetArg(wargs[n], XtNbackground, i); n++;
    sprintf(name,"%d",i);
    XtSetArg(wargs[n], XtNlabel, ""); n++; 
    XtSetArg(wargs[n], XtNheight, 20); n++; 
    XtSetArg(wargs[n], XtNwidth, 20); n++; 
    XtSetArg(wargs[n], XtNrecomputeSize, FALSE); n++; 
    colors[i] = XtCreateWidget(name, rectButtonWidgetClass, 
                               panel, wargs, n);
    /*XtAddEventHandler(colors[i], ButtonPressMask, False,
                      set_current_color, i);*/
    XtAddCallback(colors[i], XtNselect, set_current_color, i);
  }
  XtManageChildren(colors, DISPLAYCOUNT);
  
  return panel;
}

void
red_slider_moved(w, client_data, call_data)
  Widget   w;
  XtPointer client_data;
  XtPointer call_data;
{
  /*
   * Set the red color components of  the global 
   * current_color structure.
   */
  current_color.red = *(int *)call_data;
  /*
   * Update the digital rgb display and the current 
   * color label.
   */
  update_color(red_text, current_color.red);
}

void
blue_slider_moved(w, client_data, call_data)
  Widget   w;
  XtPointer client_data;
  XtPointer call_data;
{
  /*
   * Set the blue color components of  the global 
   * current_color structure.
   */
  current_color.blue = *(int *)call_data;
  /*
   * Update the digital rgb display and the current 
   * color label.
   */
  update_color(blue_text, current_color.blue);
}

void
green_slider_moved(w, client_data, call_data)
  Widget   w;
  XtPointer client_data;
  XtPointer call_data;
{
  /*
   * Set the green color components of  the global 
   * current_color structure.
   */
  current_color.green =  *(int *)call_data;
  /*
   * Update the digital rgb display and the current 
   * color label.
   */
  update_color(green_text, current_color.green);
}

update_color(w,color)
  Widget w;
  unsigned short color;
{
  Arg  wargs[1];
  char str[25];

  /*
   * Update the digital display.
   */
  xs_wprintf(w, "%d", color);
  /*
   * Update the current color.
   */
  XStoreColor(dpy, my_colormap, &current_color); 
}

/*void
set_current_color(w, number, event)
  Widget   w;
  int      number;
  XEvent  *event;*/
void
set_current_color(w, client_data, call_data)
  Widget w;
  XtPointer client_data;
  XtPointer call_data;
{
  Arg wargs[10];
  static Widget lastset = NULL;
  int number = (int)client_data;
  current_color.flags = DoRed | DoGreen | DoBlue;
  /*
   * Get the current color components of the selected button.
   */
  current_color.pixel = number;
  XQueryColor(dpy, my_colormap, &current_color);
  /*
   * Use each color component to as the new 
   * position of the corresponding slider.
   */
  XtSetArg(wargs[0], XtNsliderValue, current_color.red);
  XtSetValues(red_slider, wargs, 1);

  XtSetArg(wargs[0], XtNsliderValue, current_color.green);
  XtSetValues(green_slider, wargs, 1);

  XtSetArg(wargs[0], XtNsliderValue, current_color.blue);
  XtSetValues(blue_slider, wargs, 1);
  update_color(red_text, current_color.red);
  update_color(green_text, current_color.green);
  update_color(blue_text, current_color.blue);
  /*XtVaSetValues(w, XtNset, FALSE, NULL);*/
  if(lastset)
    XtVaSetValues(lastset, XtNset, FALSE, NULL);
  lastset = w;
  XtVaSetValues(display_color, XtNbackground, number, NULL);

}
