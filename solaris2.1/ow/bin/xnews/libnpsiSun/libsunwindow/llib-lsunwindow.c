#ident "@(#)llib-lsunwindow.c	1.2 91/07/07 LIBNPSISUN/LIBSUNWINDOW SMI"
 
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

static char *warning =
"This library used by OpenWindows in conjunction with the -nosunview option.";

extern nosunview();


defaults_get_boolean()
			{ nosunview(); }
defaults_get_character() 
			{ nosunview(); }
defaults_get_enum() 
			{ nosunview(); }
defaults_set_character() 
			{ nosunview(); }
defaults_set_enumeration() 
			{ nosunview(); }
defaults_set_integer() 
			{ nosunview(); }
defaults_set_string() 
			{ nosunview(); }
defaults_special_mode()
			{ nosunview(); }
defaults_get_integer() 
			{ nosunview(); }
defaults_get_integer_check()
			{ nosunview(); }
defaults_get_string() 
			{ nosunview(); }



notify_die()
			{ nosunview(); }
notify_do_dispatch()
			{ nosunview(); }
notify_get_destroy_func()
			{ nosunview(); }
notify_get_event_func()
			{ nosunview(); }
notify_get_exception_func()
			{ nosunview(); }
notify_get_input_func()
			{ nosunview(); }
notify_get_itimer_func()
			{ nosunview(); }
notify_get_output_func()
			{ nosunview(); }
notify_get_prioritizer_func()
			{ nosunview(); }
notify_get_signal_func()
			{ nosunview(); }
notify_get_wait3_func()
			{ nosunview(); }
notify_start()
			{ nosunview(); }
notify_stop()
			{ nosunview(); }
notify_set_signal_check()
			{ nosunview(); }
notify_get_signal_check()
			{ nosunview(); }
notify_get_signal_code()
			{ nosunview(); }
notify_get_signal_context()
			{ nosunview(); }
notify_no_dispatch()
			{ nosunview(); }
notify_post_destroy()
			{ nosunview(); }
notify_post_event()
			{ nosunview(); }
notify_post_event_and_arg()
			{ nosunview(); }
notify_remove()
			{ nosunview(); }
notify_set_destroy_func()
			{ nosunview(); }
notify_set_event_func()
			{ nosunview(); }
notify_set_exception_func()
			{ nosunview(); }
notify_set_input_func()
			{ nosunview(); }
notify_set_itimer_func()
			{ nosunview(); }
notify_set_output_func()
			{ nosunview(); }
notify_set_prioritizer_func()
			{ nosunview(); }
notify_set_signal_func()
			{ nosunview(); }
notify_set_wait3_func()
			{ nosunview(); }
notify_dispatch()
			{ nosunview(); }
notify_itimer_value()
			{ nosunview(); }
notify_veto_destroy()
			{ nosunview(); }
notify_default_wait3()
			{ nosunview(); }
notify_flush_pending()
			{ nosunview(); }
notify_client()
			{ nosunview(); }
notify_input()
			{ nosunview(); }
notify_output()
			{ nosunview(); }
notify_exception()
			{ nosunview(); }
notify_itimer()
			{ nosunview(); }
notify_event()
			{ nosunview(); }
notify_signal()
			{ nosunview(); }
notify_destroy()
			{ nosunview(); }
notify_wait3()
			{ nosunview(); }
notify_get_scheduler_func()
			{ nosunview(); }

notify_set_scheduler_func()
			{ nosunview(); }
notify_interpose_destroy_func()
			{ nosunview(); }
notify_interpose_event_func()
			{ nosunview(); }
notify_interpose_exception_func()
			{ nosunview(); }
notify_interpose_input_func()
			{ nosunview(); }
notify_interpose_itimer_func()
			{ nosunview(); }
notify_interpose_output_func()
			{ nosunview(); }
notify_interpose_signal_func()
			{ nosunview(); }
notify_interpose_wait3_func()
			{ nosunview(); }
notify_next_destroy_func()
			{ nosunview(); }
notify_next_event_func()
			{ nosunview(); }
notify_next_exception_func()
			{ nosunview(); }
notify_next_input_func()
			{ nosunview(); }
notify_next_itimer_func()
			{ nosunview(); }
notify_next_output_func()
			{ nosunview(); }
notify_next_signal_func()
			{ nosunview(); }
