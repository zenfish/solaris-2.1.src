#ident "@(#)xi_sunDials.c	24.27 92/02/26 LIBXEXTENT SMI"

/*
 *   ----------------------------------------------------------------- 
 *          Copyright (C) 1986,1991  Sun Microsystems, Inc
 *                      All rights reserved. 
 *            Notice of copyright on this source code 
 *            product does not indicate publication. 
 *   
 *                    RESTRICTED RIGHTS LEGEND: 
 *   Use, duplication, or disclosure by the Government is subject 
 *   to restrictions as set forth in subparagraph (c)(1)(ii) of 
 *   the Rights in Technical Data and Computer Software clause at 
 *   DFARS 52.227-7013 and in similar clauses in the FAR and NASA 
 *   FAR Supplement. 
 *   ----------------------------------------------------------------- 
 */


#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>

#ifdef XINPUT
/* 
 *	Name:	sunDials.c
 *
 *  Functions for the SunDials and SunButtons.
 *  Both of these devices are treated as one device that either returns motion
 *  or button events. The dials keep absolute state of the dials.
 *  
 *  Events for the dials are batched together and sent as one event.
 *  No motion history.
 *
 */

#include    <errno.h>
extern int  errno;

#include    <sys/types.h>
#include    <sys/time.h>
#include    <sys/file.h>
#include    <sys/fcntl.h>
#include    <sys/signal.h>
#include    <sys/termios.h>
#include    <memory.h>
#ifdef SYSV
#include    <sys/kbd.h>
#include    <sys/syscall.h>
#include    <sys/kbio.h>
#include    <sys/msio.h>
#include    <sys/fbio.h>
#include    <sys/vuid_event.h>
#include    <sys/stropts.h>
#include    <sys/bdio.h>
#else SYSV
#include    <sundev/kbd.h>
#include    <syscall.h>
#include    <sundev/kbio.h>
#include    <sundev/msio.h>
#include    <sun/fbio.h>
#include    <sundev/vuid_event.h>
#include    <sundev/dbio.h>
#endif SYSV

#include    <Core/obj_types.h>

#define	 NUMTYPES 15
#define	 NEED_EVENTS
#include <X11/X.h>
#include <X11/Xproto.h>
#include <Xinput/Xr4.h>
#include <X11server/inputstr.h>
#include <X11server/extnsionst.h>
#include <X11server/windowstr.h>
#include <Xinput/XI.h>
#include <Xinput/XIkeys.h>
#include <Xinput/XIproto.h>
#include <X11server/dixstruct.h>

int		sunDialsGetMotionEvents();
static char *initstr =  "/NeWS 3 0 findpackage beginpackage "
			"(NeWS/dials.ps) LoadFile pop";
static char *watchstr = "/NeWS 3 0 findpackage beginpackage "
			"(NeWS/sunwatch.ps) LoadFile pop";

/* Data particular to the dials/buttons device */

typedef struct dialsPrivate  {	/* Data private to the Dials */
    Bool	have_dials;	/* True if we actually have dials */
    Bool	have_buttons;	/* True if we have buttons */
    int		mode;		/* Relative | Absolute */
    int		fd;		/* We keep fd here */
    DeviceIntPtr dev;		/* Keep a pointer here */
} DialsPrivRec, *DialsPrivPtr;

DialsPrivRec sysDialsPriv;
DeviceIntPtr LookupDeviceIntRec();

#ifdef SYSV
struct strioctl strioctl_dbiobutlite;
unsigned int led_mask;
#endif SYSV

/* REMIND: rajgl Convert VUID ioctls to use strioctls for Svr4 */

/*-
 *-----------------------------------------------------------------------
 * buttonsp  -- Buttons existence predicate
 *
 * Results:
 *	1 | 0
 *
 * Side Effects:
 *	ioctl on the buttons fd
 *	 Date:	Dec  8 1989
 *
 *-----------------------------------------------------------------------
 */
#define DB_OK	      0
#define DB_OPEN_ERR  -1
#define DB_IOCTL_ERR -2
#define DB_WRITE_ERR -3
#define DB_READ_ERR  -4
#define DB_COMP_ERR  -5

