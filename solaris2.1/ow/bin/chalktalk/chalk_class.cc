#ident "@(#)chalk_class.cc	1.14 92/05/06 SMI"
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
// Chalk Talk 1.1 92/05/06
// written by Karl Jacob
//
// Copyright (c) 1991 by Sun Microsystems, Inc.
//


#include "chalk.h"


//
// Currently these capture wire problems and display the problem on
// the machine that started Chalk
//



wire_Handler death(wire_Wire w)  
{
  fprintf(stderr,"Chalk Talk Error: %s (Wire %d) has died (maybe a server shutdown?) try restarting Chalk Talk\n",chalkwire.name_from_wire(&w),w);
  chalkwire.remove(w);
  chalkwire.send_server();
  return((wire_Handler) wire_Current());

}

wire_Handler disease(wire_Wire w)  
{
  fprintf(stderr,"Chalk Talk Error: %s (Wire %d) is diseased attempting to recover by calling disease default...\n",chalkwire.name_from_wire(&w),w);
  wire_DiseaseDefault(w);
  return((wire_Handler) wire_Current());
}


wire_Handler unknowntag(wire_Wire w,int tag)  
{
  fprintf(stderr,"Chalk Talk Error: Tag %d %s (wire %d) has no callback.\n",tag,chalkwire.name_from_wire(&w),w);
  (void) wire_SkipEvent();
  return((wire_Handler) wire_Current());
}

//
//	This method takes a variable number of arguments and initializes
//	the callback class.  This class is initialized only once and used
//	for all the wires since the callbacks for all the wires are the
//	 same
//

void
Wire::initcallbacks(int items,...) {
  va_list		arg_ptr;
  int		argnum;
  Wire_Callbacks	*wc;
  
  va_start(arg_ptr,argnum);
  wire_callbacks=new Wire_Callbacks[items];
  wc=wire_callbacks;
  for (argnum=0;argnum<items;argnum++) {
    wc->tag=va_arg(arg_ptr,int *);
    wc->callback=va_arg(arg_ptr,wire_Handler);
    wc->ps_token=va_arg(arg_ptr,int *);
    wc->name=va_arg(arg_ptr,char *);
    wc++;
  }
}

//
//	This method takes a WireLink and a machine name and adds this
//	link to the linked list of wires.  Then it uses the Wire_Callbacks
//	class to initialize the wire and register the tags and tokens
//