notify_next_wait3_func()
			{ nosunview(); }
notify_remove_destroy_func()
			{ nosunview(); }
notify_remove_event_func()
			{ nosunview(); }
notify_remove_exception_func()
			{ nosunview(); }
notify_remove_input_func()
			{ nosunview(); }
notify_remove_itimer_func()
			{ nosunview(); }
notify_remove_output_func()
			{ nosunview(); }
notify_remove_signal_func()
			{ nosunview(); }
notify_remove_wait3_func()
			{ nosunview(); }
notify_nop()
			{ nosunview(); }
notify_dump()
			{ nosunview(); }
notify_perror()
			{ nosunview(); }

attr_create()
			{ nosunview(); }
attr_make_count()
			{ nosunview(); }
attr_copy_avlist()
			{ nosunview(); }
attr_count()
			{ nosunview(); }
attr_sprint()
			{ nosunview(); }
attr_check_pkg()
			{ nosunview(); }
attr_count_avlist()
			{ nosunview(); }
attr_skip_value()
			{ nosunview(); }
attr_free()
			{ nosunview(); }
attr_copy()
			{ nosunview(); }

attr_cu_to_y()
			{ nosunview(); }
attr_rc_unit_to_y()
			{ nosunview(); }
attr_cu_to_x()
			{ nosunview(); }
attr_rc_unit_to_x()
			{ nosunview(); }
attr_replace_cu()
			{ nosunview(); }
attr_rc_units_to_pixels()
			{ nosunview(); }

attr_create_list()
			{ nosunview(); }
attr_find()
			{ nosunview(); }
cmdline_scrunch()
			{ nosunview(); }
cursor_create()
			{ nosunview(); }
cursor_destroy()
			{ nosunview(); }
cursor_get()
			{ nosunview(); }
cursor_set()
			{ nosunview(); }
cursor_copy()
			{ nosunview(); }
getlogindir()
			{ nosunview(); }

pw_open()
			{ nosunview(); }

pw_rop()
			{ nosunview(); }
pw_write()
			{ nosunview(); }
pw_writebackground()
			{ nosunview(); }
pw_read()
			{ nosunview(); }
pw_copy()
			{ nosunview(); }
pw_batchrop()
			{ nosunview(); }
pw_stencil()
			{ nosunview(); }
pw_destroy()
			{ nosunview(); }
pw_get()
			{ nosunview(); }

pw_put()
			{ nosunview(); }
pw_vector()
			{ nosunview(); }
pw_region()
			{ nosunview(); }
pw_putattributes()
			{ nosunview(); }
pw_getattributes()
			{ nosunview(); }
pw_putcolormap()
			{ nosunview(); }
pw_getcolormap()
			{ nosunview(); }
pw_lock()
			{ nosunview(); }
pw_unlock()
			{ nosunview(); }
pw_reset()
			{ nosunview(); }
pw_getclipping()
			{ nosunview(); }

pw_close()
			{ nosunview(); }
pw_exposed()
			{ nosunview(); }
pw_damaged()
			{ nosunview(); }
pw_donedamaged()
			{ nosunview(); }
win_getdamagedid()
			{ nosunview(); }
win_getscreenposition()
			{ nosunview(); }
pw_repairretained()
			{ nosunview(); }
pw_repair()
			{ nosunview(); }
pw_batch()
			{ nosunview(); }
pw_repair_batch()
			{ nosunview(); }
pw_update_batch()
			{ nosunview(); }
pw_reset_batch()
			{ nosunview(); }
pw_set_xy_offset()
			{ nosunview(); }
pw_set_x_offset()
			{ nosunview(); }
pw_set_y_offset()
			{ nosunview(); }
pw_get_x_offset()
			{ nosunview(); }
pw_get_y_offset()
			{ nosunview(); }
pw_setcmsname()
			{ nosunview(); }
pw_getcmsname()
			{ nosunview(); }
pw_preparesurface()
			{ nosunview(); }
pw_blackonwhite()
			{ nosunview(); }
pw_whiteonblack()
			{ nosunview(); }
pw_reversevideo()
			{ nosunview(); }
pw_setdefaultcms()
			{ nosunview(); }
pw_getdefaultcms()
			{ nosunview(); }
pw_open_monochrome()
			{ nosunview(); }
pw_use_fast_monochrome()
			{ nosunview(); }
