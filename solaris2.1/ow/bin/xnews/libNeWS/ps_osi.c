#ident "@(#)ps_osi.c	24.24 92/01/27 LIBNEWS SMI"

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

#include <NeWS/PostScript.h>
#include <NeWS/input.h>
#include <NeWS/environ.h>

extern char *osi_getenv();
extern char *osi_getlocalhostname();
extern char *osi_getsocketlocaladdress();
extern char *osi_getsocketpeername();
extern char *osi_sunsecurerpcdecrypt();
extern struct object make_file_object();
extern void osi_disable_interrupt_cursor();
extern void osi_enable_interrupt_cursor();
extern void osi_signal_ready_for_connections();
extern void osi_initauthorization();
extern void osi_bell();


static int
getkeyboardtranslation_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *trans;
    register int ret;

    /* - => bool */

    ret = osi_getkeyboardtranslation();

    if (ret == -1) {
	declare_error(ioerror);
    }
    
    check_ostackoverflow(1);

    trans = ee->ostack_ptr;

    set_boolean_object(trans, ret);

    adj_ostack(1);

    JUMP_OLD;
}


static int
keyboardlayout_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *type;
    register int ret;

    /* - => num */

    ret = osi_keyboardlayout();

    if (ret == -1) {
	declare_error(ioerror);
    }
    
    check_ostackoverflow(1);

    type = ee->ostack_ptr;

    set_integer_object(type, ret);

    adj_ostack(1);

    JUMP_OLD;
}


static int
keyboardtype_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *type;
    register int ret;

    /* - => num */

    ret = osi_keyboardtype();

    if (ret == -1) {
	declare_error(ioerror);
    }
    
    check_ostackoverflow(1);

    type = ee->ostack_ptr;

    set_integer_object(type, ret);

    adj_ostack(1);

    JUMP_OLD;
}


static int
setkeyboardtranslation_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *trans;

    /* bool => - */

    check_ostackunderflow(1);

    trans = ee->ostack_ptr-1;

    if (trans->type != boolean_type) {
        declare_error(typecheck);
    }

    if (!osi_setkeyboardtranslation(trans->value.boolean)) {
        declare_error(ioerror);
    }

    adj_ostack(-1);

    JUMP_OLD;
}


static int
getenv_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *string;
    register char *name;
    register char *value;
    struct object newobj;

    /* string1 => string2 */
 
    check_ostackunderflow(1);

    string = ee->ostack_ptr-1;

    if (!is_string_type(string->type)) {
        declare_error(typecheck);
    }

    if( !is_readable(string) ) {
        declare_error(invalidaccess);
    }

    /* Make a null terminated string for getenv */
    name = (char *)ALLOCATE_LOCAL(string->value.substring.length+1);

    /* BUG FIXED: getenv did not check for VMerror */
    if (name == NULL) {
        declare_error(VMerror);
    }

    obj_to_str(string, name);

    value = osi_getenv(name);

    if (value == NULL) {
	DEALLOCATE_LOCAL(name);
        declare_error(undefined);
    }

    /* BUG FIXED: getenv did not check for VMerror */
    if (new_composite(current_pool, &newobj, 
	    string_type, strlen(value), value) == NULL) {
	DEALLOCATE_LOCAL(name);
	declare_error(VMerror);
    }

    object_decref(string);

    *string = newobj;

    DEALLOCATE_LOCAL(name);
    JUMP_OLD;
}


static int
putenv_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *name;
    register struct object *value;
    register char *string1;
    register char *string2;

    /* string1 string2 => - */

    check_ostackunderflow(2);

    name = ee->ostack_ptr-2;
    value = ee->ostack_ptr-1;

    if (!is_string_type(name->type) || !is_string_type(value->type)) {
        declare_error(typecheck);
    }

    if( !is_readable(name) || !is_readable(value) ) {
        declare_error(invalidaccess);
    }

    /* BUG FIXED: putenv did not check for VMerror */
    string1 = (char *)ALLOCATE_LOCAL(name->value.substring.length+1);
    if (string1 == NULL) {
	declare_error(VMerror);
    }

    string2 = (char *)ALLOCATE_LOCAL(value->value.substring.length+1);
    if (string2 == NULL) {
	DEALLOCATE_LOCAL(string1);
	declare_error(VMerror);
    }

    obj_to_str(name, string1);
    obj_to_str(value, string2);

    if (osi_putenv(string1, string2) != 0) {
    /* BUG FIXED: putenv did not check for VMerror */
	DEALLOCATE_LOCAL(string1);
	DEALLOCATE_LOCAL(string2);
	declare_error(VMerror);
    }

    object_decref(name);
    object_decref(value);

    adj_ostack(-2);

    DEALLOCATE_LOCAL(string1);
    DEALLOCATE_LOCAL(string2);

    JUMP_OLD;
}