int
buttonsp(db_fd)
     int db_fd;
{
  int     err, vuid_format;

  /* 0x20 for no error, 0x21 for fail */
  static unsigned char expected_response_ok[] = {0x20};
  static unsigned char expected_response_er[] = {0x21};
  static unsigned char response[sizeof (expected_response_ok)];
  static unsigned char reset_cmd[] = {0x20};

  err = DB_OK;
  /* win_remove_input_device(db_fd, "/dev/dialbox"); */
    
  /* set to "native mode", (This does not work for the 3.5 driver yet! */
  vuid_format = VUID_NATIVE;
  if (ioctl(db_fd, VUIDSFORMAT, &vuid_format) == -1) {
    osi_server_message(MESSAGE_WARNING, "buttonsp ioctl(VUIDSFORMAT, VUID_NATIVE) %m");
    err = DB_IOCTL_ERR;
  }
  while (read(db_fd, response, 1) > 0) {
    	/* just flush */ ;
  }
  sleep(1);
  /* This does not work for the 3.5 driver yet. */
  if (write(db_fd, reset_cmd, sizeof (reset_cmd)) != sizeof (reset_cmd)) {
    err = DB_WRITE_ERR;
    osi_server_message(MESSAGE_WARNING, "buttonsp() write(reset) %m");
  } else {
    sleep(1);
    if (read(db_fd, response, 1) != 1) {
      err = DB_READ_ERR;
    } else if (response[0] == expected_response_er[0]) {
      err = DB_COMP_ERR;
    } else if (response[0] == expected_response_ok[0]) {
      ;				/* OK */
    }
  }
  /* back to VUID mode */
  vuid_format = VUID_FIRM_EVENT;
  if (ioctl(db_fd, VUIDSFORMAT, &vuid_format) == -1) {
    osi_server_message(MESSAGE_WARNING, "buttonsp ioctl(VUIDSFORMAT, VUID_FIRM_EVENT) %m");
    err = DB_IOCTL_ERR;
  }
  while (read(db_fd, response, 1) > 0) {
    	/* just flush (again) */ ;
  }
#if 0
  /* re install device to window system */
  if (sunUseSunWindows()) 
     win_set_input_device(win_fd, db_fd, "/dev/dialbox");
#endif
    return err ==  DB_OK ? TRUE : FALSE ;
}
/*-
 *-----------------------------------------------------------------------
 * dialsp  --
 *	
 * Results:
 *	Predicate of dials existence
 * Side Effects:
 *	Sets and resets dials file descriptor
 *	 Date:	Dec  8 1989
 *
 *-----------------------------------------------------------------------
 */
static int
dialsp(db_fd)
     int db_fd;
{
  /* returns TRUE if dials respond properly to diag test */
  int	err, vuid_format;

  static unsigned char diag_cmd[] = {0x10, 0, 0};
  static unsigned char expected_response[] = {0x1, 0x2};
  static unsigned char response[sizeof (expected_response)];
  static unsigned char reset_cmd[] = {0x1F, 0, 0};

  err = DB_OK;
  /* win_remove_input_device(db_fd, "/dev/dialbox"); */
    
  /* set to "native mode", (This does not work for the 3.5 driver yet! */
  vuid_format = VUID_NATIVE;
  if (ioctl(db_fd, VUIDSFORMAT, &vuid_format) == -1) {
    osi_server_message(MESSAGE_WARNING, "dialsp ioctl(VUIDSFORMAT, VUID_NATIVE) %m");
    err = DB_IOCTL_ERR;
  }
  while (read(db_fd, response, 1) > 0) {
    	/* just flush */ ;
  }
  sleep(1);

  if (write(db_fd, diag_cmd, sizeof (diag_cmd)) != sizeof (diag_cmd)) {
    osi_server_message(MESSAGE_WARNING, "dialsp() write(diag) %m");
    err = DB_WRITE_ERR;
  } else {
    sleep(1);
    if (read(db_fd, response, 2) != 2) {
      err = DB_READ_ERR;
    } else if(strncmp(response,expected_response,sizeof(expected_response))) {
      err = DB_COMP_ERR;
    } else {
      ;				/* OK */
    }
  }
  sleep(1);
  if (write(db_fd, reset_cmd, sizeof (reset_cmd)) != sizeof (reset_cmd)) {
    osi_server_message(MESSAGE_WARNING, "dialsp() write(reset) %m");
    err = DB_WRITE_ERR;
  }
  /* back to VUID mode */
  vuid_format = VUID_FIRM_EVENT;
  if (ioctl(db_fd, VUIDSFORMAT, &vuid_format) == -1) {
    osi_server_message(MESSAGE_WARNING, "dialsp ioctl(VUIDSFORMAT, VUID_FIRM_EVENT) %m");
    err = DB_IOCTL_ERR;
  }
  /* Set up for "non-blocking" reads */
  if (fcntl(db_fd, F_SETFL, fcntl(db_fd, F_GETFL, 0) | O_NDELAY) == -1) {
    osi_server_message(MESSAGE_WARNING, "dialsp fcntl(non-blocking) %m");
    err = DB_IOCTL_ERR;
  }
  while (read(db_fd, response, 1) > 0) {
    	/* just flush (again) */ ;
  }

#if 0
  /* re install device to window system */
  if (sunUseSunWindows()) 
      win_set_input_device(win_fd, db_fd, "/dev/dialbox");
#endif
  return err == DB_OK ? TRUE : FALSE ;
}
/*-
 *-----------------------------------------------------------------------
 * InitSunDials  -- Device Procedure to
 *		initialize the sundials device
 *
 * Results:
 *	Success|Failure
 *
 * Side Effects:
 *      loads dials.ps 
 *
 *-----------------------------------------------------------------------
 */
