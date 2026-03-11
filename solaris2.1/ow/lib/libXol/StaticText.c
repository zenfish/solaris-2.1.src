#pragma ident	"@(#)StaticText.c	3.16	92/09/03 lib/libXol SMI"	/* statictext:src/StaticText.c 1.53 */


/*
 *	Copyright (C) 1986,1992  Sun Microsystems, Inc
 *			All rights reserved.
 *		Notice of copyright on this source code
 *		product does not indicate publication.
 *
 * RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by
 * the U.S. Government is subject to restrictions as set forth
 * in subparagraph (c)(1)(ii) of the Rights in Technical Data
 * and Computer Software Clause at DFARS 252.227-7013 (Oct. 1988)
 * and FAR 52.227-19 (c) (June 1987).
 *
 *	Sun Microsystems, Inc., 2550 Garcia Avenue,
 *	Mountain View, California 94043.
 *
 */

/*	Copyright (c) 1990 UNIX System Laboratories, Inc.	*/
/*	Copyright (c) 1988 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF     	*/
/*	UNIX System Laboratories, Inc.                     	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

/*************************************<+>*************************************
 *****************************************************************************
 **
 **		File:        StaticText.c
 **
 **		Project:     X Widgets
 **
 **		Description: Code/Definitions for StaticText widget class.
 **
 *****************************************************************************
 **   
 **   Copyright (c) 1988 by Hewlett-Packard Company
 **   Copyright (c) 1988 by the Massachusetts Institute of Technology
 **   
 **   
 *****************************************************************************
 *************************************<+>*************************************/

/*
 *************************************************************************
 *
 * Description:	Static Text widget.  Most of code from HP widget set,
 *		selection and clipboard code by Andy Oakland, AT&T.
 *
 *******************************file*header*******************************
 */


#include <Xol/OpenLookP.h>
#include <Xol/RootShell.h>
#include <Xol/StaticTexP.h>
#include <Xol/buffutil.h>
#include <Xol/memutil.h>

#include <X11/IntrinsicP.h>
#include <X11/StringDefs.h>
#include <X11/Xatom.h>
#include <X11/keysymdef.h>

#include <ctype.h>
#include <stdio.h>


/*
 *************************************************************************
 *
 * Forward Procedure definitions listed by category:
 *		1. Private Procedures
 *		2. Class   Procedures
 *		3. Action  Procedures
 *		4. Public  Procedures
 *
 **************************forward*declarations***************************
 */

					/* extern procedures */


					/* private procedures		*/

static void	StStartSelection ();
static void     StFetchSelection ();
static void	StExtendSelection ();
static void	SelectChar();
static void	SelectWord();
static void	SelectLine();
static void	SelectAll();
static void	StAlterSelection ();
static void	StHighlightSelection();
static void	StXYForPosition();
static Dimension	StGetOffset();
static char	*StPositionForXY();
static void	StStartAction();
static void	StEndAction();
static void	StDisplaySubstring();
static void	StBuildLineTable();
static void	StPasteTextOnClipBoard();
static void	WriteToCB();
static void	ValidateInputs();
static void	SetUpGCs();
static int	RetCount();
static Dimension	Maxline();
static void	FormatText();
static void	GetTextRect();
static void	SetSize();
static void 	StripSpaces();


					/* class procedures		*/

static void	Initialize();
static void	Realize();
static void	Destroy();
static void	Resize();
static Boolean	SetValues();
static void	Redisplay();
static void	ClassInitialize();

					/* action procedures		*/
static void	SelectStart();
static void	SelectAdjust();

static void(*select_table[])() = { 
	SelectChar, SelectWord, SelectLine, SelectAll, NULL
};


#define	NUM_SELECTION_TYPES	4


static OlDefine	alignment = OL_LEFT;


/*************************************<->*************************************
 *
 *
 *	Description:  default translation table for class: StaticText
 *	-----------
 *
 *	Matches events with string descriptors for internal routines.
 *
 *************************************<->***********************************/

static char defaultTranslations [] = "\
	<FocusIn>:	OlAction() \n\
	<FocusOut>:	OlAction() \n\
	<Key>:		OlAction() \n\
	<BtnDown>:	OlAction() \n\
	<BtnUp>:	OlAction() \n\
\
	<BtnMotion>:	OlAction()";

/*************************************<->*************************************
 *
 *
 *	Description:  action list for class: StaticText
 *	-----------
 *
 *	Matches string descriptors with internal routines.
 *
 *************************************<->***********************************/
/* this widget doesn't have an action list */

static Boolean	ActivateWidget OL_ARGS((Widget, OlVirtualName, XtPointer));
static void	HandleButton();
static void	HandleMotion();
static void	TakeFocus();

static OlEventHandlerRec event_procs[] =
{
	{ ButtonPress,		HandleButton	},
	{ ButtonRelease,	HandleButton	},
	{ MotionNotify,		HandleMotion	}
};

/*************************************<->*************************************
 *
 *
 *	Description:  resource list for class: StaticText
 *	-----------
 *
 *	Provides default resource settings for instances of this class.
 *	To get full set of default settings, examine resouce list of super
 *	classes of this class.
 *
 *************************************<->***********************************/

static XtResource resources[] = {
	{ XtNhSpace,
		XtCHSpace,
		XtRDimension,
		sizeof(Dimension),
		XtOffset(StaticTextWidget, static_text.internal_width),
		XtRString,
		"2"
	},
	{ XtNvSpace,
		XtCVSpace,
		XtRDimension,
		sizeof(Dimension),
		XtOffset(StaticTextWidget, static_text.internal_height),
		XtRString,
		"2"
	},

	{ XtNalignment,
		XtCAlignment,
		XtROlDefine,
		sizeof(OlDefine),
		XtOffset(StaticTextWidget,static_text.alignment),
		XtROlDefine,
		(XtPointer) &alignment
	},

	{ XtNgravity,
		XtCGravity,
		XtRGravity,
		sizeof(int),
		XtOffset(StaticTextWidget,static_text.gravity),
		XtRImmediate,
		(XtPointer) CenterGravity
	},
	{ XtNwrap,
		XtCWrap,
		XtRBoolean,
		sizeof(Boolean),
		XtOffset(StaticTextWidget,static_text.wrap),
		XtRString,
		"TRUE"
	},
	{ XtNstrip,
		XtCStrip,
		XtRBoolean,
		sizeof(Boolean),
		XtOffset(StaticTextWidget,static_text.strip),
		XtRString,
		"TRUE"
	},
	{ XtNlineSpace,
		XtCLineSpace,
		XtRInt,
		sizeof(int),
		XtOffset(StaticTextWidget,static_text.line_space),
		XtRString,
		"0"
	},
	{ XtNstring,
		XtCString,
		XtRString,
		sizeof(char *),
		XtOffset(StaticTextWidget, static_text.input_string),
		XtRString,
		NULL
	},
	{ XtNrecomputeSize,
		XtCRecomputeSize,
		XtRBoolean,
		sizeof(Boolean),
		XtOffset(StaticTextWidget,static_text.recompute_size),
		XtRString,
		"TRUE"
	},
	{ XtNbackground,
		XtCBackground,
		XtRPixel,
		sizeof(Pixel),
		XtOffset(StaticTextWidget, core.background_pixel),
		XtRString,
		XtDefaultBackground
	},
	{ XtNtraversalOn,
		XtCTraversalOn,
		XtRBoolean,
		sizeof(Boolean),
		XtOffset(StaticTextWidget, primitive.traversal_on),
		XtRImmediate,
		(XtPointer)False
	},
};


/*************************************<->*************************************
 *
 *
 *	Description:  global class record for instances of class: StaticText
 *	-----------
 *
 *	Defines default field settings for this class record.
 *
 *************************************<->***********************************/