pw_set_plane_group_preference()
			{ nosunview(); }
pw_get_plane_group_preference()
			{ nosunview(); }
pw_getcmsdata()
			{ nosunview(); }
win_get_plane_group()
			{ nosunview(); }
win_set_plane_group()
			{ nosunview(); }
pw_setgrnd()
			{ nosunview(); }
fullscreen_pw_vector()
			{ nosunview(); }
fullscreen_pw_write()
			{ nosunview(); }
fullscreen_pw_copy()
			{ nosunview(); }
pw_save_pixels()
			{ nosunview(); }
pw_restore_pixels()
			{ nosunview(); }
pwo_get()
			{ nosunview(); }
pw_line()
			{ nosunview(); }
pw_polygon_2()
			{ nosunview(); }
pw_polyline()
			{ nosunview(); }
pw_polypoint()
			{ nosunview(); }

pw_replrop()
			{ nosunview(); }
pw_cyclecolormap()
			{ nosunview(); }
pw_fork()
			{ nosunview(); }
pw_set_shared_locking()
			{ nosunview(); }
pw_char()
			{ nosunview(); }
pw_ttext()
			{ nosunview(); }
pw_text()
			{ nosunview(); }
pw_pfsysopen()
			{ nosunview(); }
pw_pfsysclose()
			{ nosunview(); }
pw_traprop()
			{ nosunview(); }
rect_intersection()
			{ nosunview(); }
rect_clipvector()
			{ nosunview(); }
rect_order()
			{ nosunview(); }
rect_bounding()
			{ nosunview(); }
rect_distance()
			{ nosunview(); }
rl_includespoint()
			{ nosunview(); }
rl_intersection()
			{ nosunview(); }
rl_sort()
			{ nosunview(); }
rl_union()
			{ nosunview(); }
rl_difference()
			{ nosunview(); }
rl_empty()
			{ nosunview(); }
rl_equal()
			{ nosunview(); }
rl_equalrect()
			{ nosunview(); }
rl_boundintersectsrect()
			{ nosunview(); }
rl_rectintersects()
			{ nosunview(); }
rl_rectintersection()
			{ nosunview(); }
rl_rectunion()
			{ nosunview(); }
rl_rectdifference()
			{ nosunview(); }
rl_initwithrect()
			{ nosunview(); }
rl_copy()
			{ nosunview(); }
rl_free()
			{ nosunview(); }
rl_coalesce()
			{ nosunview(); }
rl_normalize()
			{ nosunview(); }
rl_print()
			{ nosunview(); }
setenv()
			{ nosunview(); }
unsetenv()
			{ nosunview(); }
win_remove_input_device()
			{ nosunview(); }
win_bell()
			{ nosunview(); }
blocking_wait()
			{ nosunview(); }
win_isblanket()
			{ nosunview(); }
win_insertblanket()
			{ nosunview(); }
win_removeblanket()
			{ nosunview(); }
win_register()
			{ nosunview(); }
win_unregister()
			{ nosunview(); }
win_set_flags()
			{ nosunview(); }
win_get_flags()
			{ nosunview(); }
win_post_id()
			{ nosunview(); }
win_post_id_and_arg()
			{ nosunview(); }
win_post_event()
			{ nosunview(); }
win_post_event_arg()
			{ nosunview(); }
win_copy_event()
			{ nosunview(); }
win_free_event()
			{ nosunview(); }
win_get_fd()
			{ nosunview(); }
win_get_pixwin()
			{ nosunview(); }
pw_set_region_rect()
			{ nosunview(); }
pw_get_region_rect()
			{ nosunview(); }
pw_restrict_clipping()
			{ nosunview(); }
pw_reduce_clipping()
			{ nosunview(); }
pw_setup_clippers()
			{ nosunview(); }
win_getscreenrect()
			{ nosunview(); }
pw_set_retain()
			{ nosunview(); }
win_setcms()
			{ nosunview(); }
win_getcms()
			{ nosunview(); }
win_clearcms()
			{ nosunview(); }
win_setmouseposition()
			{ nosunview(); }
win_setcursor()
			{ nosunview(); }
win_getcursor()
			{ nosunview(); }
win_findintersect()
			{ nosunview(); }
win_enumall()
			{ nosunview(); }
win_enumscreen()
			{ nosunview(); }