int
InitSunDials(pdev)
    DeviceIntPtr	  pdev;   	/* Device pointer */
{
  int		fd;
  int		format, i;
  static int	oformat;
  BYTE    	map[33];

#ifdef SYSV
  fd = open ("/dev/bd", O_RDWR, 0);
#else
  fd = open ("/dev/dialbox", O_RDWR, 0);
#endif
  if (fd < 0) {
    return (!Success);
  }
  sysDialsPriv.fd = fd;
  if (fcntl (fd, F_SETFL, (FNDELAY|FASYNC)) < 0
      || fcntl(fd, F_SETOWN, getpid()) < 0) {
    osi_server_message(MESSAGE_WARNING, "dialbox setup on fd %d failed %m", fd);
    return !Success;
  }
  /* Let's see whether we have either dials or buttons or both */
  sysDialsPriv.have_dials   = dialsp(fd);
  sysDialsPriv.have_buttons = buttonsp(fd);
  sysDialsPriv.mode         = Relative;
  sysDialsPriv.dev          = (DeviceIntPtr)pdev;
  if (sysDialsPriv.have_dials) {
    InitValuatorClassDeviceStruct(pdev, 8, sunDialsGetMotionEvents,0, 0);
    {
      unsigned short *val = ((DeviceIntPtr)pdev)->valuator->axisVal;
      for (i=0; i<8; i++) {
	InitValuatorAxisStruct(pdev,i,0,0,1);
	*val++ = 0;		/* Initial value of dial */
      }
    }
  }

  for (i=1; i<=32; i++)
    map[i] = i;
  if (sysDialsPriv.have_buttons) {
    void ledCtrlProc();
    LedFeedbackPtr ledFeed= (LedFeedbackPtr)Xalloc(sizeof(LedFeedbackClassRec));

    InitButtonClassDeviceStruct(pdev, 32, map);
    ledFeed->CtrlProc          = ledCtrlProc;
    ledFeed->ctrl.led_values   = 0;
    ((DeviceIntPtr)pdev)->leds = ledFeed;

 #ifdef SYSV
    /*
     * Set up to do the BDIOBUTLITE ioctl:
     * These three values need be set up only once.
     * The ic_len member needs to be setup before every
     * call because it is reset to 0 by the streams module.
     */
    strioctl_dbiobutlite.ic_cmd     = BDIOBUTLITE;
    strioctl_dbiobutlite.ic_timout  = 1;    /* 1 second */
    strioctl_dbiobutlite.ic_dp      = (char *)&led_mask;
#endif SYSV
  }

  if (sysDialsPriv.have_buttons || sysDialsPriv.have_dials)
    InitFocusClassDeviceStruct(pdev);
  if (ioctl (fd,VUIDGFORMAT, &oformat) < 0) {
    osi_server_message(MESSAGE_WARNING,"<InitSunDials> DEVICE_ON VUIDGFORMAT");
    return !Success;
  }
  format = VUID_FIRM_EVENT;
  if (ioctl (fd,VUIDSFORMAT, &format) < 0) {
    osi_server_message(MESSAGE_WARNING,"<InitSunDials> DEVICE_ON VUIDSFORMAT");
    return !Success;
  }
  ((DevicePtr)pdev)->on = TRUE;
  return (sysDialsPriv.have_buttons || sysDialsPriv.have_dials)
	? Fork_PostScript_Process(initstr), Fork_PostScript_Process(watchstr)
	: Success;
}
/*-
 *-----------------------------------------------------------------------
 * sunDialsGetMotionEvents --
 *	Return the (number of) motion events in the "motion history
 *	buffer" between the given times.
 *
 * Results:
 *	The number of events stuffed.
 *
 * Side Effects:
 *	The relevant xTimecoord's are stuffed in the passed memory.
 *
 *-----------------------------------------------------------------------
 */
