% @(#)args_cps.cps 1.9 91/07/24 Copyright 1990-91 Sun Microsystems
%
% This file is a product of Sun Microsystems, Inc. and is provided for
% unrestricted use provided that this legend is included on all tape
% media and as a part of the software program in whole or part.  Users
% may copy or modify this file without charge, but are not authorized to
% license or distribute it to anyone else except as part of a product
% or program developed by the user.
% 
% THIS FILE IS PROVIDED AS IS WITH NO WARRANTIES OF ANY KIND INCLUDING THE
% WARRANTIES OF DESIGN, MERCHANTIBILITY AND FITNESS FOR A PARTICULAR
% PURPOSE, OR ARISING FROM A COURSE OF DEALING, USAGE OR TRADE PRACTICE.
% 
% This file is provided with no support and without any obligation on the
% part of Sun Microsystems, Inc. to assist in its use, correction,
% modification or enhancement.
% 
% SUN MICROSYSTEMS, INC. SHALL HAVE NO LIABILITY WITH RESPECT TO THE
% INFRINGEMENT OF COPYRIGHTS, TRADE SECRETS OR ANY PATENTS BY THIS FILE
% OR ANY PART THEREOF.
% 
% In no event will Sun Microsystems, Inc. be liable for any lost revenue
% or profits or other special, indirect and consequential damages, even
% if Sun has been advised of the possibility of such damages.
% 
% Sun Microsystems, Inc.
% 2550 Garcia Avenue
% Mountain View, California  94043

cdef ps_arglib_start()
    /findpackage where {
	pop
	/NeWS 3 0 findpackage beginpackage
	/TNTCore 3 0 findpackage beginpackage
    } if
    /tnt_ParsedArgs growabledict def

cdef ps_arglib_finish()
    /findpackage where {
	pop endpackage endpackage
    } if

cdef ps_arg0(string progname)
    tnt_ParsedArgs /Command progname put

cdef ps_scale(int scale)
    tnt_ParsedArgs /Scale scale put

cdef ps_size(w, h)
    tnt_ParsedArgs /Size [w h] put

cdef ps_position(x, y)
    tnt_ParsedArgs /Position [x y] put

cdef ps_label(string str)
    tnt_ParsedArgs /Label str put

cdef ps_fgc(float r, float g, float b)
    tnt_ParsedArgs /FG r g b rgbcolor put

cdef ps_bgc(float r, float g, float b)
    tnt_ParsedArgs /BG r g b rgbcolor put

cdef ps_fg(string color)
    color /color /convert ClassDefaultsService send {
	tnt_ParsedArgs /FG 3 -1 roll put
    } if

cdef ps_bg(string color)
    color /color /convert ClassDefaultsService send {
	tnt_ParsedArgs /BG 3 -1 roll put
    } if

cdef ps_iconlabel(string label)
    tnt_ParsedArgs /IconLabel label put

cdef ps_iconic(postscript bool)
    tnt_ParsedArgs /Iconic bool put

cdef ps_iconposition(x, y)
    tnt_ParsedArgs /IconPosition [x y] put

cdef ps_font(postscript which, string fontname)
    fontname /font /convert DefaultsService send {
	tnt_ParsedArgs which 3 -1 roll put
    } if
