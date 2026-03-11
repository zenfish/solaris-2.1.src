%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%
%
% Copyright (c) 1991 by Sun Microsystems, Inc.
%
% @(#)clock.cps	1.12 92/07/14 SMI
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
%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%


#define PACKAGE_NAME /NeWSClock
#define MAJOR_VERSION 10
#define MINOR_VERSION 0


C: #ident "@(#)clock.cps	1.12 92/07/14 SMI"


cdef ps_set_processname()
    currentprocess /ProcessName (NeWSClock io) put


cdef ps_set_tag(string tagname, int tagvalue)
    tagname tagvalue def


cdef ps_namedictbegin(string name)
    name dictbegin


cdef ps_dictenddef()
    dictend def


cdef ps_namebooleandef(string name, int value)
    name cvn value 0 ne def


cdef ps_nameintdef(string name, int value)
    name cvn value def


cdef ps_namestringdef(string name, string value)
    name cvn value def


cdef ps_begin_system_packages()
    /TNTCore 3 0 findpackage beginpackage
    /TNT 3 0 findpackage beginpackage
    /X11 3 0 findpackage beginpackage

cdef ps_need_my_package(int sync, int sts) => sync (sts)
    mark {PACKAGE_NAME MAJOR_VERSION MINOR_VERSION findpackage} stopped
    sync tagprint typedprint cleartomark

cdef ps_send_my_package(bool force)
% force is used to outwit a monitor, if any
#ifdef DEBUG
    (SRCDIR/NeWSClock.ps) run
#else
#include "NeWSClock.ps"
#endif

cdef ps_begin_my_package()
    PACKAGE_NAME MAJOR_VERSION MINOR_VERSION findpackage beginpackage


cdef ps_init_clock(int inst)
    clockargs inst clocktags /newclock MyBaseWindow send


cdef ps_set_date(token win, int month, int day, int dow)
    month day dow /sd win send


cdef ps_set_time(token win, int h, int m)
   h m /st win send


cdef ps_change_time(token win, int h, int m)
    h m /ct win send


cdef ps_change_secs(token win, int s)
    s /cs win send

%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%

cdef ps_getBindPath(int tag, string path) => tag (path)

    /TNTdemos.I18N.MessageDir
    /newsclock.i18n.messagedir
    /string /getvalue DefaultsService send
    not {
	(OPENWINHOME) {getenv} stopped
	{ pop () }
	{ (/lib/locale) append }
	ifelse
	}
    if
    tag tagprint typedprint

cdef load_strings()

    userdict begin
	/dowStrings [
	    (Sun) gettext
	    (Mon) gettext
	    (Tue) gettext
	    (Wed) gettext
	    (Thu) gettext
	    (Fri) gettext
	    (Sat) gettext
	] def
	/analogString (analog) gettext def
	/digitalString (digital) gettext def
	/offString (off) gettext def
	/onceString (once) gettext def
	/dailyString (daily) gettext def
	/About...String (About NeWSClock...) gettext def
	/Properties...String (Properties...) gettext def

	/AboutText [
	    (NeWSClock - version 2.0) gettext
	    (Copyright (c) 1990-91 Sun Microsystems, Inc.) gettext
	    (All rights reserved.) gettext
	    ()
	    (NeWSClock is a fully functioning clock written) gettext
	    (with NeWS using TNT. It is provided as is as a) gettext
	    (demo program. The source is available in) gettext
	    (OPENWINHOME) getenv (/share/src/tnt/NeWSClock.) gettext append
	    ()
	    (NeWSClock demonstrates the use of the wire) gettext
	    (service and cps for client/server communication) gettext
	    (and argument parsing. It demonstrates the) gettext
	    (use of packages and can serve as the basis) gettext
	    (for more complicated applications.) gettext ] def

	/AboutString (About ) gettext def
	/ClockFaceString (Clock Face:) gettext def
	/SecondsString (Seconds) gettext def
	/DateString (Date) gettext def
	/DisplayOptionsString (Display Options:) gettext def
	/DigitalDisplayString (Digital Display:) gettext def
	/TimezoneString (Timezone:) gettext def
	/AlarmString (Alarm:) gettext def
	/HrString (Hr:) gettext def
	/MinString (Min:) gettext def
	/24hourString (24 hour) gettext def
	/12hourString (12 hour) gettext def
	/RepeatString (Repeat:) gettext def
	/AlarmCommandString (Alarm Command:) gettext def
	/HourlyCommandString (Hourly Command:) gettext def
	/ApplyString (Apply) gettext def
	/ResetString (Reset) gettext def
	/sPropertiesString ( Properties) gettext def
	/NeWSClockString (NeWSClock) gettext def

    end

cdef update_strings(token win)

    /updateStrings win send