StaticTextClassRec statictextClassRec = {
	{ /* core_class fields */
	/* superclass            */	(WidgetClass) &(primitiveClassRec),
	/* class_name            */	"StaticText",
	/* widget_size           */	sizeof(StaticTextRec),
	/* class_initialize      */	ClassInitialize,
	/* class_part_initialize */	NULL,
	/* class_inited          */	FALSE,
	/* initialize            */	(XtInitProc) Initialize,
	/* initialize_hook       */	NULL,
	/* realize               */	(XtRealizeProc) Realize,
	/* actions               */	NULL,
	/* num_actions           */	0,
	/* resources             */	resources,
	/* num_resources         */	XtNumber(resources),
	/* xrm_class             */	NULLQUARK,
	/* compress_motion       */	TRUE,
	/* compress_exposure     */	TRUE,
	/* compress_enterleave   */	TRUE,
	/* visible_interest      */	FALSE,
	/* destroy               */	(XtWidgetProc) Destroy,
	/* resize                */	(XtWidgetProc) Resize,
	/* expose                */ 	(XtExposeProc) Redisplay,
	/* expose                	(XtExposeProc) NULL,*/
	/* set_values            */	(XtSetValuesFunc) SetValues,
	/* set_values_hook       */	NULL,
	/* set_values_almost     */	(XtAlmostProc) XtInheritSetValuesAlmost,
	/* get_values_hook       */	NULL,
	/* accept_focus          */	XtInheritAcceptFocus,
	/* version               */	XtVersion,
	/* callback private      */	NULL,
	/* tm_table              */	defaultTranslations,
	/* query_geometry        */	NULL,
	},
  {					/* primitive class	*/
      NULL,				/* reserved		*/
      XtInheritHighlightHandler,	/* highlight_handler	*/
      NULL,				/* traversal_handler	*/
      NULL,				/* register_focus	*/
      ActivateWidget,			/* activate		*/ 
      event_procs,			/* event_procs		*/
      XtNumber(event_procs),		/* num_event_procs	*/
      OlVersion,			/* version		*/
      NULL				/* extension		*/
  },
	{
		NULL,
	},
};

WidgetClass statictextWidgetClass = (WidgetClass) &statictextClassRec;
WidgetClass staticTextWidgetClass = (WidgetClass) &statictextClassRec;

/*************************************<->*************************************
 *
 *  ClassInitialize
 *
 *   Description:
 *   -----------
 *    Set up translations.
 *
 *************************************<->***********************************/
static void ClassInitialize()
{
	_OlAddOlDefineType ("center", OL_CENTER);
	_OlAddOlDefineType ("left",   OL_LEFT);
	_OlAddOlDefineType ("right",  OL_RIGHT);
}

/*************************************<->*************************************
 * 
 *	Procedures and variables private to StaticText
 * 
 *************************************<->************************************/

/*************************************<->*************************************
 *
 *  static void ValidateInputs(stw)
 *		StaticTextWidget	stw;
 *
 *	Description:
 *	-----------
 *		Checks a StaticText widget for nonsensical values, and changes 
 *		nonsense values into meaninful values.
 *
 *	Inputs:
 *	------
 *
 *	Outputs:
 *	-------
 *
 *	Procedures Called
 *	-----------------
 *		OlWarning
 *
 *************************************<->***********************************/
static void ValidateInputs(stw)
	StaticTextWidget	stw;
{
	StaticTextPart	*stp;

	stp = &(stw->static_text);

	/* Check internal spacing */
	if (stp->internal_height < 0)
	{
		OlWarning("StaticTextWidget: internal_height was less than zero, set to zero\n");
		stp->internal_height = 0;
	}
	if (stp->internal_width < 0)
	{
		OlWarning("StaticTextWidget: internal_width was less than zero, set to zero\n");
		stp->internal_width = 0;
	}
	
	/* 
	 *Check line_spacing.  We will allow text to over write,
	 * we will not allow it to move from bottom to top.
	 */
	if (stp->line_space < -100)
	{
		OlWarning("StaticTextWidget: line_space was less than -100, set to 0\n");
		stp->line_space = 0;
	}

	/*
	 * Check Alignment
	 */
	
	switch(stp->alignment)
	{
		case OL_LEFT:
			break;
		case OL_CENTER:
			break;
		case OL_RIGHT:
			break;
			/* Valid values. */
		default:
			OlWarning("StaticTextWidget: Unknown alignment, set to OL_LEFT instead");
			stp->alignment = OL_LEFT;
		break;
	}

}

/*************************************<->*************************************
 *
 * static void SetUpGCs (stw,isSensitive)
 *	StaticTextWidget stw;
 *	Boolean		 isSensitive;
 *
 *	Description:
 *	-----------
 *		Sets up GCs for the static text widget to write to.
 *		One normal, one highlighted.
 *
 *	Inputs:
 *	------
 *		stw = Points to an instance structure which has statictext.foreground
 *	   	   core.background_pixel and static_text.font appropriately
 *	   	   filled in with values.
 *
 *	Outputs:
 *	-------
 *		Initializes static_text.normal_GC, .hilite_GC
 *
 *	Procedures Called
 *	-----------------
 *		XtGetGC
 *		XtReleaseGC
 *
 *************************************<->***********************************/
static void SetUpGCs(stw,isSensitive)
	StaticTextWidget	stw;
	Boolean			isSensitive;
{
	XGCValues	values;
	XtGCMask	valueMask;

	if (stw->static_text.normal_GC != (GC)NULL)
	    XtReleaseGC((Widget)stw, stw->static_text.normal_GC);
	if (stw->static_text.hilite_GC != (GC)NULL)
	    XtReleaseGC((Widget)stw, stw->static_text.hilite_GC);
/*
** Normal GC
*/
	valueMask = GCForeground | GCBackground | GCFont | GCFunction;

	if (stw->primitive.font_color != (Pixel) -1) {
		values.foreground = stw->primitive.font_color;
	}
	else {
		values.foreground = stw->primitive.foreground;
	}
	values.background = stw->core.background_pixel;
	values.font	= stw->primitive.font->fid;
	values.function	= GXcopy;

	if (!isSensitive) {
		valueMask |= (GCStipple | GCFillStyle);
		values.fill_style = FillStippled;
		values.stipple = stw->static_text.devData->inactiveStipple;
	}

	stw->static_text.normal_GC = XtGetGC((Widget)stw,
		valueMask,&values);
/*
** Highlighted GC
*/
	valueMask = GCForeground | GCBackground | GCFont | GCFunction;

	values.foreground = stw->core.background_pixel;
	if (stw->primitive.font_color != (Pixel) -1)
		values.background = stw->primitive.font_color;
	else
		values.background = stw->primitive.foreground;

	values.font	= stw->primitive.font->fid;
	values.function	= GXcopy;

	stw->static_text.hilite_GC = XtGetGC((Widget)stw,
		valueMask,&values);
}

/*************************************<->*************************************
 *
 *	static int RetCount(string)
 *		char	*string;
 *
 *	Description:
 *	-----------
 *		This routine returns the number of '\n' characters in "string"
 *
 *	Inputs:
 *	------
 *		string = The string to be counted.
 *
 *	Outputs:
 *	-------
 *		The number of '\n' characters in the string.
 *
 *	Procedures Called
 *	-----------------
 *
 *************************************<->***********************************/
static int RetCount(string)
	char	*string;
{
	int numlines;

	numlines = (*string ? 1 : 0);
	while (*string)
	{
		if (*string == '\n')
			numlines++;
		string++;
	}
	return(numlines);
}

/*************************************<->*************************************
 *
 *	static Dimension Maxline(string, font)
 *		char	*string;
 *		XFontStruct	*font;
 *
 *	Description:
 *	-----------
 *		For a given string and a given font, returns the length of
 *		'\n' delimited series of characters.
 *
 *	Inputs:
 *	------
 *		string =  The string to be analyzed.
 *		font   = The font in which string is to be analyzed.
 *
 *	Outputs:
 *	-------
 *		The maximum length in pixels of the longest '\n' delimited series of 
 *		characters.
 *
 *	Procedures Called
 *	-----------------
 *		XTextWidth
 *
 *************************************<->***********************************/
