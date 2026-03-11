
/*      Copyright (c) 1991 Sun Microsystems, Inc.  All Rights Reserved.
        Sun considers its source code as an unpublished, proprietary
        trade secret, and it is available only under strict license
        provisions.  This copyright notice is placed here only to protect
        Sun in the event the source is deemed a published work.  Dissassembly,
        decompilation, or other means of reducing the object code to human
        readable form is prohibited by the license agreement under which
        this code is provided to the user or company in possession of this
        copy.

        RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the 
        Government is subject to restrictions as set forth in subparagraph 
        (c)(1)(ii) of the Rights in Technical Data and Computer Software 
        clause at DFARS 52.227-7013 and in similar clauses in the FAR and 
        NASA FAR Supplement.
 */

/*
 * Stub routines for instb modules.
 */

void instb_item_hdlr() {
}

display_error() {
	return;
}
disp_cat() {
	return;
}
undisp_cat() {
	return;
}
check_display() {
	return;
}
destroy_app_svr_image() {
	return;
}
disp_cadmsg() {
	return;
}
add_cat_list() {
	return;
}
clear_cat_list() {
	return;
}
set_name_width() {
	return;
}
set_curapp_items() {
	return;
}

#ifdef I18N

/* Bugid 1037382: Hack to overcome internationalization library bug. */
_assert() {
}

#else

char *
gettext(cp) 
char *cp;
{
	return (cp);
}

int
strcoll(s1, s2)
char *s1, *s2;
{
	return(strcmp(s1, s2));
}

# endif
