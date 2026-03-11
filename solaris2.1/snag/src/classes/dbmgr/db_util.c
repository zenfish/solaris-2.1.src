/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma	ident	"@(#)db_util.c	1.17	92/07/17 SMI"

/*
 * Modified 09 Mar 92 by Paul Sawyer
 *	Change Find... to begin searching at the row following the row selected.
 *	Rework writing of text files to put the fields in prescribed order and
 *	treat trailing comment fields specially.
 *
 * Modified 12 May 92 by Dave Miner, Jeff Parker, Paul Sawyer
 *	Changed the definition and use of structure db_entry to save memory.
 *	See the NOTE WELL below.
 *	Also changed handling of failure of malloc in the two places it
 *	is called, to report failure and exit gracefully rather than
 *	simply call 'abort'.
 *	Also fixed a bug in addmod_apply_notify when the database has
 *	no entries.
 *
 * Modified 2 Sept 92 by Paul Sawyer
 *	Added the aliases database. Unfortunately this database has some
 *	special-case code associated with it. Specifically, the fields
 *	"comments" and "options" are valid only for NIS+, not for NIS
 *	or /etc files. These fields must be hidden for NIS and /etc.
 */

/* XXX THe following symbol is referenced but not defined.  jdp */
#define DB_ERR_NO_MEMORY_TXT "Ran out of Memory"

/*
 * NOTE WELL:
 * A change to data structure db_entry to reduce memory consumption
 * means that the disp_field array in that structure is now doing double
 * duty: It not only records the fields displayed in the scrolling list,
 * it also records which fields are the primary and alternate key fields.
 * This double use places the following restrictions on database
 * definitions in the file database_definitions.h:
 *
 * 1. The primary key (attribute field_is_primary_key set TRUE) must be
 *    shown in the scrolling list (attribute field_is_shown_in_list must be
 *    TRUE).
 *
 * 2. If there is an alternate key (attribute field_is_alternate_key),
 *    it must be shown in the scrolling list.
 *
 * 3. No fields may be defined ahead of the primary or alt keys that
 *    are NOT shown in the scrolling list.
 *
 * 4. The primary key must be one of the first three fields defined.
 *    (Three is currently the upper limit on the number of fields shown in
 *    the scrolling list.)
 *
 * 5. If there is an alternate key, it must be one of the first three
 *    fields defined.
 */

#include <stdio.h>
#include <errno.h>
#include <sys/param.h>
#include <sys/types.h>
#include <sys/utsname.h>
#include <sys/systeminfo.h>
#include <xview/xview.h>
#include <xview/panel.h>
#include <xview/textsw.h>
#include <xview/xv_xrect.h>
#include <xview/font.h>
#include <xview/scrollbar.h>
#include <xview/notice.h>
#include <admin/adm_fw.h>
#include "cl_database_parms.h"
#include "cl_database_errs.h"
#include "gfm.h"
#include "group.h"
#include "dbmgr_ui.h"
#include "db_structs.h"
#include "db_globals.h"
#include "db_strings.h"

#include "admdb.h"

#define	PROCEDURE_NAME	"Load Database"
#define	NOTIFIER_NAME	"WriteTextFileSpec_notify"

void		addmod_apply_notify();
void		addmod_reset_notify();
void		set_add_defaults();
void		put_up_add_popup();
void		put_up_modify_popup();
int		set_modify_values();
Menu_item	ListByFieldMenu_notify();
int		dbio_list();
void		dbio_reset();
int		dbio_next_row();
int		compare_db_entries();
int		wildmatch();
int		compare_seq();
void		helpopen();
void		display_method_errmsg();



/* module globals */
Adm_data *	inargs = NULL;
Adm_data *	outargs = NULL;
Adm_error *	errors = NULL;
int		NumericSort;
namestr		PrimaryKeyParamName = "JUNK";
namestr		AltKeyParamName = "";
Xv_opaque	addmod_buttons_group_obj;





typedef struct {
	int	field_num;
	int	sequence_num;
	} seq_array_type;		


char *current_row_vals[14];	/* Global to hold fields read in get_next_row */






int
confirm_new_database (row)
	int	row;
{
Xv_Notice	load_confirm_notice;
longstr		msg;
int		notice_status;


if (FirstLoad)
	{
	/*
	 * If this is the first load, no confirmation is needed because
	 * there is no old database that would be replaced in the main 
	 * window.
	 */
	FirstLoad = FALSE;
	return TRUE;
	}
sprintf (msg, LOAD_CONFIRM_MSG, 
	(char *) xv_get (Dbmgr_LoadPopup->DBNamesList, 
			PANEL_LIST_STRING, row));
load_confirm_notice = xv_create (Dbmgr_Basewin->Basewin, NOTICE,
	NOTICE_MESSAGE_STRING,	msg,
	NOTICE_BUTTON_YES,	LOAD_CONFIRM_YES,
	NOTICE_BUTTON_NO,	LOAD_CONFIRM_NO,
	NOTICE_STATUS,		&notice_status,
	XV_SHOW,		TRUE,
	NULL);
xv_destroy_safe (load_confirm_notice);
return (notice_status == NOTICE_YES);
}





int
max2 (a, b)
int	a;
int	b;
{
return (a > b ? a : b);
}





void set_frames_busy()
{
xv_set (Dbmgr_Basewin->Basewin,			FRAME_BUSY, TRUE, NULL);
xv_set (Dbmgr_LoadPopup->LoadPopup,		FRAME_BUSY, TRUE, NULL);
xv_set (Dbmgr_ShowMatchPopup->ShowMatchPopup,	FRAME_BUSY, TRUE, NULL);
xv_set (Dbmgr_FindPopup->FindPopup, FRAME_BUSY, TRUE, NULL);
if (addmod_obj)
	xv_set (addmod_obj,			FRAME_BUSY, TRUE, NULL);
}



void
set_frames_unbusy()
{
xv_set (Dbmgr_Basewin->Basewin,			FRAME_BUSY, FALSE, NULL);
xv_set (Dbmgr_LoadPopup->LoadPopup,		FRAME_BUSY, FALSE, NULL);
xv_set (Dbmgr_ShowMatchPopup->ShowMatchPopup,	FRAME_BUSY, FALSE, NULL);
xv_set (Dbmgr_FindPopup->FindPopup,		FRAME_BUSY, FALSE, NULL);
if (addmod_obj)
	xv_set (addmod_obj,			FRAME_BUSY, FALSE, NULL);
}





void
free_outargs()
{
adm_args_freeh (outargs);
outargs = NULL;
}





void
init_method_access()
{
inargs = adm_args_newh();
if (outargs)
	free_outargs();

switch (naming_service) {
    case NS_NIS:
	adm_args_puta (inargs, DB_NAMESERVICE_PAR, ADM_STRING,
		strlen (DB_VAL_NS_NIS), DB_VAL_NS_NIS);
	break;
    case NS_NISPLUS:
	adm_args_puta (inargs, DB_NAMESERVICE_PAR, ADM_STRING,
		strlen (DB_VAL_NS_NIS_PLUS), DB_VAL_NS_NIS_PLUS);
	break;
    case NS_ETC:
	adm_args_puta (inargs, DB_NAMESERVICE_PAR, ADM_STRING,
		strlen (DB_VAL_NS_UFS), DB_VAL_NS_UFS);
	break;
    default:
    	abort();
    }
}





int
WriteTextFileSpec_notify (ip, dir, sel_file)
	gfm_popup_objects	*ip;
	char			*dir;
	char			*sel_file;
{
longstr		full_spec;
FILE *		filep;
Xv_Notice	error_notice;
char *		separator_ptr;
int		entrynum;
int		at_eof;
int		field_num;
dbdef *		db;
seq_array_type * seq_array;
field_def *	field_ptr;
int		num_entries;
int		field_count;


db = databases[current_database];

/*
 * Form the full file spec by concatenating the directory spec (dir) and
 * the file spec (sel_file). Note special case if directory spec is "/".
 */
strcpy (full_spec, dir);
if (strcmp (dir, "/") != 0)
	strcat (full_spec, "/");
strcat (full_spec, sel_file);

filep = fopen (full_spec, "w");
if (!filep)
	{
	error_notice = xv_create (Dbmgr_Basewin->Basewin, NOTICE,
		NOTICE_MESSAGE_STRINGS, 
			OPENFAIL_1,
			OPENFAIL_2,
			full_spec,
			strerror (errno),
			NULL,
		NOTICE_BUTTON_YES,     ACK_STRING,
		XV_SHOW,               TRUE,
		NULL);
	xv_destroy_safe (error_notice);
	return GFM_ERROR;  /* this keeps the file chooser window open */
	}

/* Determine the order in which fields should be written. */
seq_array = (seq_array_type *) calloc (db->num_db_fields, 
						sizeof (seq_array_type));
if (!seq_array) {
	adm_err_setf(ADM_NOCATS, DB_ERR_NO_MEMORY, 
	    ADMDB_MSGS(DB_ERR_NO_MEMORY), NOTIFIER_NAME);
	adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
	exit(ADM_FAILURE);
	}

for (field_num = 0;  field_num < db->num_db_fields;  field_num++)
	{
	seq_array[field_num].field_num = field_num;
	seq_array[field_num].sequence_num = 
		db->field_def_array[field_num].textfile_sequence_num;
	}
qsort (seq_array, db->num_db_fields, sizeof(seq_array_type), compare_seq);


set_frames_busy();

num_entries = dbio_list();

dbio_reset();

for (entrynum = 0;  entrynum < num_entries;  entrynum++)
	{
	at_eof = dbio_next_row (ALL_FIELDS);
	if (at_eof)
		{
		fprintf (stderr, 
			"Unexpected end of data in WriteTextFileSpec_notify, "
			"HowManyEntries = %d, RowsRead = %d",
			HowManyEntries, RowsRead);
		break;
		}
	for (field_count = 0;  field_count < db->num_db_fields;  field_count++)
		{
		field_num = seq_array[field_count].field_num;
		field_ptr = &(db->field_def_array[field_num]);
		separator_ptr = field_ptr->preceding_text_delimiter;
		fputs (separator_ptr, filep);
		fputs (olddatafield[field_num], filep);
		if (field_ptr->field_followed_by_unused_field)
			fputs (separator_ptr, filep);
		}
	fputs ("\n", filep);
	}

fclose (filep);

free (seq_array);

set_frames_unbusy();

return GFM_OK;
}





int
compare_seq(s1, s2)
	seq_array_type *	s1;
	seq_array_type *	s2;
{
return (s1->sequence_num - s2->sequence_num);
}