/* An arbitrary maximum number */
#define MAX_HOST_NAMES 100

static int
localhostnamearray_prim(ee)
    register struct execution_environment *ee;
{
    struct object hostnames[MAX_HOST_NAMES];
    register struct corpus *c;
    register char *hoststr;
    register int i,j;

    /* - => array */
 
    check_ostackoverflow(1);

    for (i=0; i<MAX_HOST_NAMES; i++) {

	hoststr = osi_getlocalhostname(i);

	if (hoststr == NULL)
	    break;

        c = new_composite(current_pool, &hostnames[i],
                string_type, strlen(hoststr), hoststr);

    	/* BUG FIXED: localhostnamearray did not check for VMerror */
    	if (c == NULL) {
	    for (j=0; j < i; j++) {
		object_decref(&hostnames[j]);
	    }
            declare_error(VMerror);
    	}
    }

    c = new_composite(current_pool, ee->ostack_ptr,
            array_type, i, (char *)hostnames);

    /* BUG FIXED: localhostnamearray did not check for VMerror */
    if (c == NULL) {
        declare_error(VMerror);
    }

    adj_ostack(1);

    JUMP_OLD;
}


static int
getsocketlocaladdress_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *file;
    register struct corpus *c;
    register char *localaddress;
    register char *filename;
    register PSFILE *ps_file;
    struct object tempobj;
    register int len;
    char buf[1024];

    /* file => string */

    check_ostackunderflow(1);

    file = &ee->ostack_ptr[-1];

    if (!is_file_type(file->type)) {
        declare_error(typecheck);
    }

    c = corpus_of(*file);
    ps_file = c->corpus.file.inbuf;
    tempobj = c->corpus.file.fname;

    if (is_string_type(tempobj.type))
        len = tempobj.value.substring.length;
    else
        len = 0;

    filename = (char *) ALLOCATE_LOCAL(len+1);
    if (filename == NULL) {
	declare_error(VMerror);
    }

    if (len > 0) {
        obj_to_str(&tempobj, filename);
    } else {
        filename[0] = 0;
    }

    localaddress = osi_getsocketlocaladdress(ps_file, filename, buf);

    DEALLOCATE_LOCAL(filename);
    filename = NULL;

    if (localaddress == NULL) {
	declare_error(invalidaccess);
    }

    len = strlen(localaddress);
    assert(len < sizeof buf);

    c = new_composite(current_pool, &tempobj,
        string_type, len, localaddress);

    /* BUG FIXED: getsocketlocaladdress did not check for VMerror */
    if (c == NULL) {
	declare_error(VMerror);
    }

    object_decref(file);

    *file = tempobj;

    JUMP_OLD;
}


static int
getsocketpeername_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *file;
    register struct corpus *c;
    struct object newobj;
    register char *peername;
    register PSFILE *ps_file;

    /* file => string */

    check_ostackunderflow(1);

    file = ee->ostack_ptr-1;

    if (!is_file_type(file->type)) {
        declare_error(typecheck);
    }

    ps_file = corpus_of(*file)->corpus.file.inbuf;

    peername = osi_getsocketpeername(ps_file);
    if (peername == NULL) {
  	/* BUG:  invalidaccess error for getsocketpeername is inappropriate */
        declare_error(invalidaccess);
    }

    c = new_composite(current_pool, &newobj,
            string_type, strlen(peername), peername);

    /* BUG FIXED: getsocketpeername did not check for VMerror */
    if (c == NULL) {
        declare_error(VMerror);
    }

    object_decref(file);
  
    *file = newobj;

    JUMP_OLD;
}


static int
enumeratefontdicts_prim(ee)
    register struct execution_environment *ee;
{
	FAIL;
}


static int
disableinterruptcursor_prim(ee)
    register struct execution_environment *ee;
{
    /* - => - */

    osi_disable_interrupt_cursor();
    JUMP_OLD;
}


static int
enableinterruptcursor_prim(ee)
    register struct execution_environment *ee;
{
    /* - => - */

    osi_enable_interrupt_cursor();
    JUMP_OLD;
}


