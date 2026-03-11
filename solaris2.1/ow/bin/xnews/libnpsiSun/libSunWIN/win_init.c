#ident "@(#)win_init.c	1.8 91/07/07 LIBSUNWIN SMI"  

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
#include <npsiSun/sunosi.h>
#include <npsiSun/dlutil.h>

extern int  sv_svenv_get();
extern void sv_svenv_setserver();
extern void sv_lockdevice();
extern void sv_unlockdevice();
extern void sv_update_colors();
extern void sv_acquire();
extern int  sv_setscreenposition();
extern void sv_setmouseposition();
extern int  sv_setmousetranslation();
extern void sv_startkeyboardandmouse();
extern void sv_enable_kbd_input();
extern void sv_enable_pick_input();
extern void sv_get_seg_info();

extern int  sv_add_screen();
extern int  sv_input_for_screen();
extern void sv_ReadEvents();
extern int  sv_ProcessEvent();
extern int  sv_restore_kbd();
static int  init_device_library();

init_sunwin_library(handle)
  void *handle;
{
#ifdef USE_DYNAMIC_LOADING
    svenv_get = (int (*)())osi_dlsym(handle,
	 SYMSTR("sv_svenv_get"));
    svenv_setserver = (void (*)())osi_dlsym(handle,
	 SYMSTR("sv_svenv_setserver"));
    lockdevice = (void (*)())osi_dlsym(handle,
	 SYMSTR("sv_lockdevice"));
    unlockdevice = (void (*)())osi_dlsym(handle,
	 SYMSTR("sv_unlockdevice"));
    update_colors = (void (*)())osi_dlsym(handle,
	 SYMSTR("sv_update_colors"));
    window_acquire = (void (*)())osi_dlsym(handle,
	 SYMSTR("sv_acquire"));
    setscreenposition = (int (*)())osi_dlsym(handle,
	 SYMSTR("sv_setscreenposition"));
    setmouseposition = (void (*)())osi_dlsym(handle,
	 SYMSTR("sv_setmouseposition"));
    setmstranslation = (int (*)())osi_dlsym(handle,
	 SYMSTR("sv_setmousetranslation"));
    startkbdandms = (void (*)())osi_dlsym(handle,
	 SYMSTR("sv_startkeyboardandmouse"));
    enable_kbd_input = (void (*)())osi_dlsym(handle,
	 SYMSTR("sv_enable_kbd_input"));
    enable_pick_input = (void (*)())osi_dlsym(handle,
	 SYMSTR("sv_enable_pick_input"));
    get_seg_info = (void (*)())osi_dlsym(handle,
	 SYMSTR("sv_get_seg_info"));

#else
    svenv_get = sv_svenv_get;
    svenv_setserver = sv_svenv_setserver;
    lockdevice = sv_lockdevice;
    unlockdevice = sv_unlockdevice;
    update_colors = sv_update_colors;
    window_acquire = sv_acquire;
    setscreenposition = sv_setscreenposition;
    setmouseposition = sv_setmouseposition;
    setmstranslation = sv_setmousetranslation;
    startkbdandms = sv_startkeyboardandmouse;
    enable_kbd_input = sv_enable_kbd_input;
    enable_pick_input = sv_enable_pick_input;
    get_seg_info = sv_get_seg_info;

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
	 SYMSTR("sv_add_screen"));
    InputDevice[dev].InputPending = (int (*)())osi_dlsym(handle,
	 SYMSTR("sv_input_for_screen"));
    InputDevice[dev].ReadInputDev = (void (*)())osi_dlsym(handle,
	 SYMSTR("sv_ReadEvents"));
    InputDevice[dev].ProcessInput = (int (*)())osi_dlsym(handle,
	 SYMSTR("sv_ProcessEvent"));
    InputDevice[dev].TerminateInputDev = (int (*)())osi_dlsym(handle,
	 SYMSTR("sv_restore_kbd"));

#else

    InputDevice[dev].InitInputDev = sv_add_screen;
    InputDevice[dev].InputPending = sv_input_for_screen;
    InputDevice[dev].ReadInputDev = sv_ReadEvents;
    InputDevice[dev].ProcessInput = sv_ProcessEvent;
    InputDevice[dev].TerminateInputDev = sv_restore_kbd;

#endif USE_DYNAMIC_LOADING
    strcpy (InputDevice[dev].devname, "SunWindows");
}