void
format_a_column (rownum, colnum, colwidth, formatted_column)
	int	rownum;
	int	colnum;
	int	colwidth;
	char	formatted_column[];
{
int	old_len;
int	n;
int	is_numeric;
dispstr	scratch;


is_numeric = databases[current_database]->
	field_def_array[DispFieldNum[colnum]].field_is_numeric;

/* copy up to colwidth+1 characters */
strncpy (formatted_column, datap[rownum].disp_field[colnum], colwidth + 1);

/* be sure string is null terminated by overwritting a null after colwidth */
formatted_column[colwidth + 1] = NULL;

/* if string exceeds colwidth, change the last character to ">"  */
old_len = strlen(formatted_column);
if (old_len > colwidth)
	formatted_column[colwidth-1] = '>';
else if (old_len < colwidth)
	{
	if (is_numeric)
		{
		for (n = 0;  n < (colwidth - old_len);  n++)
			scratch[n] = ' ';
		scratch[colwidth - old_len] = NULL;
		strcat (scratch, formatted_column);
		strcpy (formatted_column, scratch);
		if (strlen(formatted_column) != colwidth)
			abort();
		}
	else
		{
		/* pad it with spaces up to colwidth */
		for (n = old_len;  n < colwidth;  n++)
			formatted_column[n] = ' ';
		}
	}
formatted_column[colwidth] = NULL;
}





#define INTERCOLUMN_SPACE  "   "
#define INTERCOLUMN_SIZE  sizeof(INTERCOLUMN_SPACE)



void
format_a_row (rownum, column_width, formatted_row)
	int	rownum;
	int	column_width[];
	char	formatted_row[];
{
dispstr		formatted_column;
int		column_num;


/* initialize formatted_row so we can append to it */
formatted_row[0] = NULL;
for (column_num = 0;  column_num < num_ListBy_items;  column_num++)
	{
	format_a_column (rownum, column_num, column_width[column_num], 
			formatted_column);
	strcat (formatted_row, formatted_column);
	strcat (formatted_row, INTERCOLUMN_SPACE);
	}
}





void
redisplay_database ()
{
int		rownum;
int		column_width[MAX_DISP_FIELDS];
int		column_fixed[MAX_DISP_FIELDS];
int		old_num_rows;
int		new_row_num;
int		column_num;
int		fieldnum;
int		k;
dbdef *		db;
dispstr		formatted_row;
dispstr		column_heading;
longstr		one_head;

static dispstr	blank_head;
static int	first_time = 1;


int		limit;
Attr_attribute	attrs[ATTR_STANDARD_SIZE];	/* Series of xv ops: strings */
Attr_attribute	attrf[ATTR_STANDARD_SIZE];	/* Series of xv ops: fonts */
#define NUM_STR_BUFS  ATTR_STANDARD_SIZE/3
dispstr		scroll_list_string[NUM_STR_BUFS]; /* Strings for blocks */
int		attr_pos;			/* Where in block? */
int		str_pos;			/* Where in array of strings?*/


/*
 * If current_database is negative, it means we have been called during a
 * resize event during initialization, before any database has been
 * selected or loaded. We must do nothing in this case, because none of
 * the data we need has been initialized. Note that the base window for
 * which the resize event occurred is NOT visible at this point.
 */
if (current_database < 0)
	return;

/*
 * Note well: This routine does and should work when HowManyEntries is zero.
 */

db = databases[current_database];

/* sort based on sort_field as set by List By selection */
/* find which display field we are interested in */
for (fieldnum = 0;  fieldnum < num_ListBy_items;  fieldnum++)
	if (DispFieldNum[fieldnum] == sort_field)
		{
		SortDispField = fieldnum;
		break;
		}
NumericSort = db->field_def_array[DispFieldNum[SortDispField]].field_is_numeric;
/* sort! */
qsort (datap, HowManyEntries, sizeof(db_entry), compare_db_entries);

/* reload the scrolling list */

/* Turn the list item off while we change it. */
xv_set (Dbmgr_Basewin->DbContentsList, XV_SHOW, FALSE, NULL);

/* remove all the old entries */
old_num_rows = (int) xv_get (Dbmgr_Basewin->DbContentsList, PANEL_LIST_NROWS);
xv_set (Dbmgr_Basewin->DbContentsList, 
	PANEL_LIST_DELETE_ROWS, 0, old_num_rows,
	NULL);

/* get the default column widths */
for (column_num = 0;  column_num < 3;  column_num++)
	column_width[column_num] = 0;
for (column_num = 0;  column_num < num_ListBy_items;  column_num++)
	{
	column_width[column_num] = 
	    db->field_def_array[DispFieldNum[column_num]].column_width;
	column_fixed[column_num] = 
	    db->field_def_array[DispFieldNum[column_num]].column_is_fixed_width;
	}

/* calculate column widths based on width of window at last window resize */
resize (&column_width[0], &column_width[1], &column_width[2], DispColumnsAvail,
	 column_fixed[0],  column_fixed[1],  column_fixed[2]);

/* add new rows */
new_row_num = 0;
limit = (ATTR_STANDARD_SIZE - 5);
attr_pos = 0;
str_pos  = 0;
for (rownum = 0;  rownum < HowManyEntries;  rownum++)
	{
	format_a_row (rownum, column_width, formatted_row);

	/*
	 * What follows is a performance enhancement. We assemble groups of
	 * XView attributes and hand them to xv_set all at once, rather than
	 * make a call to xv_set for each row of the list.
	 * We keep fonts and strings in two different buffers to
	 * make ripping out the font xv_sets easy.
	 */
	strcpy (scroll_list_string[str_pos], formatted_row);
	attrs[attr_pos]   = PANEL_LIST_STRING;
	attrs[attr_pos+1] = (Attr_attribute) new_row_num;
	attrs[attr_pos+2] = (Attr_attribute) scroll_list_string[str_pos];
	attrf[attr_pos]   = PANEL_LIST_FONT;
	attrf[attr_pos+1] = (Attr_attribute) new_row_num;
	attrf[attr_pos+2] = (Attr_attribute) monofont;

	attr_pos += 3;
	str_pos  += 1;

	if (attr_pos >= (ATTR_STANDARD_SIZE - 5)) /* filled the buffers */
		{
		attrs[attr_pos] = NULL;
		xv_set (Dbmgr_Basewin->DbContentsList, ATTR_LIST, attrs, NULL);
		attrf[attr_pos] = NULL;
		xv_set (Dbmgr_Basewin->DbContentsList, ATTR_LIST, attrf, NULL);
		attr_pos = 0;
		str_pos  = 0;
		}

	new_row_num++;
	}
if (attr_pos > 0)	/* We have a partial buffer.  Display it */
	{
	attrs[attr_pos] = NULL;
	xv_set (Dbmgr_Basewin->DbContentsList, ATTR_LIST, attrs, NULL);
	attrf[attr_pos] = NULL;
	xv_set (Dbmgr_Basewin->DbContentsList, ATTR_LIST, attrf, NULL);
	}

/* format and set the column headings */
if (first_time)
	{
	first_time = 0;
	for  (k = 0;  k < (sizeof(blank_head) - 1);  k++)
		blank_head[k] = ' ';
	blank_head[sizeof(blank_head) - 1] = NULL;
	}
/* start with two blanks to line up with list contents */
strcpy (column_heading, "  ");
for (column_num = 0;  column_num < num_ListBy_items;  column_num++)
	{
	/* get the column heading string */
	strcpy (one_head, 
		db->field_def_array[DispFieldNum[column_num]].column_label);
	/* pad it with blanks */
	strcat (one_head, blank_head);
	/* truncate it to the actual column width */
	one_head[column_width[column_num]] = NULL;
	/* append it to the heading we are building */
	strcat (column_heading, one_head);
	/* don't forget the intercolumn spacing! */
	strcat (column_heading, INTERCOLUMN_SPACE);
	}

#define DEFAULT_SELECTED_ROW  0

xv_set (Dbmgr_Basewin->DbContentsList,
	PANEL_LABEL_STRING, column_heading,
	PANEL_LABEL_FONT, monofontbold,
	PANEL_LIST_SELECT, DEFAULT_SELECTED_ROW, TRUE,
	NULL);

if (HowManyEntries > 0)
	{
	strcpy (SelectedEntryPrimaryKey, 
		datap[DEFAULT_SELECTED_ROW].disp_field[PrimaryKeyFieldNum]);
	if (AltKeyFieldNum >= 0)
	    strcpy (SelectedEntryAltKey,
		datap[DEFAULT_SELECTED_ROW].disp_field[AltKeyFieldNum]);
	}

/* Turn the list item back on. */
xv_set (Dbmgr_Basewin->DbContentsList, XV_SHOW, TRUE, NULL);
}





int
compare_db_entries (
	db_entry *	e1, 
	db_entry *	e2)
{
int	n1;
int	n2;

if (NumericSort)
	{
	n1 = strtol (e1->disp_field[SortDispField], NULL, 10);
	n2 = strtol (e2->disp_field[SortDispField], NULL, 10);
	return (n1 - n2);
	}
else
	{
	return   strcmp (e1->disp_field[SortDispField], 
			 e2->disp_field[SortDispField]);
	}
}





int
dbio_list ()
{
dbdef *		db;
int		ufs_table_is_missing;
int		status;
Xv_Notice	error_notice;
int		htype;
int		entry_count;


db = databases[current_database];

entry_count = 0;
RowsRead = 0;

init_method_access();

if (naming_service == NS_NISPLUS)
	adm_args_puta (inargs, DB_DOMAIN_PAR, ADM_STRING,
		strlen (domain_host_name), domain_host_name);

status = adm_perf_method (db->list_method, inargs, &outargs, &errors,
	ADM_CLASS, DB_CLASS,
	ADM_HOST, (naming_service == NS_ETC) ? domain_host_name : ADM_LOCALHOST,
	ADM_ENDOPTS);

ufs_table_is_missing = (naming_service == NS_ETC &&
			errors->code == DB_ERR_NO_TABLE);
if ( !(status == ADM_SUCCESS || ufs_table_is_missing))
	{
	display_method_errmsg(errors->message);
	adm_err_freeh (errors);
	adm_args_freeh (inargs);
	free_outargs();
	return entry_count;
	}

adm_err_freeh (errors);
adm_args_freeh (inargs);

if (ufs_table_is_missing)
	{
	/*
	 * A missing /etc table is not an error. A table will be created
	 * if the user does an add.
	 */
	return entry_count;
	}

htype = adm_args_htype (outargs);
if ((htype & ADM_FORMATTED) == 0)
	{
	/* The database is empty */
	return entry_count;
	}
/*
 * Count the number of entries without storing them.
 * Note that the call to adm_perf_method positioned us at the first row,
 * so the first call to adm_args_nextr will get us the second row.
 */
status = adm_args_nextr (outargs);
if (status == ADM_ERR_NOFRMT)
	{
	/* No formatted data means the database exists but has no rows. */
	return entry_count;
	}
adm_args_reset (outargs);
do	{
	entry_count++;
	status = adm_args_nextr (outargs);
	if (!(status == ADM_ERR_ENDOFTABLE || status == ADM_SUCCESS))
		{
		fprintf (stderr, "Unexpected status from adm_args_nextr: %d\n", 
			status);
		break;
		}
	}
while (status != ADM_ERR_ENDOFTABLE);
	
return entry_count;
}





