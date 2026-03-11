#pragma ident  "@(#)table.widgets.c	1.5 91/10/10 lib/Xol SMI"
/*
 *      Copyright (C) 1990, 1991 Sun Microsystems, Inc
 *                 All rights reserved.
 *       Notice of copyright on this source code 
 *       product does not indicate publication. 
 *
 * RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by 
 * the U.S. Government is subject to restrictions as set forth 
 * in subparagraph (c)(1)(ii) of the Rights in Technical Data
 * and Computer Software Clause at DFARS 252.227-7013 (Oct. 1988) 
 * and FAR 52.227-19 (c) (June 1987).
 * 
 *   Sun Microsystems, Inc., 2550 Garcia Avenue,
 *   Mountain View, California 94043.
 */ 

/**********************************************************************
 *
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 *
 * table.widgets.c:  module for creating example widgets within each
 *		     widget table entry.
 *
 **********************************************************************/

/* WARNING: this code is not yet documented....*/


#include "table.h"
#include "widgethelp.h"

#include "canvas.bitmap"
#include "flatmsg.bitmap"

extern XFontStruct *font[NUMFONTS];
extern depth, color;

static int need_stub_gc = TRUE;


extern Pixmap pixmaps[4];/* array of pixmaps used for tiles when 
				run on non-colordisplays */
extern Pixel colors[NCOLORS];


extern TableEntry p_table[NUMENTRIES];

extern int entry_width, entry_height, button_height;

static unsigned char t_string[] = "Welcome to the OpenLook\nIntrinsics Toolkit.\nFrom here you can view\n all the widgets.";
static unsigned char st_string[] = "I cannot be edited.\nBut Go ahead and\ntry...Make my day!";


/************************************************
 * Datastructures for Flat widget implementation
 ************************************************/

typedef struct {
	XtArgVal label;
	XtArgVal background;
} FlatNonExclusives;

String
nonexc_fields[] = { XtNlabel, XtNbackground };

typedef struct {
	XtArgVal label;
	XtArgVal background;
} FlatExclusives;

String
exc_fields[] = { XtNlabel, XtNbackground };


typedef struct {
	XtArgVal label;
} FlatCheckBox;


String
chk_fields[] = { XtNlabel };

static FlatExclusives exc_items[4];
static FlatNonExclusives nonexc_items[3];
static FlatCheckBox chk_items[2];

/**********************************************
 *	Private procedures
**********************************************/

static void 	opupCB1(Widget w,XtPointer clientData,XtPointer callData);
static void	abbrevCB(Widget w, XtPointer clientData, XtPointer callData);
static void	leMenuCB(Widget w, XtPointer clientData, XtPointer callData);
static void	daResizeCB(Widget widget, caddr_t closure, OlDrawAreaCallbackStruct *calldata);
static void	daExposeCB(Widget widget, caddr_t closure, OlDrawAreaCallbackStruct *calldata);
void	DrawOnStub(Widget widget, XEvent *xevent, Region region);


/******************************************
 * popupCB1: pops up popupWindow
 ******************************************/
static void popupCB1(Widget w,XtPointer clientData,XtPointer callData)
{
	XtPopup(clientData,XtGrabNone);
}

/*********************************************
 * abbrevCB: Changes "current" widget to
 * display value selected off abbreviated
 * menu button's menu.
 ********************************************/
static void abbrevCB(Widget w, XtPointer clientData, XtPointer callData)
{
	Arg arg0;
	Widget currentselection = (Widget) clientData;
	char *current;

	XtSetArg(arg0, XtNlabel, &current);
	XtGetValues(w, &arg0, 1);

	XtSetArg(arg0, XtNstring, current);
	XtSetValues(currentselection, &arg0, 1);

}

/* For MenuShell */

char * comment[] = {"with Meatballs?","Good choice.","White or Red Sauce?",
			"Don't like Italian?"};

/*********************************************
 * leMenuCB: 
 ********************************************/
static void leMenuCB(Widget w, XtPointer clientData, XtPointer callData)
{
	int index = (int)clientData;
	Widget msg;

	XtVaGetValues(w,
			XtNuserData,	&msg,
			NULL);

	XtVaSetValues(msg,
			XtNstring,	(XtArgVal)comment[index],
			NULL);
}


/*
 * Define some Data for Gauge widget implementation
 */

/* Gauge Widget's State: */
#define OFF	0	
#define ON	1


int current_value = 0;  /* Keep track of Gauge's Current sliderValue */
int state = ON;		/* Keep track of Gauge's state */
XtIntervalId timerID;	/* Used to ADd/Remove Gauge's timer proc     */

#define	INTERVAL	500 /* Interval used to call Gauge timer routine */


/*************************************************************
 * moveGauge:  This is a timer proc which increases the value
 * of the Gauge widget (so that it appears to move constantly.
 *************************************************************/
void
moveGauge(Widget w,XtIntervalId id)
{
	if (current_value < 100)
		current_value = current_value + 2;
	else
		current_value = 0;

	XtVaSetValues(w,
			XtNsliderValue,(XtArgVal)current_value,
			NULL);

	timerID = XtAddTimeOut(INTERVAL, (XtTimerCallbackProc)moveGauge, w);
} 

/*************************************************************
 * toggleMode: Callback called when popupmenu item is
 *		selected to toggle the mode of the Gauge...
 *************************************************************/
void
toggleMode(Widget w, XtPointer clientData,XtPointer callData)
{
	if (state == ON) {
		XtRemoveTimeOut(timerID);
		state = OFF;
		XtVaSetValues(w,
				XtNlabel,	(XtArgVal)"Start",
				NULL);
	}
	else {
		state = ON;
		timerID = XtAddTimeOut(INTERVAL, 
				(XtTimerCallbackProc)moveGauge, clientData);
		XtVaSetValues(w,
				XtNlabel,	(XtArgVal)"Stop",
				NULL);
	}

}	
/*******************************************************************/

/* For ScrollingList */
static OlListToken	(*ListAddItem)();
static void 		(*ListTouchItem)();
static void		(*ListViewItem)();

/********************************************************************
 * makeCurrentCB:  Callback called when the user selects one of the
 *		   items in the ScrollingList.  Note it is UP TO THE
 *		   application to make the item appear "current"
 *		   (indented) by setting the attr field in the 
 *		   OlListItem structure to be OL_LIST_ATTR_CURRENT.
 *		   as well as making the previously selected item
 *		   no longer appear selected.
 *******************************************************************/
void
makeCurrentCB(Widget w, XtPointer clientData, XtPointer callData)
{
	OlListItem* new_item = OlListItemPointer((OlListToken)callData);
	OlListItem* prev_item;
	OlListToken token = (OlListToken) callData;
	static OlListToken selectedtoken;

	if (selectedtoken != token)
		{	
		/*
		* Mark the item as selected or current by setting a bit
		* in its attribute field.  Notify the widget that we have
		* touched an item.
		*/
		new_item->attr |= OL_LIST_ATTR_CURRENT;
		(*ListTouchItem)(w, token);
	
		(*ListViewItem)(w, token);

		/*
		 * If there was a previously selected item, unselect by
		 * clearing the CURRENT attribute bit.   Again, since we have
		 * modified an item, we must notify the widget.
		 */		
		if (selectedtoken != 0)
			{
			prev_item = OlListItemPointer(selectedtoken);
			prev_item->attr &= ~OL_LIST_ATTR_CURRENT;
			(*ListTouchItem)(w, selectedtoken);
			}
		/*
		 * Keep track of currently selected item in list
		 */
		selectedtoken = token;
		}
}
/***************************************************************************/	


		
/* For Menubutton */
static char *mb_choicestring[] = {" 8","10","12","14","18","24" };

#define FIND_MENUBUTTON_PART(w) &(((MenuButtonWidget)(w))->menubutton)


/* For ControlArea */
static char *ca_caption_label[] = {"Product:","UI-Type:"};
static char *ca_textfield_string[] = {"MoneyMaker", "OPEN LOOK"};

/* For ScrollingList */
static 	char *sl_liststring[] = { "Easter", "July4th", "LaborDay", "Halloween",
	"T-giving", "Hanakuh","Christmas","NewYears" };
static char sl_mnemonic[] = {'E','J','L','H','T','a','C','N'};


int ReadyToDraw;


/****************************************************************************
 * CreateExampleWidgets: routine which sequentially creates the
 * example widget implementations shown within each table entry.
 * INdividual Help text is registered with each widget.
 ****************************************************************************/	
