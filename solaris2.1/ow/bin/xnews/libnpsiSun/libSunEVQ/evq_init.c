#ident "@(#)evq_init.c	1.5 91/07/07 LIBSUNEVQ SMI"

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

#include <sys/types.h>
#include <sys/time.h>

#ifdef SYSV
#include <sys/evq_input.h>
#include <sys/evq_data.h>
#include <sys/evq_ioctl.h>
#else
#include <npsiSun/evq_input.h>
#include <npsiSun/evq_data.h>
#include <npsiSun/evq_ioctl.h>
#endif
#include <npsiSun/sunevq.h>
#include <npsiSun/sungeneric.h>

#include <npsiSun/dlutil.h>

extern int  evq_svenv_get();
extern void evq_svenv_setserver();
extern void evq_lockdevice();
extern void evq_unlockdevice();
extern void evq_update_colors();
extern void evq_acquire();
extern int  evq_setscreenposition();
extern void evq_setmouseposition();
extern int  evq_setmousetranslation();
extern void evq_startkeyboardandmouse();
extern void evq_enable_kbd_input();
extern void evq_enable_pick_input();

extern int  evq_add_screen();
extern int  evq_input_for_screen();
extern void evq_ReadEvents();
extern int  evq_ProcessEvent();
extern int  evq_restore_kbd();

init_sunevq_library(handle)
  void *handle;
{
#ifdef USE_DYNAMIC_LOADING
    svenv_get = (int (*)())osi_dlsym(handle,
	SYMSTR("evq_svenv_get"));
    svenv_setserver = (void (*)())osi_dlsym(handle,
	SYMSTR("evq_svenv_setserver"));
    lockdevice = (void (*)())osi_dlsym(handle,
	SYMSTR("evq_lockdevice"));
    unlockdevice = (void (*)())osi_dlsym(handle,
	SYMSTR("evq_unlockdevice"));
    update_colors = (void (*)())osi_dlsym(handle,
	SYMSTR("evq_update_colors"));
    window_acquire = (void (*)())osi_dlsym(handle,
	SYMSTR("evq_acquire"));
    setscreenposition = (int (*)())osi_dlsym(handle,
	SYMSTR("evq_setscreenposition"));
    setmouseposition = (void (*)())osi_dlsym(handle,
	SYMSTR("evq_setmouseposition"));
    setmstranslation = (int (*)())osi_dlsym(handle,
	SYMSTR("evq_setmousetranslation"));
    startkbdandms = (void (*)())osi_dlsym(handle,
	SYMSTR("evq_startkeyboardandmouse"));
    enable_kbd_input = (void (*)())osi_dlsym(handle,
	SYMSTR("evq_enable_kbd_input"));
    enable_pick_input = (void (*)())osi_dlsym(handle,
	SYMSTR("evq_enable_pick_input"));

#else
    svenv_get = evq_svenv_get;
    svenv_setserver = evq_svenv_setserver;
    lockdevice = evq_lockdevice;
    unlockdevice = evq_unlockdevice;
    update_colors = evq_update_colors;
    window_acquire = evq_acquire;
    setscreenposition = evq_setscreenposition;
    setmouseposition = evq_setmouseposition;
    setmstranslation = evq_setmousetranslation;
    startkbdandms = evq_startkeyboardandmouse;
    enable_kbd_input = evq_enable_kbd_input;
    enable_pick_input = evq_enable_pick_input;

#endif USE_DYNAMIC_LOADING
    init_device_library(handle);
}

static int
init_device_library(handle)
  void *handle;
{
  register dev;

    dev = InputDevCount;	/* Current device array index */

#ifdef USE_DYNAMIC_LOADING
    InputDevice[dev].InitInputDev = (int (*)())osi_dlsym(handle,
	SYMSTR("evq_add_screen"));
    InputDevice[dev].InputPending = (int (*)())osi_dlsym(handle,
	SYMSTR("evq_input_for_screen"));
    InputDevice[dev].ReadInputDev = (void (*)())osi_dlsym(handle,
	SYMSTR("evq_ReadEvents"));
    InputDevice[dev].ProcessInput = (int (*)())osi_dlsym(handle,
	SYMSTR("evq_ProcessEvent"));
    InputDevice[dev].TerminateInputDev = (int (*)())osi_dlsym(handle,
	SYMSTR("evq_restore_kbd"));

#else

    InputDevice[dev].InitInputDev = evq_add_screen;
    InputDevice[dev].InputPending = evq_input_for_screen;
    InputDevice[dev].ReadInputDev = evq_ReadEvents;
    InputDevice[dev].ProcessInput = evq_ProcessEvent;
    InputDevice[dev].TerminateInputDev = evq_restore_kbd;

#endif USE_DYNAMIC_LOADING
    strcpy (InputDevice[dev].devname, "EVQ");
}