void
dbio_reset ()
{
adm_args_reset (outargs);
RowsRead = 0;
}




void
get_data_from_outargs(allfields)
	int	allfields;
{
dbdef *		db;
int		fieldnum;
field_def *	field_ptr;
Adm_arg *	admarg;
int		status;

db = databases[current_database];

for (fieldnum = 0;  fieldnum < db->num_db_fields;  fieldnum++)
    {
    field_ptr = &(db->field_def_array[fieldnum]);
    if (allfields || field_ptr->field_is_shown_in_list)
	{
	status = adm_args_geta (outargs, field_ptr->method_param_name,
				ADM_STRING, &admarg);
	if (status == ADM_SUCCESS)
		{
		/*
		 * Do strNcpy and force final char to NULL in case data is
		 * bigger than we think.
		 */
		strncpy (olddatafield[fieldnum], admarg->valuep,
			 sizeof(olddatafield[0]));
		olddatafield[fieldnum][sizeof(olddatafield[0])-1] = NULL;
		}
	else
		{
		/*
		 * Note that missing fields are normal. 
		 * Just set string to NULL.
		 */
		olddatafield[fieldnum][0] = NULL;
		}
	}

    }
}





int
dbio_next_row (allfields)
	int	allfields;
{
/*
 * This function gets the next row of data into the strings olddatafield.
 * If the parameter allfields is true, we get all fields, else we get
 * only the fields that appear in the scrolling list. This is a performance
 * optimization in those cases where we only need the displayed fields.
 * The value of this function is TRUE if we are beyond the last row,
 * FALSE if we have retrieved a row.
 */

int		status;


/*
 * If RowsRead is zero, then we just called either adm_perf_method or
 * adm_args_reset, so the first row is already available. Thus we should
 * NOT call adm_args_nextr now.
 */
if (RowsRead > 0)
	{
	status = adm_args_nextr (outargs);
	if (status != ADM_SUCCESS)
		return 1;
	}

get_data_from_outargs(allfields);

RowsRead++;
return 0;
}





/* Get the next row from tbl, put it in global array olddatafield */
/* This array is used search and display */
/* XXX We could optimize the display by putting these in order now: */
/* Currently we need to skip over non-displayable items */

int
get_next_row (int allfields, Db_error *db_err, Table *tbl, int db_type)
{

int status;

/* We need to convert from the order that libadmdb uses and the order
 * dbmgr uses.  Comments below include the order that libadmdb uses 
 */
switch(db_type) {

	/* 	username 	path */
    case DB_AUTO_HOME_TBL:
	status = get_next_entry(&db_err, tbl, &current_row_vals[0], 
		&current_row_vals[1]);
	break;

	/* 	hostname	filesystem (not shown) */
    case DB_BOOTPARAMS_TBL:
	if (allfields)
		status = get_next_entry(&db_err, tbl, &current_row_vals[0], 
			&current_row_vals[1]);
	else 
		status = get_next_entry(&db_err, tbl, &current_row_vals[0], 
			NULL);
	break;

	/* 	ether address	hostname	comment	*/
	/* DBMgr expects these in order 1,0,2 */
    case DB_ETHERS_TBL:
	status = get_next_entry(&db_err, tbl, &current_row_vals[1], 
		&current_row_vals[0], &current_row_vals[2]);
	break;

	/*	groupname	passwd	gid	members (not shown) */
    case DB_GROUP_TBL:
	if (allfields)
		status = get_next_entry(&db_err, tbl, &current_row_vals[0], 
			NULL, &current_row_vals[1], &current_row_vals[2]);
	else 
		status = get_next_entry(&db_err, tbl, &current_row_vals[0], 
			NULL, &current_row_vals[1], NULL);
	break;

	/* 	IPAddr	Hostname	Aliases (Not shown)	Comments */
	/* DBMgr assumes order 1, 0, 2, 3 */
    case DB_HOSTS_TBL:
	if (allfields)
		status = get_next_entry(&db_err, tbl, &current_row_vals[1], 
			&current_row_vals[0], &current_row_vals[2], 
			&current_row_vals[3]);
	else 
		status = get_next_entry(&db_err, tbl, &current_row_vals[1], 
			&current_row_vals[0], NULL, &current_row_vals[3]);

	break;

	/* NetGroup	Members (not shown)	Comment (doesn't exist) */
    case DB_NETGROUP_TBL:
	if (allfields)
		status = get_next_entry(&db_err, tbl, &current_row_vals[0], 
			&current_row_vals[1], NULL);
	else 
		status = get_next_entry(&db_err, tbl, &current_row_vals[0], 
			NULL, NULL);
	break;

	/* 	Network #	NetNames	Comment	*/
    case DB_NETMASKS_TBL:
	status = get_next_entry(&db_err, tbl, &current_row_vals[0], 
			&current_row_vals[1], &current_row_vals[2]);
	break;

	/* 	Netname		Net #	Alias (not shown)	Comment	*/
    case DB_NETWORKS_TBL:
	if (allfields)
		status = get_next_entry(&db_err, tbl, &current_row_vals[0], 
			&current_row_vals[1], &current_row_vals[2], 
			&current_row_vals[3]);
	else 
		status = get_next_entry(&db_err, tbl, &current_row_vals[0], 
			&current_row_vals[1], NULL, &current_row_vals[3]);
	break;

	/* See embeded comments */
    case DB_PASSWD_TBL:
	if (allfields) {
		status = get_next_entry(&db_err, tbl, 
			&current_row_vals[0], 	/* user Name */
			NULL,			/* Password */
			&current_row_vals[1], 	/* uid */
			&current_row_vals[6], 	/* gid */
			&current_row_vals[3],	/* Comment */
			&current_row_vals[4], 	/* Path */
			&current_row_vals[5], 	/* Shell */
			&current_row_vals[9],	/* Last Changed */
			&current_row_vals[11],	/* Min */
			&current_row_vals[7], 	/* Max */
			&current_row_vals[8],	/* Warn */
			&current_row_vals[12], 	/* Inaction */
			&current_row_vals[10], 	/* Expire */
			NULL);			/* Password Status Flag */
/* How many are there? */
/* &current_row_vals[2]);	*/ /* Password Status */
	}
	else {
		status = get_next_entry(&db_err, tbl,
			&current_row_vals[0], 	/* user Name */
			NULL,			/* Password */
			&current_row_vals[1], 	/* uid */
			NULL,			/* gid */
			&current_row_vals[3],	/* Comment */
			NULL,			/* Path */
			NULL,			/* Shell */
			NULL,			/* Last Changed */
			NULL,			/* Min */
			NULL,			/* Max */
			NULL,			/* Warn */
			NULL,			/* Inaction */
			NULL,			/* Expire */
			NULL);			/* Password Status Flag */
	}
	break;

	/* Protocol Name	Protocol #	Aliases (not shown) Comment */
    case DB_PROTOCOLS_TBL:
	if (allfields)
		status = get_next_entry(&db_err, tbl, &current_row_vals[0], 
			&current_row_vals[1], &current_row_vals[2], 
			&current_row_vals[3]);
	else 
		status = get_next_entry(&db_err, tbl, &current_row_vals[0], 
			&current_row_vals[1], NULL, &current_row_vals[3]);
	break;

	/* 	RPC Name	RPC #	Aliases (not shown)	Comment */
    case DB_RPC_TBL:
	if (allfields)
		status = get_next_entry(&db_err, tbl, &current_row_vals[0], 
			&current_row_vals[1], &current_row_vals[2], 
			&current_row_vals[3]);
	else 
		status = get_next_entry(&db_err, tbl, &current_row_vals[0], 
			&current_row_vals[1], NULL, &current_row_vals[3]);
	break;

	/* Service Port Protocol Aliases (not shown) Comment (not shown)  */
    case DB_SERVICES_TBL:
	if (allfields)
		status = get_next_entry(&db_err, tbl, &current_row_vals[0], 
			&current_row_vals[1], &current_row_vals[2], 
			&current_row_vals[3], &current_row_vals[4]);
	else 
		status = get_next_entry(&db_err, tbl, &current_row_vals[0], 
			&current_row_vals[1], &current_row_vals[2], NULL, NULL);
	break;

	/* 	HostName	TimeZone	Comment */
    case DB_TIMEZONE_TBL:
	status = get_next_entry(&db_err, tbl, &current_row_vals[0], 
			&current_row_vals[1], &current_row_vals[2]);
	break;

	/*	Alias		Expansion	Options		Comment */
    case DB_MAIL_ALIASES_TBL:
	status = get_next_entry(&db_err, tbl, 
		&current_row_vals[0],	/* Alias     */
		&current_row_vals[1], 	/* Expansion */
		&current_row_vals[3],	/* Options   */
		&current_row_vals[2]);	/* Comment   */
	break;
    }

return (status);

} 






/* Convert dbmgr db indicies to libadmdb constants */
int
database_table(int index)
{
switch (current_database) {
    case AUTOHOME_DB_INDEX:	
	return DB_AUTO_HOME_TBL;
    case BOOTPARAM_DB_INDEX: 
	return DB_BOOTPARAMS_TBL;
    case ETHERS_DB_INDEX:
	return DB_ETHERS_TBL;
    case GROUP_DB_INDEX:
	return DB_GROUP_TBL;
    case HOSTS_DB_INDEX:
	return DB_HOSTS_TBL;
    case NETGROUP_DB_INDEX:
	return DB_NETGROUP_TBL;
    case NETMASKS_DB_INDEX:
	return DB_NETMASKS_TBL;
    case NETWORKS_DB_INDEX:
	return DB_NETWORKS_TBL;
    case PASSWD_DB_INDEX:
	return DB_PASSWD_TBL;
    case PROTOCOL_DB_INDEX:
	return DB_PROTOCOLS_TBL;
    case RPC_DB_INDEX:
	return DB_RPC_TBL;
    case SERVICES_DB_INDEX:
	return DB_SERVICES_TBL;
    case TIMEZONE_DB_INDEX:
	return DB_TIMEZONE_TBL;
    case ALIASES_DB_INDEX:
	return DB_MAIL_ALIASES_TBL;
    }
    /* Bad news! Fix this XXX */
    return 0;
}