static Dimension 
Maxline(stw)
StaticTextWidget	stw;
{
	int	i;
	Dimension	max = 0, cur = 0;
	char	*str1, *str2, *str3;
	int	alignment = stw->static_text.alignment;
	XFontStruct	*font = stw->primitive.font;
	StaticTextPart	*stp;

	stp = &(stw->static_text);
	str1 = stp->output_string;
	while(*str1)
	{
		if ((stp->strip) && 
			((alignment == OL_LEFT) || 
			(alignment == OL_CENTER)))
			while (*str1 == ' ')
				str1++;
		str2 = str1;
		for(i=0; ((*str1 != '\n') && *str1); i++, str1++);
		if ((stp->strip) && 
			((alignment == OL_RIGHT) || 
			(alignment == OL_CENTER)))
		{
			str3 = str1;
			str3--;
			while (*str3 == ' ')
				i--, str3--;
		}
		if (i)
			cur = (Dimension) XTextWidth(font,str2,i);
		else
			cur = 0;
		if (cur > max)
			max = cur;
		if (*str1)
			str1++; /* Step past the \n */
	}
	return(max);
}

/*************************************<->*************************************
 *
 *	static void FormatText(stw)
 *		StaticTextWidget	stw;
 *
 *	Description:
 *	-----------
 *		Inserts newlines where necessary to fit stw->static_text.output_string
 *		into stw->core.width (if specified).
 *
 *	Inputs:
 *	------
 *		stw = The StaticText widget to be formatted.
 *
 *	Outputs:
 *	-------
 *
 *	Procedures Called
 *	-----------------
 *		XTextWidth
 *
 *************************************<->***********************************/
static void 
FormatText(stw)
StaticTextWidget	stw;
{
	int	i, wordindex;
	Dimension	width, win;
	char	*str1, *str2;
	Boolean	gotone;
	StaticTextPart	*stp;

	stp = &(stw->static_text);
	str1 = stp->output_string;

	/* The available text window width is... */
	win = stw->core.width - (2 * stp->internal_width)
		- (2 * stw->static_text.highlight_thickness);

	while (*str1)
	{
		i = 0;
		width = 0;
		wordindex = -1;
		gotone = FALSE;
		str2 = str1;
		while (!gotone)
		{
			if ((stp->strip) && (wordindex == -1))
				while (*str1 == ' ')
					str1++;
			/*
			 *Step through until a character that we can
			 * break on.
			 */
			while ((*str1 != ' ') && (*str1 != '\n') && (*str1))
				i++, str1++;

			wordindex++;
			width = (i ?  XTextWidth(stw->primitive.font,str2,i)
				 : 0);
/*
width;
*/
			if (width < win)
                        {
				/*
				 * If the current string fragment is shorter than the 
				 * available window.  Check to see if we are at a 
				 * forced break or not, and process accordingly.
				 */
				switch (*str1)
				{
					case ' ':
						/*
						 * Add the space to the char count 
						 */
						i++;
						/*
						 * Check to see there's room to start another
						 * word.
						 */
						width = XTextWidth(stw->primitive.font,
							str2,i);
						if (width >= win)
						{
							/*
							 * Break the line if we can't start
							 * another word.
							 */
							*str1 = '\n';
							gotone = TRUE;
						}
						/*
						 * Step past the space
						 */
						str1++;
					break;
					case '\n':
						/*
						 * Forced break.  Step pase the \n.
						 * Note the fall through to default.
						 */
						str1++;
					default:
						/*
						 * End of string.
						 */
						gotone = TRUE;
					break;
				}
			}
			else if (width > win)
			{
				/*
				 * We know that we have something
				 */
				gotone = TRUE;

				/*
				 * See if there is at least one space to back up for.
				 */
				if (wordindex)
				{
					str1--;
					while (*str1 != ' ')
						str1--;
					*str1++ = '\n';
				}
				else
					/*
					 * We have a single word which is too long
					 * for the available window.  Let the text
					 * clip rectangle handle it.
					 */
					if (*str1)
						*str1++ = '\n';
			}
			else /* (width == win) */
                        {
				switch (*str1)
				{
					case ' ':
						/*
						 * If we stopped on a space, change it.
						 */
						*str1 = '\n';
					case '\n':
						/*
						 * Step past the \n.
						 */
						str1++;
					default:
						gotone = TRUE;
					break;
				}
                        }
		}
	}
}

/*************************************<->*************************************
 *
 *	static void GetTextRect(newstw)
 *		StaticTextWidget	newstw;
 *  
 *	Description:
 *	-----------
 *		Sets newstw->static_text.TextRect to appropriate values given 
 *		newstw->core.width and newstw->static_text.input_string.  The
 *		string is formatted if necessary.
 *		
 *		A newstw->core.width value of 0 tells this procedure to choose 
 *		its own size based soley on newstw->static_text.input_string.  
 *
 *	Inputs:
 *	------
 *
 *	Outputs:
 *	-------
 *
 *	Procedures Called
 *	-----------------
 *		Maxline
 *		RetCount
 *
 *************************************<->***********************************/
static void 
GetTextRect(newstw)
StaticTextWidget	newstw;
{
	int		numrets;
	Dimension	fheight, maxwin, maxlen;
	StaticTextPart	*stp;

	stp = &(newstw->static_text);
	/*
	 * Set the line height from the font structure.
	 */
	fheight = (Dimension) (newstw->primitive.font->ascent +
			       newstw->primitive.font->descent);

	/* Do the stripping stuff, if reqd before anything else */
		if (stp->strip) StripSpaces(newstw);

	if (!stp->recompute_size && newstw->core.width <= 0)
	    newstw->core.width = 1;
	    
	if (newstw->core.width)
	{
		/*
		 * We were requested with a specific width.  We must
		 * fit ourselves to it.
		 *
		 * The maximum available window width is...
		 */
		maxwin = newstw->core.width - (2 * stp->internal_width)
			- (2 * newstw->static_text.highlight_thickness);
		if (stp->wrap)
                {
			if ((maxlen = Maxline(newstw)) <= 
				maxwin)
				/*
				 * We fit without formatting.
				 */
				stp->TextRect.width = maxlen;
			else
			{
				stp->TextRect.width = maxwin; 
				/* 
				 * Make the string fit.
				 */
				FormatText(newstw);
			}
                }
		else
			stp->TextRect.width = Maxline(newstw);
	}
	else
		stp->TextRect.width = Maxline(newstw);
	/*
	 * See how tall the string wants to be.
	 */
	numrets = RetCount(stp->output_string);
		/* grep SC for comments */
	stp->TextRect.height = (Dimension) 
			((int)(fheight * numrets) + 
			 (int)(((numrets - 1) * (stp->line_space / 100.0)) * 
					fheight));

		/* SC:cast it to (int) because 1st part may be negative */
	if ((newstw->core.height) &&
		((int)(newstw->core.height - (2 * stp->internal_height)
			- (2 * newstw->static_text.highlight_thickness)) < 
			(int)stp->TextRect.height))
			/*
			 * Shorten the TextRect if the string wants
			 * to be too tall.
			 */
			stp->TextRect.height = newstw->core.height
				- (2 * stp->internal_height)
				- (2 * newstw->static_text.highlight_thickness);
}

/*************************************<->*************************************
 *
 *	static void SetSize(newstw)
 *		StaticTextWidget	newstw;
 *
 *	Description:
 *	-----------
 *		Copies newstw->static_text.input_string into output_string
 *
 *		Sets newstw->core.width, newstw->core.height, and
 *		newstw->static_text.TextRect appropriately, formatting the 
 *		string if necessary.
 *
 *		The Clip Rectangle is placed in the window.
 *
 *	Inputs:
 *	------
 *		stw = A meaningful StaticTextWidget.
 *
 *	Outputs:
 *	-------
 *
 *	Procedures Called
 *	-----------------
 *		strcpy
 *		GetTextRect
 *
 *************************************<->***********************************/
