%
cdef set_color(float f)
	
    f 1 1 sethsbcolor

cdef scale_to_fit()
    clippath pathbbox scale pop pop 0 0 translate

cdef clear()
    1 setshade clippath fill

cdef setlinewidth(float wid)
    wid setlinewidth

cdef moveto(float x, float y)
    x y moveto

cdef lineto(float x, float y)
    x y lineto

cdef clippath()
    clippath

cdef make_retained(token Can)
    Can /Retained true put
    Can /Mapped true put
    gsave Can setcanvas 0 setshade clippath fill grestore

% Needed for Spiral Program:

cdef center()
    clippath pathbbox 2 div exch 2 div exch 1 index 1 index translate
    min dup scale

cdef scale(float x, float y)
    x y scale

cdef rotate(float angle)
    angle rotate

cdef arc_shape()
    0 0 1 90 -90 arc 0 0 .9 -90 90 arcn

cdef circleat(int x, y)
    clippath pathbbox  	    	% x y w h
    4 -3  roll pop pop pop	% w
    2 div dup x add exch y exch	% x y w
    0 360 arc			% x y w 0 360 arc