void
load_database ()
{
int		at_eof;
int		entrynum;
int		dispfield;
int		do_filtering;
int		get_what;
int		fieldnum;
int		kept_entries;
int		keep_it;
dbdef *		db;
Menu_item	mi_add;
Menu_item	mi_modify;
Menu_item	mi_delete;

/* XXX Additions - jdp */
Db_error *	db_err;
int		db_table_index;
static Table *	tbl = (Table *)NULL;
char *		host;
int		db_lib_ns;
int		db_index;		/* Which db in libadmdb list? */

/*
 * Note well: This routine does and should work when HowManyEntries is zero.
 */


db = databases[current_database];

xv_set (Dbmgr_Basewin->Basewin, 
	FRAME_LEFT_FOOTER, LOAD_IN_PROGRESS, NULL);

set_frames_busy();


/* XXX Wrong Error return: fix */
db_index = database_table(current_database);
if ((tbl = table_of_type(db_index)) == NULL) {
	adm_err_setf(ADM_NOCATS, DB_ERR_NO_MEMORY,
                    DB_ERR_NO_MEMORY_TXT, PROCEDURE_NAME);
                adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
                exit(ADM_FAILURE);
	}

/* Convert from db_mgr values for Name services to libadmdb values */
if (naming_service == NS_ETC)
	db_lib_ns = DB_NS_UFS;
else if (naming_service == NS_NIS)
	db_lib_ns = DB_NS_NIS;
else if (naming_service == NS_NISPLUS)
	db_lib_ns = DB_NS_NISPLUS;

if (naming_service == NS_ETC) 
	host = domain_host_name;
else
	host = ADM_LOCALHOST;

HowManyEntries = list_table(db_lib_ns, host, domain_host_name, 0,
            &db_err, tbl);

/* XXX See Paul about what to do: load window is displayed */
if (HowManyEntries < 0)	{	
	display_method_errmsg(db_err->msg);
	HowManyEntries = 0;	/* Clear Display */
}

if (datap)
	free (datap);

datap = (db_entry *) calloc (HowManyEntries, sizeof (db_entry));
if (!datap) {
	adm_err_setf(ADM_NOCATS, DB_ERR_NO_MEMORY,
                    ADMDB_MSGS(DB_ERR_NO_MEMORY), PROCEDURE_NAME);
                adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
                exit(ADM_FAILURE);
	}

dbio_reset();

do_filtering = (strlen (current_match_spec) > (size_t) 0);

if (do_filtering)
	get_what = ALL_FIELDS;
else
	get_what = DISPLAYED_FIELDS;

kept_entries = 0;

for (entrynum = 0;  entrynum < HowManyEntries;  entrynum++)
	{
	at_eof = get_next_row (get_what, db_err, tbl, db_index);
	if (at_eof == 0)
		{
		fprintf (stderr, "Unexpected end of data in load_database, "
			"HowManyEntries = %d, RowsRead = %d",
			HowManyEntries, RowsRead);
		break;
		}

	/* do filtering here based on Show Entries That Match criteria */
	if (do_filtering)
		{
		keep_it = FALSE;
		for (fieldnum = 0;  fieldnum < db->num_db_fields;  fieldnum++)

		    /* Careful: some of the values may be nil */
		    if ((current_row_vals[fieldnum]) &&
		        (wildmatch (current_row_vals[fieldnum], 
				current_match_spec)))
			{
			keep_it = TRUE;
			break;
			}
		}
	else
		keep_it = TRUE;
	
	if (keep_it)
		{
		for (dispfield = 0; dispfield < num_ListBy_items; dispfield++)
			{
		        if (current_row_vals[DispFieldNum[dispfield]])
			    strcpy (datap[kept_entries].disp_field[dispfield], 
				current_row_vals[DispFieldNum[dispfield]]);
			else
			    datap[kept_entries].disp_field[dispfield][0] = 0; 
			}
		kept_entries++;
		}
	}

HowManyEntries = kept_entries;

/* If HowManyEntries is zero, disable the Modify and Delete menu options. */

mi_add    = (Menu_item) xv_get (EditMenu_obj, MENU_NTH_ITEM, 
		ADD_MENU_ITEM_NUM);
mi_modify = (Menu_item) xv_get (EditMenu_obj, MENU_NTH_ITEM, 
		MODIFY_MENU_ITEM_NUM);
mi_delete = (Menu_item) xv_get (EditMenu_obj, MENU_NTH_ITEM, 
		DELETE_MENU_ITEM_NUM);

if (HowManyEntries == 0)
	{
	xv_set (mi_modify, MENU_INACTIVE, TRUE, NULL);
	xv_set (mi_delete, MENU_INACTIVE, TRUE, NULL);
	}
else
	{
	xv_set (mi_modify, MENU_INACTIVE, FALSE, NULL);
	if (naming_service != NS_NIS)
		xv_set (mi_delete, MENU_INACTIVE, FALSE, NULL);
	}

redisplay_database();

set_frames_unbusy();

if (do_filtering && (HowManyEntries == 0))
	xv_set (Dbmgr_Basewin->Basewin, 
		FRAME_LEFT_FOOTER, NO_MATCH, NULL);
else
	xv_set (Dbmgr_Basewin->Basewin, 
		FRAME_LEFT_FOOTER, "", NULL);
}





static	Xv_opaque	addmod_panel;


void
set_new_database ()
{
dbdef *		db;
int		n;
int		k;
Menu_item	mi;
Menu_item	mi_add;
Menu_item	mi_modify;
Menu_item	mi_delete;
int		where_insert;

static int	first = 1;	/* Is this the first time? */

db = databases[current_database];

current_match_spec[0] = NULL;
xv_set (Dbmgr_ShowMatchPopup->ShowMatchText, PANEL_VALUE, "", NULL);

/* create the addmod popup */
if (addmod_obj)
	xv_destroy_safe (addmod_obj);
addmod_obj = xv_create (Dbmgr_Basewin->Basewin, FRAME_CMD,
	XV_KEY_DATA, ADDMOD_IS_MODIFY, 0,
	/* XV_X, db->addmod_window_x_pos, */
	/* XV_Y, db->addmod_window_y_pos, */
	XV_X, ((int) xv_get (Dbmgr_Basewin->Basewin, XV_X) + 26),
	XV_Y, ((int) xv_get (Dbmgr_Basewin->Basewin, XV_Y) + 26),
	XV_LABEL, "This space for rent",
	XV_SHOW, FALSE,
	FRAME_SHOW_FOOTER, TRUE,
	FRAME_SHOW_RESIZE_CORNER, FALSE,
	FRAME_CMD_DEFAULT_PIN_STATE, FRAME_CMD_PIN_OUT,
	NULL);
addmod_panel = xv_get(addmod_obj, FRAME_CMD_PANEL);
xv_set (addmod_panel,
	WIN_BORDER, FALSE,
	XV_HELP_DATA, "db_item:AddModControls",
	NULL);

for (n = 0;  n < db->num_db_fields;  n++)
    {
    if (db->field_def_array[n].field_is_choice_item)
	{
	db->field_def_array[n].item_obj =
	    xv_create (addmod_panel, PANEL_CHOICE_STACK,
		PANEL_VALUE_X, db->field_def_array[n].item_x,
		PANEL_VALUE_Y, db->field_def_array[n].item_y,
		PANEL_LABEL_STRING, db->field_def_array[n].entry_label,
		XV_HELP_DATA, db->field_def_array[n].help_tag,
		NULL);
	for (k = 0;  k < db->field_def_array[n].num_choices;  k++)
	    {
	    xv_set (db->field_def_array[n].item_obj,
		PANEL_CHOICE_STRING, k, 
			db->field_def_array[n].choice_array[k].choice_text,
	    	NULL);
	    }
	}
    else if (db->field_def_array[n].field_is_numeric)
	{
	db->field_def_array[n].item_obj = 
	    xv_create(addmod_panel, PANEL_NUMERIC_TEXT,
		PANEL_VALUE_X, db->field_def_array[n].item_x,
		PANEL_VALUE_Y, db->field_def_array[n].item_y,
		PANEL_VALUE_DISPLAY_LENGTH, 
				db->field_def_array[n].num_chars_displayed,
		PANEL_VALUE_STORED_LENGTH, 
				db->field_def_array[n].db_field_size,
		PANEL_LABEL_STRING, db->field_def_array[n].entry_label,
		PANEL_READ_ONLY, FALSE,
		XV_HELP_DATA, db->field_def_array[n].help_tag,
		PANEL_MIN_VALUE, 0,
		PANEL_MAX_VALUE, 999999,
		NULL);
	}
    else
	{
	db->field_def_array[n].item_obj = 
	    xv_create(addmod_panel, PANEL_TEXT,
		PANEL_VALUE_X, db->field_def_array[n].item_x,
		PANEL_VALUE_Y, db->field_def_array[n].item_y,
		PANEL_VALUE_DISPLAY_LENGTH, 
				db->field_def_array[n].num_chars_displayed,
		PANEL_VALUE_STORED_LENGTH, 
				db->field_def_array[n].db_field_size,
		PANEL_LABEL_STRING, db->field_def_array[n].entry_label,
		PANEL_READ_ONLY, FALSE,
		XV_HELP_DATA, db->field_def_array[n].help_tag,
		NULL);
	}
    }

addmod_apply_button_obj = xv_create (addmod_panel, PANEL_BUTTON,
	XV_X, db->addmod_apply_button_x,
	XV_Y, db->addmod_apply_button_y,
	XV_HELP_DATA, "db_item:addmod_apply_button",
	PANEL_LABEL_STRING, "<apply>",
	PANEL_NOTIFY_PROC, addmod_apply_notify,
	NULL);

addmod_reset_button_obj = xv_create (addmod_panel, PANEL_BUTTON,
	XV_X, db->addmod_reset_button_x,
	XV_Y, db->addmod_reset_button_y,
	XV_HELP_DATA, "db_item:addmod_reset_button",
	PANEL_LABEL_STRING, "<reset>",
	PANEL_NOTIFY_PROC, addmod_reset_notify,
	NULL);

addmod_help_button_obj = xv_create (addmod_panel, PANEL_BUTTON,
	XV_X, db->addmod_help_button_x,
	XV_Y, db->addmod_help_button_y,
	XV_HELP_DATA, "db_item:addmod_help_button",
	PANEL_LABEL_STRING, "Help...",
	NULL);

addmod_buttons_group_obj = xv_create (addmod_panel, GROUP,
	GROUP_TYPE, GROUP_ROW,
	XV_X, db->addmod_apply_button_x,
	XV_Y, db->addmod_apply_button_y,
	GROUP_MEMBERS,
		addmod_apply_button_obj,
		addmod_reset_button_obj,
		addmod_help_button_obj,
		NULL,
	GROUP_ROW_ALIGNMENT, GROUP_BOTTOM_EDGES,
	GROUP_HORIZONTAL_SPACING, 13,
	NULL);

xv_set (addmod_buttons_group_obj, GROUP_LAYOUT, TRUE, NULL);

xv_set (addmod_obj,
	FRAME_LEFT_FOOTER, "",
	FRAME_RIGHT_FOOTER, nameserv_footer_label[naming_service],
	NULL);

window_fit (addmod_panel);
window_fit (addmod_obj);


/* change the View Menu to include List By entries for this database */

/* first delete the old menu items, if any */
for (n = 0;  n < num_ListBy_items;  n++)
	{
	xv_set (ViewMenu_obj, 
		MENU_REMOVE, ListByItemNum,
		NULL);
	}
num_ListBy_items = 0;

/* then add in the menu items for this database */
AltKeyFieldNum = -1;
AltKeyParamName[0] = NULL;
where_insert = ListByItemNum - 1;
for (n = 0;  n < db->num_db_fields;  n++)
	{
	if (db->field_def_array[n].field_is_shown_in_list)
		{
		mi = (Menu_item) xv_create (NULL, MENUITEM,
			MENU_STRING, db->field_def_array[n].menu_label,
			MENU_GEN_PROC, ListByFieldMenu_notify,
			XV_KEY_DATA, FIELD_NUM, n,
			XV_KEY_DATA, INSTANCE, Dbmgr_Basewin,
			NULL);
		xv_set (ViewMenu_obj,
			MENU_INSERT, where_insert++, mi,
			NULL);
		if (num_ListBy_items < MAX_DISP_FIELDS)
			DispFieldNum[num_ListBy_items] = n;
		num_ListBy_items++;
		}
	if (db->field_def_array[n].field_is_primary_key)
		{
		PrimaryKeyFieldNum = n;
		strcpy (PrimaryKeyParamName, 
		    db->field_def_array[PrimaryKeyFieldNum].method_param_name);
		}
	if (db->field_def_array[n].field_is_alternate_key)
		{
		AltKeyFieldNum = n;
		strcpy (AltKeyParamName, 
		    db->field_def_array[AltKeyFieldNum].method_param_name);
		}
	}

/*
 * Change the edit menu to enable/disable Add/Modify/Delete as appropriate
 * for the selected naming service.
 */
mi_add    = (Menu_item) xv_get (EditMenu_obj, MENU_NTH_ITEM, 
		ADD_MENU_ITEM_NUM);
mi_modify = (Menu_item) xv_get (EditMenu_obj, MENU_NTH_ITEM, 
		MODIFY_MENU_ITEM_NUM);
mi_delete = (Menu_item) xv_get (EditMenu_obj, MENU_NTH_ITEM, 
		DELETE_MENU_ITEM_NUM);

if (naming_service == NS_NIS)
	{
	xv_set (mi_add,    MENU_INACTIVE, TRUE, NULL);
	xv_set (mi_modify, MENU_STRING, MODIFY_MENU_NIS_TEXT, NULL);
	xv_set (mi_delete, MENU_INACTIVE, TRUE, NULL);
	}
else
	{
	xv_set (mi_add,    MENU_INACTIVE, FALSE, NULL);
	xv_set (mi_modify, MENU_STRING, OriginalMenuModifyString, NULL);
	xv_set (mi_delete, MENU_INACTIVE, FALSE, NULL);
	}

xv_set (Dbmgr_Basewin->Basewin, 
	XV_LABEL, db->window_header, 
	FRAME_LEFT_FOOTER, "",
	FRAME_RIGHT_FOOTER, nameserv_footer_label[naming_service],
	NULL);

xv_set (Dbmgr_ShowMatchPopup->ShowMatchPopup,
	FRAME_LEFT_FOOTER, "",
	FRAME_RIGHT_FOOTER, nameserv_footer_label[naming_service],
	NULL);

xv_set (Dbmgr_FindPopup->FindPopup,
	FRAME_LEFT_FOOTER, "",
	FRAME_RIGHT_FOOTER, nameserv_footer_label[naming_service],
	NULL);

load_database();
/* Redisplay will be done by the resize callback */

{
/* Resize width of base window to match default column widths. */
int	dispnum;
int	total_columns_needed = 0;
int	new_win_width;

for (dispnum = 0;  dispnum < num_ListBy_items;  dispnum++)
	total_columns_needed += 
		db->field_def_array[DispFieldNum[dispnum]].column_width;
total_columns_needed += (num_ListBy_items - 1) * 3;
new_win_width = ((total_columns_needed + 4) * mono_char_width) + 
	BaseWidthK + BaseOrigListX;
xv_set (Dbmgr_Basewin->Basewin,
	XV_WIDTH, new_win_width,
	NULL);
}

if (first == 1)
	first = 0;
else
	redisplay_database();
}





