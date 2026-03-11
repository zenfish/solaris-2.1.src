#
# Makefile for the OpenWindows tnt demos
#
# @(#)Makefile	1.11 92/05/06
#

#
# Copyright (c) 1991 by Sun Microsystems, Inc.
#

#
# This file is a product of Sun Microsystems, Inc. and is provided for
# unrestricted use provided that this legend is included on all tape
# media and as a part of the software program in whole or part.  Users
# may copy or modify this file without charge, but are not authorized to
# license or distribute it to anyone else except as part of a product
# or program developed by the user.
# 
# THIS FILE IS PROVIDED AS IS WITH NO WARRANTIES OF ANY KIND INCLUDING THE
# WARRANTIES OF DESIGN, MERCHANTIBILITY AND FITNESS FOR A PARTICULAR
# PURPOSE, OR ARISING FROM A COURSE OF DEALING, USAGE OR TRADE PRACTICE.
# 
# This file is provided with no support and without any obligation on the
# part of Sun Microsystems, Inc. to assist in its use, correction,
# modification or enhancement.
# 
# SUN MICROSYSTEMS, INC. SHALL HAVE NO LIABILITY WITH RESPECT TO THE
# INFRINGEMENT OF COPYRIGHTS, TRADE SECRETS OR ANY PATENTS BY THIS FILE
# OR ANY PART THEREOF.
# 
# In no event will Sun Microsystems, Inc. be liable for any lost revenue
# or profits or other special, indirect and consequential damages, even
# if Sun has been advised of the possibility of such damages.
# 
# Sun Microsystems, Inc.
# 2550 Garcia Avenue
# Mountain View, California  94043
#

SOURCEDIR		= ../..

include ${SOURCEDIR}/config/Master.cfg

SCRIPT			=		\
			circles		\
			fontview	\
			gallery		\
			magnify		\
			manual.colors	\
			pixelview	\
			pizzatool	\
			rap		\
			rubbertext	\
			sampler_tnt	\
			text

MANPAGE			=		\
			circles.6	\
			fontview.6	\
			gallery.6	\
			magnify.6	\
			manual.colors.6	\
			pizzatool.6	\
			pixelview.6	\
			rap.6		\
			rubbertext.6	\
			sampler_tnt.6	\
			text.6

INSTALL.script.dir	= ${DEST.demo}
INSTALL.manpage.dir	= ${DEST.man6}

MAKE.install.target	= install_script install_man

include ${RULESET.include}