static void 
SetSize(newstw)
	StaticTextWidget	newstw;
{
	StaticTextPart	*stp;

	stp = &(newstw->static_text);
	/*
	 * Copy the input string into the output string.
	 */
	if (stp->output_string != NULL)
		XtFree(stp->output_string);
	stp->output_string = XtMalloc(_OlStrlen(stp->input_string)+1);
	strcpy(stp->output_string,stp->input_string);
	if (*(stp->output_string))
		/*
		 * If we have a string then size it.
		 */
		GetTextRect(newstw);
	else
	{
		stp->TextRect.width = 0;
		stp->TextRect.height = newstw->primitive.font->ascent +
				       newstw->primitive.font->descent;
	}

	/*
	 * Has a width been specified?
	 */
	if (newstw->core.width)
        {
		if ((int)(newstw->core.width	/* grep SC for comments */
			- (2 * newstw->static_text.highlight_thickness)
			- (2 * stp->internal_width)) > (int)stp->TextRect.width)
                {
			/*
			 * Use the extra space according to the gravity
			 * resource setting.
			 */
			switch (stp->gravity)
			{
				case EastGravity:
				case NorthEastGravity:
				case SouthEastGravity:
					stp->TextRect.x = (Position) (newstw->core.width -
						(newstw->static_text.highlight_thickness + 
						stp->TextRect.width + stp->internal_width));
				break;
				case WestGravity:
				case NorthWestGravity:
				case SouthWestGravity:
					stp->TextRect.x = (Position)(stp->internal_width + 
						newstw->static_text.highlight_thickness);
				break;
				default: /* grep SC for comments */
					stp->TextRect.x = (Position) ((int)(newstw->core.width
						- stp->TextRect.width) / 2);
				break;
			}
                }
		else
			/*
		 	* We go to the left.
		 	*/
			stp->TextRect.x = (Position) (newstw->static_text.highlight_thickness + stp->internal_width);
        }
	else
	{
		/*
		 * We go to the left.
		 */
		stp->TextRect.x = (Position) (newstw->static_text.highlight_thickness + stp->internal_width);
		newstw->core.width = stp->TextRect.width
			+ (2 * stp->internal_width)
			+ (2 * newstw->static_text.highlight_thickness);
	}
	/*
	 * Has a height been specified?
	 */
	if (newstw->core.height)
        {
		if ((int)(newstw->core.height - (2 * stp->internal_height)
			- (2 * newstw->static_text.highlight_thickness)) > 
			(int)stp->TextRect.height) /* grep SC for comments */
                {
			/*
			 * Use the extra space according to the gravity
			 * resource setting.
			 */
			switch (stp->gravity)
			{
				case NorthGravity:
				case NorthEastGravity:
				case NorthWestGravity:
					stp->TextRect.y = (Position) (stp->internal_height +
						newstw->static_text.highlight_thickness);
				break;
				case SouthGravity:
				case SouthEastGravity:
				case SouthWestGravity:
					stp->TextRect.y = (Position) (newstw->core.height -
						(newstw->static_text.highlight_thickness + 
						stp->TextRect.height + stp->internal_width));
				break;
				default: /* grep SC for comments */
					stp->TextRect.y = (Position) ((int)(newstw->core.height 
						- stp->TextRect.height)/ 2);
				break;
			}
                }
		else
                {
			/*
			 * We go to the top.
			 */
			stp->TextRect.y = (Position) (newstw->static_text.highlight_thickness + stp->internal_height);
                }
        }
	else
	{
		/*
		 * We go to the top.
		 */
		stp->TextRect.y = (Position) (newstw->static_text.highlight_thickness
			+ stp->internal_height);
		/*
		 * We add our size to the current size.
		 * (Primitive has already added highlight_thicknesses.)
		 */
		newstw->core.height = stp->TextRect.height
			+ (2 * stp->internal_height)
			+ (2 * newstw->static_text.highlight_thickness);
	}
/*
**  Keep intrinsics happy by enforcing a minimum size.
*/
	if (newstw->core.width <= 0) {
		newstw->core.width = 1;
	}

	if (newstw->core.height <= 0) {
		newstw->core.height = newstw->primitive.font->ascent +
				      newstw->primitive.font->descent;
	}
}

static void 
ProcessBackslashes(output,input)
	char	*output, *input;
{
	char *out, *in;

	out = output;
	in = input;
	while(*in)
		if (*in == '\\')
		{
			in++;
			switch (*in)
			{
				case 'n':
					*out++ = '\n';
				break;
				case 't':
					*out++ = '\t';
				break;
				case 'b':
					*out++ = '\b';
				break;
				case 'r':
					*out++ = '\r';
				break;
				case 'f':
					*out++ = '\f';
				break;
				default:
					*out++ = '\\';
					*out++ = *in;
				break;
			}
			in++;
		}
		else
			*out++ = *in++;
	*out = '\0';
}
/*************************************<->*************************************
 *
 *  static void Initialize (request, new, args, p_num_args)
 *  	Widget request, new;
 *		ArgList args;
 *		Cardinal *p_num_args;
 *  
 *	Description:
 *	-----------
 *		See XToolKit Documentation
 *
 *
 *	Inputs:
 *	------
 *
 *	Outputs:
 *	-------
 *
 *	Procedures Called
 *	-----------------
 *		Xmalloc
 *		ProcessBackslashes
 *		SetSize
 *
 *************************************<->***********************************/
/* ARGSUSED */
static void 
Initialize (req, new, args, p_num_args)
StaticTextWidget req, new;
ArgList args;
Cardinal *p_num_args;
{
	char *s;

	new->static_text.output_string = NULL;

	if (new->static_text.input_string != NULL)  {
		/*
		 * Copy the input string into local space.
		 */
		s = XtMalloc(_OlStrlen(new->static_text.input_string)+1);
		ProcessBackslashes(s,new->static_text.input_string);
		new->static_text.input_string = s;
	}
	else  {
		s = XtMalloc(1);
		*s = 0;
		new->static_text.input_string = s;
	}

	ValidateInputs(new);
	new->core.width = req->core.width;
	new->core.height = req->core.height;

 	new->static_text.line_table = (char **) XtMalloc(5 * sizeof(char *));
 	new->static_text.line_count = 5;

 	new->static_text.selection_mode = 0;
 	new->static_text.selection_start= (char *) NULL;
 	new->static_text.selection_end= (char *) NULL;
 	new->static_text.oldsel_start= (char *) NULL;
 	new->static_text.oldsel_end= (char *) NULL;
  	new->static_text.clip_contents= (char *) NULL;
 	new->static_text.ev_x = 0;
 	new->static_text.ev_y = 0;
 	new->static_text.old_x = 0;
 	new->static_text.old_y = 0;
 	new->static_text.highlight_thickness = 0;
	/* We basically need a stipple to draw inactive text. The
	 * stipple needs to be created for the current "screen" and
	 * with the "current visual". _OlgGetDeviceData() maintains
	 * a global linked list of device_recs corresponding to each 
	 * screen +  visual + scale combination. We just borrow one
	 * from that list. Note that this avoids creation of a pixmap
	 * for each instance of the statictext -JMK
	 */
	new->static_text.devData = _OlgGetDeviceData(new,
	 				OL_DEFAULT_POINT_SIZE);
	new->static_text.normal_GC = (GC)NULL;
	new->static_text.hilite_GC = (GC)NULL;

	SetSize(new);
}

/*************************************<->*************************************
 *
 *	static Boolean SetValues(current, request, new, last)
 *		StaticTextWidget current, request, new;
 *		Boolean last;
 *
 *	Description:
 *	-----------
 *		See XToolKit Documentation
 *
 *
 *	Inputs:
 *	------
 *
 *	Outputs:
 *	-------
 *
 *	Procedures Called
 *	-----------------
 *		ValidateInputs
 *		strcmp
 *		SetSize
 *		SetUpGCs
 *
 *************************************<->***********************************/
