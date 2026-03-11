#ifndef lint
static char sccsid[]="@(#)fm.seln.c	4.3 24 Feb 1992 Copyright 1987-1991 Sun Microsystems, Inc.";
#endif

/*
 *  Copyright (c) 1987-1991 Sun Microsystems, Inc.
 *  All Rights Reserved.
 *
 *  Sun considers its source code as an unpublished, proprietary
 *  trade secret, and it is available only under strict license
 *  provisions.  This copyright notice is placed here only to protect
 *  Sun in the event the source is deemed a published work.  Dissassembly,
 *  decompilation, or other means of reducing the object code to human
 *  readable form is prohibited by the license agreement under which
 *  this code is provided to the user or company in possession of this
 *  copy.
 *
 *  RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the
 *  Government is subject to restrictions as set forth in subparagraph
 *  (c)(1)(ii) of the Rights in Technical Data and Computer Software
 *  clause at DFARS 52.227-7013 and in similar clauses in the FAR and
 *  NASA FAR Supplement.
 */ 

#include <stdio.h>
#include <string.h>

#include <xview/xview.h>
#include <xview/seln.h>
#include <xview/canvas.h>
#include <xview/scrollbar.h>
#include <xview/panel.h>

#include "fm.h"
#include "fm.extern.h"

#define PRIMARY_CHOICE    0  /* get/set the primary selection */
#define SECONDARY_CHOICE  1  /* get/set the secondary selection */
#define SHELF_CHOICE    2  /* get/set the shelf */

#define FIRST_BUFFER    0
#define NOT_FIRST_BUFFER  1


