% @(#)args_cps.cps 1.14 92/08/07 Copyright 1990-91 Sun Microsystems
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
	/TNT 3 0 findpackage beginpackage
    } if
    /tnt_ParsedArgs growabledict def


cdef ps_getlocale(  int SYNCTAG,
			string lc_collate,
			string lc_ctype,
			string lc_messages,
			string lc_monetary,
			string lc_numeric,
			string lc_time)
			=> SYNCTAG
		     (	lc_collate,
			lc_ctype, lc_messages,
			lc_monetary,
			lc_numeric,
			lc_time )

    currentdict /tnt_ParseArgsLocale known {
	% If tnt_ParseArgsLocale is of length one, check
	% to see if the  known one is  /basiclocale
	tnt_ParseArgsLocale length 1 eq {
	    tnt_ParseArgsLocale /basiclocale known {
		/tnt_ParseArgsLocale tnt_ParseArgsLocale
		/basiclocale get def
	    } if
	}{
	    % else check to see if a basic locale was specified. If so run
	    % through all the catagories and see if any are not defined.
	    % If not then put in the basiclocale name for that catagory.
	    tnt_ParseArgsLocale /basiclocale known {
		[
		    /LC_CTYPE
		    /LC_MESSAGES
		    /LC_NUMERIC
		    /LC_TIME
		    /LC_MONETARY
		    /LC_COLLATE
		] {
		    dup tnt_ParseArgsLocale exch
		    known not {					 % /lc_mumble
			tnt_ParseArgsLocale /basiclocale get % /lc_blah /fr
			tnt_ParseArgsLocale 3 -2 roll put    % -
		    }{
			pop
		    } ifelse
		} forall
		tnt_ParseArgsLocale /basiclocale undef
	    } if
	} ifelse

	/tnt_ParseArgsLocale tnt_ParseArgsLocale /findlocale
	LocaleService send def
    } if

    currentdict /tnt_ParseArgsLocale known {
	tnt_ParseArgsLocale
    }{
	ClassFramebuffer pop
	/locale framebuffer send
    } ifelse

    /LocaleDescription get

    SYNCTAG tagprint
    [
	/LC_COLLATE
	/LC_CTYPE
	/LC_MESSAGES
	/LC_MONETARY
	/LC_NUMERIC
	/LC_TIME
    ] {
	1 index exch get 20 string cvs typedprint
    } forall pop

    /findpackage where {
	pop endpackage endpackage endpackage
    } if

cdef ps_arg0(string progname)
    tnt_ParsedArgs /Command progname put

cdef ps_scale(double scale)
    tnt_ParsedArgs /Scale scale 12 mul put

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


cdef ps_iconimage(string file, cstring image)
    tnt_ParsedArgs /IconImage image put
    tnt_ParsedArgs /IconImageFile file put

cdef ps_font(postscript which, string fontname)
    fontname /font /convert DefaultsService send {
	tnt_ParsedArgs which 3 -1 roll put
    } if

cdef ps_setlocale(string LC_FOO, string locale_name)
    currentdict /tnt_ParseArgsLocale known not {
	/tnt_ParseArgsLocale growabledict def
    } if

    % Check to see if LC_FOO is the same as the
    % basiclocale entry (if there is one).
    % If they are the same then don't define this entry

    tnt_ParseArgsLocale /basiclocale known {
	tnt_ParseArgsLocale /basiclocale get locale_name cvn eq not {
	    tnt_ParseArgsLocale LC_FOO cvn locale_name cvn put
	} if
    } {
	tnt_ParseArgsLocale LC_FOO cvn locale_name cvn put
    } ifelse