/* ARGSUSED */
static Boolean 
SetValues(current, request, new, args, num_args)
	StaticTextWidget current, request, new;
	ArgList		args;
	Cardinal *	num_args;
{
	Boolean	flag = FALSE;
	Boolean	newstring = FALSE;
	char	*newstr, *curstr;
	char	*s;
	Dimension	new_w, new_h;
	StaticTextPart *	newstp = &(new->static_text);
	StaticTextPart *	curstp = &(current->static_text);

	if (newstp->input_string != curstp->input_string) {
		newstring = TRUE;
		/*
		 * Copy the input string into local space.
		 */
		if (newstp->input_string == NULL)  {
			s = XtMalloc(1);
			*s = 0;
			}
		else
			s = XtMalloc(_OlStrlen(newstp->input_string)+1);
		ProcessBackslashes(s,newstp->input_string);
		/*
		 * Deallocate the old string.
		 */
		XtFree(curstp->input_string);
		/*
		 * Have everybody point to the new string.
		 */
		newstp->input_string = s;
		curstp->input_string = s;
		request->static_text.input_string = s;

		/*
		 * clear the selection
		 */
 		newstp->selection_mode = 0;
 		newstp->selection_start= (char *) NULL;
 		newstp->selection_end= (char *) NULL;
 		newstp->oldsel_start= (char *) NULL;
 		newstp->oldsel_end= (char *) NULL;
	}

	ValidateInputs(new);

#define	DIFFERENT(field)	(newstp->field != curstp->field)

	if ((newstring) ||
		DIFFERENT(strip) ||
		DIFFERENT(wrap) ||
		DIFFERENT(recompute_size) ||
		DIFFERENT(line_space) ||
		DIFFERENT(alignment) ||
		DIFFERENT(gravity) ||
		DIFFERENT(internal_height) ||
		DIFFERENT(internal_width) ||
		(request->primitive.font != current->primitive.font) ||
		((new->core.width <= 0) || (new->core.height <= 0)) ||
		(request->core.width != current->core.width) ||
		(request->core.height != current->core.height))
	{

		if (new->core.width <= 0) {
			OlWarning("StaticTextWidget: Cannot resize to a non-positive width.");
			new->core.width = 1;
		}
		if (new->core.height <= 0) {
			OlWarning("StaticTextWidget: Cannot resize to a non-positive height.");
			new->core.height = 1;
		}
#undef DIFFERENT
/*
**	If we're allowed to recompute our size, set height/width to zero
**	to indicate this.
*/
		if (newstp->recompute_size) {
			new->core.width = 0;
			new->core.height = 0;
		}

		/*
		 * Call SetSize to get the new size.
		 */
		SetSize(new);

		/*
		 * Save changes that SetSize does to the layout.
		 */
		new_w = new->core.width;
		new_h = new->core.height;
		/*
		 * In case our parent won't let us change size we must
		 * now restore the widget to the current size.
		 */
		new->core.width = current->core.width;
		new->core.height = current->core.height;
		SetSize(new);
		/*
		 * Reload new with the new sizes in order cause XtSetValues
		 * to invoke our parent's geometry management procedure.
		 */
		new->core.width = new_w;
		new->core.height = new_h;

		flag = TRUE;
	}

	if ((new->primitive.font_color != current->primitive.font_color) ||
	    (new->core.background_pixel != current->core.background_pixel) ||
	    (new->primitive.font != current->primitive.font) ||
	    (XtIsSensitive((Widget)new) != XtIsSensitive((Widget)current))) {
		if (XtIsRealized((Widget)new)) {
		    SetUpGCs(new,XtIsSensitive((Widget)new));
		}
		flag = TRUE;
	}
	/* JMK - Rebuild the linetable, if "string" has been changed.
		Earlier, the Redisplay routine used to take care of
		this,but with users doin crazy things, like changing
		the text for a KeyPress event, can't delay this !
	*/
	if (newstring)
		StBuildLineTable(new);
	
	return(flag);
}

/*************************************<->*************************************
 *
 *	static void Realize(w , valueMask, attributes)
 *		Widget              	w;
 *		XtValueMask         	*valueMask;
 *		XSetWindowAttributes	*attributes;
 *
 *	Description:
 *	-----------
 *		See XToolKit Documentation
 *
 *	Inputs:
 *	------
 *
 *	Outputs:
 *	-------
 *
 *	Procedures Called
 *	-----------------
 *		XtCreateWindow
 *		SetUpGCs
 *
 *************************************<->***********************************/
static void 
Realize(stw , valueMask, attributes)
StaticTextWidget		stw;
XtValueMask         	*valueMask;
XSetWindowAttributes	*attributes;
{

	XtCreateWindow((Widget)stw,InputOutput,(Visual *) CopyFromParent,
			*valueMask,attributes);
	SetUpGCs(stw,XtIsSensitive((Widget)stw));
}

/*************************************<->*************************************
 *
 *	static void Destroy(stw)
 *		StaticTextWidget	stw;
 *
 *	Description:
 *	-----------
 *		See XToolKit Documentation
 *
 *	Inputs:
 *	------
 *
 *	Outputs:
 *	-------
 *
 *	Procedures Called
 *	-----------------
 *		XtFree
 *		XtReleaseGC
 *
 *************************************<->***********************************/
static void 
Destroy(stw)
StaticTextWidget	stw;
{
	XtFree(stw->static_text.input_string);
	XtFree(stw->static_text.output_string);
	XtFree((char *)(stw->static_text.line_table));
	if (XtIsRealized((Widget)stw)) {
		XtReleaseGC((Widget)stw,stw->static_text.normal_GC);
		XtReleaseGC((Widget)stw,stw->static_text.hilite_GC);
	}

}

/*************************************<->*************************************
 *
 *	static void Redisplay(stw)
 *		StaticTextWidget	stw;
 *
 *************************************<->***********************************/
static void 
Redisplay(stw)
StaticTextWidget	stw;
{
 	XEvent	junk_event;
	int hpad, vpad;
	 
/*
** eat multiple exposes
*/

	while (XCheckWindowEvent(	XtDisplay(stw),
					XtWindow(stw),
					ExposureMask,
					&junk_event))
		;

	StBuildLineTable(stw);
	/* If we are insensitive, dont bother to highlight text .. */
	if (XtIsSensitive((Widget)stw)) {
		StDisplaySubstring(stw,
				stw->static_text.output_string,
				stw->static_text.output_string +
					strlen(stw->static_text.output_string),
				stw->static_text.normal_GC,
				True);
		StHighlightSelection(stw,True);
	}
	else {
		StDisplaySubstring(stw,
				stw->static_text.output_string,
				stw->static_text.output_string +
					strlen(stw->static_text.output_string),
				stw->static_text.normal_GC,
				False);
	}

/*
** draw the "clipping" rectangles along the south and east edges
 */
	hpad = vpad = stw->static_text.highlight_thickness;
	hpad += stw->static_text.internal_width;
	vpad += stw->static_text.internal_height;

	if (hpad > 0)
	    XClearArea(XtDisplay(stw), XtWindow(stw),
		stw->core.width - hpad, vpad,
		hpad, stw->core.height - vpad, False);
	if (vpad > 0)
	    XClearArea(XtDisplay(stw), XtWindow(stw),
		hpad, stw->core.height - vpad,
		stw->core.width - hpad - hpad, vpad, False);
}
/*************************************<->*************************************
 *
 *	static void Resize(stw)
 *		StaticTextWidget	stw;
 *
 *	Description:
 *	-----------
 *		See XToolKit Documentation
 *
 *	Inputs:
 *	------
 *
 *	Outputs:
 *	-------
 *
 *	Procedures Called
 *	-----------------
 *		SetSize
 *
 *************************************<->***********************************/
static void 
Resize(stw)
StaticTextWidget	stw;
{
	if (stw->core.width <= 0)
	{
		OlWarning("StaticTextWidget: Cannot resize to a non-positive width.");
		stw->core.width = 1;
	}
	if (stw->core.height <= 0)
	{
		OlWarning("StaticTextWidget: Cannot resize to a non-positive height.");
		stw->core.height = 1;
	}

	/*
	 * Same as at initialization except just look at the new widget.
	 */
	SetSize(stw);
}

/*
** Selection/Clipboard routines
*/

static void 
SelectStart(stw, event)
StaticTextWidget stw;
XEvent *event;
{
	TakeFocus((Widget) stw, event);
	StStartAction(stw, event);
	StAlterSelection(stw, StaticTextSelect);
	StEndAction(stw);
}