void
addmod_apply_notify (item, event)
	Panel_item	item;
	Event *		event;
{
int		is_modify;
dbdef *		db;
int		n;
char *		fieldptr;
int		choice_index;
int		choice_numeric;
Xv_Notice	error_notice;
int		selected_row;
int		status;


db = databases[current_database];

is_modify = (int) xv_get (addmod_obj, XV_KEY_DATA, ADDMOD_IS_MODIFY);

init_method_access();

if (naming_service == NS_NISPLUS)
	adm_args_puta (inargs, DB_DOMAIN_PAR, ADM_STRING,
		strlen (domain_host_name), domain_host_name);

/* fetch all item values */
for (n = 0;  n < db->num_db_fields;  n++)
	{
	if (db->field_def_array[n].field_is_choice_item)
		{
		choice_index = (int) xv_get (db->field_def_array[n].item_obj, 
								PANEL_VALUE);
		fieldptr = db->field_def_array[n].choice_array[choice_index].
				database_value;
		if (strcmp (fieldptr, "--") == 0)
			strcpy (newdatafield[n], olddatafield[n]);
		else
			strcpy (newdatafield[n], fieldptr);
		}
	else if (db->field_def_array[n].field_is_numeric)
		{
		choice_numeric = (int) xv_get (db->field_def_array[n].item_obj,
								PANEL_VALUE);
		sprintf (newdatafield[n], "%d", choice_numeric);
		}
	else  /* it's just a string */
		{
		fieldptr = (char *) xv_get (db->field_def_array[n].item_obj, 
								PANEL_VALUE);
		strcpy (newdatafield[n], fieldptr);
		}

	adm_args_puta (inargs, db->field_def_array[n].method_param_name,
		ADM_STRING, strlen (newdatafield[n]), newdatafield[n]);
	}

if (is_modify)
	{
	adm_args_puta (inargs, DB_ADDFLAG_PAR, ADM_STRING,
		strlen (DB_VAL_OVERWRITEONLY), DB_VAL_OVERWRITEONLY);
	xv_set (addmod_obj, FRAME_LEFT_FOOTER, MODIFYING_DB, NULL);
	}
else
	{
	adm_args_puta (inargs, DB_ADDFLAG_PAR, ADM_STRING,
		strlen (DB_VAL_ADDONLY), DB_VAL_ADDONLY);
	xv_set (addmod_obj, FRAME_LEFT_FOOTER, ADDING_TO_DB, NULL);
	}

set_frames_busy();

status = adm_perf_method (db->set_method, inargs, &outargs, &errors,
	ADM_CLASS, DB_CLASS,
	ADM_HOST, (naming_service == NS_ETC) ? domain_host_name : ADM_LOCALHOST,
	ADM_ENDOPTS);

set_frames_unbusy();
xv_set (addmod_obj, FRAME_LEFT_FOOTER, "", NULL);

adm_args_freeh (inargs);
free_outargs();

if (status != ADM_SUCCESS)
	{
	display_method_errmsg(errors->message);
	adm_err_freeh (errors);
	/*
	 * An error occurred, perhaps in the user's input. Leave the addmod
	 * window as is and still visible to allow the user to try again.
	 * Do not reload the database in this case.
	 */
	xv_set (item, PANEL_NOTIFY_STATUS, XV_ERROR, NULL);
	return;
	}

adm_err_freeh (errors);

/* Save the old selected row number */
selected_row = (int) xv_get (Dbmgr_Basewin->DbContentsList,
	PANEL_LIST_FIRST_SELECTED);
/* If the list is empty, -1 is returned. Force this to zero. */
if (selected_row < 0)
	selected_row = 0;

/*
 * Re-load the database to update the modified entry and to catch any other
 * changes that happened in the mean time.
 */
load_database();

redisplay_database();

/*
 * Select the same row number that the user had before. It is probably but
 * not necessarily the same entry - it could be a different entry if the
 * database changed behind this user's back.
 */
xv_set (Dbmgr_Basewin->DbContentsList,
	PANEL_LIST_SELECT, selected_row, TRUE,
	NULL);

/*
 * It is remotely possible that the database is still empty. Check
 * HowManyEntries to be sure there is something to copy.
 */
if (HowManyEntries > 0)
	{
	strcpy (SelectedEntryPrimaryKey, 
		datap[selected_row].disp_field[PrimaryKeyFieldNum]);
	if (AltKeyFieldNum >= 0)
	    strcpy (SelectedEntryAltKey,
		datap[selected_row].disp_field[AltKeyFieldNum]);
	}

/*
 * Now reset stuff in case the user pinned the window up. 
 * In the ADD case it is straightforward.
 * In the MODIFY case, what is in the popup may be unrelated to the
 * entry that is now selected in the scrolling list.
 */
if (!is_modify)
	{
	set_add_defaults();
	put_up_add_popup(FALSE);
	}
}





void
addmod_reset_notify (item, event)
	Panel_item	item;
	Event *		event;
{
int	is_modify;



is_modify = (int) xv_get (addmod_obj, XV_KEY_DATA, ADDMOD_IS_MODIFY);

/* reset window fields */
if (is_modify)
	{
	put_up_modify_popup(FALSE);
	}
else
	{
	put_up_add_popup(FALSE);
	}

/* Set notify status to prevent the window from being dismissed. */
xv_set (item, PANEL_NOTIFY_STATUS, XV_ERROR, NULL);
}





void
add_help_notify (item, event)
	Panel_item	item;
	Event *		event;
{
	helpopen(item, "database.hh:5 #dbmgr.addentry");

/* Set notify status to prevent the window from being dismissed. */
xv_set (item, PANEL_NOTIFY_STATUS, XV_ERROR, NULL);
}








void
mod_help_notify (item, event)
	Panel_item	item;
	Event *		event;
{
	helpopen(item, "database.hh:5 #dbmgr.modentry");

/* Set notify status to prevent the window from being dismissed. */
xv_set (item, PANEL_NOTIFY_STATUS, XV_ERROR, NULL);
}





/*
 *	JParker		Feb 24, 1992
 */

int 
/* resize (int *a, int *b, int *c, int raw_max, 
   int a_fixed, int b_fixed, int c_fixed) */