void
CreateExampleWidgets(void)
{
	Arg arg[24];
	Widget 	bb_textfield, 
		ca_caption[2], ca_textfield[2],
		button,shell, rt_text[3], 
		f_text[3], 
		sw_stub, 
		ne_rectbutton[2], 
		e_rectbutton[2], 
		fp_textfield, fp_stub, 
		f_child[3],
		pws_button,pws_ca[2], pws_footer, pws_caption, pws_errortext, 
		pws_textfield, pws_buttons[2],
		ns_button,  ns_okaybutton, ns_textarea, ns_controlarea, 
		ns_parent,
		ms_menupane, ms_statictext, ms_menubutton[4], ms_comment, 
		amb_menupane, amb_preview,
	        mb_menupane, mb_exclusive, 
		mb_choice[XtNumber(mb_choicestring)],mb_menu,
		sw_vscrollbar, sw_hscrollbar, 
		sbar,
		g_menu, g_menupane, g_toggle,
		child;

	OlListItem *sl_listitem;
	int n, reset, i, j[4];
	int xoffset, yoffset;
	int max_hgt, widget_hgt, widget_wth;

	/* 
	 * Since the info button takes up height in the entry, calculate the
	 * height available to hold the widget example.
	 */
	max_hgt = entry_height - button_height;


	/************************************************************
	 * Create BulletinBoard Example.
	 ************************************************************/

	widget_hgt = 60;
	widget_wth = 94;

	p_table[C_BULLETINBOARD].widget = XtVaCreateManagedWidget(
				"constraintexample",
				bulletinBoardWidgetClass,
				p_table[C_BULLETINBOARD].entry,
				XtNx, (XtArgVal) (entry_width - widget_wth)/2,
				XtNy, (XtArgVal) (max_hgt - widget_hgt)/2,
				XtNborderWidth,	(XtArgVal) 1,
				XtNlayout, 	(XtArgVal) OL_IGNORE,
				XtNwidth,  	(XtArgVal) widget_wth,
				XtNheight, 	(XtArgVal) widget_hgt,
				NULL);

	if (color)
		XtVaSetValues(p_table[C_BULLETINBOARD].widget,
				XtNbackground, (XtArgVal)colors[BACKGROUND],
				NULL);

	bb_textfield = XtVaCreateManagedWidget("constraintchild",
				textFieldWidgetClass,
				p_table[C_BULLETINBOARD].widget,
				XtNborderWidth, 	(XtArgVal) 1,
				XtNmaximumSize, 	(XtArgVal)8,
				XtNstring, 		(XtArgVal)" Pin Me",
				XtNfont, 		(XtArgVal)font[SIZE10],
				NULL);

	if (color)
		XtVaSetValues(bb_textfield,
				XtNbackground, (XtArgVal)colors[CONSTCHILD],
				NULL); 

	OlRegisterHelp(OL_WIDGET_HELP, 
				(XtPointer)(p_table[C_BULLETINBOARD].widget), 
				"Example BulletinBoard", 
				OL_STRING_SOURCE, 
				bulletinboardhelp);



	/************************************************************
	 * Create ControlArea Widget Example
	 ***********************************************************/

	p_table[C_CONTROLAREA].widget = XtVaCreateManagedWidget(
					"constraintexample", 
					controlAreaWidgetClass,
					p_table[C_CONTROLAREA].entry,
					XtNborderWidth,	(XtArgVal) 1,
					XtNlayoutType, 	(XtArgVal)OL_FIXEDCOLS,
					XtNalignCaptions,(XtArgVal) True,
					XtNvSpace, 	(XtArgVal)0,
					XtNx,(XtArgVal) (entry_width - 130)/2,
					XtNy,(XtArgVal) (max_hgt - 40)/2 + 4,
					NULL);

	if (color)
		XtVaSetValues(p_table[C_CONTROLAREA].widget,
				XtNbackground, (XtArgVal)colors[BACKGROUND],
				NULL);


	for (i = 0; i < XtNumber(ca_caption_label); i++){

		ca_caption[i] = XtVaCreateManagedWidget("constraintchild",
					captionWidgetClass,
					p_table[C_CONTROLAREA].widget, 
					XtNborderWidth,	(XtArgVal)0,
					XtNfont,	(XtArgVal)font[SIZE10],
					XtNlabel,(XtArgVal)ca_caption_label[i],
					NULL);

		ca_textfield[i] = XtVaCreateManagedWidget("constraintchild",
				textFieldWidgetClass,
				ca_caption[i], 
				XtNborderWidth,	(XtArgVal)0,
				XtNfont, 	(XtArgVal)font[SIZE10],
				XtNstring,(XtArgVal)ca_textfield_string[i],
				XtNmaximumSize,	(XtArgVal)10,
				NULL);

		if (color){
			XtVaSetValues(ca_caption[i],
				XtNbackground, (XtArgVal)colors[BACKGROUND],
				NULL);
			XtVaSetValues(ca_textfield[i],
				XtNbackground, (XtArgVal)colors[BACKGROUND],
				NULL);
		}
	}


	OlRegisterHelp(OL_WIDGET_HELP,
				(XtPointer)(p_table[C_CONTROLAREA].widget), 
				"Example ControlArea", 
				OL_STRING_SOURCE, 
				controlareahelp);

	/*************************************************************
 	 * Create RubberTile Widget Example 
	 *************************************************************/

	button = XtVaCreateManagedWidget("shellbutton", 
				oblongButtonWidgetClass,
				p_table[C_RUBBERTILE].entry,
				XtNx, 		(XtArgVal)2,
				XtNy, 		(XtArgVal)36,
				XtNlabel, 	(XtArgVal)"PopUp RubberTile..",
				NULL);


	shell = XtVaCreatePopupShell("Stretch Me....",
				transientShellWidgetClass,
				button,
				XtNwinType,	(XtArgVal)OL_WT_CMD,
				XtNresizeCorners, (XtArgVal)True,
				XtNpushpin, 	(XtArgVal)OL_OUT,
				XtNx, 		(XtArgVal)(2 * entry_width) + 3,
				XtNy, 		(XtArgVal)entry_height + 3,
				NULL);

	p_table[C_RUBBERTILE].widget = XtVaCreateManagedWidget(
				"constraintexample",
				rubberTileWidgetClass,
				shell,
				XtNorientation,	(XtArgVal)OL_VERTICAL,
				NULL);

	rt_text[0] = XtVaCreateManagedWidget("constchild",
			staticTextWidgetClass,
			p_table[C_RUBBERTILE].widget,
			XtNweight,	(XtArgVal)1,
			XtNstring,	(XtArgVal)"I Absorb 1/6 height changes",
			XtNgravity,	(XtArgVal)CenterGravity,
			XtNborderWidth,	(XtArgVal)1,
			NULL);
	rt_text[1] = XtVaCreateManagedWidget("constchild",
			staticTextWidgetClass,
			p_table[C_RUBBERTILE].widget,
			XtNweight,	(XtArgVal)2,
			XtNstring,	(XtArgVal)"I get 1/3 height changes",
			XtNgravity,	(XtArgVal)CenterGravity,
			XtNborderWidth,	(XtArgVal)1,
			NULL);

	rt_text[2] = XtVaCreateManagedWidget("constchild",
			staticTextWidgetClass,
			p_table[C_RUBBERTILE].widget,
			XtNweight,	(XtArgVal)3,
			XtNstring,	(XtArgVal)"I Get 1/2 height changes",
			XtNgravity,	(XtArgVal)CenterGravity,
			XtNborderWidth,	(XtArgVal)1,
			NULL);

	if (color){
		XtVaSetValues(button,
				XtNbackground, (XtArgVal)colors[CONSTRAINT],
				NULL);
		XtVaSetValues(rt_text[0],
				XtNbackground, (XtArgVal)colors[CONSTCHILD],
				NULL);
		XtVaSetValues(rt_text[1],
				XtNbackground, (XtArgVal)colors[SHELLBUTTON],
				NULL);
		XtVaSetValues(rt_text[2],
				XtNbackground, (XtArgVal)colors[SHELL],
				NULL);
	}

	/* 
   	 * Add callback to popup button now that we have popupshell widget ID. 
	*/
	XtAddCallback(button, XtNselect, popupCB1, shell);


	




	/************************************************************
	 * Create Form Widget Example
	 ***********************************************************/

	button = XtVaCreateManagedWidget("shellbutton", 
				oblongButtonWidgetClass,
				p_table[C_FORM].entry,
				XtNx, 		(XtArgVal)18,
				XtNy, 		(XtArgVal)36,
				XtNlabel, 	(XtArgVal)"PopUp Form..",
				NULL);


	shell = XtVaCreatePopupShell("Stretch Me....",
				transientShellWidgetClass,
				button,
				XtNwinType,	(XtArgVal)OL_WT_CMD,
				XtNresizeCorners, (XtArgVal)True,
				XtNpushpin, 	(XtArgVal)OL_OUT,
				XtNx, 		(XtArgVal)(2 * entry_width) + 3,
				XtNy, 		(XtArgVal)entry_height + 3,
				NULL);

	p_table[C_FORM].widget = XtVaCreateManagedWidget("constraintexample",
					formWidgetClass,
					shell,
					NULL);

	f_text[0] = XtVaCreateManagedWidget("constchild",
				staticTextWidgetClass,
				p_table[C_FORM].widget,
				XtNstring,	(XtArgVal)"I Span The Top",
				XtNgravity,	(XtArgVal)CenterGravity,
				XtNborderWidth,	(XtArgVal)1,
				XtNxAttachRight,(XtArgVal)True,
				XtNxResizable,	(XtArgVal)True,
				XtNyResizable,	(XtArgVal)True,
				XtNrecomputeSize,(XtArgVal)True,
				XtNxVaryOffset,	(XtArgVal)False,
				XtNyVaryOffset,	(XtArgVal)False,
				NULL);

	f_text[1] = XtVaCreateManagedWidget("constchild",
				staticTextWidgetClass,
				p_table[C_FORM].widget,
				XtNstring,	(XtArgVal)"I sit on LowerLeft",
				XtNgravity,	(XtArgVal)CenterGravity,
				XtNborderWidth,	(XtArgVal)1,
				XtNyRefWidget,	(XtArgVal)f_text[0],
				XtNyAddHeight,	(XtArgVal)True,
				XtNyAttachBottom,(XtArgVal)True,
				XtNyResizable,	(XtArgVal)True,
				XtNyVaryOffset,	(XtArgVal)False,
				XtNxVaryOffset,	(XtArgVal)False,
				XtNxResizable,	(XtArgVal)True,
				XtNyResizable,	(XtArgVal)True,
				XtNrecomputeSize,(XtArgVal)True,
				NULL);

	f_text[2] = XtVaCreateManagedWidget("constchild",
				staticTextWidgetClass,
				p_table[C_FORM].widget,
				XtNstring,	(XtArgVal)"I span LowerRight",
				XtNgravity,	(XtArgVal)CenterGravity,
				XtNborderWidth,	(XtArgVal)1,
				XtNyRefWidget,	(XtArgVal)f_text[0],
				XtNyAddHeight,	(XtArgVal)True,
				XtNyAttachBottom,(XtArgVal)True,
				XtNyResizable,	(XtArgVal)True,
				XtNyVaryOffset,	(XtArgVal)False,
				XtNxRefWidget,	(XtArgVal)f_text[1],
				XtNxAddWidth,	(XtArgVal)True,
				XtNxAttachRight,(XtArgVal)True,
				XtNxResizable,	(XtArgVal)True,
				XtNxVaryOffset,	(XtArgVal)False,
				XtNrecomputeSize,(XtArgVal)True,
				NULL);

	if (color){
		XtVaSetValues(button,
				XtNbackground, (XtArgVal)colors[CONSTRAINT],
				NULL);
		XtVaSetValues(f_text[0],
				XtNbackground, (XtArgVal)colors[CONSTCHILD],
				NULL);
		XtVaSetValues(f_text[1],
				XtNbackground, (XtArgVal)colors[SHELLBUTTON],
				NULL);
		XtVaSetValues(f_text[2],
				XtNbackground, (XtArgVal)colors[SHELL],
				NULL);
	}

	/* 
   	 * Add callback to popup button now that we have popupshell widget ID. 
	*/
	XtAddCallback(button, XtNselect, popupCB1, shell);




	OlRegisterHelp(OL_WIDGET_HELP, 
				(XtPointer)(p_table[C_FORM].widget), 
				"Example Form", 
				OL_STRING_SOURCE, 
				formhelp);



	/************************************************************
	 * Create ScrolledWindow Example
	 ***********************************************************/

	widget_wth = 104;
	widget_hgt = 84;

	n = 0;
	XtSetArg(arg[n], XtNx, 	(XtArgVal)(entry_width - widget_wth)/2 + 4);		n++;
	XtSetArg(arg[n], XtNy, 	(XtArgVal) 5); 			n++;
	XtSetArg(arg[n], XtNwidth, 	(XtArgVal) widget_wth);	n++;
	XtSetArg(arg[n], XtNheight, 	(XtArgVal) widget_hgt);	n++;

	p_table[C_SCROLLEDWINDOW].widget = XtCreateManagedWidget("scrollwindow",
					scrolledWindowWidgetClass,
					p_table[C_SCROLLEDWINDOW].entry, 
					arg, n);

	/*
	 * We want the scrollbars to also have color, we must explicitly set it
	 */
	if (color){
		n = 0;
		XtSetArg(arg[n], XtNvScrollbar,	&sw_vscrollbar);	n++;
		XtSetArg(arg[n], XtNhScrollbar, &sw_hscrollbar);	n++;
		XtGetValues(p_table[C_SCROLLEDWINDOW].widget, arg, n);

		XtSetArg(arg[0], XtNbackground, colors[BACKGROUND]);
		XtSetValues(sw_vscrollbar, arg, 1);
		XtSetValues(sw_hscrollbar, arg, 1);
		}

	n = 0;
	if (color) 
		XtSetArg(arg[n], XtNbackground, (Pixel)colors[BACKGROUND]);n++;
	XtSetArg(arg[n], XtNwidth, 		(XtArgVal) 120);	n++;
	XtSetArg(arg[n], XtNheight,		(XtArgVal) 100);	n++;
	XtSetArg(arg[n], XtNborderWidth, 	(XtArgVal)0);		n++;
	sw_stub = XtCreateManagedWidget("constraintexample", 
					stubWidgetClass, 
					p_table[C_SCROLLEDWINDOW].widget,
					 arg, n);

	XtAddEventHandler(sw_stub, ExposureMask, FALSE,
					 (XtEventHandler)DrawOnStub, NULL);

	OlRegisterHelp(OL_WIDGET_HELP, 
				(XtPointer)(p_table[C_SCROLLEDWINDOW].widget),
				"Example ScrolledWindow", 
				OL_STRING_SOURCE, 
				scrolledwinhelp);




	/************************************************************
	 * Create TextField Example
	 ***********************************************************/

	widget_wth = 106;
	widget_hgt = 16;

	n = 0;
	if (color) 
		XtSetArg(arg[n], XtNbackground, (Pixel)colors[BACKGROUND]);		n++;
	XtSetArg(arg[n], XtNx,		(XtArgVal)(entry_width - widget_wth)/2);	n++;
	XtSetArg(arg[n], XtNy, 		(XtArgVal)(max_hgt - widget_hgt)/2 + 4);	n++;
	XtSetArg(arg[n], XtNmaximumSize, 	(XtArgVal)16);				n++;
	XtSetArg(arg[n], XtNstring, 		(String)"  any text...");		n++;
	XtSetArg(arg[n], XtNborderWidth, 	(XtArgVal)1);				n++;
	XtSetArg(arg[n], XtNfont, 		(XtArgVal)font[SIZE10]);		n++;
	p_table[C_TEXTFIELD].widget = XtCreateManagedWidget("constraintexample",
						textFieldWidgetClass, 
						p_table[C_TEXTFIELD].entry, 
						arg, n);

	OlRegisterHelp(OL_WIDGET_HELP, 
				(XtPointer)(p_table[C_TEXTFIELD].widget), 
				"Example TextField", 
				OL_STRING_SOURCE, 
				textfieldhelp);



	/***********************************************************
	 * Create TextEdit Example
	 ***********************************************************/

	widget_wth = 120;
	widget_hgt = 40;

	n = 0;
	if (color){
		XtSetArg(arg[n], XtNinputFocusColor, (Pixel)colors[SHELL]);n++; 
		XtSetArg(arg[n], XtNbackground,      (Pixel)colors[BACKGROUND]);	  	n++;
		}
	XtSetArg(arg[n], XtNx, (XtArgVal)(entry_width - widget_wth)/2);	n++;
	XtSetArg(arg[n], XtNy, (XtArgVal)(max_hgt - widget_hgt)/2 + 4);	n++;
	XtSetArg(arg[n], XtNheight, (XtArgVal) 38);			n++;
	XtSetArg(arg[n], XtNwidth, (XtArgVal)118);			n++;
	XtSetArg(arg[n], XtNborderWidth, (XtArgVal)1);	n++;
	XtSetArg(arg[n], XtNsource,
			(String)"I'm a Multi-Line Text Editor...");	n++;
	XtSetArg(arg[n], XtNfont,	(XFontStruct *)font[SIZE12]);		n++;
	p_table[C_TEXTEDIT].widget = XtCreateManagedWidget("primitiveexample", 
						textEditWidgetClass,
						p_table[C_TEXTEDIT].entry, 
						arg, n);

	OlRegisterHelp(OL_WIDGET_HELP, 
				(XtPointer)(p_table[C_TEXTEDIT].widget),
				"Example TextEdit ", 
				OL_STRING_SOURCE, 
				textedithelp);




	/************************************************************
	 * Create ScrollingList Example
	 ***********************************************************/

	p_table[C_SCROLLINGLIST].widget = XtVaCreateManagedWidget(
				"constraintexample", 
				scrollingListWidgetClass, 
				p_table[C_SCROLLINGLIST].entry, 
				XtNx,		(XtArgVal)26,
				XtNy, 		(XtArgVal) 5,
				XtNviewHeight, 	(XtArgVal) 3,
				XtNfont, 	(XtArgVal)font[SIZE10],
				XtNselectable, 	(XtArgVal)True,
				NULL);

	if (color)
		XtVaSetValues(p_table[C_SCROLLINGLIST].widget,
				XtNbackground,	(XtArgVal)colors[BACKGROUND],
				NULL);



	/*
	 * Get handle to routines
	 */
	n = 0;
	XtSetArg(arg[n], XtNapplAddItem, (XtArgVal) &ListAddItem); 	n++;
	XtVaGetValues(p_table[C_SCROLLINGLIST].widget, 
				XtNapplAddItem,    (XtArgVal)&ListAddItem,
				XtNapplTouchItem,  (XtArgVal)&ListTouchItem,
				XtNapplViewItem,   (XtArgVal)&ListViewItem,
				NULL);

	/*
	 * Malloc up space for listitem data.
	 */
	sl_listitem = 
	    (OlListItem *)XtMalloc(XtNumber(sl_liststring)*sizeof(OlListItem));

	/*
	 * Add items to List
	 */

	for(i=0;i < XtNumber(sl_liststring);i++) {
		sl_listitem[i].label_type = (XtArgVal) OL_STRING;
		sl_listitem[i].label = XtNewString(sl_liststring[i]);
		sl_listitem[i].attr = 0;
		sl_listitem[i].mnemonic = sl_mnemonic[i];
		(*ListAddItem) (p_table[C_SCROLLINGLIST].widget,NULL,NULL,sl_listitem[i]); 
	}

	XtAddCallback(p_table[C_SCROLLINGLIST].widget, XtNuserMakeCurrent, 
			makeCurrentCB, NULL);


	OlRegisterHelp(OL_WIDGET_HELP, 
				(XtPointer)(p_table[C_SCROLLINGLIST].widget),
				"Example ScrollingList", 
				OL_STRING_SOURCE, 
				scrollinglisthelp);



	/************************************************************
	 * Create PopupWindowShell Example
	 ***********************************************************/

	pws_button = XtVaCreateManagedWidget("shellbutton", 
				oblongButtonWidgetClass,
				p_table[C_POPUPWINDOWSHELL].entry,
				XtNx, 		(XtArgVal)10,
				XtNy, 		(XtArgVal)34,
				XtNlabel, 	(XtArgVal)"PopUp Window..",
				NULL);

	if (color)
		XtVaSetValues(pws_button,
				XtNbackground, (XtArgVal)colors[SHELLBUTTON],
				NULL);

	p_table[C_POPUPWINDOWSHELL].widget = XtVaCreatePopupShell(
			"File Selection Window",
			popupWindowShellWidgetClass,
			pws_button,
			XtNpushpin, 	(XtArgVal)OL_OUT,
			XtNx, 		(XtArgVal)(2 * entry_width) + 3,
			XtNy, 		(XtArgVal)entry_height + 3,
			NULL);

	/* 
   	 * Add callback to popup button now that we have popupshell widget ID. 
	*/
	XtAddCallback(pws_button, XtNselect, popupCB1, 
				p_table[C_POPUPWINDOWSHELL].widget);

	/*
	 The popup window automatically makes three children: upper and
	 lower control areas and footer: get widget IDs to populate them.
	*/
	XtVaGetValues (p_table[C_POPUPWINDOWSHELL].widget,
					XtNupperControlArea, 	&pws_ca[0],
					XtNlowerControlArea, 	&pws_ca[1],
					XtNfooterPanel, 	&pws_footer,
					NULL);

	XtVaSetValues(pws_ca[0],
				XtNlayoutType, 	(XtArgVal)OL_FIXEDHEIGHT,
				XtNmeasure,	(XtArgVal)1,
				XtNwidth, 	(XtArgVal) entry_width,
				NULL);

	XtVaSetValues(pws_ca[1],
				XtNlayoutType, 	(XtArgVal)OL_FIXEDHEIGHT,
				XtNmeasure,	(XtArgVal)1,
				XtNwidth, 	(XtArgVal) entry_width,
				XtNhSpace,	(XtArgVal) 56,
				XtNhPad,  	(XtArgVal) 48,
				XtNvPad,  	(XtArgVal) 16,
				NULL);
	
	/* 
	  Populate popup upper, lower control areas, and footer.
	*/
	pws_caption =XtVaCreateManagedWidget("caption", 
				captionWidgetClass, 
				pws_ca[0],
				XtNlabel, 	(XtArgVal)"Filename:",
				NULL);


	pws_textfield = XtVaCreateManagedWidget("shellchild", 
				textFieldWidgetClass, 
				pws_caption,
				XtNmaximumSize, (XtArgVal)24,
				NULL); 


	pws_buttons[0] = XtVaCreateManagedWidget("Load...",
				oblongButtonWidgetClass,
				pws_ca[1],
				XtNdefault, 	(XtArgVal)TRUE,
				NULL);


	pws_buttons[1] = XtVaCreateManagedWidget("Cancel",
				oblongButtonWidgetClass,
				pws_ca[1],
				NULL);

	pws_errortext = XtVaCreateManagedWidget("shellchild",
				staticTextWidgetClass, 
				pws_footer,
				XtNstring,	(XtArgVal)"errors:",
				XtNgravity,	(XtArgVal)WestGravity,
				NULL);

	if (color){
		XtVaSetValues(pws_ca[0],
				XtNbackground,(XtArgVal)colors[BACKGROUND],
				NULL);
		XtVaSetValues(pws_ca[1],
				XtNbackground,(XtArgVal)colors[BACKGROUND],
				NULL);
		XtVaSetValues(pws_footer,
				XtNbackground,(XtArgVal)colors[BACKGROUND],
				NULL);
		XtVaSetValues(pws_caption,
				XtNbackground,(XtArgVal)colors[BACKGROUND],
				NULL);
		XtVaSetValues(pws_errortext,
				XtNbackground,(XtArgVal)colors[BACKGROUND],
				NULL);
		XtVaSetValues(pws_textfield,
				XtNbackground,(XtArgVal)colors[BACKGROUND],
				NULL);
		XtVaSetValues(pws_buttons[0],
				XtNbackground,(XtArgVal)colors[BACKGROUND],
				NULL);
		XtVaSetValues(pws_buttons[1],
				XtNbackground,(XtArgVal)colors[BACKGROUND],
				NULL);


	}


	OlRegisterHelp(OL_WIDGET_HELP, (XtPointer)pws_button, 
				"Example PopupWindow", OL_STRING_SOURCE, 
				popupwindowhelp);

	

	/************************************************************
	 * Create NoticeShell Example
	 ***********************************************************/

	ns_button = XtVaCreateManagedWidget("shellbutton", 
					oblongButtonWidgetClass,
					p_table[C_NOTICESHELL].entry,
					XtNx, (XtArgVal)18,
					XtNy, (XtArgVal)34,
					XtNlabel, (XtArgVal)"Show Notice..",
					NULL);

	p_table[C_NOTICESHELL].widget = XtVaCreatePopupShell("shellexample", 
		     			noticeShellWidgetClass, 
					ns_button,
					XtNx, (XtArgVal)(3 * entry_width) + 3,
					XtNy, (XtArgVal)entry_height + 3,
					XtNemanateWidget, (XtArgVal)ns_button,
					NULL);

	/* 
   	 * Add callback to popup button now that we have noticeshell widget ID. 
	*/
	XtAddCallback(ns_button, XtNselect, popupCB1, 
						p_table[C_NOTICESHELL].widget);

	XtVaGetValues(p_table[C_NOTICESHELL].widget, 
				XtNtextArea, &ns_textarea,
				XtNcontrolArea, &ns_controlarea,
				NULL);

	ns_parent = XtParent(ns_textarea);

	/* add text to text area of noticebox */
	XtVaSetValues(ns_textarea,
				XtNstring,(XtArgVal)"Read This Yet?:\nConfirm",
				NULL);

	XtVaSetValues(ns_controlarea,
				XtNhPad,	(XtArgVal)20,
				XtNspace, (XtArgVal)30,
				NULL);


	/* this button has an exit() callback */
	ns_okaybutton = XtVaCreateManagedWidget("shellchild", 
						oblongButtonWidgetClass,
						ns_controlarea,
						XtNlabel, (XtArgVal)"OKAY",
						NULL);

	if (color){
		XtVaSetValues(ns_button,
				XtNbackground,(XtArgVal)colors[SHELLBUTTON],
				NULL);
		XtVaSetValues(p_table[C_NOTICESHELL].widget,
				XtNbackground,(XtArgVal)colors[BACKGROUND],
				NULL);
		XtVaSetValues(ns_textarea,
				XtNbackground,(XtArgVal)colors[BACKGROUND],
				NULL);
		XtVaSetValues(ns_controlarea,
				XtNbackground,(XtArgVal)colors[BACKGROUND],
				NULL);
		XtVaSetValues(ns_okaybutton,
				XtNbackground,(XtArgVal)colors[BACKGROUND],
				NULL);
		XtVaSetValues(ns_parent,
				XtNbackground,(XtArgVal)colors[BACKGROUND],
				NULL);

	}

	OlRegisterHelp(OL_WIDGET_HELP, (XtPointer)ns_button, 
				"Example Notice ", OL_STRING_SOURCE, 
				noticehelp);



	/************************************************************
	 * Create MenuShell Example
	 ***********************************************************/

	n = 0;
	XtSetArg(arg[n], XtNx, (XtArgVal) 3);n++;
	XtSetArg(arg[n], XtNy, (XtArgVal)33);n++;
	if (color) 
		XtSetArg(arg[n], XtNbackground, colors[SHELL]);n++;
	XtSetArg(arg[n], XtNrecomputeSize, False);n++;
	XtSetArg(arg[n], XtNwidth, entry_width - 6);n++;
	XtSetArg(arg[n], XtNheight, 18);n++;
	XtSetArg(arg[n], XtNalignment, OL_CENTER);n++;
	XtSetArg(arg[n], XtNfont, font[SIZE14]);n++;
	XtSetArg(arg[n], XtNstring, "Click Here for Menu");n++;

	ms_statictext = XtCreateManagedWidget("shellbutton", 
					staticTextWidgetClass,
					p_table[C_MENUSHELL].entry, arg, n);

	ms_comment = XtVaCreateManagedWidget("comment",
				staticTextWidgetClass,
				p_table[C_MENUSHELL].entry,
				XtNx,		(XtArgVal)2,
				XtNy,		(XtArgVal)58,
				XtNrecomputeSize,(XtArgVal)False,
				XtNwidth,	(XtArgVal)entry_width -4,
				XtNstring,(XtArgVal)"                       ",
				XtNstrip,	(XtArgVal)False,
				XtNgravity,	(XtArgVal)CenterGravity,
				XtNfont,	(XtArgVal)font[SIZE10],
				NULL);

	n = 0;
	if (color) 
		XtSetArg(arg[n], XtNbackground, colors[BACKGROUND]);n++;
	XtSetArg(arg[n], XtNpushpin, OL_OUT);n++;
	XtSetArg(arg[n], XtNtitle, "Le Menu");n++;
	p_table[C_MENUSHELL].widget = XtCreatePopupShell("shellexample",
			 menuShellWidgetClass, ms_statictext,arg,n);

	n = 0;
	XtSetArg(arg[n], XtNmenuPane, &ms_menupane);n++;
	XtGetValues(p_table[C_MENUSHELL].widget, arg, n);
	n = 0;
	ms_menubutton[0] =XtVaCreateManagedWidget("spaghetti",  
					oblongButtonWidgetClass, 
					ms_menupane,
					XtNaccelerator,	(XtArgVal)"Ctrl<s>",
					XtNacceleratorText, (XtArgVal)"^s",
					NULL);

	ms_menubutton[1] =XtVaCreateManagedWidget("ravioli",    
					oblongButtonWidgetClass, 
					ms_menupane,
					XtNaccelerator,	(XtArgVal)"Ctrl<r>",
					XtNacceleratorText, (XtArgVal)"^r",
					NULL);	
	ms_menubutton[2] =XtVaCreateManagedWidget("linguini",   
					oblongButtonWidgetClass, 
					ms_menupane,
					XtNaccelerator,	(XtArgVal)"Ctrl<l>",
					XtNacceleratorText, (XtArgVal)"^l",
					NULL);
	ms_menubutton[3] =XtVaCreateManagedWidget("hamburger",  
					oblongButtonWidgetClass, 
					ms_menupane, 
					XtNaccelerator,	(XtArgVal)"Ctrl<h>",
					XtNacceleratorText, (XtArgVal)"^h",
					NULL);

	for (i=0; i<XtNumber(ms_menubutton);i++){
		XtVaSetValues(ms_menubutton[i],
					XtNuserData,	(XtArgVal)ms_comment,
					NULL);
		XtAddCallback(ms_menubutton[i],XtNselect,leMenuCB,(XtPointer)i);
	}

	if (color){
		for(i=0; i < XtNumber(ms_menubutton); i++)
			XtVaSetValues(ms_menubutton[i],
					XtNbackground,	
					   (XtArgVal)colors[BACKGROUND],
					NULL);

		XtVaSetValues(ms_comment,
				XtNbackground,	
					  (XtArgVal)colors[SHELL],
				NULL);
	}
	else
		XtVaSetValues(ms_comment,
				XtNbackgroundPixmap, (XtArgVal)pixmaps[SHELL],
				NULL);



	OlRegisterHelp(OL_WIDGET_HELP, (XtPointer)ms_statictext, 
				"Example Menu", OL_STRING_SOURCE, 
				menuhelp);

	/************************************************************
	 * Create AbbrevMenuButton Example
	 ***********************************************************/

	n = 0;
	XtSetArg(arg[n], XtNx, (XtArgVal)  8);n++;
	XtSetArg(arg[n], XtNy, (XtArgVal) 38);n++;
	if (color) 
		XtSetArg(arg[n], XtNbackground, colors[BACKGROUND]);n++;
	p_table[C_ABBREVMENUBUTTON].widget = XtCreateManagedWidget(
				"primitiveexample",
				abbrevMenuButtonWidgetClass, 
				p_table[C_ABBREVMENUBUTTON].entry, arg, n);

	n = 0;
	if (color) 
		{XtSetArg(arg[n], XtNbackground, colors[PRIMITIVE]);n++;}
	else	
		XtSetArg(arg[n], XtNbackgroundPixmap, pixmaps[PRIMITIVE]);n++;
	XtSetArg(arg[n], XtNstring, "Sparcstation1+");n++;
	XtSetArg(arg[n], XtNx, 28);n++;
	XtSetArg(arg[n], XtNy, 38);n++;
	amb_preview = XtCreateManagedWidget("Sparcstation1+", 
			staticTextWidgetClass,
			p_table[C_ABBREVMENUBUTTON].entry, arg, n);
	n = 0;				
	XtSetArg(arg[n], XtNpreviewWidget, amb_preview);n++;
	XtSetValues(p_table[C_ABBREVMENUBUTTON].widget, arg, n);


	n = 0;
	XtSetArg(arg[n], XtNmenuPane, &amb_menupane);n++;
	XtGetValues(p_table[C_ABBREVMENUBUTTON].widget, arg, n);
	n = 0;
	if (color) 
		XtSetArg(arg[n], XtNbackground, colors[BACKGROUND]);n++;
	XtSetValues(amb_menupane, arg, n);
	XtAddCallback(XtCreateManagedWidget("Sparcstation1+",
			  oblongButtonWidgetClass, amb_menupane,
			 arg, n), XtNselect, abbrevCB, (Widget)amb_preview);
	XtAddCallback(XtCreateManagedWidget("SparcstationSLC",
			    oblongButtonWidgetClass, amb_menupane,
			 arg, n), XtNselect, abbrevCB, (Widget)amb_preview);
	XtAddCallback(XtCreateManagedWidget("SparcstationIPC",
			   oblongButtonWidgetClass, amb_menupane, 
			arg, n), XtNselect, abbrevCB, (Widget)amb_preview);

	
	OlRegisterHelp(OL_WIDGET_HELP, 
			(XtPointer)(p_table[C_ABBREVMENUBUTTON].widget),
			 "Example AbbrevMenuButton", OL_STRING_SOURCE, 
				abbrevmenubuthelp);
	OlRegisterHelp(OL_WIDGET_HELP, (XtPointer)amb_preview, 
				"Example AbbrevMenuButton", OL_STRING_SOURCE, 
				abbrevmenubuthelp);


	/************************************************************
	 * Create Gauge Example
	 ***********************************************************/

	
	p_table[C_GAUGE].widget = XtVaCreateManagedWidget("primexample", 
					gaugeWidgetClass, 
					p_table[C_GAUGE].entry,
					XtNx,		(XtArgVal)22,
					XtNy,		(XtArgVal)34,
					XtNorientation,	(XtArgVal)OL_HORIZONTAL,
					XtNwidth,	(XtArgVal)100,
					XtNsliderValue,	(XtArgVal)45,
					XtNtickUnit,	(XtArgVal)OL_PERCENT,
					XtNticks,	(XtArgVal)5,
					NULL); 


	timerID = XtAddTimeOut(INTERVAL, (XtTimerCallbackProc)moveGauge, 
					p_table[C_GAUGE].widget);

	/*
	 * Build PopupMenu so user can toggle Mode of Gauge
	 * (and stop/start the timer)
	 */
	g_menu = XtVaCreatePopupShell("menu",
				menuShellWidgetClass,
				p_table[C_GAUGE].widget,
				XtNtitle,	(XtArgVal)"Gauge Mode",
				NULL);

	XtVaGetValues(g_menu,
				XtNmenuPane,	&g_menupane,
				NULL);

	g_toggle = XtVaCreateManagedWidget("Stop",
				oblongButtonWidgetClass,
				g_menupane,
				NULL);

	if (color){
		XtVaSetValues(p_table[C_GAUGE].widget,
					XtNbackground,	colors[BACKGROUND],
					NULL);
		XtVaSetValues(g_menu,
					XtNbackground,	colors[BACKGROUND],
					NULL);
	}




	XtAddCallback(g_toggle, XtNselect, toggleMode, p_table[C_GAUGE].widget);



	OlRegisterHelp(OL_WIDGET_HELP, 
				(XtPointer)(p_table[C_GAUGE].widget),
				"Example Gauge", OL_STRING_SOURCE, 
				gaugehelp);


	/************************************************************
	 * Create NonExclusives Example
	 ***********************************************************/
	n = 0;
	XtSetArg(arg[n], XtNx, (XtArgVal) 36);n++;
	XtSetArg(arg[n], XtNy, (XtArgVal) 14);n++;
	XtSetArg(arg[n], XtNlayoutType, (XtArgVal) OL_FIXEDCOLS);n++;
	XtSetArg(arg[n], XtNmeasure, (XtArgVal) 1);n++;
	p_table[C_NONEXCLUSIVES].widget = XtCreateManagedWidget(
				"constraintexample",
				 nonexclusivesWidgetClass, 
				p_table[C_NONEXCLUSIVES].entry, arg, n);
	n = 0;
	if (color) 
		XtSetArg(arg[n], XtNbackground, colors[BACKGROUND]);n++;
	XtSetArg(arg[n], XtNrecomputeSize, False);n++;
	XtSetArg(arg[n], XtNwidth,	64);n++;
	XtSetArg(arg[n], XtNlabelJustify, OL_CENTER);n++;
	XtSetArg(arg[n], XtNset, True);n++;
	reset = n;

	XtSetArg(arg[n], XtNlabel, "Pick Me");n++;
	ne_rectbutton[0] = XtCreateManagedWidget("PickMe",
			 rectButtonWidgetClass,
			p_table[C_NONEXCLUSIVES].widget, arg, n);
	n = reset;
	XtSetArg(arg[n], XtNlabel, "And/Or Me");n++;
	ne_rectbutton[1] = XtCreateManagedWidget("And/Or Me",
			rectButtonWidgetClass,
			p_table[C_NONEXCLUSIVES].widget, arg, n);

	OlRegisterHelp(OL_WIDGET_HELP, 
			(XtPointer)(p_table[C_NONEXCLUSIVES].widget),
			 "Example Nonexclusives", 
			OL_STRING_SOURCE, nonexclhelp);



	/************************************************************
	 * Create Exclusives Example
	 ***********************************************************/
	n = 0;
	XtSetArg(arg[n], XtNx, (XtArgVal) 44);n++;
	XtSetArg(arg[n], XtNy, (XtArgVal) 18);n++;
	XtSetArg(arg[n], XtNlayoutType, (XtArgVal) OL_FIXEDCOLS);n++;
	XtSetArg(arg[n], XtNmeasure, (XtArgVal) 1);n++;
	p_table[C_EXCLUSIVES].widget = XtCreateManagedWidget(
				"constraintexample", exclusivesWidgetClass, 
				p_table[C_EXCLUSIVES].entry, arg, n);
	n = 0;
	if (color) 
		XtSetArg(arg[n], XtNbackground, colors[BACKGROUND]);n++;
	XtSetArg(arg[n], XtNrecomputeSize, False);n++;
	XtSetArg(arg[n], XtNwidth,	64);n++;
	XtSetArg(arg[n], XtNlabelJustify, OL_CENTER);n++;
	reset = n;

	XtSetArg(arg[n], XtNlabel, "Pick Me");n++;
	e_rectbutton[0] = XtCreateManagedWidget("PickMe", rectButtonWidgetClass,
					p_table[C_EXCLUSIVES].widget, arg, n);
	n = reset;
	XtSetArg(arg[n], XtNlabel, "Or Me");n++;
	e_rectbutton[1] = XtCreateManagedWidget("Or Me",rectButtonWidgetClass,
					p_table[C_EXCLUSIVES].widget, arg, n);

	OlRegisterHelp(OL_WIDGET_HELP, 
				(XtPointer)(p_table[C_EXCLUSIVES].widget),
				 "Example Exclusives", OL_STRING_SOURCE, 
				exclhelp);




	/************************************************************
	 * Create Checkbox Example
	 ***********************************************************/
	n = 0;
	XtSetArg(arg[n], XtNx, (XtArgVal) 20);n++;
	XtSetArg(arg[n], XtNy, (XtArgVal) 30);n++;
	XtSetArg(arg[n], XtNlabel, "Check Me:");n++;
	XtSetArg(arg[n], XtNset, True);n++;

	p_table[C_CHECKBOX].widget = XtCreateManagedWidget(
				"constraintexample", checkBoxWidgetClass, 
				p_table[C_CHECKBOX].entry, arg, n);

	XtSetArg(arg[0], XtNforeground, 
		BlackPixel(XtDisplay(p_table[C_CHECKBOX].widget), 
		DefaultScreen(XtDisplay(p_table[C_CHECKBOX].widget))));n++;
	XtSetValues(p_table[C_CHECKBOX].widget, arg, 1);


	OlRegisterHelp(OL_WIDGET_HELP, 
			(XtPointer)(p_table[C_CHECKBOX].widget),
			 "Example CheckBox", OL_STRING_SOURCE, 
				checkboxhelp);



	/************************************************************
	 * Create Slider Example
	 ***********************************************************/
	n = 0;
	XtSetArg(arg[n], XtNx, (XtArgVal) 27);n++;
	XtSetArg(arg[n], XtNy, (XtArgVal) 34);n++;
	if (color) 
		XtSetArg(arg[n], XtNbackground, colors[BACKGROUND]);n++;
	XtSetArg(arg[n], XtNorientation, OL_HORIZONTAL);n++;
	XtSetArg(arg[n], XtNgranularity, (XtArgVal) 3);n++;
	XtSetArg(arg[n], XtNwidth,  (XtArgVal) 95);n++;
	XtSetArg(arg[n], XtNsliderMax, 70);n++;
	XtSetArg(arg[n], XtNsliderValue, 15);n++;
	p_table[C_SLIDER].widget = XtCreateManagedWidget(
				"primitiveexample", sliderWidgetClass, 
				p_table[C_SLIDER].entry, arg, n);

	OlRegisterHelp(OL_WIDGET_HELP, 
			(XtPointer)(p_table[C_SLIDER].widget),
				 "Example Slider", OL_STRING_SOURCE, 
				sliderhelp);


	/************************************************************
	 * Create MenuButton Example
	 ***********************************************************/
	if (color) 
		XtSetArg(arg[n], XtNbackground, colors[BACKGROUND]);n++;
	p_table[C_MENUBUTTON].widget = XtVaCreateManagedWidget(
				"primitiveexample", 
				menuButtonWidgetClass, 
				p_table[C_MENUBUTTON].entry,
				XtNx, 		(XtArgVal) 11,
				XtNy, 		(XtArgVal) 34,
				XtNlabel, 	(XtArgVal)"BringUpMenu",
				XtNpushpin, 	(XtArgVal)OL_OUT,
				XtNtitle,	(XtArgVal)"FontSize",
				NULL);

	XtVaGetValues(p_table[C_MENUBUTTON].widget,
				XtNmenuPane, &mb_menupane,
				NULL);

	mb_exclusive = XtVaCreateManagedWidget("primchild", 
				exclusivesWidgetClass,
				mb_menupane,
				XtNlayoutType, (XtArgVal) OL_FIXEDCOLS,
				XtNmeasure, (XtArgVal) 2,
				NULL);

	for (i=0; i < XtNumber(mb_choicestring); i++){
		mb_choice[i] = XtVaCreateManagedWidget(mb_choicestring[i], 
				rectButtonWidgetClass,
				mb_exclusive,
				XtNlabelJustify, (XtArgVal)OL_CENTER,
				NULL);
		if (color)				
			XtVaSetValues(mb_choice[i],
				XtNbackground,(XtArgVal)colors[BACKGROUND],
				NULL);
	}

	/* HACK in order to get around bug with coloring a MenuButton's Menu 
	 * This is NAUGHTY Intrinsics programming!!!
	mb_ptr = FIND_MENUBUTTON_PART(p_table[C_MENUBUTTON].widget);
	mb_menu = (Widget)mb_ptr->submenu;

	 */
	if (color){
		XtVaSetValues(p_table[C_MENUBUTTON].widget,
				XtNbackground,(XtArgVal)colors[BACKGROUND],
				NULL);
		XtVaSetValues(mb_menupane,
				XtNbackground,(XtArgVal)colors[BACKGROUND],
				NULL);
	}

	OlRegisterHelp(OL_WIDGET_HELP,(XtPointer)(p_table[C_MENUBUTTON].widget),
				"Example MenuButton", OL_STRING_SOURCE, 
				menubuttonhelp);


	/************************************************************
	 * Create RectButton Example
	 ***********************************************************/
	n = 0;
	XtSetArg(arg[n], XtNx, (XtArgVal) 4);n++;
	XtSetArg(arg[n], XtNy, (XtArgVal) 35);n++;
	if (color) 
		XtSetArg(arg[n], XtNbackground, colors[BACKGROUND]);n++;
	XtSetArg(arg[n], XtNlabel, (char*) "UseMe2Build 12&13");n++;
	p_table[C_RECTBUTTON].widget = XtCreateManagedWidget("primitiveexample",
					 rectButtonWidgetClass, 
					p_table[C_RECTBUTTON].entry, arg, n);

	OlRegisterHelp(OL_WIDGET_HELP, 
				(XtPointer)(p_table[C_RECTBUTTON].widget), 
				"Example RectButton", OL_STRING_SOURCE, 
				rectbuttonhelp);



	/************************************************************
	 * Create Stub Example
	 ***********************************************************/

	n = 0;
	XtSetArg(arg[n], XtNx, (XtArgVal) 34);n++;
	XtSetArg(arg[n], XtNy, (XtArgVal)  2);n++;
	if (color) 
		XtSetArg(arg[n], XtNbackground, colors[BACKGROUND]);n++;
	XtSetArg(arg[n], XtNborderWidth, (XtArgVal) 1);n++;
	XtSetArg(arg[n], XtNwidth, (XtArgVal) 75);n++;
	XtSetArg(arg[n], XtNheight, (XtArgVal) 75);n++;
	XtSetArg(arg[n], XtNexpose, (XtArgVal)DrawOnStub);n++;

	p_table[C_STUB].widget = XtCreateManagedWidget("constraintexample",
					 stubWidgetClass, 
					p_table[C_STUB].entry, arg, n);


	OlRegisterHelp(OL_WIDGET_HELP, 
			(XtPointer)(p_table[C_STUB].widget),
				"Example Stub", OL_STRING_SOURCE, 
				stubhelp);




	/************************************************************
	 * Create Flatnonexclusives Example
	 ***********************************************************/
	n = 0;
	XtSetArg(arg[n], XtNx, (XtArgVal) 38);n++;
	XtSetArg(arg[n], XtNy, (XtArgVal) 1);n++;

	if (color) {
		nonexc_items[0].background = (XtArgVal)colors[BACKGROUND];
		nonexc_items[1].background = (XtArgVal)colors[BACKGROUND];
		nonexc_items[2].background = (XtArgVal)colors[BACKGROUND];

		}
	nonexc_items[0].label = (XtArgVal)XtNewString("Bold");
	nonexc_items[1].label = (XtArgVal)XtNewString("Italic");
	nonexc_items[2].label = (XtArgVal)XtNewString("Underline");
	
	XtSetArg(arg[n], XtNlayoutType, (XtArgVal) OL_FIXEDCOLS);n++;
	XtSetArg(arg[n], XtNitems, nonexc_items);n++;
	XtSetArg(arg[n], XtNnumItems, XtNumber(nonexc_items));n++;
	XtSetArg(arg[n], XtNitemFields, nonexc_fields);n++;
	XtSetArg(arg[n], XtNnumItemFields, XtNumber(nonexc_fields));n++;
	p_table[C_FLATNONEXCLUSIVES].widget = XtCreateManagedWidget(
				"flatnonexclusive",
				flatNonexclusivesWidgetClass, 
				p_table[C_FLATNONEXCLUSIVES].entry, arg, n);




	/************************************************************
	 * Create FlatExclusives Example
	 ***********************************************************/
	n = 0;
	XtSetArg(arg[n], XtNx, (XtArgVal) 30);n++;
	XtSetArg(arg[n], XtNy, (XtArgVal) 22);n++;
	XtSetArg(arg[n], XtNwidth, (XtArgVal) 60);n++;
	XtSetArg(arg[n], XtNheight, (XtArgVal) 50);n++;


	if (color) {
		exc_items[0].background = (XtArgVal) colors[BACKGROUND];
		exc_items[1].background = (XtArgVal) colors[PRIMITIVE];
		exc_items[2].background = (XtArgVal) colors[SHELL];
		exc_items[3].background = (XtArgVal) colors[CONSTRAINT];
		}

	exc_items[0].label = (XtArgVal)XtNewString("Gray");
	exc_items[1].label = (XtArgVal)XtNewString("Blue");
	exc_items[2].label = (XtArgVal)XtNewString("Pink");
	exc_items[3].label = (XtArgVal)XtNewString("Aqua");

	
	XtSetArg(arg[n], XtNlayoutType, (XtArgVal) OL_FIXEDCOLS);n++;
	XtSetArg(arg[n], XtNmeasure,	(XtArgVal) 2); n++;
	XtSetArg(arg[n], XtNitems, exc_items);n++;
	XtSetArg(arg[n], XtNnumItems, 4);n++;
	XtSetArg(arg[n], XtNitemFields, exc_fields);n++;
	XtSetArg(arg[n], XtNnumItemFields, XtNumber(exc_fields));n++;
	p_table[C_FLATEXCLUSIVES].widget = XtCreateManagedWidget(
				"flatexclusive",flatExclusivesWidgetClass,
				p_table[C_FLATEXCLUSIVES].entry, arg, n);





	/************************************************************
	 * Create FlatCheckbox Example
	 ***********************************************************/

	n = 0;
	XtSetArg(arg[n], XtNx, (XtArgVal) 20);n++;
	XtSetArg(arg[n], XtNy, (XtArgVal) 26);n++;
	XtSetArg(arg[n], XtNwidth, (XtArgVal) 60);n++;
	XtSetArg(arg[n], XtNheight, (XtArgVal) 50);n++;

	chk_items[0].label = (XtArgVal)XtNewString("Owner Access:");
	chk_items[1].label = (XtArgVal)XtNewString("Group Access:");
	
	XtSetArg(arg[n], XtNlayoutType, (XtArgVal) OL_FIXEDCOLS);n++;
	XtSetArg(arg[n], XtNfont,	(XtArgVal)font[LABEL]);n++;
	XtSetArg(arg[n], XtNitems, chk_items);n++;
	XtSetArg(arg[n], XtNnumItems, 2);n++;
	XtSetArg(arg[n], XtNitemFields, chk_fields);n++;
	XtSetArg(arg[n], XtNnumItemFields, XtNumber(chk_fields));n++;
	p_table[C_FLATCHECKBOX].widget = XtCreateManagedWidget(
				"flatcheckbox",flatCheckBoxWidgetClass,
				p_table[C_FLATCHECKBOX].entry, arg, n);





	/************************************************************
	 * Create OblongButton Example
	 ***********************************************************/
	n = 0;
	XtSetArg(arg[n], XtNx, (XtArgVal) 30);n++;
	XtSetArg(arg[n], XtNy, (XtArgVal) 34);n++;
	if (color) 
		XtSetArg(arg[n], XtNbackground, colors[BACKGROUND]);n++;
	XtSetArg(arg[n], XtNlabel, (char*) "Press Me...");n++;
	p_table[C_OBLONGBUTTON].widget = XtCreateManagedWidget(
					"primitiveexample", 
					oblongButtonWidgetClass, 
					p_table[C_OBLONGBUTTON].entry, arg, n);

	OlRegisterHelp(OL_WIDGET_HELP, 
				(XtPointer)(p_table[C_OBLONGBUTTON].widget), 
				"Example OblongButton", OL_STRING_SOURCE, 
				oblongbuttonhelp);


	/************************************************************
	 * Create ScrollBar Example
	 ***********************************************************/
	n = 0;
	XtSetArg(arg[n], XtNx, (XtArgVal) 20);n++;
	XtSetArg(arg[n], XtNy, (XtArgVal) 34);n++;
	if (color) 
		XtSetArg(arg[n], XtNbackground, colors[BACKGROUND]);n++;
	XtSetArg(arg[n], XtNorientation, OL_HORIZONTAL);n++;
	XtSetArg(arg[n], XtNwidth,  (XtArgVal) 110);n++;
	XtSetArg(arg[n], XtNsliderMin,	(XtArgVal)	 0);n++;
	XtSetArg(arg[n], XtNsliderMax,	(XtArgVal)	150);n++;
	p_table[C_SCROLLBAR].widget = XtCreateManagedWidget("primitiveexample",
				 scrollbarWidgetClass, 
				p_table[C_SCROLLBAR].entry, arg, n);

	OlRegisterHelp(OL_WIDGET_HELP, 
			(XtPointer)(p_table[C_SCROLLBAR].widget),
			"Example Scrollbar", OL_STRING_SOURCE, 
				scrollbarhelp);



	/************************************************************
	 * Create Caption Example
	 ***********************************************************/
	n = 0;
	XtSetArg(arg[n], XtNx, (XtArgVal)  5);n++;
	XtSetArg(arg[n], XtNy, (XtArgVal) 34);n++;
	XtSetArg(arg[n], XtNborderWidth, 1);n++;
	if (color) 
		XtSetArg(arg[n], XtNbackground, colors[BACKGROUND]);n++;
	XtSetArg(arg[n], XtNfont, font[LABEL]);n++;
	XtSetArg(arg[n], XtNlabel, "Generic Label:");n++;
	p_table[C_CAPTION].widget = XtCreateManagedWidget("constraintexample", 
				captionWidgetClass, 
				p_table[C_CAPTION].entry, arg, n);
	n = 0;
	if (color) 
		XtSetArg(arg[n], XtNbackground, colors[BACKGROUND]);n++;
	XtSetArg(arg[n], XtNborderWidth, (XtArgVal) 0);n++;
	XtSetArg(arg[n], XtNmaximumSize, 5);n++;
	XtSetArg(arg[n], XtNstring, "Text");n++;
	XtSetArg(arg[n], XtNfont, font[SIZE10]);n++;
	XtCreateManagedWidget("primchild", textFieldWidgetClass,
					p_table[C_CAPTION].widget, arg, n);

	OlRegisterHelp(OL_WIDGET_HELP, 
			(XtPointer)(p_table[C_CAPTION].widget),
			 "Example Caption", OL_STRING_SOURCE, 
				captionhelp);



	/************************************************************
	 * Create StaticText Example
	 ***********************************************************/
	n = 0;
	XtSetArg(arg[n], XtNx, (XtArgVal) 14);n++;
	XtSetArg(arg[n], XtNy, (XtArgVal) 28);n++;
	XtSetArg(arg[n], XtNborderWidth, 1);n++;
	if (color) 
		XtSetArg(arg[n], XtNbackground, colors[BACKGROUND]);n++;
	XtSetArg(arg[n], XtNfont, font[SIZE10]);n++;
	XtSetArg(arg[n], XtNstring, st_string);n++;
	p_table[C_STATICTEXT].widget = XtCreateManagedWidget(
				"primitiveexample", staticTextWidgetClass, 
				p_table[C_STATICTEXT].entry, arg, n);

	OlRegisterHelp(OL_WIDGET_HELP, 
				(XtPointer)(p_table[C_STATICTEXT].widget), 
				"Example StaticText", OL_STRING_SOURCE, 
				statictexthelp);



	/************************************************************
	 * Create FooterPanel Example
	 ***********************************************************/
	n = 0;
	XtSetArg(arg[n], XtNx, (XtArgVal) 26);n++;
	XtSetArg(arg[n], XtNy, (XtArgVal) 14);n++;
	p_table[C_FOOTERPANEL].widget = XtCreateManagedWidget(
				"footer panel", footerPanelWidgetClass, 
				p_table[C_FOOTERPANEL].entry, arg, n);
	n = 0;
	if (color) 
		XtSetArg(arg[n], XtNbackground, colors[BACKGROUND]);n++;
	XtSetArg(arg[n], XtNborderWidth, 1);n++;
	reset = n;
	XtSetArg(arg[n], XtNwidth,  95);n++;
	XtSetArg(arg[n], XtNheight, 40);n++;
	fp_stub = XtCreateManagedWidget("constraintchild", stubWidgetClass,
				 p_table[C_FOOTERPANEL].widget, arg, n);
	n = reset;
	XtSetArg(arg[n], XtNstring, "error: messages");n++;
	XtSetArg(arg[n], XtNfont, font[SIZE10]);n++;
	fp_textfield = XtCreateManagedWidget(
				"constraintchild", staticTextWidgetClass,
				p_table[C_FOOTERPANEL].widget, arg, n);

	OlRegisterHelp(OL_WIDGET_HELP, 
				(XtPointer)(p_table[C_FOOTERPANEL].widget), 
				"Example FooterPanel", OL_STRING_SOURCE, 
				footerphelp);


	/*************************************************************
 	 * Create DrawArea Example
	 *************************************************************/

	button = XtVaCreateManagedWidget("shellbutton", 
					oblongButtonWidgetClass,
					p_table[C_DRAWAREA].entry,
					XtNx, 		(XtArgVal)3,
					XtNy, 		(XtArgVal)36,
					XtNlabel,(XtArgVal)"PopUp DrawArea..",
					NULL);


	shell = XtVaCreatePopupShell("Stretch Me....",
					transientShellWidgetClass,
					button,
					XtNwinType,	(XtArgVal)OL_WT_CMD,
					XtNresizeCorners, (XtArgVal)True,
					XtNpushpin, 	(XtArgVal)OL_OUT,
					XtNx,	(XtArgVal)(2 * entry_width) + 3,
					XtNy, 	(XtArgVal)entry_height + 3,
					NULL);

	p_table[C_DRAWAREA].widget = XtVaCreateManagedWidget(
					"constraintexample",
					drawAreaWidgetClass,
					shell,
					XtNlayout,	(XtArgVal)OL_IGNORE,
					XtNheight,	220,
					XtNwidth,	300,
					NULL);

	XtAddCallback(p_table[C_DRAWAREA].widget, XtNexposeCallback, 
			(XtCallbackProc)daExposeCB, (XtPointer)NULL);
	XtAddCallback(p_table[C_DRAWAREA].widget, XtNresizeCallback, 
			(XtCallbackProc)daResizeCB, (XtPointer)NULL);


	child = XtVaCreateManagedWidget("constchild",
			staticTextWidgetClass,
			p_table[C_DRAWAREA].widget,
			XtNstring, (XtArgVal)"This DrawArea contains a Box...",
			XtNx,		8,
			XtNy,		8,
			NULL);

	if (color){
		XtVaSetValues(button,
				XtNbackground, (XtArgVal)colors[CONSTRAINT],
				NULL);
		XtVaSetValues(p_table[C_DRAWAREA].widget,
				XtNbackground, (XtArgVal)colors[BACKGROUND],
				NULL);
		XtVaSetValues(child,
				XtNbackground, (XtArgVal)colors[BACKGROUND],
				NULL);
	}

	/* 
   	 * Add callback to popup button now that we have popupshell widget ID. 
	*/
	XtAddCallback(button, XtNselect, popupCB1, shell);

	OlRegisterHelp(OL_WIDGET_HELP, (XtPointer)button, 
				"Example DrawArea", 
				OL_STRING_SOURCE, 
				drawareahelp);




}

