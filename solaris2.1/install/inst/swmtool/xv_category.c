/*
 * Copyright (c) 1992 SunSoft, Inc.  All Rights Reserved
 */

#ident  "@(#)xv_category.c 1.1 92/06/22"

#include "ui.h"
#include "swmtool.h"
#include <string.h>
#include <stdlib.h>
#include <unistd.h>

static	int	last_selected;	/* for "reset" */

void
#ifdef __STDC__
InitCategory(void)
#else
InitCategory()
#endif
{
	Xv_opaque list = BaseMenu_CatWin->CatList;
	Media	*media = get_media();
	Category *catp;
	char	*lastname = (char *)0;
	int	nrows = (int)xv_get(list, PANEL_LIST_NROWS);
	int	row = (int)xv_get(list, PANEL_LIST_FIRST_SELECTED);

	if (row != -1)	/* previous selection */
		lastname =
		    xstrdup((char *)xv_get(list, PANEL_LIST_STRING, row));

	if (nrows > 0)
		xv_set(list, PANEL_LIST_DELETE_ROWS, 0, nrows, NULL);

	if (media != (Media *)0) {
		nrows = 0;
		for (catp = &media->med_categories;
		    catp; catp = catp->cat_next) {
			xv_set(list,
				PANEL_LIST_INSERT,	nrows,
				PANEL_LIST_STRING,	nrows,	catp->cat_name,
				PANEL_LIST_CLIENT_DATA,	nrows,	catp,
				NULL);
			/*
			 * Select the previously-selected category
			 */
			if (lastname != (char *)0 &&
			    strcmp(lastname, catp->cat_name) == 0) {
				xfree(lastname);
				lastname = (char *)0;
				xv_set(list,
					PANEL_LIST_SELECT, nrows, TRUE, NULL);
			}
 			nrows++;
		}
		/*
		 * If no previous selection or we
		 * didn't find the previous selection
		 * in the current list of categories,
		 * select the first category ("All").
		 */
		if (row == -1 || lastname != (char *)0)
			xv_set(list, PANEL_LIST_SELECT, 0, TRUE, NULL);
	}
	xfree(lastname);
	SetCategory();
}

void
#ifdef __STDC__
SetCategory(void)
#else
SetCategory()
#endif
{
	Xv_opaque list = BaseMenu_CatWin->CatList;
	Category *catp;
	int	row;

	row = (int)xv_get(list, PANEL_LIST_FIRST_SELECTED);
	last_selected = row;
	if (row == -1) {
		catp = (Category *)0;
		xv_set(Base_BaseWin->BaseCat, PANEL_VALUE, "", NULL);
	} else {
		catp = (Category *)xv_get(list, PANEL_LIST_CLIENT_DATA, row);
		xv_set(Base_BaseWin->BaseCat,
			PANEL_VALUE,	catp->cat_name,
			NULL);
	}
	set_category(catp);
}

void
#ifdef __STDC__
ResetCategory(void)
#else
ResetCategory()
#endif
{
	Xv_opaque list = BaseMenu_CatWin->CatList;
	int	row = last_selected;

	if (row != -1)
		xv_set(list, PANEL_LIST_SELECT, row, TRUE, NULL);
	else {
		row = (int)xv_get(list, PANEL_LIST_FIRST_SELECTED);
		xv_set(list, PANEL_LIST_SELECT, row, FALSE, NULL);
	}
}