static void	
LosePrimary(stw, atom)
StaticTextWidget	stw;
Atom			*atom;
{

/*
** We make the start of the selection equal to the end of the selection,
** unhighlighting the text.
*/
	stw->static_text.selection_start = stw->static_text.selection_end;
 	stw->static_text.selection_mode = 0;
	StHighlightSelection(stw,True);
}


static void	
LoseClipboard(stw, atom)
StaticTextWidget	stw;
Atom			*atom;
{
	if ( stw->static_text.clip_contents) {
		XtFree ( stw->static_text.clip_contents);
		stw->static_text.clip_contents = 0;
	}
}

static Boolean	
ConvertSelection(stw, selection, target, type_return, value_return, length_return, format_return)
StaticTextWidget	stw;
Atom		*selection, *target, *type_return;
XtPointer	*value_return;
unsigned long	*length_return;
int		*format_return;
{
	int	i;
	char	*start, *end, *buffer;
	Atom	atom;
	Atom	*atoms;

if (*selection != XA_PRIMARY && *selection 
			!=  XA_CLIPBOARD(XtDisplay(stw))) {
		OlWarning ("stext:	Request for unknown selection ignored\n");
		return (False);
	}

if (*target == (atom = OlInternAtom(XtDisplay(stw), _OL_COPY_NAME))) {
		WriteToCB(stw);
		*value_return = NULL;
		*length_return = NULL;
		*format_return = NULL;
		*type_return = atom;
		return (False);
	}

else if (*target == (atom = OlInternAtom(XtDisplay(stw), _OL_CUT_NAME))) {
		OlWarning ("stext:	Not allowed to cut from static text\n");
		return (False);
	}

else if (*target == OlInternAtom(XtDisplay(stw), TARGETS_NAME)) {
      		*format_return = (int)(8*sizeof(Atom));
      		*length_return = (unsigned long)3;
      		atoms=(Atom *)
			MALLOC((unsigned)((*length_return)*(sizeof(Atom))));
      		atoms[0] = OlInternAtom(XtDisplay(stw), TARGETS_NAME);
      		atoms[1] = XA_STRING;
      		atoms[2] = OlInternAtom (XtDisplay(stw), LENGTH_NAME);
      		*value_return = (XtPointer)atoms;
      		*type_return = XA_ATOM;
      		return (True);
      }

else if (*selection == XA_PRIMARY && *target == XA_STRING) {

		StFetchSelection(stw, &start, &end);
		i = end - start;

		buffer = XtMalloc(1 + i);
		strncpy (buffer, start, i);
		buffer[i] = '\0';

		*value_return = buffer;
		*length_return = i;
		*format_return = 8;
		*type_return = XA_STRING;

		return (True);
	}

else if (*target == XA_STRING && *selection == XA_CLIPBOARD(XtDisplay(stw))) {
		buffer = XtMalloc(_OlStrlen(stw->static_text.clip_contents) + 1);
		strcpy (buffer, stw->static_text.clip_contents);

		*value_return = buffer;
		*length_return = _OlStrlen(stw->static_text.clip_contents) + 1;
		*format_return = 8;
		*type_return = XA_STRING;
		return (True);
	}

#ifdef sun      

else if (*target == OlInternAtom (XtDisplay(stw), LENGTH_NAME)) {

		int *intbuffer;

       		intbuffer = (int *) XtMalloc(sizeof(int));
       		*intbuffer = (int) (strlen (stw->static_text.clip_contents));
       	 	*value_return = (XtPointer)intbuffer;
        	*length_return = 1;
        	*format_return = sizeof(int) * 8;
        	*type_return = (Atom) *target;
		return (True);
      }

#endif 

else {

#ifdef  sun
           	char        *atom;
           	static char prefix[] = "_SUN_SELN";
 
	        atom = XGetAtomName(XtDisplay(stw), *target);
 
                if (strncmp(prefix, atom, strlen(prefix)) != 0)
#endif 
     		      OlWarning("StaticText: Can't convert");
#ifdef  sun
           	XFree(atom);
#endif
	   	return (False);
   } /* else */     

} /* ConvertSelection */


static void 
SelectAdjust(stw, event)
StaticTextWidget stw;
XEvent *event;
{
	TakeFocus((Widget) stw, event);
	StStartAction(stw, event);
	StAlterSelection(stw, StaticTextAdjust);
	StEndAction(stw);
}

static void
WriteToCB(stw)
StaticTextWidget	stw;
{
	int	i;
	char	*buffer;
	char	*selstart, *selend;
	
	StFetchSelection(stw, &selstart, &selend);
	i = selend - selstart;
	if (stw->static_text.clip_contents != NULL)
		XtFree(stw->static_text.clip_contents);

	stw->static_text.clip_contents = XtMalloc(1 + i);
	buffer = stw->static_text.clip_contents;
	strncpy (buffer, selstart, i);
	buffer[i] = '\0';

	if (!XtOwnSelection(	(Widget)stw,
				XA_CLIPBOARD(XtDisplay(stw)),
				stw->static_text.time,
				ConvertSelection,
				LoseClipboard,
				NULL))
		OlWarning("stext:	We didn't get the selection!\n");
}

/*
** This routine sets the start-of- and end-of-selection points, checks for
** multiclicks and increments the select mode appropriately,
*/

static void 
StStartSelection (stw, position, motion)
StaticTextWidget stw;
char	*position;
Boolean motion;
{
	static int last_time;

	if ( stw->static_text.time - last_time < 500) {
		stw->static_text.selection_mode =
				(stw->static_text.selection_mode + 1) % 
				NUM_SELECTION_TYPES;
	}

	else {
		stw->static_text.selection_mode = 0;
	}

	last_time = stw->static_text.time;

	stw->static_text.selection_start = position;
	stw->static_text.selection_end = position;
}

/*
** This routine just sets the selection end to the current position.
*/

static void 
StExtendSelection (stw, position)
StaticTextWidget stw;
char	*position;
{
	stw->static_text.selection_end = position;
}

/*
** This routine figures out what the widget's selection would be in
** the current mode {char, word, line, all}, and returns ptrs to the
** start and finish of it.
*/

static void
StFetchSelection (stw,start,finish)
StaticTextWidget stw;
char **start, **finish;
{
	(*select_table[stw->static_text.selection_mode]) (
			stw->static_text.selection_start,
			stw->static_text.selection_end,
			start,
			finish,
			stw->static_text.output_string);
}

/*
**  The following family of functions implements different types of selection.
**  All are passed two char *'s indicating the two mouse positions
**  input by the user, two char **'s which will be set to
**  the real start and end of the selection in the current mode,
**  and a pointer to the start of the string.
**
**  The user-supplied start need not be less than the user-supplied end,
**  but the result start will be.
**
*/

/*
** Select char by char.
*/

static void
SelectChar(inputstart,inputend,start,end,stringstart)
char *inputstart, *inputend;
char **start, **end;
char *stringstart;
{
	*start = _OlMin(inputstart, inputend);
	*end = _OlMax(inputstart, inputend);
}

/*
** Select word by word.
*/

static void
SelectWord(inputstart,inputend,start,end,stringstart)
char *inputstart, *inputend;
char **start, **end;
char *stringstart;
{
	char 	*temp;

	temp = _OlMin(inputstart, inputend) - 1;

	while (	(int)temp >= (int)stringstart && 
			*temp != ' ' && *temp != '\t' && *temp != '\n' ) {
		temp--;
	}

	*start = temp + 1;

	temp = _OlMax(inputstart, inputend);
	while (	*temp && *temp != ' ' && *temp != '\t' && 
		*temp != '\n') {
		temp++;
	}
	*end = temp;
}

static void
SelectLine(inputstart,inputend,start,end,stringstart)
char *inputstart, *inputend;
char **start, **end;
char *stringstart;
{
	char 	*temp;

	temp = _OlMin(inputstart, inputend) - 1;

	while (	(int)temp >= (int)stringstart && *temp != '\n') {
		temp--;
	}

	*start = temp + 1;

	temp = _OlMax(inputstart, inputend);
	while (	*temp && *temp != '\n') {
		temp++;
	}
	*end = temp;
}