/*ARGSUSED*/
static int
sunDialsGetMotionEvents (buff, start, stop, pScreen)
{
    return 0;
}
/*-
 *-----------------------------------------------------------------------
 * ledCtrlProc  -- led on/off function
 *	
 *
 * Side Effects:
 *    Sets state of buttons leds
 *	 Date:	Dec 11 1989
 *
 *-----------------------------------------------------------------------
 */
static void
ledCtrlProc(dev,ledc)
     DeviceIntPtr dev;
     LedCtrl *ledc;
{
#ifdef SYSV
  /*
   * Do the BDIOBUTLITE ioctl:
   * The ic_len member needs to be setup before every
   * call because it is reset to 0 by the streams module.
   */
  strioctl_dbiobutlite.ic_len = sizeof(led_mask);
  led_mask = ledc->led_values;
#endif SYSV

#ifndef SYSV
  if (ioctl (sysDialsPriv.fd,DBIOBUTLITE, &ledc->led_values) == -1) {
    osi_server_message(MESSAGE_WARNING, "ledCtrlProc ioctl(DBIOBUTLITE) %m");
  }
#else SYSV
  if(ioctl(sysDialsPriv.fd, I_STR, &strioctl_dbiobutlite) == -1) {
    osi_server_message(MESSAGE_WARNING, "ledCtrlProc ioctl(BDIOBUTLITE) %m");
  }
#endif SYSV
}
/*	
	For sunview compatibility; if the cursor leaves NeWS unselect
	the dials fd so sunview is able to get input unhampered. Called
	from sunwatch.ps .
*/
int
sunview_dials_sleep(ee)
register struct execution_environment *ee;
{
  struct corpus *c;
  struct object *ostack_ptr;

  /* file => - */
  
  check_ostackunderflow(1);
  
  ostack_ptr = ee->ostack_ptr - 1;

  if (!is_file_type(ostack_ptr->type)) {
    declare_error(typecheck);
  }
  
  c = corpus_of(*ostack_ptr);
  remove_selectable_inputfile(c->corpus.file.inbuf->file);
  adj_ostack(-1);
  
  JUMP_OLD;
}
/*	
	For sunview compatibility; if the cursor enters NeWS select
	the dials fd so NeWS is able to get input unhampered. Called
	from sunwatch.ps .
*/
int
sunview_dials_wake(ee)
register struct execution_environment *ee;
{
  struct corpus *c;
  struct object *ostack_ptr;

  /* file => - */
  
  check_ostackunderflow(1);

  ostack_ptr = ee->ostack_ptr - 1;

  if (!is_file_type(ostack_ptr->type)) {
    declare_error(typecheck);
  }
  
  c = corpus_of(*ostack_ptr);
  add_selectable_inputfile(c->corpus.file.inbuf->file);

  adj_ostack(-1);

  JUMP_OLD;
}

/* Defined in Xwrite.c maybe others could use it ? */
/* the mod in the following macro will be a type to cast it to like (short).
   Note you have to have the parenthesis in the call to the macro itself. 
   You wouldn't have to do something silly like this if you programmed
   in a true functional language.... */

#ifdef	DEBUG
#define integer_val(src, dest, mod)   {					\
				assert(src->type == integer_type);	\
				dest = mod (src->value.integer);	\
				}
#else
#define integer_val(src, dest, mod)	{				\
				if (src->type == integer_type) 		\
				     dest = mod (src->value.integer);	\
				 else 					\
				     return typecheck_error_code;	\
				}
#endif	/* DEBUG */

static deviceKeyButtonPointer mevTable[3]; /* This avoids a malloc */
/*-
 *-----------------------------------------------------------------------
 * dial_motion_handler  -- gets called when the x interpreter receives 
 *				the /DialMotion event
 *
 *-----------------------------------------------------------------------
 */
