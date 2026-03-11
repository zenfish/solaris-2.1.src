
#ident "@(#)chalk.cc	1.11 91/07/26 SMI"
// This file is a product of Sun Microsystems, Inc. and is provided for
// unrestricted use provided that this legend is included on all tape
// media and as a part of the software program in whole or part.  Users
// may copy or modify this file without charge, but are not authorized to
// license or distribute it to anyone else except as part of a product
// or program developed by the user.
//
// THIS FILE IS PROVIDED AS IS WITH NO WARRANTIES OF ANY KIND INCLUDING THE
// WARRANTIES OF DESIGN, MERCHANTIBILITY AND FITNESS FOR A PARTICULAR
// PURPOSE, OR ARISING FROM A COURSE OF DEALING, USAGE OR TRADE PRACTICE.
//
// This file is provided with no support and without any obligation on the
// part of Sun Microsystems, Inc. to assist in its use, correction,
// modification or enhancement.
//
// SUN MICROSYSTEMS, INC. SHALL HAVE NO LIABILITY WITH RESPECT TO THE
// INFRINGEMENT OF COPYRIGHTS, TRADE SECRETS OR ANY PATENTS BY THIS FILE
// OR ANY PART THEREOF.
//
// In no event will Sun Microsystems, Inc. be liable for any lost revenue
// or profits or other special, indirect and consequential damages, even
// if Sun has been advised of the possibility of such damages.
//
// Sun Microsystems, Inc.
// 2550 Garcia Avenue
// Mountain View, California  94043
//
//
// Chalk Talk 1.1 91/07/26
// written by Karl Jacob
//
// Copyright (c) 1991 by Sun Microsystems, Inc.
//


#define DEFINE_GLOBALS

#include "chalk.h"


//	Soon it will be possible to specify the C++ method directly. 
//	As a matter of fact you can do it now, but you have to attach
//	the this pointer for your class to the wire and then set it in
//	each method.  Not very pretty.
//	NOTE: At several points in this code, code size was sacrificed for 
//	performance.  This application makes exetensive use of the wire
//	service i.e. drawing a rectangle could send a start and as many 
//	motion events as the server picks up to the other wires and then a
//	stop. This alone is a good reason to optimize the code for speed. 
//


//
//	This gets called when one of the Chalk users wishes to quit.
//	

void
quit (int ,char *) {
  wire_Wire w=wire_Current();
  wire_ReadInt();				// get the token off the wire
  WireLink *l=chalkwire.link_from_wire(&w);
  chalkwire.send_quit(&w,l->user_machine());
  chalkwire.send_server();
};


//
// Given a machinename:display.screen open a connection and request
// access.
//

void
open_connection (int ,char *) {
  char machine[255];
  wire_Wire w=wire_Current();
  wire_ReadInt();				// get the token off the wire
  wire_ReadString(machine);
  chalkwire.append(new WireLink,machine,myname,mymachine);
};

//
//	This callback gets called when one wire is attempting to access
//	a machine on another wire and the user responds to the notice
//	that appears on their screen.  
//

void
machine_access (int ,char *) {
  wire_Wire w=wire_Current();
  int answer;
  wire_ReadInt();				// get the token off the wire
  WireLink *l=chalkwire.link_from_wire(&w);
  answer=wire_ReadInt();
  chalkwire.send_access(answer,l->user_machine());
};

//
//	This callback gets called when a keypress is received in one
//	of the chalk windows with the x and y position of the keypress and
//	which key was pressed
//

void
key (int ,char *) {
  int x,y,letter;

  wire_ReadInt();				// get the token off the wire
  letter=wire_ReadInt();
  x=wire_ReadInt();
  y=wire_ReadInt();
  
  chalkwire.send_key(x,y,letter);
};

//
//	Since we need to know some more info about a character
//	when we want to	delete it I seperated it into another callback.
//

void
delete_char (int,char *) {
  int x,y,w,h;

  wire_ReadInt();				// get the token off the wire
  x=wire_ReadInt();
  y=wire_ReadInt();
  w=wire_ReadInt();
  h=wire_ReadInt();
  chalkwire.send_delete(x,y,w,h);
};


//
//	The following callbacks correspond to track start motion and stop
//	events that occur on the server side.  They are called when an
//	event occurs in one of the chalk windows and then call the method
//	in the Wire class to redistribute the event to the other windows.
//

void
trackstart  (int ,char *) {
  int	x,y,mode;
  
  wire_ReadInt();
  x=wire_ReadInt();
  y=wire_ReadInt();
  mode=wire_ReadInt();
  chalkwire.send_start(x,y,mode);
}

void
trackstop  (int ,char *) {
  int	x,y,mode,sx,sy;
  
  wire_ReadInt();
  x=wire_ReadInt();
  y=wire_ReadInt();
  mode=wire_ReadInt();
  sx=wire_ReadInt();
  sy=wire_ReadInt();
  chalkwire.send_stop(x,y,mode,sx,sy);
}

void
trackmotion  (int ,char *) {
  int	x,y,sx,sy,mode;
  
  wire_ReadInt();
  x=wire_ReadInt();
  y=wire_ReadInt();
  mode=wire_ReadInt();
  sx=wire_ReadInt();
  sy=wire_ReadInt();
  chalkwire.send_motion(x,y,mode,sx,sy);
}

//
//	The main routine which gets the servers the user wishes
//	to connect to or if none connects server on the current 
//	machine.
//


main ( int argc,char *argv[])
{
  struct utsname *utsinfo=new struct utsname;
  struct passwd *pwd;

  
//
//	Get the user's name from the passwd struct.  The user name is used
//	to determine whether or not the notice box should appear of course
//	you want to connect to yourself!  The myname variable is sent to
//	the other Chalk users when the notice appears so that they know
//	 who is attempting to reach them
//

  pwd=getpwuid(getuid());
  myname=new char[strlen(pwd->pw_name)+1];
  strcpy(myname,pwd->pw_name);
  
  uname(utsinfo); 
  mymachine=new char[strlen(utsinfo->nodename)+1];
  strcpy(mymachine,utsinfo->nodename);
  delete utsinfo;

  
//
//	Inititalize the callbacks.  There are several ways this can be done
//	I like this method because it is easy to change the callbacks
//	and easy for people access them.  It is also a good example
//	 of using variable arguments in C++
//	format:# of callbacks,token,c-side procedure,token,name of PS tag
//
  
  chalkwire.initcallbacks(9,
			  &tkn_trackstart,&trackstart,&canvastoken,
			  "TRACKSTART",
			  &tkn_trackmotion,&trackmotion,&canvastoken,
			  "TRACKMOTION",
			  &tkn_trackstop,&trackstop,&canvastoken,"TRACKSTOP",
			  &tkn_key,&key,&canvastoken,"KEY",
			  &tkn_delete,&delete_char,&canvastoken,"DELETE",
			  &tkn_quit,&quit,&canvastoken,"QUIT",
			  &tkn_access,&machine_access,&noticetoken,"ACCESS",
			  &tkn_connect,&open_connection,&canvastoken,
			  "CONNECT",
			  0,0,0,0);
  
  
  wire_ParseArguments(argc,argv);


//
//	Append the first wire to the list of wires
//  
  
  
  chalkwire.append(new WireLink,NULL,myname,mymachine);    

  
  
//
//	Everything is ready  Rock and Roll
//
  
  wire_EnterNotifier();
  
}
