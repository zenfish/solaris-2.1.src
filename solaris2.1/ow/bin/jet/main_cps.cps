%  @(#)main_cps.cps 1.3 92/10/06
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

#define JET_MAJOR_VERSION 10
#define JET_MINOR_VERSION 0

#define	PACKAGE_STATUS	123

cdef ps_init()
    /NeWS 3 0 findpackage beginpackage
    /TNTCore 3 0 findpackage beginpackage
    /TNT 3 0 findpackage beginpackage
%   /X11 3 0 findpackage beginpackage
    ClassFramebuffer pop
    shareddict /NeWSJet-monitor-critter known not {
	shareddict /NeWSJet-monitor-critter createmonitor put
    } if
    /my_tagdict 30 dict def

%% Loading in the package is a bit more complex than usual, because
%% people often start several jets up at once.  By using a monitor,
%% we cause exactly one of these to define the package, and the
%% others to wait.  If this was not done, several copies of the
%% package could be defined.

cdef ps_get_package(bool return_value) => PACKAGE_STATUS (return_value)
    shareddict /NeWSJet-monitor-critter get {
	mark
	{/jet JET_MAJOR_VERSION JET_MINOR_VERSION findpackage} stopped
	{cleartomark true}{exch pop false} ifelse
	% if found, package is left on stack
	PACKAGE_STATUS tagprint typedprint flush
    } monitor

cdef ps_define_package(bool force)
    shareddict /NeWSJet-monitor-critter get {
	force {
	    true
	}{
	    % just maybe, another jet snuck in here and defined the
	    % package.  At least don't make two packages, although
	    % we are still going to waste the time downloading the
	    % code:
	    mark
	    {/jet JET_MAJOR_VERSION JET_MINOR_VERSION findpackage} stopped
	    {cleartomark true}{exch pop false} ifelse
	} ifelse {
#include "package.ps"
	    /jet JET_MAJOR_VERSION JET_MINOR_VERSION findpackage
	    % leave new package on stack
	} if
    } monitor

cdef ps_enter_package()
    beginpackage

%% A rather disgusting internationaization effort:
%% this should be done when needed, not at startup!

cdef ps_update_popups()
	about_jet_string /setlabel about_win send
	/paint about_win send
	terminal_properties_string /setlabel prop_popup send

	% reset prop_panel critters
	fonts_string /setvalue font_label send
	font_list_string /setvalue list_label send
	base_font_sizes_string /setvalue size_label send
	font_size_string /setvalue scale_label send
	columns_string /setvalue columns_label send
	saved_lines_string /setvalue saved_lines_label send
	display_properties_string /setvalue displaylabel send
	scrolling_string /setvalue scrolllabel send
	scrollbar_position_string /setvalue sbar_label send
	terminal_properties_string /setvalue terminallabel send
	terminal_id_string /setvalue identlabel send

	/value fixed_set send
	[fixed_string scaling_string] /setitemlist fixed_set send
	/setvalue fixed_set send

	/value sbar-pos send
	[left_side_string right_side_string] /setitemlist sbar-pos send
	/setvalue sbar-pos send

	/value scrolling_set send
	[   supersmooth_string
	    smooth_string
	    jump_string
	    superjump_string
	] /setitemlist scrolling_set send
	/setvalue scrolling_set send

	/value retained_check send
	[retained_string] /setitemlist retained_check send
	/setvalue retained_check send

	[apply_string reset_string save_string] /setitemlist buttons send

	% Here is how to relayout these new strings:
	%
	null /adjustclients property_panel send
	/adjustsize prop_popup send


cdef ps_load_internationalized_strings()
    userdict begin
	/about_jet_string (About Jet) gettext def
	/about_text [
	    (Jet - version 2.0) gettext
	    (Copyright (c) 1992 Sun Microsystems, Inc.) gettext
	    (All rights reserved.) gettext
	    ()
	    (Jet is a OPEN LOOK terminal emulator written using) gettext
	    (The NeWS Toolkit (informally TNT) for OpenWindows.) gettext
	    (It is a example of a complete TNT application for) gettext
	    (the OpenWindows desktop.) gettext
	] def
	/about_jet...string (About jet...) gettext def
	/props...string (Properties) gettext def
	/clearstring (Clear) gettext def
	/terminal_properties_string (Terminal Properties) gettext def
	/fonts_string (Fonts) gettext def
	/font_list_string (font list) gettext def
	/base_font_sizes_string (font size) gettext def
	/font_size_string (Font size: ) gettext def
	/columns_string (Columns: ) gettext def
	/left_side_string (left side) gettext def
	/right_side_string (right side) gettext def
	/scrollbar_position_string (Scrollbar Position: ) gettext def
	/saved_lines_string (Saved Lines:) gettext def
	/display_properties_string (Display properties) gettext def
	/supersmooth_string (supersmooth) gettext def
	/smooth_string (smooth) gettext def
	/jump_string (jump) gettext def
	/superjump_string (superjump) gettext def
	/scrolling_string (Scrolling: ) gettext def
	/retained_string (retained) gettext def
	/terminal_id_string (terminal id: ) gettext def
	/apply_string (Apply) gettext def
	/reset_string (Reset) gettext def
	/save_string (Save) gettext def
	/fixed_string (fixed) gettext def
	/scaling_string (scaling) gettext def
    end

cdef ps_init_ps(bool retained,
    bool scrollbar_side,  bool autos, int c_thing, int r_thing,
    string window_label, string icon_label, int s_lines, int s_mode,
    string t_id,string font_name,int font_size)
    /saved_lines s_lines def
    /scrollmode s_mode def
    /term_id t_id def

    NeWSTerm-startup-part1

    autos /set_autoscale can send

    font_name dup length 0 gt {
	cvn findfont font_size scalefont
	/settextfont can send
    }{pop} ifelse
    
    scrollbar_side c_thing r_thing NeWSTerm-startup-part2

    /Label /promoted? win send not {
	window_label /setlabel win send
    } if
    /IconLabel /promoted? win send not {
	icon_label /seticonlabel win send
    } if
    can /Retained retained put
    /map win send
    /reset_can can send
    {
	[] /ready_tag self wiresend
	currentfile cvx exec
    } can send

cdef ps_set_tag(string name, int tag_num)
    name cvn tag_num def
    my_tagdict name cvn tag_num put

cdef ps_setclientargs(cstring x)
    x /setclientargs win send

cdef ps_reshape_win(int x1,int y1,int x2,int y2)
    gsave
	framebuffer setcanvas
	x1 y1 x2 y2 /reshape win send
    grestore

cdef ps_close_connection()
    currentfile closefile
