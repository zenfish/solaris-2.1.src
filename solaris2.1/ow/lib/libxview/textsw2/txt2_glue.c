/*
 * txt2_glue.c	-- glue routines for binary compatability.
 * 
 * this file is transitory in it's usefulness. it is used to make the new
 * textsw2 package easily slide under the older package. all the procedural
 * and data structures herein are used to call into the new package from the
 * old binaries.
 * 
 * the usefulness of this is to easily provide a method to backin or backout the
 * use of the new textsw2 code. if this file is not included in the library
 * then the new package retains unique entry points. if this file is
 * inserted, then it should provide the same binary interface as the old
 * package.
 */

#include <xview_private/txt2_impl.h>

/*
 * this is for the basic xview packaging needs. the old package calls get
 * converted to the new package calls. the net effect of this is that the
 * diffusion of this code into three packages has been replaced with a
 * central, "meta" package.
 */

static int textsw_init();
static Xv_opaque textsw_get();
static Xv_opaque textsw_set();
static int textsw_destroy();

#ifdef NOTUSED
static int termsw_init();
static int tty_init();
#endif /* NOTUSED */

/* here's the bandaid to get to the old stuff, which goes to new */
/*SUPPRESS 40*/
Xv_pkg          xv_textsw_pkg = {
    "Textsw",
    ATTR_PKG_TEXTSW,
    sizeof(Xv_textsw),
    &xv_openwin_pkg,
    textsw_init,
    textsw_set,
    textsw_get,
    textsw_destroy,
    NULL			/* no find proc */
};

#ifdef NOTUSED
Xv_pkg          xv_termsw_pkg = {
    "Termsw",
    (Attr_pkg) ATTR_PKG_TERMSW,
    sizeof(Xv_termsw),
    &xv_openwin_pkg,
    termsw_init,
    textsw_set,
    textsw_get,
    textsw_destroy,
    NULL			/* no find proc */
};



Xv_pkg          xv_tty_pkg = {
    "Tty",
    (Attr_pkg) ATTR_PKG_TTY,
    sizeof(Xv_tty),
    &xv_openwin_pkg,
    tty_init,
    textsw_set,
    textsw_get,
    textsw_destroy,
    NULL			/* no find proc */
};
#endif /* NOTUSED */



static int
textsw_init(parent, textsw_pub, avlist)
    Xv_Window       parent;
    Textsw          textsw_pub;
    Attr_avlist     avlist;
{
    return (int) txt2_xview_create(parent, textsw_pub, avlist);
}


static Xv_opaque
textsw_set(textsw_pub, avlist)
    Textsw          textsw_pub;
    Attr_attribute *avlist;
{
    return (Xv_opaque) txt2_xview_set(textsw_pub, avlist);
}

static Xv_opaque
textsw_get(textsw_pub, ret_status, attr, avlist)
    Textsw          textsw_pub;
    int            *ret_status;
    Attr_attribute  attr;
    Attr_avlist     avlist;
{
    return (Xv_opaque) txt2_xview_get(textsw_pub, ret_status, attr, avlist);
}

static int
textsw_destroy(textsw_pub, status)
    Textsw          textsw_pub;
    Destroy_status  status;
{
    return (int) txt2_xview_destroy(textsw_pub, status);
}


#ifdef NOTUSED
extern int
termsw_init(parent, textsw_pub, avlist)
    Xv_Window       parent;
    Textsw          textsw_pub;
    Attr_avlist     avlist;
{
    Xv_textsw      *xv_textsw;
    Textob         *textsw;
    int             status;

    status = (int) txt2_xview_create(parent, textsw_pub, avlist);

    /* if we have create the textsw, change it to ttysw mode */
    if (status == XV_OK) {
	xv_textsw = (Xv_textsw *) textsw_pub;
	textsw = (Textob *) xv_textsw->private_data;

	textsw->is_tty_mode = TRUE;
    }
    return status;
}


extern int
tty_init(parent, textsw_pub, avlist)
    Xv_Window       parent;
    Textsw          textsw_pub;
    Attr_avlist     avlist;
{
    Xv_textsw      *xv_textsw;
    Textob         *textsw;
    int             status;

    status = (int) txt2_xview_create(parent, textsw_pub, avlist);

    /* if we have create the textsw, change it to ttysw mode */
    if (status == XV_OK) {
	xv_textsw = (Xv_textsw *) textsw_pub;
	textsw = (Textob *) xv_textsw->private_data;

	if (!textsw->is_tty_inited)
	    txt2_perform_action(textsw, NULL, TEXT_ACTION_TTY_INITIALIZE);

	if (!textsw->is_tty_mode)
	    txt2_perform_action(textsw, NULL, TEXT_ACTION_TTY_ENABLE);

	(void) xv_set(textsw_pub, TERMSW_MODE, TTYSW_MODE_TYPE, 0);
    }
    return status;
}
#endif /* NOTUSED */