static int
signalready_prim(ee)
    register struct execution_environment *ee;
{
    /* - => - */

    osi_signal_ready_for_connections();
    JUMP_OLD;
}


static int
initauthorization_prim(ee)
    register struct execution_environment *ee;
{
    /* - => - */

    osi_initauthorization();
    JUMP_OLD;
}




static int
beep_prim(ee)
    register struct execution_environment *ee;
{
    int kbenv;
    int volume;
    int pitch;
    int duration;

    /* - => - */

    kbenv        = findfirstenvironment(keyboard_type);

    if (kbenv < 0) {
        volume   = DEFAULT_BELL;
        pitch    = DEFAULT_BELL_PITCH;
        duration = DEFAULT_BELL_DURATION;
    } else {
        volume   = currentenvironment[kbenv].env.keybd.bell;
        pitch    = currentenvironment[kbenv].env.keybd.bell_pitch;
        duration = currentenvironment[kbenv].env.keybd.bell_duration;
    }

    osi_bell(volume, pitch, duration);

    JUMP_OLD;
}



#ifdef AUDIOHOME
static int
setbellfile_prim(ee)
    register struct execution_environment *ee;
{
    struct object *o;
    int err;

    /* string | null => boolean */

    check_ostackunderflow(1);
    o = &ee->ostack_ptr[-1];

    if (o->type == null_type) {
	err = osi_setbellfile(NULL, FALSE);
    } else if (is_string_type(o->type)) {
	char *fname;
	int len;

	len = o->value.substring.length - o->value.substring.start;
	fname = (char *) ALLOCATE_LOCAL(len + 1);
	xnewscopy(fname,
		&corpus_of(*o)->corpus.string.chars[o->value.substring.start],
		len);
	fname[len] = '\0';
	err = osi_setbellfile(fname, FALSE);
	DEALLOCATE_LOCAL(fname);
    } else {
	declare_error(typecheck);
    }

    if (!err) {
	declare_error(typecheck);
    }

    object_decref(o);
    adj_ostack(-1);
    JUMP_OLD;
}
#endif



static int
currenttime_prim(ee)
    register struct execution_environment *ee;
{
    /* - => Time array */
    struct object newobj;
    TimeStamp ts;
    enum error_type err;

    check_ostackoverflow(1);
    
    ts = GetCurrentTime();

    if ((err = TimeStampToTimeObj(&newobj, &ts)) != no_error_code) {
	handle_error(ee, err);
	JUMP_NEW;
    }

    ee->ostack_ptr[0] = newobj;
    adj_ostack(1);

    JUMP_OLD;
}


#ifdef SUN_SECURE_RPC


static int
sunsecurerpcdecrypt_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *data;
    struct object netname;
    register struct corpus *c;
    register char* message;
    register char *cleartext;
    register int len;

    /* string => string true */
    /* string => false	     */

    check_ostackunderflow(1);

    data = ee->ostack_ptr-1;
 
    if (!is_string_type(data->type)) {
	declare_error(typecheck);
    }

    message = (char *)(corpus_of(*data)->corpus.string.chars + data->value.substring.start);
    len = data->value.substring.length;

    cleartext = osi_sunsecurerpcdecrypt(message, len);

    if (cleartext == NULL) {
        object_decref(data);
        set_boolean_object(data, FALSE);
    } else {
    	c = new_composite(current_pool, &netname,
        	string_type, strlen(cleartext), cleartext);
    	if (c == NULL) {
            declare_error(VMerror);
     	}

    	check_ostackoverflow(1);

    	data = ee->ostack_ptr-1;

    	object_decref(data);

    	*data = netname;
    	set_boolean_object(data + 1, TRUE);

    	adj_ostack(1);
    }

    JUMP_OLD;
}
 

#endif SUN_SECURE_RPC