static void
SelectAll(inputstart,inputend,start,end,stringstart)
char *inputstart, *inputend;
char **start, **end;
char *stringstart;
{
	*start = stringstart;
	*end = stringstart;
	while (	**end) {
		(*end)++;
	}
}

static void
StAlterSelection (stw, mode)
StaticTextWidget     stw;
int      mode;   /* StaticTextStart, StaticTextAdjust, StaticTextEnd */
{
	char	*position;

	position = StPositionForXY (	stw, 
					(Position) stw->static_text.ev_x, 
					(Position) stw->static_text.ev_y);

	if (position == 0)	/* not on any text */
		return;

	if (!XtOwnSelection(	(Widget)stw,
				XA_PRIMARY,
				stw->static_text.time,
				ConvertSelection,
				LosePrimary,
				NULL)) {

		printf("We didn't get the selection!\n");
	}

	switch (mode) {

	case StaticTextSelect: 
		StStartSelection (stw, position,True);
		StHighlightSelection(stw,False);
		break;

	case StaticTextAdjust: 
            	StExtendSelection (stw, position);
		StHighlightSelection(stw,False);
		break;
	}
}

/*
** This routine redisplays the minimum
** span of text necessary to indicate a new selection.
**
** Forceit is True if the current selection might be identical to the old
** one but we want to force full redisplay anyway (eg, called from Redisplay)
**
** If the new start and end are the same, there is no current selection.
*/

static void
StHighlightSelection(stw,forceit)
StaticTextWidget	stw;
Boolean	forceit;
{
	char	*old_start = stw->static_text.oldsel_start;
	char	*old_end = stw->static_text.oldsel_end;
	char	*new_start, *new_end;
	Position	x,y;

	StFetchSelection(stw,&new_start, &new_end);

	if ((forceit != True) && (old_start == new_start && old_end == new_end))
		return;			/* new selection identical to old */

	if (!new_start || !new_end)	/* no selection set */
		return;
/*
** First selection ever?
*/
	if (!old_start && !old_end) {
		StDisplaySubstring(	stw,
					_OlMin(new_start,new_end),
					_OlMax(new_start,new_end),
					stw->static_text.hilite_GC,
					True);
		StXYForPosition(stw,stw->static_text.selection_start,&x, &y);
	}
/*
** Is there no current selection?
*/

	if (new_start == new_end) {
		StDisplaySubstring(	stw,
					old_start,
					old_end,
					stw->static_text.normal_GC,
					True);
		StXYForPosition(stw,stw->static_text.selection_start,&x, &y);
	}

/*
** Has the selection gotten smaller on the left?
*/
	else if (old_end == new_end && new_start > old_start) {
		StDisplaySubstring(	stw,
					old_start,
					new_start,
					stw->static_text.normal_GC,
					True);
	}

/*
** Has the selection gotten smaller on the right?
*/
	else if (old_start == new_start && new_end < old_end) {
		StDisplaySubstring(	stw,
					new_end,
					old_end,
					stw->static_text.normal_GC,
					True);
	}


/*
** Has it gotten larger on the right?
*/
	else if (old_start == new_start && new_end > old_end) {
		StDisplaySubstring(	stw,
					old_end,
					new_end,
					stw->static_text.hilite_GC,
					True);
	}
/*
** Has it gotten larger on the left?
*/
	else if (old_end == new_end && new_start < old_start) {
		StDisplaySubstring(	stw,
					new_start,
					old_start,
					stw->static_text.hilite_GC,
					True);
	}

/*
** Let's give up and just update the whole bloody thing.
*/
	else {
		StDisplaySubstring(	stw,
					old_start,
					old_end,
					stw->static_text.normal_GC,
					True);
		StDisplaySubstring(	stw,
					new_start,
					new_end,
					stw->static_text.hilite_GC,
					True);
		StXYForPosition(stw,stw->static_text.selection_start,&x, &y);
	}

	stw->static_text.oldsel_start = new_start;
	stw->static_text.oldsel_end = new_end;
}

/*
** Given a static text widget and a char * within it, return the 
** (x,y) position of the lower left corner of the specified character.
*/

static void
StXYForPosition(stw,position,px,py)
StaticTextWidget	stw;
char	*position;
Position	*px, *py;
{
	XFontStruct	*font;
	XRectangle	*cliprect;
	Dimension	delta;
	int	line;
	StaticTextPart	*stp = &(stw->static_text);

	font = stw->primitive.font;
	cliprect = &(stp->TextRect);
/*
** Figure out which line the char belongs to, and set the Y value.
*/
	line = 0; 
	while (	stp->line_table[line] &&
			position >= stp->line_table[line]) {
		line++;
	}

	line--;

	delta = ((stp->line_space / 100.0) + 1) * 
				(font->descent + font->ascent);

	*py = cliprect->y + (Position) ((line * delta) + font->ascent);

/*
** And what is the X-coordinate for this specific char?
*/

	*px =	(Position) StGetOffset(stw, stp->line_table[line]) +
		XTextWidth(	font, 
				stp->line_table[line],
				position - stp->line_table[line]);
}

/*
** Figure the X offset for the given line with the widget's alignment.
*/

static Dimension
StGetOffset(stw,pline)
StaticTextWidget stw;
char	*pline;
{
	Dimension xoff;
	int i;
	StaticTextPart	*stp = &(stw->static_text);
	XRectangle	*cliprect = &(stp->TextRect);
	char	*str1;
	XFontStruct	*font = stw->primitive.font;
	switch (stp->alignment) {

	case OL_LEFT:
		xoff = 0;
		break;

	case OL_CENTER:
		str1 = pline;
		for (i = 0; (*str1 && (*str1 != '\n')); i++, str1++)
			;
			/* SC: this is the only one I have question:
				is it OK to cast to (Dimension) */
		xoff = (Dimension) ((int)(cliprect->width - XTextWidth(font, pline, i)) / 2 );
		break;

	case OL_RIGHT:
		str1 = pline;
		for (i = 0; (*str1 && (*str1 != '\n')); i++, str1++)
			;
		xoff = (Dimension) (cliprect->width -
			XTextWidth(font, pline, i));
		break;
	default:  
/*
** How did we get here? 
*/
		OlWarning("StaticTextWidget: An Unknown Alignment has crept into the code\n");
		xoff = 0;
		break;
	}

	xoff += (Dimension) (cliprect->x);
	return (xoff);
}

/* 
 * This routine maps an x and y position in a window that is displaying text
 * into the corresponding char * into the source.
 */

/*--------------------------------------------------------------------------+*/
static char *
StPositionForXY (stw, x, y)
/*--------------------------------------------------------------------------+*/
StaticTextWidget stw;
Position x,y;
{
	int	i, line;
	Dimension	y_delta; 
	int	templine;
	char	*tempstring;
	char	*result;
	StaticTextPart	*stp;
	XFontStruct	*font;

	stp = &(stw->static_text);
	font = stw->primitive.font;

/*
** Ensure the event is not outside the widget (This can happen with drags)
*/

	if (x < 0 || x > (Position) stw->core.width) {
		return (0);
	}
	
	if (y < 0 || y > (Position) stw->core.height) {
		return (0);
	}

/*
** Now figure out which line we're on...
*/

	y_delta = (Dimension) (((stp->line_space / 100.0) + 1) * 
			(font->descent + font->ascent));

	if (y_delta != 0) {
		for (	line = 0; 
			(int) ((line+1) * y_delta) < (int) (y - stp->TextRect.y);
			(line)++)
			;
	}
	else {
		line = 0;
	}

	/*
	** If line is 'beyond' the intialized string table, the user
	** clicked in "no-mans" land!
	*/
	if (line >= stp->line_count)
		return(0);

	tempstring = stp->line_table[line];

	if (!tempstring)
		return (0);

/*
** now hunt for the right character within the line...
*/
	x -= (Position) StGetOffset(stw,tempstring);

	for (i = 0; tempstring[i] && XTextWidth(font,tempstring,i+1) < x; i++)
		if (tempstring[i] == '\n')
			break;

	result = tempstring + i;
	return result;
}

