%  @(#)tnt_cps.cps 1.32 92/09/28
%
% Copyright (c) 1991 by Sun Microsystems, Inc.
%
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

cdef ps_cursor_off()
    C0

cdef ps_cursor_on()
    C1

cdef ps_cursor_qoff()
    C2

cdef ps_cursor_set()
    CS

cdef ps_movetosol(float y)
    2.0 y moveto

cdef ps_moveinit(float x)
    x

cdef ps_moveincr(cstring str)
    str stringwidth pop add

cdef ps_movefini(float y)
    y moveto

cdef ps_movetof(float x, float y)
    x y moveto

cdef ps_invto(float x, float y)
    x IC

cdef ps_cleol()
    CE

cdef ps_dump()
    dump

cdef ps_inv_show(cstring str)
    str SI

cdef ps_normalfont()
    NF

cdef ps_boldfont()
    BF

cdef ps_italicfont()
    IF

cdef ps_bolditalicfont()
    BIF

cdef ps_highlight_off()
    H0

cdef ps_highlight_on()
    H1

cdef ps_highlight_pin_set()
    HP

cdef ps_highlight_end_set()
    HE

cdef ps_highlight_scroll(float y1,float y2,float y3)
    y1 y2 y3 HS

cdef ps_erase(float y1, float y2)
    0.0 y1 size pop y2 CR

cdef ps_clear_screen()
    CA

cdef ps_reset_canvas()
    /reset_can can send

cdef ps_copy(float y1, float y2, float y3)
    0.0 y1 size pop y2 rectpath 0.0 y3 copyarea pause

cdef ps_bell()
    beep

cdef ps_set_size(float xsize, float ysize)
    framebuffer setcanvas
    xsize ysize RS
    pause pause pause
    can setcanvas
    newpath clipcanvas

cdef ps_setvalue(int value)
    value /setvalue slider send

cdef ps_setparameters(int value,int pagesize,int datasize)
    value pagesize datasize /setparameters slider send
