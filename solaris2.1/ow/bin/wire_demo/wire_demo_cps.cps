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
% Copyright (c) 1990 by Sun Microsystems, Inc.
%
%   @(#)wire_demo_cps.cps 1.12 92/08/26
%

% Set up all of TNT: load the required packages and also "touch"
% the framebuffer class, which causes the framebuffer to be made into
% an actual TNT object and not just a NeWS canvas.  Failure to do
% this can cause messages to the framebuffer to fail, in the rare
% case that this is the first TNT program run.
cdef ps_load_packages()
    /NeWS    3 0 findpackage beginpackage
    /TNTCore 3 0 findpackage beginpackage
    /TNT     3 0 findpackage beginpackage
    ClassFramebuffer pop

% Create the slider and position it at (x,y). Give it the standard
% height and make it "width" wide. The executable array is the
% slider's notify proc. In this case it simply tagprints the
% client tag, and typedprints its value.
%
% Note that the server_handle is passed in as an int because the
% usertoken hasn't been initialized yet.
%
cdef ps_create_slider(int client_handle, int quit_tag, int server_handle,
    int x, int y, int width, string title)

    % Make a window with a calculated pane.
    /pan /Calculated framebuffer /new ClassPanel send def
    /win pan framebuffer /new ClassBaseWindow send def

    % Set up win as a wire client. The tag values are passed in as
    % arguments, and associated with names in a dict.
    % The next argument is the token server_handle. Since the optional
    % third argument is not given, the current process' /Stdout will get
    % the writes.
    2 dict dup begin
	/client_handle client_handle def
	/quit_tag quit_tag def
    end server_handle /setwireclient win send

    % Make a slider.
    /slider framebuffer /new ClassHSlider send def

    % Turn on the end boxes.  Don't bother with end labels.
    true /setendboxes slider send

    % Let's start out with a range of 0..20
    0 20 /setrange slider send

    % And let's set tic marks every two units.
    2 /settickmarks slider send

    % Make values integers.
    { round cvi } /setnormalizer slider send

    % Set up slider target, notifier, and previewer.
    win /settarget slider send

    { % Notifier:				% value slider
	% Send our new value to the client side
	[2 index] /client_handle win wiresend

	% Tell target (our window) to set its footer.
	exch 20 string { BeginLocale locale_cvs EndLocale } win send
	(Slider Notify) gettext exch		% s (SN) (v)
	/setfooter /sendtarget 5 -1 roll	% (SN) (v) /sf /st s
	send					% -
    } /setnotifier slider send

    { % Previewer:				% value slider
	% Tell target (our window) to set its footer.
	exch 20 string { BeginLocale locale_cvs EndLocale } win send
	(Slider Preview) gettext exch		% s (SN) (v)
	/setfooter /sendtarget 5 -1 roll	% (SN) (v) /sf /st s
	send				%
    } /setpreviewer slider send

    % Put the slider in the center of the panel.
    /slider slider [/Center {/Center PARENT POSITION}]
    /addclient pan send

    % Size it
    x y width /minsize slider send exch pop
    /reshape slider send

    /QuitFromUser { % CallingControl => -
	% Tell the client side to shut down
	[] /quit_tag self wiresend
	/QuitFromUser super send
    } /installmethod win send

    % Reshape and activate the window.
    20 40 20 40 /setgaps win send
    (Slider Value) gettext (0) /setfooter win send

    title
    dup /setlabel win send
    dup /seticonlabel win send
    /new ClassEventMgr send
    dup /ProcessName 4 -1 roll put
    /place win send
    /activate win send
    /map win send


%
% Grow the slider. Don't ask me why.
%
% Note that server_handle is declared as a token so that the usertoken
% lookup will be performed.
%
cdef ps_grow_slider(token server_handle, int delta)
    /bbox server_handle send
    exch delta add exch
    /reshape server_handle send

    /bbox win send  /preferredsize win send
    xymax /reshape win send
