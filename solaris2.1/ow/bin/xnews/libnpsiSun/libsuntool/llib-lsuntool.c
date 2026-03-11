#ident "@(#)llib-lsuntool.c	1.2 91/07/07 LIBNPSISUN/LIBSUNTOOL SMI"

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

msgsw_event()
		{ nosunview(); }
msgsw_destroy()
		{ nosunview(); }
msgsw_create()
		{ nosunview(); }
msgsw_init()
		{ nosunview(); }
msgsw_done()
		{ nosunview(); }
msgsw_display()
		{ nosunview(); }
msgsw_setstring()
		{ nosunview(); }
msgsw_createtoolsubwindow()
		{ nosunview(); }

esw_begin()
		{ nosunview(); }
esw_init()
		{ nosunview(); }
esw_done()
		{ nosunview(); }
esw_createtoolsubwindow()
		{ nosunview(); }

selection_set()
		{ nosunview(); }
selection_get()
		{ nosunview(); }
selection_clear()
		{ nosunview(); }
selection_filename()
		{ nosunview(); }
tool_select()
		{ nosunview(); }
tool_sigchld()
		{ nosunview(); }
tool_sigwinch()
		{ nosunview(); }
gfxsw_init()
		{ nosunview(); }
gfxsw_handlesigwinch()
		{ nosunview(); }
gfxsw_done()
		{ nosunview(); }
gfxsw_createtoolsubwindow()
		{ nosunview(); }
gfxsw_getretained()
		{ nosunview(); }
gfxsw_interpretesigwinch()
		{ nosunview(); }
gfxsw_select()
		{ nosunview(); }
gfxsw_selected()
		{ nosunview(); }
gfxsw_selectdone()
		{ nosunview(); }

gfxsw_notusingmouse()
		{ nosunview(); }
gfxsw_setinputmask()
		{ nosunview(); }
gfxsw_inputinterrupts()
		{ nosunview(); }
initrandom()
		{ nosunview(); }
r()
		{ nosunview(); }
sqroot()
		{ nosunview(); }
tool_layoutsubwindows()
		{ nosunview(); }
tool_positionsw()
		{ nosunview(); }
tool_stripeheight()
		{ nosunview(); }
tool_borderwidth()
		{ nosunview(); }
tool_subwindowspacing()
		{ nosunview(); }
fullscreen_init()
		{ nosunview(); }
fullscreen_destroy()
		{ nosunview(); }

menu_display()
		{ nosunview(); }
save_bits()
		{ nosunview(); }
restore_bits()
		{ nosunview(); }
menu_prompt()
		{ nosunview(); }

tool_display()
		{ nosunview(); }
tool_displayicon()
		{ nosunview(); }
tool_displaynamestripe()
		{ nosunview(); }
tool_displaytoolonly()
		{ nosunview(); }
_tool_displaydefaulticon()
		{ nosunview(); }
formatstringtorect()
		{ nosunview(); }
draw_box()
		{ nosunview(); }
tool_find_sw_with_client()
		{ nosunview(); }
tool_kbd_use()
		{ nosunview(); }
tool_kbd_done()
		{ nosunview(); }
tool_is_exposed()
		{ nosunview(); }
rootfd_for_toolfd()
		{ nosunview(); }
tool_input()
		{ nosunview(); }

tool_walkmenu()
		{ nosunview(); }
tool_menu_zoom_state()
		{ nosunview(); }
tool_menu_open_state()
		{ nosunview(); }
tool_menu_open()
		{ nosunview(); }
tool_menu_move()
		{ nosunview(); }
tool_menu_cmove()
		{ nosunview(); }
tool_menu_stretch()
		{ nosunview(); }
tool_menu_cstretch()
		{ nosunview(); }
tool_menu_zoom()
		{ nosunview(); }
tool_menu_fullscreen()
		{ nosunview(); }
tool_menu_expose()
		{ nosunview(); }
tool_menu_hide()
		{ nosunview(); }
tool_menu_redisplay()
		{ nosunview(); }
tool_menu_quit()
		{ nosunview(); }

wmgr_fullscreen()
		{ nosunview(); }
wmgr_open()
		{ nosunview(); }
wmgr_close()
		{ nosunview(); }
wmgr_move()
		{ nosunview(); }
wmgr_stretch()
		{ nosunview(); }
wmgr_top()
		{ nosunview(); }
wmgr_bottom()
		{ nosunview(); }
wmgr_handletoolmenuitem()
		{ nosunview(); }
wmgr_setupmenu()
		{ nosunview(); }
wmgr_forktool()
		{ nosunview(); }
wmgr_confirm()
		{ nosunview(); }
constructargs()
		{ nosunview(); }
wmgr_changerect()
		{ nosunview(); }
wmgr_winandchildrenexposed()
		{ nosunview(); }
wmgr_completechangerect()
		{ nosunview(); }
wmgr_refreshwindow()
		{ nosunview(); }
