% @(#)preview_cps.cps 1.4 92/05/06 Copyright 1990-91 Sun Microsystems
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

cdef cps_preview_init(int open_tag, numeric_tag)
    /make_page_preview_popup { % jc => -
	/reshape { % x y w h => -
	    6 dict begin
		/h exch def
		/w exch def
		/y exch def
		/x exch def
		/sx w 8.5 72 mul div def
		/sy h 11 72 mul div def

		gsave
		    sx sy scale
		    x 1 sx div mul
		    y 1 sy div mul
		    w 1 sx div mul
		    h 1 sy div mul
		    /reshape super send
		grestore
	    end
	} /installmethod 3 index send
		
	/preferredsize {
	    8.5 72 mul 2 div 11 72 mul 2 div
	} /installmethod 3 index send

	false /settrackable 2 index send
	false /setselectable 2 index send
	false /setreceptible 2 index send

	/pp_popup exch framebuffer /new ClassPopupWindow send def
	pp_popup /addsubwindow JedWindow send
	/Footer? true /setattribute pp_popup send
	/Label? true /setattribute pp_popup send
	/open {
	    /open super send
	    open_tag tagprint
	    1 typedprint
	} /installmethod pp_popup send

	/close {
	    /close super send
	    open_tag tagprint
	    0 typedprint
	} /installmethod pp_popup send

	/PageLabel (Goto Page:) framebuffer /new ClassLabel send def
	/PageNumeric framebuffer /new ClassNumericField send def
	2 /setminimumvisible PageNumeric send
	1 /setvalue PageNumeric send
	1 /setdelta PageNumeric send
	{ pop numeric_tag tagprint typedprint }
	    /setnotifier PageNumeric send
	/PagePanel /Calculated framebuffer /new ClassPanel send def
	/PageLabel PageLabel [ /West {/West PARENT POSITION} ]
	    /addclient PagePanel send
	/PageNumeric PageNumeric [ /West { /East PREVIOUS POSITION 10 0 xyadd } ]
	    /addclient PagePanel send
	0 0 /preferredsize PagePanel send 10 add /reshape PagePanel send
	/North PagePanel /addclient pp_popup send
	false /setfocusforwardable PagePanel send

	/place pp_popup send
	JedEventMgr /activate pp_popup send
    } def

cdef cps_init_pp_popup(token jot_canvas)
    jot_canvas make_page_preview_popup

cdef cps_get_print_values(int tag) => tag ()
    tag tagprint /values print_panel send
