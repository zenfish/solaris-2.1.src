/* LINTLIBRARY */

/*
 *	Copyright (c) 1989-1992 Sun Microsystems, Inc.  All Rights Reserved.
 *	Sun considers its source code as an unpublished, proprietary
 *	trade secret, and it is available only under strict license
 *	provisions.  This copyright notice is placed here only to protect
 *	Sun in the event the source is deemed a published work.  Dissassembly,
 *	decompilation, or other means of reducing the object code to human
 *	readable form is prohibited by the license agreement under which
 *	this code is provided to the user or company in possession of this
 *	copy.
 *	RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the
 *	Government is subject to restrictions as set forth in subparagraph
 *	(c)(1)(ii) of the Rights in Technical Data and Computer Software
 *	clause at DFARS 52.227-7013 and in similar clauses in the FAR and
 *	NASA FAR Supplement.
 */


#ifndef sw_release_h_INCLUDED
#define sw_release_h_INCLUDED

/*
 * The following macros are defined in this file:
 *	SW_TOOL_IDENT(toolname, toolid)		For executable, near main()
 *	SW_SRC_IDENT(sccsid)			For source files
 *	SW_HDR_IDENT(sccsid)			For header files
 *
 * They are all intended to be given as the argument to #ident:
 *	#ident SW_SRC_IDENT(%\M% %\I% %\E%)
 * (The backslashes should not be used in actual code)
 */



#define SW_PRODUCT_NAME		SW2.0_Alpha
#define SW_PRODUCT_NAME_STRING	"SW2.0"
#define SW_PRODUCT_DATE		92/02/05
#define SW_IDENT_HDR		@(#)RELEASE VERSION
#define SW_RELEASE_STR(s)	SW_RELEASE_STR2(s)
#define SW_RELEASE_STR2(s)	#s

#if (!defined(__STDC__) && !defined(__cplusplus))
/*
 *	K&R C
 */
#define SW_TOOL_IDENT(toolname,toolid) "SW2.0"
#define SW_SRC_IDENT(filename) "SW2.0"
#define SW_HDR_IDENT(filename) "SW2.0"
#else
/*
 * ANSI c or C++
 */
#define SW_TOOL_IDENT(toolname,toolid) \
	SW_RELEASE_STR(SW_IDENT_HDR SW_PRODUCT_NAME	toolname toolid	SW_PRODUCT_DATE)
#define SW_SRC_IDENT(filename) \
	SW_RELEASE_STR(SW_PRODUCT_NAME	filename)
#define SW_HDR_IDENT(filename) \
	SW_RELEASE_STR(SW_PRODUCT_NAME	filename)
#endif

/*
 * default expiration date for this release
 */
#define SW_TB_EXPIRE_YEAR 1992
#define SW_TB_EXPIRE_MONTH 9

#ident SW_HDR_IDENT(release.h 1.10 92/03/02)

#endif
