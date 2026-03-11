C: #ident "@(#)news-procs.cps	1.3 90/11/01 winsysck SMI"

%
% Copyright (c) 1990 by Sun Microsystems, Inc.
%

C: #include <stdio.h>
C: #include <NeWS/psmacros.h>

#define TAG_READ_IDENT  1

%
% Read the value of property prop_name and return it.
%
cdef ps_read_prop(string ts, int len, string prop_name, int ok) 
    => TAG_READ_IDENT (ts, ok)
    Xcompat_private begin
        framebuffer				% canvas
	prop_name cvn false XInternAtom		% c atom
	0					% c a offset
	32000 string				% c a o string
	xgetproperty		% data type format bytes_after bool
        {
            dup 0 ne		% data type format bytes_after
            2 index 8 ne or
            3 index /STRING false XInternAtom ne or
            4 index length len ne or
            not {
		pop pop pop
	        TAG_READ_IDENT tagprint
                typedprint
                1 typedprint
            } {
                pop pop pop pop
	        TAG_READ_IDENT tagprint
                len string typedprint
                0 typedprint
            } ifelse
        } {
	    TAG_READ_IDENT tagprint
            len string typedprint
            0 typedprint
        } ifelse
    end

C: int
C: ConnectToNeWS () {
C:     return((ps_open_PostScript() != NULL));
C: }

C: int
C: DisconnectFromNeWS () {
C:     ps_close_PostScript();
C:     return(1);
C: }