resize (a, b, c, raw_max, a_fixed, b_fixed, c_fixed)
	int *	a;
	int *	b;
	int *	c;
	int 	raw_max;
	int 	a_fixed;
	int 	b_fixed;
	int 	c_fixed;
{
	int deflt[3];
	int is_fixed[3];
	int i;
	int min = 0;
	int total = 0;		/* How many cols is the default? */
	int slots = 0;		/* How many cols can we adjust? */
	int diff;		/* Difference between default size and max */
	int extra;		/* How much do we add (sub) from each? */
	int spare;		/* Initial columns get the spares */
	int usable_max;

	deflt[0] = *a;
	deflt[1] = *b;
	deflt[2] = *c;

	is_fixed[0] = a_fixed;
	is_fixed[1] = b_fixed;
	is_fixed[2] = c_fixed;

	/* allow for the intercolumn spacing */
	usable_max = raw_max;
	for (i=1; i < 3; i++)   {
		if (deflt[0] > 0)
			usable_max -= INTERCOLUMN_SIZE;
	}

	for (i=0; i < 3; i++)	{
		total = total + deflt[i];
		if (is_fixed[i])
			min = min + deflt[i];
	}

	/* We hope the default case is most common */
	if (total == usable_max)
		return usable_max;

	/* Can we meet the minimal requirements? */
	if (min >= usable_max)	{
		if (!is_fixed[0])
			*a = 0;
		if (!is_fixed[1])
			*b = 0;
		if (!is_fixed[2])
			*c = 0;
		if (min == usable_max)
			return usable_max;
		else
			return (-min);
	}

	/* How many cols are we dealing with? */
	for (i = 0; i < 3; i++)
		if ((!is_fixed[i]) && (deflt[i] > 0))
			slots++;
	if (slots == 0)
		return total;
		
	/* Divy up the remainders */
	diff = usable_max - total;

	extra = diff / slots;
	if (diff >= 0)
		spare = diff % slots;
	else {	/* Let extra be more negative, spare be positive */
		if (extra*slots != diff) {
			extra--;
			spare = (diff - (extra*slots));
		}
	}

	if (!is_fixed[0])	{	/* If it won't resize, don't bother */
		*a = *a + extra;
		if (spare)	{
			spare--;
			(*a)++;
		}
	}
	if (!is_fixed[1])	{
		*b = *b + extra;
		if (spare)	{
			spare--;
			(*b)++;
		}
	}
	if (!is_fixed[2])	{
		*c = *c + extra;
		if (spare)	{
			spare--;
			(*c)++;
		}
	}
	return *a + *b + *c;
}





void
find_and_scroll (matchstr)
	char *		matchstr;
/*
 * This routine services the "Find..." menu item. The parameter matchstr
 * is what the user entered into the text field in the Find popup.
 * There is no connection between this match string and the global
 * current_match_spec which is used for the "Show Entries That Match"
 * feature.
 * In this release, the search scope for Find... is limited to the data
 * that the user sees in the scrolling list, and which is maintained in
 * array datap. This is in contrast to the search scope for Show Entries
 * That Match, which searches all fields of all entries of the database.
 */
{
int		which_item;
int		num_list_items;
int		rows_displayed;
int		scroll_offset;
int		entry_num;
int		entry_count;
int		dispnum;
int		found_it;


xv_set (Dbmgr_Basewin->Basewin, FRAME_LEFT_FOOTER, BUSY_SEARCHING, NULL);

/* If we don't find a match, default to the row currently selected. */
which_item = (int) xv_get (Dbmgr_Basewin->DbContentsList,
	PANEL_LIST_FIRST_SELECTED);

/* start searching with the row following the current row */
found_it = FALSE;
for (	entry_count = 0, entry_num = which_item + 1;  
	entry_count < HowManyEntries;  
	entry_count++, entry_num++)
    {
    if (entry_num >= HowManyEntries)
    	entry_num = 0;
    for (dispnum = 0;  dispnum < num_ListBy_items;  dispnum++)
	if (wildmatch (datap[entry_num].disp_field[dispnum], matchstr))
		{
		which_item = entry_num;
		found_it = TRUE;
		goto proceed;
		}
    }
proceed:

/* Set the row in the scrolling list, and remember its associated data. */
xv_set (Dbmgr_Basewin->DbContentsList, 
	PANEL_LIST_SELECT, which_item, TRUE,
	NULL);
if (datap)
	{
	strcpy (SelectedEntryPrimaryKey,
		datap[which_item].disp_field[PrimaryKeyFieldNum]);
	if (AltKeyFieldNum >= 0)
	    strcpy (SelectedEntryAltKey,
		datap[which_item].disp_field[AltKeyFieldNum]);
	}

/*
 * Choose a scroll offset so that the selected item is toward the
 * middle of the scrolling list. However, if all current entries
 * can be displayed in the scrolling list, be sure that all of
 * them ARE displayed.
 */
num_list_items = (int) xv_get (Dbmgr_Basewin->DbContentsList, 
						PANEL_LIST_NROWS);
rows_displayed = (int) xv_get (Dbmgr_Basewin->DbContentsList, 
						PANEL_LIST_DISPLAY_ROWS);
scroll_offset = which_item - (rows_displayed / 3);
if (scroll_offset < 0 || num_list_items <= rows_displayed)
	scroll_offset = 0;
xv_set ((Xv_opaque)xv_get (Dbmgr_Basewin->DbContentsList, PANEL_LIST_SCROLLBAR),
	SCROLLBAR_VIEW_START, scroll_offset, 
	NULL);

if (found_it)
	xv_set (Dbmgr_Basewin->Basewin, FRAME_LEFT_FOOTER, "", NULL);
else
	xv_set (Dbmgr_Basewin->Basewin, FRAME_LEFT_FOOTER, NO_MATCH, NULL);
}





void
fetch_naming_service_and_name ()
{
naming_service = (int) xv_get 
			(Dbmgr_LoadPopup->NameServiceSetting, PANEL_VALUE);
switch (naming_service) {
	case NS_NISPLUS:
		strcpy (domain_host_name, (char *) xv_get 
		(Dbmgr_LoadPopup->NameServiceNispDomainText, PANEL_VALUE));
		if (strlen (domain_host_name) == 0)
			{
			strcpy (domain_host_name, def_domain);
			xv_set (Dbmgr_LoadPopup->NameServiceNispDomainText,
				PANEL_VALUE, def_domain,
				NULL);
			}
		break;
	case NS_NIS:
		strcpy (domain_host_name, (char *) xv_get 
		(Dbmgr_LoadPopup->NameServiceNisDomainText, PANEL_VALUE));
		if (strlen (domain_host_name) == 0)
			{
			strcpy (domain_host_name, def_domain);
			xv_set (Dbmgr_LoadPopup->NameServiceNisDomainText,
				PANEL_VALUE, def_domain,
				NULL);
			}
		break;
	case NS_ETC:
		strcpy (domain_host_name, (char *) xv_get 
		(Dbmgr_LoadPopup->NameServiceEtcHostText, PANEL_VALUE));
		if (strlen (domain_host_name) == 0)
			{
			strcpy (domain_host_name, def_host);
			xv_set (Dbmgr_LoadPopup->NameServiceEtcHostText,
				PANEL_VALUE, def_host,
				NULL);
			}
		break;
	}
}





void
set_addmod_popup_fields()
{
dbdef *		db;
int		n;
int		field_numeric;
int		choice_index;
char *		choice_val;
int		found_it;


db = databases[current_database];
for (n = 0;  n < db->num_db_fields;  n++)
    {
    if (db->field_def_array[n].field_is_choice_item)
	/*
	 * The idea here is to find a match between the database value and
	 * a value in our choices table. If we find a match, we set the
	 * choice item to that index value.
	 * If we don't find a match, then we search our table for the
	 * value "--" which is the choice indicator for all other values
	 * in the database field, and we use that index for the choice item.
	 */
	{
	found_it = 0;
	for (choice_index = 0; 
	     choice_index < db->field_def_array[n].num_choices;  
	     choice_index++)
	    {
	    choice_val = db->field_def_array[n].
			choice_array[choice_index].database_value;
	    if (strcmp (olddatafield[n], choice_val) == 0)
		{
		xv_set (db->field_def_array[n].item_obj,
			PANEL_VALUE, choice_index,
			NULL);
		found_it = 1;
		break;
		}
	    }
	if (!found_it)
	    for (choice_index = 0; 
		 choice_index < db->field_def_array[n].num_choices;  
		 choice_index++)
		{
		choice_val = db->field_def_array[n].
			choice_array[choice_index].database_value;
		if (strcmp (choice_val, "--") == 0)
		    {
		    xv_set (db->field_def_array[n].item_obj,
			PANEL_VALUE, choice_index,
			NULL);
		    break;
		    }
		}
	}
    else if (db->field_def_array[n].field_is_numeric)
	{
	field_numeric = strtol (olddatafield[n], NULL, 10);
	xv_set (db->field_def_array[n].item_obj,
		PANEL_VALUE, field_numeric,
		NULL);
	}
    else  /* it's just a string */
	{
	xv_set (db->field_def_array[n].item_obj,
		PANEL_VALUE, olddatafield[n],
		NULL);
	}
    }
}






void
put_up_add_popup (set_visible)
	int	set_visible;
{
dbdef *		db;
int		n;
int		show_them;


db = databases[current_database];

set_addmod_popup_fields();

for (n = 0;  n < db->num_db_fields;  n++)
	{
	xv_set (db->field_def_array[n].item_obj,
		PANEL_READ_ONLY, FALSE,
		PANEL_VALUE_UNDERLINED, TRUE,
		NULL);
	}
/*
 * This is a complete hack: The aliases database has two fields that
 * are valid only for NIS+ and that should be hidden otherwise.
 */
if (current_database == ALIASES_DB_INDEX)
	{
	show_them = (naming_service == NS_NISPLUS);
	xv_set (db->field_def_array[2].item_obj,
		XV_SHOW, show_them,
		NULL);
	xv_set (db->field_def_array[3].item_obj,
		XV_SHOW, show_them,
		NULL);
	}


xv_set (addmod_apply_button_obj,
	PANEL_LABEL_STRING, db->add_apply_button_label,
	XV_SHOW, TRUE,
	NULL);
xv_set (addmod_reset_button_obj,
	PANEL_LABEL_STRING, db->add_reset_button_label,
	XV_SHOW, TRUE,
	NULL);
xv_set (addmod_help_button_obj,
	PANEL_NOTIFY_PROC, add_help_notify,
	XV_SHOW, TRUE,
	NULL);
xv_set (addmod_panel,
	XV_HELP_DATA, "db_item:AddControls",
	NULL);

/*
 * The set_visible parameter tells us whether we should *force* the popup
 * to be visible. If the user has chosen Add... from the menu, then we
 * force the popup to be visible. But if the user has just finished an
 * add or modify, we do the other things to update the popup but we
 * don't change the visibility.
 */
if (set_visible)
	xv_set (addmod_obj,
		XV_LABEL, db->add_popup_title,
		XV_KEY_DATA, ADDMOD_IS_MODIFY, 0,
		FRAME_CMD_DEFAULT_PIN_STATE, FRAME_CMD_PIN_IN,
		XV_SHOW, TRUE,
		NULL);
else
	xv_set (addmod_obj,
		XV_LABEL, db->add_popup_title,
		XV_KEY_DATA, ADDMOD_IS_MODIFY, 0,
		FRAME_CMD_DEFAULT_PIN_STATE, FRAME_CMD_PIN_IN,
		NULL);

xv_set (addmod_buttons_group_obj, GROUP_LAYOUT, TRUE, NULL);
}