/**********************************************************************
 * DrawOnStub: routine to handle expose events on the Stub widgets
 * (both in the Stub table entry and the ScrolledWindow table entry).
 * This basically copies a bitmap to the STub's window.
 **********************************************************************/
void
DrawOnStub(Widget widget, XEvent *xevent, Region region)
{
	Display *display;
	static GC gc;
	XGCValues gc_values;
	Pixel bg_color, fg_color;
	Window paint_win;
	static Pixmap canvas_pixmap;

	display = XtDisplay(widget);
	paint_win = XtWindow(widget);
	if (need_stub_gc) {
		if (color){
			fg_color = colors[PRIMITIVE];
			bg_color = colors[BACKGROUND];
		}
		else {
			fg_color = WhitePixel(display, DefaultScreen(display));
			bg_color = BlackPixel(display, DefaultScreen(display));
		}
		gc_values.foreground = fg_color;
		gc_values.background = bg_color; 
		gc = XCreateGC(display, DefaultRootWindow(display),
			 GCForeground | GCBackground, &gc_values);
		canvas_pixmap = XCreatePixmapFromBitmapData(display, 
			DefaultRootWindow(display),
			(char *)canvas_bits, 64, 64, fg_color, bg_color,
			DefaultDepth(display,DefaultScreen(display)));

		need_stub_gc = FALSE;
	}

	XCopyArea(display, canvas_pixmap, paint_win, gc, 0, 0, 64, 64, 5, 5);
}