/*
 * this is for the procedural interface needs. all of these routines call
 * their counterparts that are named with the '2' distinction. this will be
 * changed when the package is fully integrated and functional.
 */


extern          Textsw_mark
textsw_add_mark(textsw_pub, position, flags)
    Textsw          textsw_pub;
    Textsw_index    position;
    unsigned        flags;
{
    return (Textsw_mark) textsw2_add_mark(textsw_pub, position, flags);
}

extern int
textsw_append_file_name(textsw_pub, name)
    Textsw          textsw_pub;
    char           *name;
{
    return (int) textsw2_append_file_name(textsw_pub, name);
}

extern          Textsw_index
textsw_delete(textsw_pub, first, last_plus_one)
    Textsw          textsw_pub;
    Textsw_index    first, last_plus_one;
{
    return (Textsw_index) textsw2_delete(textsw_pub, first, last_plus_one);
}

extern          Textsw_index
textsw_edit(textsw_pub, unit, count, direction)
    Textsw          textsw_pub;
    unsigned        unit, count, direction;
{
    return (Textsw_index) textsw2_edit(textsw_pub, unit, count, direction);
}


extern          Textsw_index
textsw_erase(textsw_pub, first, last_plus_one)
    Textsw          textsw_pub;
    Textsw_index    first, last_plus_one;
{
    return (Textsw_index) textsw2_erase(textsw_pub, first, last_plus_one);
}

extern void
textsw_file_lines_visible(textsw_pub, top, bottom)
    Textsw          textsw_pub;
    int            *top, *bottom;
{
    (void) textsw2_file_lines_visible(textsw_pub, top, bottom);
}

extern int
textsw_find_bytes(textsw_pub, first, last_plus_one, buf, buf_len, flags)
    Textsw          textsw_pub;
    Textsw_index   *first, *last_plus_one;
    char           *buf;
    unsigned        buf_len, flags;
{
    return (int) textsw2_find_bytes(textsw_pub, first, last_plus_one, buf, buf_len, flags);
}

extern          Textsw_index
textsw_find_mark(textsw_pub, mark)
    Textsw          textsw_pub;
    Textsw_mark     mark;
{
    return (Textsw_index) textsw2_find_mark(textsw_pub, mark);
}

extern          Textsw
textsw_first(textsw_pub)
    Textsw          textsw_pub;
{
    return (Textsw) textsw2_first(textsw_pub);
}

extern          Textsw_index
textsw_index_for_file_line(textsw_pub, line)
    Textsw          textsw_pub;
    int             line;
{
    return (Textsw_index) textsw2_index_for_file_line(textsw_pub, line);
}

extern          Textsw_index
textsw_insert(textsw_pub, buf, buf_len)
    Textsw          textsw_pub;
    char           *buf;
    int             buf_len;
{
    return (Textsw_index) textsw2_insert(textsw_pub, buf, buf_len);
}

extern int
textsw_match_bytes(textsw_pub, first, last_plus_one,
		 start_sym, start_sym_len, end_sym, end_sym_len, field_flag)
    Textsw          textsw_pub;
    Textsw_index   *first, *last_plus_one;
    char           *start_sym, *end_sym;
    int             start_sym_len, end_sym_len;
    unsigned        field_flag;
{
    return (int) textsw2_match_bytes(textsw_pub, first, last_plus_one,
		start_sym, start_sym_len, end_sym, end_sym_len, field_flag);
}

extern          Textsw
textsw_next(textsw_pub)
    Textsw          textsw_pub;
{
    return (Textsw) textsw2_next(textsw_pub);
}


extern void
textsw_normalize_view(textsw_pub, position)
    Textsw          textsw_pub;
    Textsw_index    position;
{
    (void) textsw2_normalize_view(textsw_pub, position);
}

extern void
textsw_notify_proc(textsw_pub, avlist)
    Textsw          textsw_pub;
    Attr_avlist     avlist;
{
    (void) textsw2_notify_proc(textsw_pub, avlist);
}