void
put_up_modify_popup (set_visible)
	int	set_visible;
{
dbdef *		db;
int		n;
char *		label_str;
int		show_them;


db = databases[current_database];

set_addmod_popup_fields();

for (n = 0;  n < db->num_db_fields;  n++)
	{
	if (db->field_def_array[n].field_is_primary_key ||
	    db->field_def_array[n].field_is_alternate_key ||
	    naming_service == NS_NIS)
		{
		if (db->field_def_array[n].field_is_choice_item)	{
			xv_set (db->field_def_array[n].item_obj,
				PANEL_INACTIVE, TRUE,
				NULL);
			}
		else 
			{
			xv_set (db->field_def_array[n].item_obj,
				PANEL_READ_ONLY, TRUE,
				PANEL_VALUE_UNDERLINED, FALSE,
				NULL);
			}
		}
	else
		{
		xv_set (db->field_def_array[n].item_obj,
			PANEL_READ_ONLY, FALSE,
			PANEL_VALUE_UNDERLINED, TRUE,
			NULL);
		}
	}

/*
 * This is a complete hack: The aliases database has two fields that
 * are valid only for NIS+ and that should be hidden otherwise.
 */
if (current_database == ALIASES_DB_INDEX)
	{
	show_them = (naming_service == NS_NISPLUS);
	xv_set (db->field_def_array[2].item_obj,
		XV_SHOW, show_them,
		NULL);
	xv_set (db->field_def_array[3].item_obj,
		XV_SHOW, show_them,
		NULL);
	}

xv_set (addmod_apply_button_obj,
	PANEL_LABEL_STRING, db->modify_apply_button_label,
	NULL);
xv_set (addmod_reset_button_obj,
	PANEL_LABEL_STRING, db->modify_reset_button_label,
	NULL);
xv_set (addmod_help_button_obj,
	PANEL_NOTIFY_PROC, mod_help_notify,
	XV_SHOW, TRUE,
	NULL);
xv_set (addmod_panel,
	XV_HELP_DATA, "db_item:ModControls",
	NULL);

if (naming_service == NS_NIS)
	{
	label_str = db->view_popup_title;
	xv_set (addmod_apply_button_obj, XV_SHOW, FALSE, NULL);
	xv_set (addmod_reset_button_obj, XV_SHOW, FALSE, NULL);
	}
else
	{
	label_str = db->modify_popup_title;
	xv_set (addmod_apply_button_obj, XV_SHOW, TRUE, NULL);
	xv_set (addmod_reset_button_obj, XV_SHOW, TRUE, NULL);
	}

if (set_visible)
	xv_set (addmod_obj,
		XV_LABEL, label_str,
		XV_KEY_DATA, ADDMOD_IS_MODIFY, 1,
		FRAME_CMD_DEFAULT_PIN_STATE, FRAME_CMD_PIN_OUT,
		XV_SHOW, TRUE,
		NULL);
else
	xv_set (addmod_obj,
		XV_LABEL, label_str,
		XV_KEY_DATA, ADDMOD_IS_MODIFY, 1,
		FRAME_CMD_DEFAULT_PIN_STATE, FRAME_CMD_PIN_OUT,
		NULL);

xv_set (addmod_buttons_group_obj, GROUP_LAYOUT, TRUE, NULL);
}




void
set_add_defaults()
{
dbdef *		db;
field_def *	field_p;
choice_def *	choice_p;
int		n;
int		choice_index;

db = databases[current_database];

for (n = 0; n < db->num_db_fields;  n++)
	{
	field_p = &(db->field_def_array[n]);
	if (field_p->field_is_choice_item)
		{
		for (choice_index = 0; 
		     choice_index < field_p->num_choices;
		     choice_index++)
		    {
		    choice_p = &(field_p->choice_array[choice_index]);
		    if (choice_p->choice_is_default)
			{
			strcpy (olddatafield[n], choice_p->database_value);
			break;
			}
		    }
		}
	else
		olddatafield[n][0] = NULL;
	}
}





int
set_modify_values()
{
/*
 * When this routine is called, SelectedEntryPrimaryKey 
 * and SelectedEntryAltKey have been set for us.
 * We do the GET method to retrieve all data for this key value, and leave
 * that data in the olddatafield[] array. From there the data will be used
 * fill in items in the modify popup window.
 */

dbdef *		db;
int		status;
Xv_Notice	error_notice;
int		fieldnum;
Adm_arg *	admarg;


db = databases[current_database];

init_method_access();

if (naming_service == NS_NISPLUS)
	adm_args_puta (inargs, DB_DOMAIN_PAR, ADM_STRING,
		strlen (domain_host_name), domain_host_name);

adm_args_puta (inargs, PrimaryKeyParamName, ADM_STRING,
	strlen (SelectedEntryPrimaryKey), SelectedEntryPrimaryKey);

if (AltKeyFieldNum >= 0)
	adm_args_puta (inargs, AltKeyParamName, ADM_STRING,
		strlen (SelectedEntryAltKey), SelectedEntryAltKey);

xv_set (Dbmgr_Basewin->Basewin, FRAME_LEFT_FOOTER, BUSY_GENERIC, NULL);
set_frames_busy();

status = adm_perf_method (db->get_method, inargs, &outargs, &errors,
	ADM_CLASS, DB_CLASS,
	ADM_HOST, (naming_service == NS_ETC) ? domain_host_name : ADM_LOCALHOST,
	ADM_ENDOPTS);

set_frames_unbusy();
xv_set (Dbmgr_Basewin->Basewin, FRAME_LEFT_FOOTER, "", NULL);

if (status != ADM_SUCCESS)
	{
	display_method_errmsg(errors->message);
	adm_err_freeh (errors);
	adm_args_freeh (inargs);
	free_outargs();
	
	for (fieldnum = 0;  fieldnum < db->num_db_fields;  fieldnum++)
		olddatafield[fieldnum][0] = NULL;

	return 1;
	}

adm_err_freeh (errors);
adm_args_freeh (inargs);

status = adm_args_geta (outargs, DB_SRCH_RES_PAR, ADM_STRING, &admarg);
if (status != ADM_SUCCESS)
	abort();
if (strcmp (admarg->valuep, DB_VAL_SRCH_NOTFOUND) == 0)
	{
	display_method_errmsg(DBMGR_ERR_OTHERMOD_TXT);
	free_outargs();
	
	for (fieldnum = 0;  fieldnum < db->num_db_fields;  fieldnum++)
		olddatafield[fieldnum][0] = NULL;

	return 1;
	}

get_data_from_outargs(ALL_FIELDS);

free_outargs();
return 0;
}





void
do_db_remove()
{
dbdef *		db;
Xv_Notice	error_notice;
int		status;
int		selected_row;


db = databases[current_database];


/* What we should do here is a GET on the entry and a comparison
 * of displayed fields gotten with displayed fields in datap. For now
 * we just remove the entry and hope it wasn't change behind this
 * user's back.
 */

init_method_access();

if (naming_service == NS_NISPLUS)
	adm_args_puta (inargs, DB_DOMAIN_PAR, ADM_STRING,
		strlen (domain_host_name), domain_host_name);

adm_args_puta (inargs, PrimaryKeyParamName, ADM_STRING,
	strlen (SelectedEntryPrimaryKey), SelectedEntryPrimaryKey);
if (AltKeyFieldNum >= 0)
	adm_args_puta (inargs, AltKeyParamName, ADM_STRING,
		strlen (SelectedEntryAltKey), SelectedEntryAltKey);

set_frames_busy();

status = adm_perf_method (db->remove_method, inargs, &outargs, &errors,
	ADM_CLASS, DB_CLASS,
	ADM_HOST, (naming_service == NS_ETC) ? domain_host_name : ADM_LOCALHOST,
	ADM_ENDOPTS);

set_frames_unbusy();

if (status != ADM_SUCCESS)
	{
	display_method_errmsg(errors->message);
	adm_err_freeh (errors);
	adm_args_freeh (inargs);
	free_outargs();
	return;
	}

adm_err_freeh (errors);
adm_args_freeh (inargs);
free_outargs();

/* Save the old selected row number */
selected_row = (int) xv_get (Dbmgr_Basewin->DbContentsList,
	PANEL_LIST_FIRST_SELECTED);

/*
 * Re-load the database to remove the deleted item and to catch any other
 * changes that happened in the mean time.
 */
load_database();

redisplay_database();

/*
 * Select the same row number that the user had before. This will usually
 * be the row that followed the deleted row, unless the database was
 * changed behind this user's back.
 * Note that the database will usually have one fewer entries now, 
 * so if the user was positioned on the last row, we need to back
 * up one.
 * Also note that the database could now be empty if the user just
 * deleted the last row.
 */
if (selected_row >= HowManyEntries)
	selected_row = HowManyEntries - 1;

if (HowManyEntries > 0)
	{
	xv_set (Dbmgr_Basewin->DbContentsList,
		PANEL_LIST_SELECT, selected_row, TRUE,
		NULL);

	strcpy (SelectedEntryPrimaryKey, 
		datap[selected_row].disp_field[PrimaryKeyFieldNum]);
	if (AltKeyFieldNum >= 0)
	    strcpy (SelectedEntryAltKey,
		datap[selected_row].disp_field[AltKeyFieldNum]);
	}
}





/*
 * Wildcard matching routine by Karl Heuer.  Public Domain.
 *
 * Test whether string s is matched by pattern p.
 * Supports "?", "*", "[", each of which may be escaped with "\";
 * Character classes may use "!" for negation and "-" for range.
 * Not yet supported: internationalization; "\" inside brackets.
 */

#define YES	1
#define	NO	0

int
wildmatch(char *s, char *p)
{
    char c;

    while ((c = *p++) != '\0') {	/* While there's still string */
	if (c == '?') {
	    if (*s++ == '\0') return (NO);
					/* Else ok so far: loop again */

	} else if (c == '[') {		/* Start of choice */
	    int wantit = YES;
	    int seenit = NO;
	    if (*p == '!') {
		wantit = NO;
		++p;
	    }
	    c = *p++;
	    do {
		if (c == '\0') return (NO);
		if (*p == '-' && p[1] != '\0') {
		    if (*s >= c && *s <= p[1]) seenit = YES;
		    p += 2;
		} else {
		    if (c == *s) seenit = YES;
		}
	    } while ((c = *p++) != ']');
	    if (wantit != seenit) return (NO);
	    ++s;

	} else if (c == '*') {			/* Wildcard */
	    if (*p == '\0') return (YES); 	/* optimize common case */
	    do {
		if (wildmatch(s, p)) return (YES);
	    } while (*s++ != '\0');
	    return (NO);

	} else if (c == '\\') {
	    if (*p == '\0' || *p++ != *s++) return (NO);
	} else {
	    if (c != *s++) return (NO);
	}
    }
    return (*s == '\0');
}





