% #ident "91/06/28 @(#)chalk_cps.cps	1.4 SMI"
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
%
%
% @(#)Chalk Talk 1.1 91/07/26
% written by Karl Jacob
%
% Copyright (c) 1991 by Sun Microsystems, Inc.
%
%
%	This file contains the cps stuff that gets sent across the wire
%	when the corresponding PS call is made
%



%
%	Initialize the connection and send down the PS code
%	myname is used to send your user name to the other machines
%	you wish to connect to and it is also used to see if chalktalk is
%	on the same machine that started it
%

cdef PS_initialize( string myname)
    myname
    
#include "chalk.ps"

%
%   	Begin the dict I will store tag name value pairs into
%    

cdef PS_BeginTagDict()
    growabledict begin
	
%	
%	Used by initcallbacks to store a tag on the server side.  When 
%	the tagname is used it references a value in the tag dictionary.
%
	
cdef PS_store_tag(string tagname, int tagvalue)
       tagname cvn tagvalue def

%
%   	End the tag dict and set the wireclient with the dict and object
%	in this case the canvas	
%
	
cdef PS_EndTagDict(int obj)
    dictend obj /setwireclient can send


%	We need to refer to these objects and make SURE that we are refering
% 	to the correct object! (the one on the correct wire.  Sometimes 
% 	just refering to the PostScript name is not enough in this app
%	mostly for performance reasons
%    

cdef PS_assoc_tokens(int tk1,int tk2,int tk3)
    can tk1 setfileinputtoken
    win tk2 setfileinputtoken
    notice tk3 setfileinputtoken

%
%	These procedures send the necessary data to the other Chalk windows
%	to simulate an event that has been inititated by a user in one of
%	the Chalk windows
%

cdef PS_Fake_Track_Start(token object,int x,int y,int mode)
    x y mode /FakeTrackStart object send

cdef PS_Fake_Track_Stop(token object,int x,int y,int mode,int sx,int sy)
    x y sx sy mode /FakeTrackStop object send

cdef PS_Fake_Track_Motion(token object,int x,int y,int mode,int sx,int sy)
    x y sx sy mode /FakeTrackMotion object send

cdef PS_Fake_Key (token object,int x,int y,int let)
    let x y /FakeStandardKey object send

cdef PS_Fake_Delete (token object,int x,int y,int w,int h)
    x y w h /FakeDeleteKey object send

%
%	Send a message to all the windows that such and such user and
%	machine has either connected or disconnected from the Chalk
%	session
%

cdef PS_Access( token window, int answer,string user)
        answer 0 eq {
	user (Connection Established)
	/setfooter window send
	/flashwindow window send
	beep
    } {
	 user (Connection Terminated)
	/setfooter window send
	/flashwindow window send
	beep
    } ifelse

%
%   Set the footer in the specified window and flash and beep
%

cdef PS_SetErrorFooter(token window,string left,string right)
    left right /setfooter window send
    /flashwindow window send
    beep

%
%   Set the footer in the specified window
%
    
cdef PS_SetFooter(token window,string left,string right)
    left right /setfooter window send

%
%   Gets the user from the current connection
%

cdef PS_GetUser (string user) => 999 (user)
    (USER) (Unknown) ?getenv 999 tagprint typedprint
    

cdef PS_StartArray()
    [

cdef PS_EndArray()
    ] 

cdef PS_SetList()
    /setitemlist hostlist send 

cdef PS_AppendItem (string item)
    item /appenditem hostlist send

cdef PS_SendName(string name)
    name 