extern void
textsw_possibly_normalize(textsw_pub, position)
    Textsw          textsw_pub;
    Textsw_index    position;
{
    (void) textsw2_possibly_normalize(textsw_pub, position);
}

extern void
textsw_remove_mark(textsw_pub, mark)
    Textsw          textsw_pub;
    Textsw_mark     mark;
{
    (void) textsw2_remove_mark(textsw_pub, mark);
}

extern          Textsw_index
textsw_replace_bytes(textsw_pub, first, last_plus_one, buf, buf_len)
    Textsw          textsw_pub;
    Textsw_index    first, last_plus_one;
    char           *buf;
    unsigned        buf_len;
{
    return (Textsw_index) textsw2_replace_bytes(textsw_pub, first, last_plus_one, buf, buf_len);
}


/*ARGSUSED*/
extern void
textsw_reset(textsw_pub, x, y)
    Textsw          textsw_pub;
    int             x, y;
{
    (void) textsw2_reset(textsw_pub);
}

extern unsigned
textsw_save(textsw_pub, x, y)
    Textsw          textsw_pub;
    int             x, y;
{
    return (unsigned) textsw2_save(textsw_pub, x, y);
}

extern int
textsw_screen_line_count(textsw_pub)
    Textsw          textsw_pub;
{
    return (int) textsw2_screen_line_count(textsw_pub);
}

extern void
textsw_scroll_lines(textsw_pub, count)
    Textsw          textsw_pub;
    int             count;
{
    (void) textsw2_scroll_lines(textsw_pub, count);
}

/*ARGSUSED*/
extern int
textsw_set_selection(textsw_pub, first, last_plus_one, type)
    Textsw          textsw_pub;
    Textsw_index    first, last_plus_one;
    unsigned        type;
{
    return (int) textsw2_set_selection(textsw_pub, first, last_plus_one);
}

extern unsigned
textsw_store_file(textsw_pub, filename, x, y)
    Textsw          textsw_pub;
    char           *filename;
    int             x, y;
{
    return (unsigned) textsw2_store_file(textsw_pub, filename, x, y);
}


extern int
ttysw_input(textsw_pub, buf, buf_len)
    Textsw          textsw_pub;
    char           *buf;
    int             buf_len;
{
    return (int) ttysw2_input(textsw_pub, buf, buf_len);
}

extern int
ttysw_output(textsw_pub, buf, buf_len)
    Textsw          textsw_pub;
    char           *buf;
    int             buf_len;
{
    return (int) ttysw2_output(textsw_pub, buf, buf_len);
}


extern          Textsw_mark
textsw_add_glyph_on_line(textsw_pub, lineno, pixdata,
			 operation, xoffset, yoffset, flags)
    Textsw          textsw_pub;
    int             lineno;
    Xv_opaque      *pixdata;
    int             operation;
    int             xoffset, yoffset;
    int             flags;
{
    return (Textsw_mark) textsw2_add_glyph_on_line(textsw_pub, lineno, pixdata,
					operation, xoffset, yoffset, flags);
}

/*ARGSUSED*/
extern void
textsw_remove_glyph(textsw_pub, mark, flags)
    Textsw          textsw_pub;
    Textsw_mark    *mark;
    int             flags;
{
    (void) textsw2_remove_glyph(textsw_pub, mark);
}

/*
 * these are more undocumented calls that are used. note that the first one
 * is used in textedit, but the specific call is prior to the creation of the
 * textsw (!) and the return value is not used!! So we are just short cutting
 * it.
 */

/*ARGSUSED*/
Xv_public long
textsw_get_from_defaults(attribute)
    short           attribute;	/* Not implemented */
{
    return 0;
}

/*ARGSUSED*/
Xv_public int
textsw_load_file(textsw_pub, filename, reset_views, locx, locy)
    Textsw          textsw_pub;
    char           *filename;
    int             reset_views;	/* Not implemented */
    int             locx, locy;
{
    Xv_textsw      *xv_textsw = (Xv_textsw *) textsw_pub;
    Textob         *textsw = (Textob *) xv_textsw->private_data;
    int             status;

    /* catch object problems first off (magic number check) */
    txt2_check_object_integrity(textsw, "textsw_load_file");

    strcpy(textsw->action_text, filename);

    textsw->action_data[0] = locx;
    textsw->action_data[1] = locy;

    status = txt2_perform_action(textsw, NULL, ACTION_LOAD);

    return (status == TEXT_SUCCESS ? XV_OK : XV_ERROR);
}