wmgr_providefeedback()
		{ nosunview(); }
wmgr_get_placeholders()
		{ nosunview(); }
wmgr_set_placeholders()
		{ nosunview(); }
wmgr_setrectalloc()
		{ nosunview(); }
wmgr_getrectalloc()
		{ nosunview(); }
wmgr_figureiconrect()
		{ nosunview(); }
wmgr_figuretoolrect()
		{ nosunview(); }
wmgr_constrainrect()
		{ nosunview(); }
fullscreen_not_draw_box()
		{ nosunview(); }
wmgr_background_close()
		{ nosunview(); }
wmgr_changestate()
		{ nosunview(); }
wmgr_iswindowopen()
		{ nosunview(); }
wmgr_changelevel()
		{ nosunview(); }
wmgr_changelevelonly()
		{ nosunview(); }
wmgr_full()
		{ nosunview(); }
tool_moveboundary()
		{ nosunview(); }
tool_expand_neighbors()
		{ nosunview(); }
tool_compute_constraint()
		{ nosunview(); }
tool_create()
		{ nosunview(); }
tool_createsubwindow()
		{ nosunview(); }
tool_destroy()
		{ nosunview(); }
tool_destroysubwindow()
		{ nosunview(); }
icon_display()
		{ nosunview(); }
tool_find_attribute()
		{ nosunview(); }
tool_get_attribute()
		{ nosunview(); }
tool_parse_all()
		{ nosunview(); }
tool_parse_one()
		{ nosunview(); }
tool_parse_font()
		{ nosunview(); }
tool_headerheight()
		{ nosunview(); }
tool_heightfromlines()
		{ nosunview(); }
tool_widthfromcolumns()
		{ nosunview(); }
tool_linesfromheight()
		{ nosunview(); }
tool_columnsfromwidth()
		{ nosunview(); }
tool_free_attribute()
		{ nosunview(); }
tool_make()
		{ nosunview(); }
tool_set_attributes()
		{ nosunview(); }
tool_cmsname()
		{ nosunview(); }
tool_setgroundcolor()
		{ nosunview(); }
tool_usage()
		{ nosunview(); }
tool_install()
		{ nosunview(); }
tool_remove()
		{ nosunview(); }
tool_sw_input()
		{ nosunview(); }
tool_sw_from_client()
		{ nosunview(); }
tool_done_with_no_confirm()
		{ nosunview(); }
tool_done()
		{ nosunview(); }
tool_veto_destroy()
		{ nosunview(); }
tool_confirm_destroy()
		{ nosunview(); }
tool_begin()
		{ nosunview(); }
tool_event()
		{ nosunview(); }

icon_create() 
		{ nosunview(); }
icon_destroy()
		{ nosunview(); }
icon_set()
		{ nosunview(); }
icon_get()
		{ nosunview(); }
cursor_confirm()
		{ nosunview(); }
icon_open_header()
		{ nosunview(); }
icon_read_pr()
		{ nosunview(); }
icon_load_mpr()
		{ nosunview(); }
icon_init_from_pr()
		{ nosunview(); }
icon_load()
		{ nosunview(); }
expand_name()
		{ nosunview(); }
anyof()
		{ nosunview(); }
make_0list()
		{ nosunview(); }
make_1list()
		{ nosunview(); }
makelist()
		{ nosunview(); }
free_namelist()
		{ nosunview(); }
expand_path()
		{ nosunview(); }

scrollbar_build()
		{ nosunview(); }
scrollbar_create()
		{ nosunview(); }
scrollbar_init()
		{ nosunview(); }
scrollbar_set()
		{ nosunview(); }
scrollbar_get()
		{ nosunview(); }
scrollbar_destroy()
		{ nosunview(); }
scrollbar_scroll_to()
		{ nosunview(); }
scrollbar_paint()
		{ nosunview(); }
scrollbar_paint_clear()
		{ nosunview(); }
scrollbar_clear()
		{ nosunview(); }
scrollbar_paint_bubble()
		{ nosunview(); }
scrollbar_clear_bubble()
		{ nosunview(); }
scrollbar_repaint()
		{ nosunview(); }
scrollbar_paint_buttons()
		{ nosunview(); }
scrollbar_paint_all_clear()
		{ nosunview(); }
scrollbar_paint_all()
		{ nosunview(); }

seln_init_request()
		{ nosunview(); }
seln_query()
		{ nosunview(); }
seln_report_event()
		{ nosunview(); }
seln_create()
		{ nosunview(); }
seln_destroy()
		{ nosunview(); }
seln_acquire()
		{ nosunview(); }
seln_ask()
		{ nosunview(); }
seln_done()
		{ nosunview(); }
seln_dump_function_buffer()
		{ nosunview(); }
seln_dump_function_key()
		{ nosunview(); }
seln_dump_file_args()
		{ nosunview(); }
seln_dump_holder()
		{ nosunview(); }