static void
StStartAction(stw, event)
StaticTextWidget stw;
XEvent *event;
{
	if (event) {
		stw->static_text.time = event->xbutton.time;
		stw->static_text.ev_x = event->xbutton.x;
		stw->static_text.ev_y = event->xbutton.y;
	}
}

static void
StEndAction(stw)
StaticTextWidget stw;
{
}

/*************************************<->*************************************
 *
 *	static void StDisplaySubstring(stw,start,finish,gc)
 *		StaticTextWidget	stw;
 *		char	*start, *finish;
 *		GC	gc;
 *
 *	Description:
 *		Display the string from "start" to "finish" with the
 *		supplied GC.  Include "start" but not "finish".
 *
 *************************************<->***********************************/
static void 
StDisplaySubstring(stw,start,finish,gc,isSensitive)
StaticTextWidget	stw;
char	*start, *finish;
GC	gc;
Boolean isSensitive;
{
	int	i;
	Position	cur_x, cur_y;	/* Current start of baseline */
	Dimension	y_delta;	/* Absolute space between baselines */
	Dimension	x_delta;	/* Left bearing of first char in line */
	char	*str1, *str2, *str3;
	XFontStruct	*font;
	XCharStruct	overall;
	StaticTextPart	*stp;
	int		(*drawFunc)();

/*
 * This is to save typing for me and
 * pointer arithmetic for the machine.
 */
	stp = &(stw->static_text);
	str1 = str2 = start;
	font = stw->primitive.font;

/*
 * Watch out for null strings.
 */

	if (!start || !*start)
		return;
	/* XDrawImageString enforces fillstyle = FillSolid (ref man).
	 * Hence we cannot use this for drawing insensitive text.
	 * However, its quite handy for drawing selected/highlighted
	 * stuff. So we switch between these two funcs as reqd .. -JMK
	 */
	drawFunc = (isSensitive ? XDrawImageString : XDrawString);

	while(*str1 && (str1 < finish)) {

/*
 * Find where the first char of the string goes on-screen
 */
		StXYForPosition(stw, str1, &cur_x, &cur_y);
/*
* Look for a newline or end-of-string and count characters.
*/
		str2 = str1;
		for(	i = 0; 
			(*str1 && (*str1 != '\n') && (str1 < finish)); 
			i++, str1++)
			;
/*
* Did we get anything?  If so, write text to window.
*/
		if (i) {

#ifdef sun
			(*drawFunc)(XtDisplay(stw), XtWindow(stw),
						gc, cur_x, cur_y, str2,i);
#else
			XDrawImageString(	XtDisplay(stw), XtWindow(stw), 
						gc, cur_x, cur_y, str2,i);
#endif
		}
/*
* Move to the next line.
*/
		if (*str1)
			str1++; /* Step past the \n */
	}
}

static void
StBuildLineTable(stw)
StaticTextWidget	stw;
{
	char	*str1 = stw->static_text.output_string;
	int	cur_line = 0;
	int	i;
	char	c;
	StaticTextPart	*stp = &(stw->static_text);

	while (*str1) {
		stp->line_table[cur_line++] = str1;
		for( i = 0; ( *str1 && (*str1 != '\n')); i++, str1++)
			;
		if (*str1) {
		    str1++;
		    if (cur_line >= stp->line_count) {
			stp -> line_count += stp->line_count;
			stp->line_table =  (char **)
				XtRealloc (	(char *)(stp->line_table), 
						stp->line_count*sizeof(char *));
		    }
		}
	}
	for (i = cur_line; i < stp->line_count; i++)
		stp->line_table[i] = NULL;
}

/*
 *  ActivateWidget - this routine is used to activate the text related
 *			operation.
 *
 *		     currently, it only handles OL_COPY.
 */

static Boolean
ActivateWidget OLARGLIST((w, type, call_data))
	OLARG( Widget,		w)
	OLARG( OlVirtualName,	type)
	OLGRA( XtPointer,	call_data)
{
	Boolean consumed = False;

	switch (type)
	{
		case OL_COPY:
			consumed = True;
			WriteToCB((StaticTextWidget)w);
			break;
		default:
			break;
	}
	return (consumed);
} /* end of ActivateWidget */

/*
 *  HandleButton: this routine handles the ButtonPress and ButtonRelease
 *			events.
 *
 *	note: now this widget is only interested in a perfect match
 *		of a coming event. e.g., ctrl<selectBtn> won't come
 *		in as OL_SELECT, this is the only difference between
 *		the old way and this one.
 */
static void
HandleButton (w, ve)
	Widget		w;
	OlVirtualEvent	ve;
{
	switch (ve->virtual_name)
	{
		case OL_SELECT:
			ve->consumed = True;
			if (ve->xevent->type == ButtonPress)
				SelectStart ((StaticTextWidget)w, ve->xevent);
			else
				SelectAdjust ((StaticTextWidget)w, ve->xevent);
			break;
		case OL_ADJUST:
			if (ve->xevent->type == ButtonRelease)
			{
				ve->consumed = True;
				SelectAdjust((StaticTextWidget)w, ve->xevent);
			}
			break;
		default:
			break;
	}
} /* end of HandleButton */

/*
 *  HandleMotion: this routine handles the Montion events
 */
static void
HandleMotion(w, ve)
	Widget		w;
	OlVirtualEvent	ve;
{
	switch (ve->virtual_name)
	{
		case OL_SELECT:
		case OL_ADJUST:
			ve->consumed = True;
			SelectAdjust((StaticTextWidget)w, ve->xevent);
			break;
		default:
			break;
	}
} /* end of HandleMotion */

static void
TakeFocus(w, event)
	Widget		w;
	XEvent *	event;
{
#define HAS_FOCUS(w)	(((StaticTextWidget)(w))->primitive.has_focus == TRUE)

	if (!HAS_FOCUS(w) && _OlMouseless(w))
	{
#if 1 /* take it out after removing pointer warping for the dft highlighting */
		Window		junk_win;
		int		junk_xy, x, y;
		unsigned int	junk_mask;

		XQueryPointer(XtDisplay(w), XtWindow(w), &junk_win,
				&junk_win, &junk_xy, &junk_xy,
				&x, &y, &junk_mask);
		(void) OlCallAcceptFocus((Widget)w, event->xbutton.time);
		XWarpPointer(XtDisplay(w),None,XtWindow(w),0,0,0,0,x,y);
#else
		(void) OlCallAcceptFocus(w, event->xbutton.time);
#endif
	}
#undef HAS_FOCUS
} /* end of TakeFocus */

/* Routine to strip leading/trailing spaces from a buffer, which can
 * contain a numer of lines -JMK 
*/
static void
StripSpaces(stw)
StaticTextWidget stw;
{
        StaticTextPart *stp = &(stw->static_text);
        int alignment = stw->static_text.alignment;
        char *p1,*p2,*old_p2;

        p1 = p2 = stp->output_string;

        while (*p1) {

        /*
         *      skip leading blanks ...
        */
                if ((alignment == OL_LEFT) || (alignment == OL_CENTER))
                        while (*p1 == ' ') p1++;

        /*
         *      copy over valid chars. Use of old_p2 ? ref below
        */
                old_p2 = p2;
                while ((*p1 != '\n') && (*p1 != '\0'))
                        *p2++ = *p1++;

        /*
         *      skip trailing blanks ..
        */
                if (((alignment == OL_RIGHT) || (alignment == OL_CENTER))
                                && (p2 > old_p2)) {
        /* NOTE: What if the a line consists only of spaces ?!
         *      -> below "--p2" might go before buffer_beginning .
         *      For that special case, we bypass this loop, using old_p2 -
         *      as in that case, the prev 'while' loop would be skipped !
        */
                        while (*--p2 == ' ');
                        p2++;
                }
        /*
         *      Copy over '\n' OR '\0'
        */
                *p2 = *p1;
                if (*p1 == '\0')
                        break;
                p1++ , p2++;
        }

        /*
         *      Below reqd, if '\0' follows '\n'
        */
        if (*p2) *p2 = '\0';
}