/*
 * Resize Callback for DrawArea
 */
static void
daResizeCB(Widget widget, caddr_t closure, OlDrawAreaCallbackStruct *calldata)
{

        printf("olittable: DrawArea was resized to %d by %d\n", 
					calldata->width, calldata->height);
}

/*
 * Expose Callback for DrawArea
 */
static void
daExposeCB(Widget widget, caddr_t closure, OlDrawAreaCallbackStruct *calldata)
{
	static Boolean gotGC = False;
	static GC gc[2];
	Window win = XtWindow(widget);
	Display *display = XtDisplay(widget);

	/*
	 * Draw in Window
	 */
	if (!gotGC) {
		XtGCMask mask;
		XGCValues values;
		/*
	 	 * Get GC
		 */
		mask = (XtGCMask)(GCForeground | GCLineWidth);
		
		values.foreground =
	color? colors[CONSTRAINT] : BlackPixel(display, DefaultScreen(display));
		values.line_width = 6;
		gc[0] = XtGetGC(widget,mask,&values);
		values.foreground = 
	color?  colors[SHELL]:  BlackPixel(display, DefaultScreen(display));
		gc[1] = XtGetGC(widget,mask,&values);

		gotGC = True;
	}
	/*
	 * Draw...
	 */
	XClearArea(display,win, 0, 0, calldata->width, calldata->height, False);
	XFillRectangle(display,win,gc[1],30,30,
			 (calldata->width)-60, (calldata->height)-60 );
	XDrawRectangle(display,win,gc[0],30,30,
			 (calldata->width)-60, (calldata->height)-60 );

}