static int
pipe_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *cmd;
    struct object to_obj;
    struct object from_obj;
    register char *cmdname;
    PSFILE *fromchild, *tochild;
    register int len;
    char *err_str = NULL;
    
    /* command => rfile wfile */

    check_ostackunderflow(1);

    check_ostackoverflow(1);

    cmd = ee->ostack_ptr-1;

    if (!is_string_type(cmd->type)) {
	declare_error(typecheck);
    }

    len = cmd->value.substring.length;

    cmdname = (char *)ALLOCATE_LOCAL(len+1);
    if (cmdname == NULL) {
	declare_error(VMerror);
    }

    obj_to_str(cmd, cmdname);

    if (osi_open_pipe(cmdname, &tochild, &fromchild, &err_str) < 0) {
	DEALLOCATE_LOCAL(cmdname);
	ee->error_detail = err_str;
        declare_error(undefinedfilename);
    }

    /* BUG:  pipe doesn't kill children */
    from_obj = make_file_object(NULL, fromchild, len, cmdname);
    if (from_obj.type == null_type) {
	psio_close(fromchild);
	psio_close(tochild);
	DEALLOCATE_LOCAL(cmdname);
	declare_error(VMerror);
    }
	
    to_obj = make_file_object(tochild, NULL, len, cmdname);
    if (to_obj.type == null_type) {
	psio_close(fromchild);
	psio_close(tochild);
	DEALLOCATE_LOCAL(cmdname);
	declare_error(VMerror);
    }

    object_decref(cmd);

    cmd[0] = from_obj;
    cmd[1] = to_obj;

    adj_ostack(1);

    DEALLOCATE_LOCAL(cmdname);
    JUMP_OLD;
}


static int
runprogram_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *cmd;
    register char *cmdname;
    register int len;
    
    /* string => - */

    check_ostackunderflow(1);

    cmd = ee->ostack_ptr-1;

    if (!is_string_type(cmd->type)) {
	declare_error(typecheck);
    }

    len = cmd->value.substring.length;

    cmdname = (char *)ALLOCATE_LOCAL(len+1);
    if (cmdname == NULL) {
	declare_error(VMerror);
    }

    obj_to_str(cmd, cmdname);

    if (osi_spawn_process(cmdname, len)) {
	DEALLOCATE_LOCAL(cmdname);
	/* BUG:  undefinedfilename error in runprogram is inappropriate */
        declare_error(undefinedfilename);
    }

    object_decref(cmd);

    adj_ostack(-1);

    DEALLOCATE_LOCAL(cmdname);
    JUMP_OLD;
}


static int
shutdownserver_prim(ee)
    register struct execution_environment *ee;
{
    /* - => - */

    shutdownserver(0);
    declare_error(unregistered);
}


initialize_ps_osi()
{
}


dno_ps_osi(NeWSPackage)
    DICT *NeWSPackage;
{
    /*
     * REMINDJDN
     * This isn't even implemented!
     */
    define_package_operator("enumeratefontdicts", enumeratefontdicts_prim,
	NeWSPackage);

    define_package_operator("getenv", getenv_prim, NeWSPackage);
    define_package_operator("putenv", putenv_prim, NeWSPackage);
    define_package_operator("currenttime", currenttime_prim, NeWSPackage);  
    define_package_operator("pipe", pipe_prim, NeWSPackage);  
    define_package_operator("shutdownserver", shutdownserver_prim, NeWSPackage);    
    define_package_operator("getkeyboardtranslation",
	getkeyboardtranslation_prim, NeWSPackage);
    define_package_operator("keyboardlayout",
	keyboardlayout_prim, NeWSPackage);
    define_package_operator("keyboardtype",
	keyboardtype_prim, NeWSPackage);
    define_package_operator("setkeyboardtranslation",
	setkeyboardtranslation_prim, NeWSPackage);
    define_package_operator("localhostnamearray",
	localhostnamearray_prim, NeWSPackage);
    define_package_operator("getsocketpeername",
	getsocketpeername_prim, NeWSPackage);
    define_package_operator("getsocketlocaladdress",
	getsocketlocaladdress_prim, NeWSPackage);
    define_package_operator("disableinterruptcursor",
	disableinterruptcursor_prim, NeWSPackage);
    define_package_operator("enableinterruptcursor",
	enableinterruptcursor_prim, NeWSPackage);
    define_package_operator("signalready", signalready_prim, NeWSPackage);
    define_package_operator("initauthorization",
	initauthorization_prim, NeWSPackage);
    define_package_operator("beep", beep_prim, NeWSPackage);
#ifdef AUDIOHOME
    define_package_operator("setbellfile", setbellfile_prim, NeWSPackage);
#endif
    define_package_operator("runprogram", runprogram_prim, NeWSPackage);
#ifdef SUN_SECURE_RPC
    define_package_operator("sunsecurerpcdecrypt",
	sunsecurerpcdecrypt_prim, NeWSPackage);
#endif SUN_SECURE_RPC
}