void
helpopen(item, doc_name_and_page)
	Panel_item	item;
	char		*doc_name_and_page;
{
Xv_Notice	error_notice;
int		unique_id;
int		command_return_code;
int		notice_return_code;
int		charsused;
int		charsread;
char		command_string[MAXPATHLEN + 1];
char		wrapped_command_string[MAXPATHLEN + 129];
char		errmsg_string[MAXPATHLEN + 1];
char		errmsg_details[(4*MAXPATHLEN) +1];
char		errmsg_filename[MAXPATHLEN];
FILE		*errmsg_stream;
Display		*dpy = NULL;
static int      help_env_initialized = 0;
char		*newenviron = NULL;

#define COMMAND "helpopen"

#ifndef MAYBE_ENVBUG
/*
 * For now set our environment every time even though this is
 * inefficient, since it appears our environment is getting
 * overwritten somehow.
 *
 * To test without this, compile with -DMAYBE_ENVBUG=0 on the
 * command line.  If it works okay, then this code can be deleted.  
 */
#define MAYBE_ENVBUG 1
#endif
#if (MAYBE_ENVBUG)
	{
#else
if (help_env_initialized == 0) {
#endif

	char	*adm_lpath = NULL;
	char	*lc_messages = NULL;
	Display	*dpy = NULL;
	char	*newdisplayvar = NULL;
	char	*newlangvar = NULL;
	char	*oldhelppathvar = NULL;
	char	*newhelppathvar = NULL;

	if (getenv("DISPLAY") == NULL) {
		/*
		 * If DISPLAY is not sent in our environment, 
		 * set it before forking.
		 */
		dpy = (Display *) xv_get (Dbmgr_Basewin->Basewin, XV_DISPLAY);
		newdisplayvar = (char *)malloc(strlen(dpy->display_name) + 10);
		sprintf(newdisplayvar, "DISPLAY=%s", dpy->display_name);
		putenv(newdisplayvar);
		}

	if ((adm_lpath = getenv("ADM_LPATH")) == NULL ) {
		adm_lpath = "/usr/snadm/classes/locale";
		}

	if ((lc_messages = getenv("LC_MESSAGES")) == NULL ) {
		if ((lc_messages = getenv("LANG")) == NULL ) {
			lc_messages = "C";
			}
		}

	if ((oldhelppathvar = getenv("HELPPATH")) != NULL) {
		newhelppathvar = (char *)malloc(strlen(oldhelppathvar)
		    + strlen(adm_lpath) + strlen(lc_messages) + 20);
		sprintf(newhelppathvar, "HELPPATH=%s/%s/help:%s", 
		    adm_lpath, lc_messages, oldhelppathvar);
		putenv(newhelppathvar);
	} else {
		newhelppathvar = (char *)malloc(strlen(adm_lpath)
		    + strlen(lc_messages) + 20);
		sprintf(newhelppathvar, "HELPPATH=%s/%s/help", 
		    adm_lpath, lc_messages);
		putenv(newhelppathvar);
		}

	help_env_initialized = 1;
}

unique_id = getpid();
sprintf(errmsg_filename,
    "/tmp/database.hh.msgs.%d", unique_id);
sprintf(command_string, "%s \"%s\"",
    COMMAND, doc_name_and_page);
sprintf(wrapped_command_string, "(%s) >%s 2>&1",
    command_string, errmsg_filename);

command_return_code = system(wrapped_command_string);

if (command_return_code == 0) {
	sprintf(errmsg_string, NO_ERROR);
	sprintf(errmsg_details, NO_ERROR_DETAILS);
} else if (command_return_code == -1) {
	sprintf(errmsg_string, SYSTEM_ERROR, COMMAND);
	sprintf(errmsg_details, SYSTEM_ERROR_REASON, 
	    command_string, strerror(errno));
} else if (command_return_code == 127) {
	sprintf(errmsg_string, SYSTEM_ERROR, COMMAND);
	sprintf(errmsg_details, SYSTEM_ERROR_GENERIC);
} else if ((command_return_code > 0) && (command_return_code < 256)) {
	sprintf(errmsg_string, COMMAND_SIGNAL, COMMAND);
	sprintf(errmsg_details, COMMAND_SIGNAL_REASON,
	    command_string, command_return_code);
} else if (command_return_code >= 256) {
	sprintf(errmsg_string, COMMAND_ERROR,
	    COMMAND, (command_return_code >>8));
	sprintf(errmsg_details, COMMAND_ERROR_DETAILS, command_string);
	charsused = strlen(errmsg_details);
	sleep(2);	/* let command complete and close errmsg file */
	/* not sure above is right amount of time, or is needed at all */
	if ((errmsg_stream = fopen(errmsg_filename, "r")) != NULL) {
		charsread = fread((errmsg_details + charsused),
		    sizeof(*errmsg_details), 
		    ((sizeof(errmsg_details) - charsused) - 1),
		    errmsg_stream);
		charsused += charsread;
		errmsg_details[charsused] = '\0';
		fclose(errmsg_stream);
	} else {
		sprintf((errmsg_details + charsused), NO_ERROR_DETAILS);
	}
} else {
	sprintf(errmsg_string, UNKNOWN_ERROR, COMMAND);
	sprintf(errmsg_details, UNKNOWN_ERROR_REASON,
	    command_string, command_return_code); 
}

if (command_return_code == 0) {
	return;
} else {
	error_notice = xv_create (Dbmgr_Basewin->Basewin, NOTICE,
	    NOTICE_MESSAGE_STRINGS, 
		errmsg_string,
		ERRMSG_DETAIL_QUERY,
		NULL,
	    NOTICE_BUTTON,      ERRMSG_DETAIL_NO, 	0,	/* default */
	    NOTICE_BUTTON,	ERRMSG_DETAIL_YES,	1,
	    NOTICE_STATUS,	&notice_return_code,
	    XV_SHOW,		TRUE,
	    NULL);
	xv_destroy_safe (error_notice);
}

if (notice_return_code == 1)  {
	error_notice = xv_create (Dbmgr_Basewin->Basewin, NOTICE,
	    NOTICE_MESSAGE_STRINGS, 
		errmsg_details,
		NULL,
	    NOTICE_BUTTON_YES,	ACK_STRING,
	    XV_SHOW,               TRUE,
	    NULL);
	xv_destroy_safe (error_notice);
}

return;
}





typedef struct {
	char * trace;
	char * text;
	} split_errmsg;



split_errmsg
filter_errmsg(char * const original_message)
{
	char * working_pointer;
	int working_counter;
	int msglen;
	char * last_pointer;
	enum {SEARCHFOR_WHITESPACE_OR_COLON,
	    SEARCHFOR_NON_WHITESPACE} forward_state;
	enum {SEARCHFOR_WHITESPACE,
	    SEARCHFOR_COLON} backward_state;
	static char emptystring[] = "";
	split_errmsg result = {emptystring, emptystring};

	/* detect and handle degenerate call */
	if ((original_message == NULL) || (strlen(original_message) == 0))
		return(result);

	/* initialize */
	working_pointer = original_message;
	msglen = strlen(original_message);
	last_pointer = original_message + msglen;
	forward_state = SEARCHFOR_WHITESPACE_OR_COLON;
	backward_state = SEARCHFOR_WHITESPACE;

	/* clear trailing line feed if any */
	if (*last_pointer == '\n')
		*last_pointer == '\0';

	/* search forward to first whitespace (except following colon) */
	/* may search all the way to end of string if no whitespace found */
	for (working_counter = 0; working_counter < msglen;
	    ++working_counter, ++working_pointer) {
		if (forward_state == SEARCHFOR_WHITESPACE_OR_COLON) {
			if (isspace(*working_pointer))
				break;
			if (*working_pointer == ':')
				forward_state = SEARCHFOR_NON_WHITESPACE;
		} else if (forward_state == SEARCHFOR_NON_WHITESPACE) {
			if (!isspace(*working_pointer))
				forward_state = SEARCHFOR_WHITESPACE_OR_COLON;
		}
	}
	/* back up to previous colon-whitespace */
	/* may back up clear to beginning of string if no colon encountered */
	if (working_counter < msglen)
		for (; working_counter >= 0; 
		    --working_counter, --working_pointer) {
			if (backward_state == SEARCHFOR_WHITESPACE) {
				if (isspace(*working_pointer))
					backward_state = SEARCHFOR_COLON;
			} else if (backward_state == SEARCHFOR_COLON) {
				if (*working_pointer == ':')
					break;
				if (!isspace(*working_pointer))
					backward_state = SEARCHFOR_WHITESPACE;
			}
		}
	/* if we have a trace part, frame it */
	if (working_counter > 0) {
		/* zip out the colon */
		*working_pointer = '\0';
		result.trace = original_message;
	}
	/* find beginning of real text */
	for (++working_pointer, ++working_counter ; working_counter < msglen;
	    ++working_counter, ++working_pointer) {
		if (!isspace(*working_pointer))
			break;
	}
	/* allow for empty text part */
	if (working_counter < msglen)
		result.text = working_pointer;
	return(result);
}





void
display_method_errmsg(char * const errmsg)
{
	split_errmsg	after;
	Xv_Notice	error_notice;
	int		notice_return_code;

	after = filter_errmsg(errmsg);

	if ((after.trace == NULL) || (strlen(after.trace) == 0)) {
		error_notice = xv_create (Dbmgr_Basewin->Basewin, NOTICE,
		    NOTICE_MESSAGE_STRINGS, 
			METHODFAIL_1,
			METHODFAIL_2,
			after.text,
			NULL,
		    NOTICE_BUTTON_YES,     ACK_STRING,
		    XV_SHOW,               TRUE,
		    NULL);
		xv_destroy_safe (error_notice);
	} else if ((after.trace != NULL) && (strlen(after.trace) != 0)) {
		error_notice = xv_create (Dbmgr_Basewin->Basewin, NOTICE,
		    NOTICE_MESSAGE_STRINGS, 
			METHODFAIL_1,
			METHODFAIL_2,
			after.text,
			ERRMSG_DETAIL_QUERY,
			NULL,
		    NOTICE_BUTTON,      ERRMSG_DETAIL_NO, 	0, /* default */
		    NOTICE_BUTTON,	ERRMSG_DETAIL_YES,	1,
		    NOTICE_STATUS,	&notice_return_code,
		    XV_SHOW,		TRUE,
		    NULL);
		xv_destroy_safe (error_notice);
		if (notice_return_code == 1)  {
			error_notice = xv_create (Dbmgr_Basewin->Basewin, 
					NOTICE,
			    NOTICE_MESSAGE_STRINGS, 
				METHODFAIL_1,
				METHODFAIL_2,
				ERRMSG_TRACE_HEADER,
				after.trace,
				ERRMSG_TEXT_HEADER,
				after.text,
				NULL,
			    NOTICE_BUTTON_YES,	ACK_STRING,
			    XV_SHOW,		TRUE,
			    NULL);
			xv_destroy_safe (error_notice);
		}
	}
	return;
}
