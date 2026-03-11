% @(#)psinter.cps 1.38 92/05/06 Copyright 1990-91 Sun Microsystems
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

cdef cps_usecanvas(token canvas) canvas setcanvas
cdef cps_unusecanvas(token canvas) framebuffer setcanvas
cdef cps_makecanvas(int index, int pid) pid index MKCV
cdef cps_set_font(wid, string name, int size, int pmatch)
    => (wid, name, size, pmatch)
cdef cps_selection_querystart(int cv, fixed x, fixed y) => (cv, x, y)
cdef cps_mouse_event(int cv, int button, int action, fixed x, fixed y)
    =>  (cv, button, action, x, y)

cdef cps_damagestart(token cv, int y1, int y2, int tag) => tag (y1, y2)
    /DamageStart cv send
cdef cps_reshape(int cv, int w, int h) => (cv, w, h)
cdef cps_damageend(token cv) /DamageEnd cv send
cdef cps_erasecanvas(token cv) /EraseCanvas cv send

cdef cps_createtext(int id, int pid_id)
    pid_id id /new ClassJotText send pop

cdef cps_deftag(string name, int value)
    JotTags name cvn value put

cdef cps_begin_jot_package(int major, int minor, bool success, int tag) => tag (success)
    tag tagprint
    [ { /libjot major minor findpackage beginpackage } stopped {
	cleartomark false typedprint
    } {
	pop		    %; the marker
	true typedprint
    } ifelse

cdef cps_define_libjot_package()
#   include "libjot.ps"

cdef cps_startup()
    /JotTags growabledict def

    true setpacking

    /MKCV {	% pid token => -
	framebuffer /new ClassJotCanvas send		    % pid token cv
	3 -1 roll /setjotid 2 index send		    % token cv
	JotTags 3 1 roll /setwireclient exch send	    % -
    } def

    /MVR { % delta height ymin => -	Move a rectangle
	0 exch moveto 3000 exch rect 0 exch copyarea
    } def

    /SETSBAR { % vtop viewsize max jotcanvas => -
	/scrollbar get				% vtop vbot max sb
	/setparameters exch send
    } def

    /WSBAR { % canvas => - ; warp the scrollbar
	/scrollbar get 
	/warpcursor exch send
    } def

    /GETSEL { % rankno tag => -
	tagprint			    % rankno
	/RanknoToRank ClassJotCanvas send   % rank
	getselection dup null eq {	    % selection|null
	    pop -1 typedprint
	} {
	    /ContentsAscii /query 3 -1 roll send {
		dup length typedprint print
	    } {
		-1 typedprint
	    } ifelse
	} ifelse
    } def

cdef cps_widthshow(fixed x, cstring s) x 0 32 s widthshow
cdef cps_show(cstring s) s show
cdef cps_moverect(fixed ymin, fixed height, fixed delta) delta height ymin MVR
cdef cps_fmoveto(fixed x, fixed y) x y moveto
cdef cps_flineto(fixed x, fixed y) x y lineto
cdef cps_stroke() stroke
cdef cps_rectpath(fixed x, fixed y, fixed w, fixed h)
    x y w h rectpath

cdef cps_setscrollbar(token canvas, int top, int viewsize, int max)
    top viewsize max canvas SETSBAR

cdef cps_warpsbar(token canvas)
    canvas WSBAR

cdef cps_setholder(token canvas, token holder)
    holder /setselectionholder canvas send

cdef cps_return_boolean(token client, int bool)
    [bool 0 ne] /wireresume client send

cdef cps_destroy(token obj)
    /destroy obj send

cdef cps_get_selection(int rank, int nbytes, int tag) => tag (nbytes)
    rank tag GETSEL

cdef cps_beep() beep

cdef cps_setqueryselectionstart(token cv, int bool)
    /QuerySelectionStart? bool 0 ne /promote cv send

cdef cps_settrackable(token cv, int bool)
    bool 0 ne /settrackable cv send

cdef cps_fill() fill

cdef cps_setshape(token canvas, int w, int h)
    /location canvas send w h /reshape canvas send

cdef cps_resume(token obj, postscript value)
    [value] /wireresume obj send
