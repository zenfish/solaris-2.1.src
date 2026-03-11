% @(#)helplib_cps.cps 1.6 92/05/06 Copyright 1990-91 Sun Microsystems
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


% Associates tag name with number in userdict
cdef cps_HelpDefineTag(string tagname, int tagnum)
    tagname cvn tagnum def

% Associates token name with number
cdef cps_HelpDefineToken(string tokenname, int tokennum)
    tokenname cvn tokennum def

% Adds the jot canvas to the Help window
cdef cps_Help_AddJotCanvas(token window, token canvas)
    canvas /addJotCanvas window send

% Pops up the no help notice when a message lookup fails
cdef cps_NoHelpNotice()
    /NoHelp where {
	begin NoHelp end				% not
    } {
	null framebuffer /new ClassNoHelpNotice send	% not
	/NoHelp 1 index def				% not
%	/text 1 index send				% not str
%	[exch (Message lookup failed)]			% not [..]
%	/settext 2 index send				% not
    } ifelse						% not
    /triggered? MenuService send {
	/CancelNotify MenuService send
    } if						% not
    null /open 2 index send				% not
    /new ClassEventMgr send /activate 3 -1 roll send	% -

% Sends the x,y coordinates to the magnifying glass canvas
cdef cps_SetMagnifierCoordinates(token window,float X,float Y)
    X Y /showmagnify window send

% Opens the Help window
cdef cps_OpenHelpWindow(token window)
    /triggered? MenuService send {
	/CancelNotify MenuService send
    } if
    /open window send

% Adds the More Help button to the Help window
cdef cps_AddMoreHelpButton(token window)
    /addMoreHelpButton window send

% Removes it.
cdef cps_RemoveMoreHelpButton(token window)
    /removeMoreHelpButton window send

cdef cps_HasMoreHelpButton(token window,int result,int tag) => tag(result)
    /MoreHelpButton? window send
    {1} {0} ifelse
    tag tagprint
    typedprint

cdef cps_HelpWindowExists(int tk,int exists,int can,int tag) => tag(exists,can)
    tk getfileinputtoken dup null eq {
	pop 0 0
    } {	      	    	    	    	    	% help-window
	/jotadded? exch send {
	    1 1
	} {
	    0 1
	} ifelse
    } ifelse
    tag tagprint
    typedprint
    typedprint

cdef cps_UpdateNeeded(token hw, int needed, int tag) => tag(needed)
    hw null eq {0} {
	/opened? hw send {1} {0} ifelse
    } ifelse
    tag tagprint
    typedprint

cdef cps_SetLabel( token hw, string title)
    title /setlabel hw send


