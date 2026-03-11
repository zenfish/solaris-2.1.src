%
% @(#)cps_iface.cps	1.13 25 Apr 1991 Copyright 1990 Sun Microsystems, Inc.

%
% Initialize the XView connection to NeWS.
%

%
% Definitions
%
#define	FILLBOX		0
#define	XOR_OPCODE	6
#define	SRC_OPCODE	12

#ifdef	DEBUG
cdef ps_InitNeWS(int debugBoolean)
#else
cdef ps_InitNeWS()
#endif

%
% Initialize Variables
%

#ifdef	DEBUG
debugBoolean 0 eq {
    /debugOn false def			% Turn debugging off
}{
    /debugOn true def			% Turn it on
} ifelse
#endif

%
% Define PostScript Procedures
%

#ifdef   DEBUG
/DebugPrintf {				% fmtString [array] => -
    debugOn { 				%ifelse
	dup
	type /stringtype eq {		%ifelse
	    console exch
	}{				%else
	    console 3 1 roll
	} ifelse
	fprintf
    }{				    	% debugOn is false, pop arguments
	type /stringtype ne {		%if
	    pop
	} if
    } ifelse
} def

(Initialising server ... ) DebugPrintf
#endif
%
% Given a bbox draw a rectangle around it or fill it
%
/drawbox {	  	    	% type bbox_llx bbox_lly bbox_urx bbox_ury => -
    newpath			% type bbox_llx bbox_lly bbox_urx bbox_ury
    points2rect			% type bbox_llx bbox_lly w h
    rectpath			% type
    closepath			% type
    XOR_OPCODE setrasteropcode	% type
    FILLBOX eq {		% -
	% Fill the box
	fill
    }{
	% Draw an outline
	1 setlinewidth
	stroke
    } ifelse
    SRC_OPCODE setrasteropcode
} def

/fillcanvas { %  grey  =>  -  (Fills current canvas w/ gray)
    setshade clippath fill
} def

#ifdef	DEBUG
(end initialisation\n) [] DebugPrintf
#endif

%
% CPS routines with C interfaces
%

%
% Draw a PostScript bounding box
%
cdef ps_DrawBox(int type,
		int bbox_llx, int bbox_lly, int bbox_urx, int bbox_ury)
#ifdef DEBUG
(ps_DrawBox: type = % bbox = \(% % % %\)\n)
type bbox_llx bbox_lly bbox_urx bbox_ury 5 array astore
DebugPrintf
#endif
type bbox_llx bbox_lly bbox_urx bbox_ury drawbox

%
% Erase the canvas
%
cdef ps_EraseCanvas()
#ifdef	DEBUG
(ps_EraseCanvas: entered\n) [] DebugPrintf
#endif
gsave
    newpath currentcanvas false getbbox rectpath
    1.0 setgray fill
grestore

%
%
%
cdef ps_Restore()
#ifdef	DEBUG
(ps_Restore: entered\n) [] DebugPrintf
clear
{ currentdict userdict ne { end } { exit } ifelse } loop
userdict /dv_SaveObject known {
  userdict /dv_SaveObject get restore
}{
console (ps_Restore: /dv_SaveObject unknown!!\n) [] fprintf
} ifelse
#else
{ currentdict userdict ne { end } { exit } ifelse } loop
userdict /dv_SaveObject known {
  userdict /dv_SaveObject get restore
} if
#endif

cdef ps_Save()
#ifdef	DEBUG
(ps_Save: entered\n) [] DebugPrintf
#endif
userdict /dv_SaveObject save put

%
% Scale the Canvas to scaleVal
%
cdef ps_ScaleCanvas(float scaleVal)
#ifdef	DEBUG
(ps_ScaleCanvas: scaling canvas by %\n) scaleVal 1 array astore DebugPrintf
#endif
scaleVal scaleVal scale

%
% Translate the origin
%
cdef ps_XlateOrigin(int x, int y)
#ifdef	DEBUG
(ps_XlateOrigin: xlate origin to % %\n) x y 2 array astore
DebugPrintf
#endif
x y translate