enum error_type
dial_motion_handler(ee, e, xe)
    register struct execution_environment *ee;
    register struct corpus *e;
    register xEvent *xe;
{
  extern int			DeviceMotionNotify;

  deviceKeyButtonPointer *mev;
  ValuatorClassPtr 	val  ;
  unsigned short * 		changed_dial;
  int				dial_value;
  int				dial_num;
  struct object *		optr;
  struct corpus	*		a;
  ClientPtr		 	client;
  Leds *leds;
  REF cv;
  XNCANVAS xn;


	/* filter events by device */
  cv = getref(&e->corpus.event.canvas);
  xn =  xncv_ref(cv);

  a = corpus_of(e->corpus.event.client_data);
  optr = &a->corpus.array.objects[1]; 
  mev 		= mevTable;
  integer_val(optr, mev->deviceid, (short));
  val = (LookupDeviceIntRec((CARD8) mev->deviceid))->valuator;

  if (!CompareMasks(xn,DeviceMotionNotify, mev->deviceid))
	return no_error_code;


  if (sysDialsPriv.have_buttons)
  	leds = &sysDialsPriv.dev->leds->ctrl.led_values;
	else leds = NULL;

  if ((client = clients[ee->xcid]) == NullClient) {
    return rangecheck_error_code;
  }

  optr = &e->corpus.event.action;
  integer_val(optr, dial_num, (int));
  
  mev->time = TSTOMILLI(e->corpus.event.time);
  if (leds) mev->state 	= *leds;
  else mev->state = 0;
  mev->sequenceNumber = client->sequence;
  mev->type	= DeviceMotionNotify;

  changed_dial = val->axisVal + dial_num;

  optr = &a->corpus.array.objects[0];
  integer_val(optr, dial_value, (short));

  optr = &a->corpus.array.objects[1]; 
  integer_val(optr, mev->deviceid, (short));

  if (sysDialsPriv.mode == Absolute) {
    /* Doing full word signed arithmetic*/
    dial_value += *changed_dial;
  } 
  *changed_dial = dial_value;
  more_events(mev,client,ee,e,dial_num);
  return no_error_code;
}
/*-
 *-----------------------------------------------------------------------
 * button_motion_handler  -- gets called when the x interpreter receives 
 *				the /Button events
 *
 *-----------------------------------------------------------------------
 */