win_enumerate_children()
			{ nosunview(); }
win_enumerate_subtree()
			{ nosunview(); }
win_get_tree_layer()
			{ nosunview(); }
win_enum_input_device()
			{ nosunview(); }
we_setparentwindow()
			{ nosunview(); }
we_getparentwindow()
			{ nosunview(); }
we_setinitdata()
			{ nosunview(); }
we_getinitdata()
			{ nosunview(); }
we_clearinitdata()
			{ nosunview(); }
we_setgfxwindow()
			{ nosunview(); }
we_getgfxwindow()
			{ nosunview(); }
we_setmywindow()
			{ nosunview(); }
win_getrect_from_source()
			{ nosunview(); }
win_setrect_at_source()
			{ nosunview(); }
win_getrect()
			{ nosunview(); }
win_setrect()
			{ nosunview(); }
win_setsavedrect()
			{ nosunview(); }
win_getsavedrect()
			{ nosunview(); }
win_getsize()
			{ nosunview(); }
win_getheight()
			{ nosunview(); }
win_getwidth()
			{ nosunview(); }
win_screenget()
			{ nosunview(); }
win_lockdata()
			{ nosunview(); }
win_unlockdata()
			{ nosunview(); }
win_computeclipping()
			{ nosunview(); }
win_partialrepair()
			{ nosunview(); }
win_grabio()
			{ nosunview(); }
win_releaseio()
			{ nosunview(); }
win_getfocusevent()
			{ nosunview(); }
win_setfocusevent()
			{ nosunview(); }
win_getinputmask()
			{ nosunview(); }
win_setinputmask()
			{ nosunview(); }
input_imnull()
			{ nosunview(); }
input_imall()
			{ nosunview(); }
input_readevent()
			{ nosunview(); }
win_get_kbd_mask()
			{ nosunview(); }
win_set_kbd_mask()
			{ nosunview(); }
win_get_pick_mask()
			{ nosunview(); }
win_set_pick_mask()
			{ nosunview(); }
win_get_designee()
			{ nosunview(); }
win_set_designee()
			{ nosunview(); }
win_get_focus_event()
			{ nosunview(); }
win_set_focus_event()
			{ nosunview(); }
win_get_swallow_event()
			{ nosunview(); }
win_set_swallow_event()
			{ nosunview(); }
win_get_event_timeout()
			{ nosunview(); }
win_set_event_timeout()
			{ nosunview(); }
win_get_vuid_value()
			{ nosunview(); }
win_refuse_kbd_focus()
			{ nosunview(); }
win_release_event_lock()
			{ nosunview(); }
win_set_kbd_focus()
			{ nosunview(); }
win_get_kbd_focus()
			{ nosunview(); }
win_get_button_order()
			{ nosunview(); }
win_set_button_order()
			{ nosunview(); }
win_get_scaling()
			{ nosunview(); }
win_set_scaling()
			{ nosunview(); }
win_is_input_device()
			{ nosunview(); }
win_getuserflags()
			{ nosunview(); }
win_setuserflags()
			{ nosunview(); }
win_getowner()
			{ nosunview(); }
win_setowner()
			{ nosunview(); }

werror()
			{ nosunview(); }
win_errordefault()
			{ nosunview(); }
win_setuserflag()
			{ nosunview(); }
win_screennew()
			{ nosunview(); }
win_screendestroy()
			{ nosunview(); }
win_setscreenpositions()
			{ nosunview(); }
win_getscreenpositions()
			{ nosunview(); }
win_setkbd()
			{ nosunview(); }
win_setms()
			{ nosunview(); }
win_initscreenfromargv()
			{ nosunview(); }
win_getsinglecolor()
			{ nosunview(); }
win_screenadj()
			{ nosunview(); }
win_set_input_device()
			{ nosunview(); }
win_getlink()
			{ nosunview(); }
win_setlink()
			{ nosunview(); }
win_insert()
			{ nosunview(); }
win_remove()
			{ nosunview(); }
win_nextfree()
			{ nosunview(); }
win_numbertoname()
			{ nosunview(); }
win_nametonumber()
			{ nosunview(); }
win_fdtoname()
			{ nosunview(); }
win_fdtonumber()
			{ nosunview(); }
win_getnewwindow()
			{ nosunview(); }
we_getmywindow()
			{ nosunview(); }