seln_dump_inform_args()
		{ nosunview(); }
seln_dump_rank()
		{ nosunview(); }
seln_dump_response()
		{ nosunview(); }
seln_dump_result()
		{ nosunview(); }
seln_dump_service()
		{ nosunview(); }
seln_dump_state()
		{ nosunview(); }
seln_figure_response()
		{ nosunview(); }
seln_hold_file()
		{ nosunview(); }
seln_holder_same_process()
		{ nosunview(); }
seln_holder_same_client()
		{ nosunview(); }
seln_yield_all()
		{ nosunview(); }
seln_inform()
		{ nosunview(); }
seln_functions_state()
		{ nosunview(); }
seln_get_function_state()
		{ nosunview(); }
seln_inquire()
		{ nosunview(); }
seln_inquire_all()
		{ nosunview(); }
seln_debug()
		{ nosunview(); }
seln_clear_functions()
		{ nosunview(); }
seln_stop()
		{ nosunview(); }
seln_request()
		{ nosunview(); }
seln_use_timeout()
		{ nosunview(); }
seln_use_test_service()
		{ nosunview(); }
seln_secondary_made()
		{ nosunview(); }
seln_secondary_exists()
		{ nosunview(); }
seln_same_holder()
		{ nosunview(); }

menu_show()
		{ nosunview(); }
menu_show_using_fd()
		{ nosunview(); }
menu_create()
		{ nosunview(); }
menu_create_item()
		{ nosunview(); }
menu_set()
		{ nosunview(); }
menu_get()
		{ nosunview(); }
menu_destroy()
		{ nosunview(); }
menu_destroy_with_proc()
		{ nosunview(); }
menu_pullright_return_result()
		{ nosunview(); }
menu_return_value()
		{ nosunview(); }
menu_return_item()
		{ nosunview(); }
menu_return_no_value()
		{ nosunview(); }
menu_return_no_item()
		{ nosunview(); }
menu_find()
		{ nosunview(); }
menu_create_customizable()
		{ nosunview(); }
menu_customizable_entry()
		{ nosunview(); }

panel_accept_key()
		{ nosunview(); }
panel_accept_menu()
		{ nosunview(); }
panel_accept_preview()
		{ nosunview(); }
panel_advance_caret()
		{ nosunview(); }
panel_backup_caret()
		{ nosunview(); }
panel_button_image()
		{ nosunview(); }
panel_begin_preview()
		{ nosunview(); }
panel_cancel_preview()
		{ nosunview(); }
panel_create_item()
		{ nosunview(); }
panel_destroy_item()
		{ nosunview(); }
panel_default_handle_event()
		{ nosunview(); }
panel_event()
		{ nosunview(); }
panel_get()
		{ nosunview(); }
panel_paint()
		{ nosunview(); }
panel_set()
		{ nosunview(); }
panel_text_notify()
		{ nosunview(); }
panel_update_scrolling_size()
		{ nosunview(); }
panel_update_preview()
		{ nosunview(); }
panel_window_event()
		{ nosunview(); }
textsw_add_mark()
		{ nosunview(); }
textsw_append_file_name()
		{ nosunview(); }
textsw_index_for_file_line()
		{ nosunview(); }
textsw_scroll_lines()
		{ nosunview(); }
textsw_set_selection()
		{ nosunview(); }
textsw_delete()
		{ nosunview(); }
textsw_erase()
		{ nosunview(); }
textsw_file_lines_visible()
		{ nosunview(); }
textsw_find_bytes()
		{ nosunview(); }
textsw_find_mark()
		{ nosunview(); }
textsw_first()
		{ nosunview(); }
textsw_edit()
		{ nosunview(); }
textsw_insert()
		{ nosunview(); }
textsw_next()
		{ nosunview(); }
textsw_remove_mark()
		{ nosunview(); }
textsw_replace_bytes()
		{ nosunview(); }
textsw_possibly_normalize()
		{ nosunview(); }
textsw_normalize_view()
		{ nosunview(); }
textsw_save()
		{ nosunview(); }
textsw_screen_line_count()
		{ nosunview(); }
textsw_store_file()
		{ nosunview(); }
textsw_reset()
		{ nosunview(); }

ttysw_output()
		{ nosunview(); }
ttysw_input()
		{ nosunview(); }

canvas_event()
		{ nosunview(); }
canvas_window_event()
		{ nosunview(); }
		
window_bell()
		{ nosunview(); }
window_create()
		{ nosunview(); }
window_destroy()
		{ nosunview(); }
window_done()
		{ nosunview(); }
window_get()
		{ nosunview(); }
window_loop()
		{ nosunview(); }
window_return()
		{ nosunview(); }
window_set()
		{ nosunview(); }
window_read_event()
		{ nosunview(); }
window_refuse_kbd_focus()
		{ nosunview(); }
window__release_event_lock()
		{ nosunview(); }
window_main_loop()
		{ nosunview(); }
