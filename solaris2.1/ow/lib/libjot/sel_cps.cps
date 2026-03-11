% @(#)sel_cps.cps 1.19 92/05/06 Copyright 1990-91 Sun Microsystems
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

cdef cps_selection_initiate(int canvas, mousebutton, rank, level, pd, style, fixed x, fixed y) =>
     (canvas, mousebutton, rank, level, pd, style, x, y)
cdef cps_selection_adjust(fixed x, fixed y) => (x, y)
cdef cps_deselect(rank) => (rank)
cdef cps_selectionrequest(canvas, rank, request) => (canvas, rank, request)
cdef cps_deleteselection(canvas, rank) => (canvas, rank)
cdef cps_insertion_point(canvas, rank, fixed x, fixed y, where) => (canvas, rank, x, y, where)
cdef cps_inselection(cv, rank, fixed x, fixed y) => (cv, rank, x, y)
cdef cps_reception(canvas, type, x, y, nbytes) => (canvas, type, x, y, nbytes)

cdef cps_selection_startup()
    /CRT {	% draw caret: x y => -
	/XorCaret currentcanvas send
    } def

    /XOR-op {  % op => - ; execute OP with XOR as current raster op
	currentrasteropcode		    % op <rop-code>
	    6 setrasteropcode exch 	    % <rop-code> op
	    cvx exec			    % <rop-code>
	setrasteropcode			    % 
    } def	

cdef cps_setpixel(int pixel) pixel setpixel
cdef cps_caretat(fixed x, fixed y) x y CRT
cdef cps_sel_fill() /fill XOR-op
cdef cps_sel_stroke() /stroke XOR-op

cdef cps_sendcontents(token holder, cstring contents)
    [contents] /wireresume holder send

cdef cps_return_integer(token holder, int value)
    [value] /wireresume holder send

cdef cps_incrementstart(token holder, int size, bool ok, int tag) => tag (ok)
    size /incrstart holder send tag tagprint typedprint

cdef cps_incrementappend(token holder, cstring buffer)
    buffer /incrappend holder send

cdef cps_incrementstop(token holder)
    /incrstop holder send

cdef cps_own_selection(token holder, rank)
    rank /OwnSelection holder send

cdef cps_clear_selection(rank)
    rank /RanknoToRank ClassJotCanvas send clearselection

cdef cps_reactivate_canvas(token canvas)
    true /setselectable canvas send
    true /settrackable canvas send

cdef cps_return_selection(token caller, token holder)
    [/ShelfSelection holder /new ClassJotSelection send]
	/wireresume caller send