Wire&
Wire::append(WireLink *l,char *machine,char *my_name,char *my_machine)
{
  Wire_Callbacks *wc;
  int *tokenptrs[4];
  tokenptrs[0] = &canvastoken;
  tokenptrs[1] = &windowtoken;
  tokenptrs[2] = &noticetoken;
  tokenptrs[3] = 0;
  int		x=0;
  char 		user[50];
  wire_Wire     connectee=wire_Current();

    if (chalkwire.first()) {
      wire_SetCurrent(connectee);
      PS_SetFooter(windowtoken,"Chalk Talk: Connection Open",
		   "Waiting For User To Respond...");
    }
  
  l->wire(wire_Open(machine));
  l->errno(wire_Errno);

//
//	Register the callbacks for wire problems
//
  
  wire_Problems(l->wire(),(wire_Handler) death,
		(wire_Handler) disease,(wire_Handler) unknowntag);  
  
  if (l->wire()==-1) {
    wire_SetCurrent(connectee);

    switch (l->errno()) {
      case wire_ECONNECTIONREFUSED:
	if (chalkwire.first())
	  PS_SetErrorFooter(windowtoken,"Chalk Error: Connection Refused",
		       "Check Network Security");
	else
	  fprintf (stderr,"Chalk Error: Connection Refused From %s Check Network Security\n",machine);
	break;
	
      case wire_EBADWIRE:
	if (chalkwire.first())
	  PS_SetErrorFooter(windowtoken,"Chalk Error: Connection Refused",
		       "Check Network Security");
	else
	  fprintf (stderr,"Chalk Error: Connection Refused From %s Check Network Security\n",machine);
	break;

      case wire_EUNKNOWNHOST:
	if (chalkwire.first())
	  PS_SetErrorFooter(windowtoken,"Chalk Error: Unknown Host",
		       "Usage host:display.screen ex Merlin:0.0");
	else
	  fprintf (stderr,"Chalk Error: Unknown Host %s Usage host:display.screen ex Merlin:0.0\n",machine);
	break;

      case wire_ENOSUCHSERVER:
	if (chalkwire.first())
	  PS_SetErrorFooter(windowtoken,"Chalk Error: No Server",
		       "No X11/NeWS Server Running On Specified Host ");
	else
	  fprintf (stderr,"Chalk Error: No X11/NeWS Server Running On Host %s\n",machine);
	break;


    }
    delete l;
    return *this;
}
  
  //
  // Append the WireLink to the list of wires
  //
  
  if(last()) {		
    last()->next(l);
    l->prev(last());
  }
  else
    first(l);
  last(l);
  

  
  //
  //	Now that the wire is open w/o error send across the arguments
  //	that will determine size placement etc of Base Window
  //

    wire_ExecuteArguments();

  //
  //	Allocate the tokens and associate tags with callbacks
  //
  
  wire_AllocateNamedTokens(l->wire(),tokenptrs);
  for (wc=wire_callbacks;wc->tag!=0;wc+=1) {
    *(wc->tag) = wire_AllocateTags(1);
    wire_RegisterTag(*wc->tag,(wire_Handler) wc->callback, NULL);
  }

  PS_initialize(my_name);
  PS_assoc_tokens(canvastoken,windowtoken,noticetoken);
  PS_BeginTagDict();
  for (wc=wire_callbacks;wc->tag!=0;wc+=1) {
      PS_store_tag(wc->name,*wc->tag);
  }
  
  PS_EndTagDict(canvastoken);
  
  //
  //	Get the user on the other machine and store it in the instance
  //	of class Wire that user is on.
  //
  PS_GetUser(user);
  l->user(user);
  if (machine)
    l->machine(machine);
  else
    l->machine(my_machine);


  
  
  //
  // Update everyones list of machines they are connected to
  //
  
  chalkwire.send_server();
  return *this;
};

//
//	Given a pointer to a WireLink delete it from the list of wires
//

Wire&
Wire::remove(WireLink *l) {
  
  if (l==first())
    first(first()->next());
  if(l==last())
    last(last()->prev());
  if (l->next()) {
    l->next()->prev(l->prev());
  }
  if (l->prev()) {
    l->prev()->next(l->next());
  }
  l->next(0);
  l->prev(0);
  return *this;
}

//
//	Given a wire delete the corresponding WireLink.  This is used
//	most often since I can get the current wire from wire_Current()
//	more easily than trying to grovel through my list of wires trying
//	to match the current.
//

Wire&
Wire::remove(wire_Wire w) {
  WireLink *l=first();
  
  while(l->wire()!=w)
    l=l->next();
  if (l==first())
    first(first()->next());
  if(l==last())
    last(last()->prev());
  if (l->next()) {
    l->next()->prev(l->prev());
  }
  if (l->prev()) {
    l->prev()->next(l->next());
  }
  l->next(0);
  l->prev(0);
  wire_Close(l->wire());
  return *this;
}

WireLink::~WireLink()
{
  if(next()) next()->prev()->prev(prev());
  if(prev()) prev()->next()->next(next());
  next(0);
  prev(0);
}


Wire::~Wire()
{
  delete _first;
  delete _last;
  delete wire_callbacks;

}

//
//	Make a WireLink from another WireLink
//


