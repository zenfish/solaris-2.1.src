/*****************************************************************************
 * gauge.c: Demonstrate the Gauge widget.
 *
 *         From:
 *                   The X Window System, 
 *            Programming and Applications with Xt
 *                   OPEN LOOK Edition
 *         by
 *              Douglas Young & John Pew
 *              Prentice Hall, 1991
 *
 *              Example described on pages: 
 *
 *
 *  Copyright 1991 by Prentice Hall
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

#include <X11/Intrinsic.h>
#include <X11/StringDefs.h>
#include <Xol/OpenLook.h>
#include <Xol/ControlAre.h>
#include <Xol/Slider.h>
#include <Xol/Gauge.h>

main(argc, argv)
  int argc;
  char *argv[];
{
  void       slider_callback();
  Widget     toplevel, con, slider, gauge;

  toplevel = OlInitialize(argv[0], "Gauge", NULL, 0, 
			  (Cardinal *)&argc, argv);
  con = XtCreateManagedWidget("control", controlAreaWidgetClass,
                              toplevel, NULL, 0);
  /*
   * Create a slider and a gauge widget
   */
  slider = XtCreateManagedWidget("slider", sliderWidgetClass,
                                 con, NULL, 0);
  gauge = XtCreateManagedWidget("gauge", gaugeWidgetClass,
                                con, NULL, 0);
  XtAddCallback(slider, XtNsliderMoved, slider_callback, gauge);

  XtRealizeWidget(toplevel);
  XtMainLoop();
}

void
slider_callback(w, client_data, call_data)
  Widget w;
  XtPointer client_data, call_data;
{
  int     celsius, fahrenheit;
  Widget  gauge = (Widget)client_data;

  celsius = *(int *)call_data;
  fahrenheit = celsius * 9 / 5 + 32;
  OlSetGaugeValue(gauge, fahrenheit);
}
