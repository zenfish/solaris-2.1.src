% @(#)font_cps.cps 1.18 92/05/06 Copyright 1990-91 Sun Microsystems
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


cdef cps_fontinit()
    /Ytransform { % Yvalue => Y pixel boundery
	0 exch dtransform round
	idtransform exch pop
    } def

    /locatefont { % name => -
	cvn {
	    findfont
	} stopped {
	    pop 0
	} {
	    pop 1
	} ifelse typedprint
    } def

    /assignfont { % token pmatched size name => -
	findfont /ModifyFont ClassDrawable send	    % t_id pmatched? size font
	exch scalefont				    % t_id pmatched? font
	exch printermatchfont			    % t_id font
	exch setfileinputtoken			    % -
    } def

    /fontwidths where not {
	/fontwidths { % font array => widtharray
	    pop /WidthArray get
	} def
    } {
	pop
    } ifelse

    /uploadfont { % font => -
	dup fontheight Ytransform typedprint
	dup fontdescent Ytransform typedprint
	512 array fontwidths
	dup length 2 idiv typedprint
	aload length 2 idiv {
	    pop typedprint	    % pop height send up width
	} repeat
    } def


cdef cps_locatefont(string name, int success, tag) => tag (success)
    tag tagprint
    name locatefont

cdef cps_assignfont(string name, size, pmatched, token_id)
    token_id pmatched 0 ne size name assignfont

cdef cps_uploadfont(token font, int length, fixed bbheight, fixed descent, int tag) => tag (bbheight, descent, length)
    tag tagprint
    font uploadfont

cdef cps_uploadfontfamilies(int nfamilies, tag) => tag (nfamilies)
    tag tagprint
    /families FontManager send
    dup length typedprint
    { 256 string cvs typedprint } forall

cdef cps_get_font_name(string family, string facecode, string buffer, int tag) => tag (buffer)
    facecode family /lookupfont FontManager send {
	256 string cvs
    } {
	family
    } ifelse
    tag tagprint typedprint

cdef cps_fixed(fixed x) => (x)
cdef cps_getstring(string s) => (s)
cdef cps_usefont(token font) font setfont