WireLink::WireLink(WireLink& l)
{
  if (l._wire) {
    _next=l._next;
    _prev=l._prev;
    _wire=l._wire;
    _errno=l._errno;
    strcpy(_machine,l._machine);
    strcpy(_user,l._user);
  } else {
    _next=0;
    _prev=0;
    _wire=0;
    _errno=0;
  }
};


//
//	Distribute a trackstart event to the rest of the wires
//

void
Wire::send_start(int x,int y,int mode) {
  
  WireLink *l=first();
  
  wire_Wire w=wire_Current();
  while(l) {
    if (l->wire()!=w) {
      wire_SetCurrent(l->wire());
      PS_Fake_Track_Start(canvastoken,x,y,mode);
    }
    l=l->next();
  }
}


void
Wire::send_motion(int x,int y,int mode,int sx,int sy) {
  
  WireLink *l=first();
  
  wire_Wire w=wire_Current();
  while(l) {
    if (l->wire()!=w) {
      wire_SetCurrent(l->wire());
      PS_Fake_Track_Motion(canvastoken,x,y,mode,sx,sy);
    }
    l=l->next();
  }
}


void
Wire::send_stop(int x,int y,int mode,int sx,int sy) {
  
  WireLink *l=first();
  
  wire_Wire w=wire_Current();
  while(l) {
    if (l->wire()!=w) {
      wire_SetCurrent(l->wire());
      PS_Fake_Track_Stop(canvastoken,x,y,mode,sx,sy);
    }
    l=l->next();
  }
}


void
Wire::send_key(int x,int y,int letter) {
  
  WireLink *l=first();
  wire_Wire w=wire_Current();
  
  while(l) {
    if (l->wire()!=w) {
      wire_SetCurrent(l->wire());
      PS_Fake_Key(canvastoken,x,y,letter);
    }
    l=l->next();
  }
}


void
Wire::send_access(int answer,char *machine) {
  
  wire_Wire w=wire_Current();  
  if (answer==1){
    chalkwire.remove(w);
    chalkwire.send_server();
  }
  WireLink *l=first();
  while(l) {
    if (l->wire()!=w) {
      wire_SetCurrent(l->wire());
      PS_Access(windowtoken,answer,machine);
    }
    l=l->next();
  }
}

void
Wire::send_delete(int x,int y,int width,int height) {
  
  WireLink *l=first();
  wire_Wire w=wire_Current();
  while(l) {
    if (l->wire()!=w) {
      wire_SetCurrent(l->wire());
      PS_Fake_Delete(canvastoken,x,y,width,height);
    }
    l=l->next();
  }
}

void
Wire::send_quit(wire_Wire *goner,char *user) {
  
  chalkwire.remove(*goner);
  
  WireLink *l=first();
  while(l) {
    if (l->wire()!=*goner) {
      wire_SetCurrent(l->wire());
      PS_SetErrorFooter(windowtoken,user,"Connection Terminated");
    }
    l=l->next();
  }	
  
}  


//
//	Send the name of the machine and the user to the other 
//	chalktalk users
//

void
Wire::send_server() {
  
  WireLink *l=first();
  while (l) {
    wire_SetCurrent(l->wire());
    WireLink *nl=first();
    PS_StartArray();
    while (nl) {
      PS_SendName(nl->user_machine());
      nl=nl->next();
    }
    PS_EndArray();
    PS_SetList();
    l=l->next();
  }
}


//
//	Utility methods to make life easier
//

//
//	Given a wire return the link in the list of wires that corresponds
//

WireLink *
Wire::link_from_wire(wire_Wire *w) {
  WireLink *l=first();
  
  while (l){
    if (*w==l->wire())
      return l;
    l=l->next();
  }
  return NULL;
}


//
//	Given a wire return the user on that wire useful for more
//	informative error messages
//

char*
Wire::name_from_wire(wire_Wire *w) {
  WireLink *l=first();
  
  while (l){
    if (*w==l->wire())
      return l->user_machine();
    l=l->next();
  }
  return NULL;
}


