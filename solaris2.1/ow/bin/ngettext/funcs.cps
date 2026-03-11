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
% SunSoft, Inc.
% 2550 Garcia Avenue
% Mountain View, California  94043
%
%
% @(#)funcs.cps	1.2 91/11/27 Copyright (c) 1991 by SunSoft, Inc.
%


%---------------------------------------------------------------------------


%%  Set the process name on the listener process.
%%
cdef ngt_set_processname(string name, int pid)
    currentprocess  /ProcessName  name pid 10 string cvs append  put


%%  Return the translated string value
%%
cdef ngt_set_string(string data, token obj)
    [ data ] /wireresume obj send


%%  Return a void value (resume with no value)
cdef ngt_return_void(token obj)
    nullarray /wireresume obj send


%%  Create and initialize a new instance.
%%
cdef ngt_new(int	    gettextTag,
    	     int	    requestdomainTag,
             int            bindtextdomainTag,
    	     int	    syncTag,
    	     int	    tokenId)

    /new ClassGetText send  		      	    	%  obj
    4 dict dup begin
	/TAG_GetText        gettextTag	    	def
	/TAG_RequestDomain  requestdomainTag	def
        /TAG_BindTextDomain bindtextdomainTag   def
	/TAG_Sync	    syncTag	    	def
    end			    		    	    	%  obj dict
    tokenId						%  obj dict token
    /setwireclient 3 index send			%  obj
    /addclient
        null /GetTextService /findservice ServiceRegistry send pop send % obj

%%  Indicate that a given instance can provide messaging for a
%%  given locale::textdomain combinatino
cdef ngt_provide(token obj, string locale, string textdomain, int handle)
    handle locale textdomain /provide obj send
    
    
%%  Determine whether the I18N package has been defined anywhere yet.
%%
cdef ngt_check_package(int tag, int known)	=> tag (known)
    [ /NeWS /TNTCore /TNT ] {
	dup 3 0 knownpackage not { dup 3 0 findpackage beginpackage } if
	pop
    } forall
    
    { /I18N 3 0 findpackage } stopped not
    tag tagprint typedprint
    

%%  Load the I18N package onto our package stack
%%
cdef ngt_load_package()
    /I18N 3 0 findpackage beginpackage
    

%%  Define the I18N package
%%    
cdef ngt_define_package()
    /NeWS 3 0 findpackage beginpackage
    
    true setpacking
    
    /I18N 20 dict dup begin
	/PackageType        1 def
	/PackageName        /I18N def
	/MajorVersion       3 def
	/MinorVersion       0 def
		
	/TNT 3 0 findpackage beginpackage	    %++%

	    % ------------------------------------------------------------
	    
	    %	The GetTextService provides the rondezvous between the
	    %	individual application GetText instances and the
   	    %	appropriate provider
	    %
	    /GetTextService /new ClassCollection send	def

	    GetTextService begin
		/Providers  	growabledict	    def
		/Delimiter	(:)		    def
		/Name	    	(GetTextService)    def
	    end
	    
	    % override
	    % 	When one of our clients goes obsolete, we must remove any
	    % 	entries in /Providers that refer to it.
	    %
	    %	client  =>  -
	    /HandleObsoleteTarget { %	client  =>  -
		dup /ClientName self send { dup /removeclient self send } if
		pop		     	    	    	%  client

		/HandleObsoleteTarget super send    	%  -
	    } /installmethod GetTextService send


	    % override
	    %	When a new client registers, ask it if it provides any
	    %	of the locale::domain combinations that we have already
	    %	been asked about.
	    %
	    %	object  =>  -
	    /addclient {
 		soften dup
                dup /addclient super send       	%  object

		Providers {				%  obj name array
		    pop					%  obj name
		    dup length string cvs		%  obj str
		    Delimiter search {			%  obj dstr delim lstr
			cvn 3 -1 roll cvn		%  obj delim loc dom
			/requestdomain 4 index send	%  obj delim bool
			pop				%  obj delim
		    } if				%  obj str
		} forall				%  obj

                DomainBindings {                        % obj dom path
                    exch /bindtextdomain 3 index send   % obj path dom msg obj
                } forall
		pop					%  -
	    } /installmethod GetTextService send


	    % override
	    %	When a client is removed, it must also be removed from any
	    %	Providers arrays that it appears in.
	    %
	    %	/name  =>  -
	    /removeclient { %	/name  =>  -
		dup /client self send {	    	    	%  name client
		    /Providers self send {    	    	%  nm client key arr
                        dup 3 index arrayindex {
			    arraydelete			%  nm client key arr'
			    /Providers self send	%  nm cli key arr' dict
			    3 1 roll put		%  name client
			} {				%  name client key arr
			    pop pop			%  name client
			} ifelse			%  name client
		    } forall				%  name client
		    pop					%  name
		} if					%  name

		/removeclient super send    	    	%  -
	    } /installmethod GetTextService send


	    % public
	    % 	Convert a locale and domain into a name suitable for use
	    % 	as a key into the Providers dict.
	    %
	    %	locale  domain  =>  name
	    /makekey {	%   locale  domain  =>  name
		exch	    	    	    	    	    	    % dom loc
		dup type /nametype eq { dup length string cvs } if  % dom Loc
		Delimiter append exch				    % Loc' dom
		dup type /nametype eq { dup length string cvs } if  % Loc' Dom
		append cvn					    % name
	    } /installmethod GetTextService send

	    % public
	    % 	Register one of our clients as a provider for a given
	    % 	locale::domain combinatin.
	    %
	    %	client  locale  domain  =>  -
	    /provide {	%   client  locale  domain  =>  -
		/makekey self send  	    	    	%  client name
		
		/Providers self send	%++%
		    exch    	    	    	    	%  client dict name
		    2 copy nullarray ?get		%  client dict name arr
		    4 -1 roll soften			%  dict name arr client
		    1 array astore append		%  dict name arr'
		put	    	    	%--%		%  -
	    } /installmethod GetTextService send


	    % public
	    % 	Request the list of providers for a given locale::domain
	    % 	combination.  Returns nullarray if there are no currently
	    %	registered providers.
	    %
	    %	locale  domain  =>  array
	    /providers {    %	locale  domain  =>  array
		2 copy /makekey self send    	    	%  loc dom name
		/Providers self send exch    	    	%  loc dom dict name

		%   If there are no providers registered yet for that
		%   combination, let each of our clients know that we
		%   want it; and give them the opportunity to register.
		%   
		2 copy known not {  	    	    	%  loc dom dict name
		    %	Create a stub entry so we won't bother the
		    %	providers if this comes up again.
		    %
		    2 copy nullarray put

		    
		    %	Let each of the providers registered know that
		    %	somebody has requested this locale::domain
		    %	combination.  If any of them wish to provide
		    %	messaging for this combination, it will send us
		    %	a /provide before returning.
		    %
		    {					%  l d dict nm nm' cl
			exch pop			%  l d dict nm cl
			4 index 4 index			%  l d dict nm cl l d
			/provides? 4 -1 roll send	%  l d dict nm bool
			pop				%  l d dict nm
		    } /foreachclient self send		%  l d dict nm
		} if					%  dict name
		4 2 roll pop pop			%  dict name
		
		nullarray ?get	    	    	    	%  array
	    } /installmethod GetTextService send

	    %	Now register the GetTextService with the Service Registry
	    /GetTextService GetTextService /addclient ServiceRegistry send

	    % ------------------------------------------------------------

	    %	ClassGetText is the server side of a gettext provider.
	    %	It can also forward requests to another provider if
	    %	this instance can't handle it.
	    %
	    /ClassGetText   ClassComponent  nulldict
	    classbegin

		%=% 	Class Variables and Defaults

		%   A dict listing the locale::textdomain combinations
		%   provided by this instance.  It is not an exhaustive
		%   list, just those which have been volunteered by the
		%   client side, or requested via /requestdomain.
		%   
		/Provides   	nulldict    def
                /mymonitor createmonitor def

		%=% 	Methods

		% override
		%   When created, stash a reference to the GetTextService
		%   so we don't have to ask the ServiceRegistry for it
		%   every time.
		%
		%   -  =>  -
		/NewInit {  %	-  =>  -
		    /NewInit super send

		    /Provides growabledict promote

		    null /GetTextService /findservice ServiceRegistry send
		    /undefined assert
		    /GetTextService exch promote
		} def

		% Private
		%   Indicate that this instance can (or can't) provide message
		%   translation for the given locale::textdomain combination.
		%
		%   int  locale  domain  =>  -
		/provide {  %	int locale  domain  =>  -
		    %	If we are providing messaging for this combination,
		    %	let the gettext meta-service know.
		    %
		    %	This assumes that a provider will never revoke
		    %	translation for an individual locale::textdomain
		    %	once it has agreed to provide it.
		    2 index -1 ne {			    %  int loc dom
			self 3 copy pop			    %  i l d self l d
			/provide GetTextService send	    %  int loc dom
		    } if				    %  int loc dom
		    
		    /makekey GetTextService send    	    %  int name
		    Provides 3 1 roll exch put		    %  -
		} def


		% public
		%   Let the client side know that somebody is interested
		%   in a given locale::textdomain combination; but don't
		%   bother waiting to find out if it can provide it.
		%
		%   locale  textdomain  =>  -
		/requestdomain {    %   locale  textdomain  =>  -
                    dup length string cvs exch 
                    dup length string cvs exch              %  lstr tstr
		    2 array astore			    %  l d nm arr
		    /TAG_RequestDomain self wiresend	    %  loc dom name
		} def


		% public
		%   Ensure that the client-side has processed all
		%   pending requests.
		%
		%   -  =>  -
		/syncronize {	%   -  =>  -
		    nullarray /TAG_Sync  self wiresendsync
		} def

		% public
		%   Can this instance provide message translation for the
		%   given locale::textdomain combination?
		%
		%   locale  textdomain  =>  bool
		/provides? {	%   locale  textdomain  =>  bool
                    mymonitor {
		        2 copy /makekey GetTextService send	    %  loc dom name
		        Provides 1 index known not {	    %  loc dom name
			    3 copy pop			    %  l d nm l d
			    /requestdomain self send	    %  loc dom name
			    /syncronize self send		    %  loc dom name
		        } if				    %  loc dom name

		        Provides exch -1 ?get		    %  loc dom int
		        3 1 roll pop pop			    %  int
		        -1 ne				    %  bool
                    } monitor
		} def

		% public
		%   Send the given string to the client side for
		%   translation according to the given locale and domain.
		%
		%   string  locale  textdomain  =>  string'
		/gettext {  %   string  locale  textdomain  =>  string'
                    mymonitor {
		        /makekey GetTextService send    %  string name
		        Provides exch get		    %  string int
		        2 array astore		    %  array
		        /TAG_GetText self wiresendsync  %  string'
                    } monitor
		} def

		% public
		%   Send the given string to the client side for
		%   translation according to the given locale and domain.
		%
		%   path textdomain  =>  -
		/bindtextdomain {  %   path textdomain  =>  -
                    mymonitor {
                        dup length string cvs
		        2 array astore		               %  array
		        /TAG_BindTextDomain self wiresend      %  -
                    } monitor
		} def

	    classend def    	    %-%	ClassGetText
	    
	endpackage		% TNT		    %--%

    end definepackage pop
    
    endpackage % NeWS