enum error_type
button_handler(ee, e, xe)
    register struct execution_environment *ee;
    register struct corpus *e;
    register xEvent *xe;
{
    extern int
                DeviceButtonPress,
                DeviceButtonRelease;
    deviceKeyButtonPointer *mev;
    unsigned int button;
    ClientPtr   client;
    extern struct object EventKeyNames[];
    struct corpus *a;
    struct object *optr;
    void ActivateDialGrab();

    Leds
	* leds;
    REF         cv;
    XNCANVAS    xn;
    DeviceIntPtr dev,
                LookupDeviceIntRec();

    if ((client = clients[ee->xcid]) == NullClient) {
	return rangecheck_error_code;
    }
    /* filter events by device */
    cv = getref(&e->corpus.event.canvas);
    xn = xncv_ref(cv);
    a = corpus_of(e->corpus.event.client_data);
    optr = &a->corpus.array.objects[0];
    integer_val(optr, button, (short));
    optr = &a->corpus.array.objects[1];
    mev = mevTable;
    mev->deviceid = (optr)->value.integer;
    if (sysDialsPriv.have_buttons &&  mev->deviceid == sysDialsPriv.dev->id)
    	leds = &sysDialsPriv.dev->leds->ctrl.led_values;
	else {
		DeviceIntPtr temp;
	temp = LookupDeviceIntRec( (CARD8) mev->deviceid);
	leds = &(temp->leds->ctrl.led_values);
	}

    if (equal_ref(getref(&e->corpus.event.name),
		  getref(&EventKeyNames[DeviceButtonPress]))) {
	mev->type = DeviceButtonPress;
	*leds |= (1 << (button - 1));
    } else if (equal_ref(getref(&e->corpus.event.name),
			 getref(&EventKeyNames[DeviceButtonRelease]))) {
	mev->type = DeviceButtonRelease;
	*leds &= ~(1 << (button - 1));
    } else
	osi_server_message(MESSAGE_WARNING, "<sunDials> Bad keyword in event name!\n");

    if (!CompareMasks(xn, (int) mev->type, mev->deviceid))
	return no_error_code;

    mev->detail = button;
    mev->time = TSTOMILLI(e->corpus.event.time);
    mev->state = *leds;
    mev->sequenceNumber = client->sequence;
    more_events(mev, client, ee, e, 0);
    dev = LookupDeviceIntRec((CARD8) optr->value.integer);
    if (mev->type == DeviceButtonPress) {	/* start automatic grab */
	GrabRec     temp;

	memset((char *)&temp, 0, sizeof(GrabRec));
	temp.client = client;
	temp.window = cv;
	temp.detail.exact = button;
	temp.passive = TRUE;
	temp.active = FALSE;
	ActivateDialGrab(dev, &temp, currentTime, TRUE);
    } else {
	/* remove automatic grab */
	GrabPtr    *prev,
	           *chain,
	            remove;

	prev = chain = &(dev->grab);
	/* you can have a release when back inside the auto grab window
	without a press (press outside move inside - release) */
	if (!(*chain)) return no_error_code; 
	do {
	    if (*chain != &(dev->activeGrab))
		if ((*chain)->detail.exact == button) {
		    remove = *chain;
		    if (chain == &(dev->grab))
			dev->grab = (*chain)->all_next;
		    else
			    if ((*chain)->all_next)
				(*prev)->all_next = (*chain)->all_next;
			    else
				(*prev)->all_next = NULL;
		} else
		    prev = chain;
	    if (*chain)
		chain = &((*chain)->all_next);
	} while (*chain != NULL);
	if (remove->passive) {
	    Xfree((char*) remove);
	}
    }
    return no_error_code;
}
static
more_events(mev,client,ee,e,dial_num)
register deviceKeyButtonPointer *mev;
ClientPtr		 	client;
register struct execution_environment *ee;
register struct corpus 		*e;
int		dial_num;
{
  REF			cv;
  deviceValuator 	*vev;
  int 			count = 1;
  register ValuatorClassPtr 	val;
  ValuatorClassRec	 	lp_val;
  extern int		DeviceMotionNotify, DeviceValuator;
  int 			i;

  cv = getref(&e->corpus.event.canvas);
  mev->root   = x_root_window(cv);
  mev->event  = x_event_window(cv);
  mev->child  = x_child_window(cv, cv);
#ifdef MULTI
  mev->root_x = (e->corpus.event.loc_x -
		 canvas_get_x(rcv_ref(cs_screeninfo(cv)->canvases)));
  mev->root_y = (e->corpus.event.loc_y -
		 canvas_get_y(rcv_ref(cs_screeninfo(cv)->canvases)));
#else
  mev->root_x = e->corpus.event.loc_x;
  mev->root_y = e->corpus.event.loc_y;
#endif
  x_coords_from_NeWS(ee, e, cv,&mev->event_x,&mev->event_y);
val = (LookupDeviceIntRec((CARD8) mev->deviceid))->valuator;

  if (sysDialsPriv.mode == Absolute && sysDialsPriv.have_dials) {

    if (val->numAxes != 0) {
      mev->deviceid |= MORE_EVENTS;    
      vev = (deviceValuator *) ++mev;
      count++;
      vev->sequenceNumber = mev->sequenceNumber;
      vev->type = DeviceValuator;
      vev->deviceid = mev->deviceid;
      vev->first_valuator = 0;
      vev->num_valuators = val->numAxes < 6 ? val->numAxes : 6;
      for (i=0; i < (int)vev->num_valuators; i++)
	vev->valuators[i] = val->axisVal[i];
    }
    if (val->numAxes > 6) {
      vev->deviceid |= MORE_EVENTS;
      vev++;
      count++;
      vev->type = DeviceValuator;
      vev->deviceid = mev->deviceid;
      vev->sequenceNumber = mev->sequenceNumber;
      vev->first_valuator = 6;
      vev->num_valuators = val->numAxes - 6;
      for (i=0; i < (int)vev->num_valuators; i++)
	vev->valuators[i] = val->axisVal[6+i];
    }
  } else if (val) 
  	 {
	    deviceValuator 	*vev;

	    mev->deviceid |= MORE_EVENTS;    
	    vev = (deviceValuator *) ++mev;
	    count++;
	    vev->sequenceNumber = mev->sequenceNumber;
	    vev->type = DeviceValuator;
	    vev->deviceid = mev->deviceid;
	    vev->first_valuator = dial_num;
	    vev->num_valuators = 1;
	    vev->valuators[0] = val->axisVal[dial_num];
  }
  WriteEventsToClient(client, count, mevTable);
}

#endif XINPUT
