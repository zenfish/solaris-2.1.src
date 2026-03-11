cdef ps_make_notice(int token, token frame, int callbacktag)
    frame framebuffer /new ClassNotice send		    % N
    JedEventMgr /activate 2 index send			    % N
    dup soften token setfileinputtoken			    % N
    /Calculated framebuffer /new ClassButtons send	    % N B
    {	% index buttongroup
	/close /Parent 2 index send send
	callbacktag tagprint /item exch send typedprint
    } /setnotifier 2 index send				    % N B
    /setbuttons 2 index send				    % N
    dup def

cdef ps_notice_map(token n)
    /buttons n send 0 0 /preferredsize 3 index send
    /reshape 6 -1 roll send
%    /basewindow n send /open n send
    [lasteventx lasteventy] /open n send

cdef ps_notice_unmap(token n)
    /close n send

cdef ps_notice_addbutton(token n, string buttonstring)
    dictbegin
	/invalidate n send
	/b /buttons n send def
	/itemcount b send 0 eq {
	    0 buttonstring [/West { /West PARENT POSITION } ]
		/insertitem b send
	    0 /setdefault b send
	} {
	    buttonstring [/West { /East PREVIOUS POSITION 10 0 xyadd } ]
		/appenditem b send
	} ifelse
    dictend

cdef ps_notice_settext(token n, string s)
    s /settext n send
