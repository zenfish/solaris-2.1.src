%
% Copyright (c) 1985 by Sun Microsystems, Inc.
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
%

%
% @(#)opensrvr.cps 23.4 92/08/17
%

%
%   Present the authorization information to the waiting listener
%   then (assuming that the authorization passed) clear the stack
%   and return a value to the client.  The only reason for the return
%   value is so that the client can tell when the authorization is
%   complete (to eliminate a potential race condition.)  If the
%   authorization is rejected, the listener will close the connection
%   without even executing the `clear'.
%   
cdef ps_checkauthorization(cstring authname, cstring authdata, bool ok) =>(ok)
	authname authdata clear true typedprint
	
%
%   There is room for improvement here but this should get
%   the job done for now. This will work for connecting to
%   both old and new servers.
%
cdef ps_setframebuffer(int index)
	{
	    /NeWS 3 0 findpackage beginpackage
	    { /framebuffer rootcanvases index get def } stopped clear
	    framebuffer setcanvas
	    endpackage
	} stopped clear

