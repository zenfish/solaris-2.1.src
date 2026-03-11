#ident "@(#)attach.c	1.59 31 Jul 1992 Copyright 1987-1991 Sun Microsystems, Inc."

/*
 *  Copyright (c) 1987-1991 Sun Microsystems, Inc.
 *  All Rights Reserved.
 *
 *  Sun considers its source code as an unpublished, proprietary
 *  trade secret, and it is available only under strict license
 *  provisions.  This copyright notice is placed here only to protect
 *  Sun in the event the source is deemed a published work.  Dissassembly,
 *  decompilation, or other means of reducing the object code to human
 *  readable form is prohibited by the license agreement under which
 *  this code is provided to the user or company in possession of this
 *  copy.
 *
 *  RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the
 *  Government is subject to restrictions as set forth in subparagraph
 *  (c)(1)(ii) of the Rights in Technical Data and Computer Software
 *  clause at DFARS 52.227-7013 and in similar clauses in the FAR and
 *  NASA FAR Supplement.
 */ 

#include <stdio.h>
#include <string.h>
#include <fcntl.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/mman.h>
#include <memory.h>

#include "folder.h"
#include "msg.h"
#include "attach.h"
#include "misc.h"
#include "ck_strings.h"
#include "bool.h"

#define DEBUG_FLAG mt_debugging
extern DEBUG_FLAG;
#include "debug.h"

#define	AT_RFC_FIELD(fno)	At_fields[fno].at_rfc
#define	AT_SUN_FIELD(fno)	At_fields[fno].at_sun
#define	AT_GEN_FIELD(fno)	At_fields[fno].at_generic
#define	NO_VALUE		""

struct at_fields {
	char	*at_sun;		/* Beta Version header fields	*/
	char	*at_rfc;		/* RFC header fields		*/
	char	*at_generic;		/* Generic Mail header fields	*/
};

struct at_fields At_fields[] =
{
  { "X-Sun-Data-Type",	    "Content-Type",		"X-Data-Type"	},
  { "X-Sun-Data-Name",	    "Content-Description",	"X-Data-Name"	},
  { "X-Sun-Encoding-Info",  "Content-Transfer-Encoding","X-Encoding-Info" },
  { "X-Sun-Content-Length", NO_VALUE, 			"X-Content-Length" },
  { "X-Sun-Content-Lines",  NO_VALUE,			"X-Content-Lines" },
  { "X-Sun-Data-Description", NO_VALUE,			"X-Data-Description" },
  { "X-Sun-Data-File",	    NO_VALUE,			NO_VALUE	},
  { "X-Sun-Reference-File", NO_VALUE,			NO_VALUE	},
  { "X-Sun-Text-Type",	    NO_VALUE,			"X-Text-Type"	},
  { NO_VALUE,		    "Mnemonic-Intro",		NO_VALUE	},
  { NULL,		    NULL,			NULL		},
};

#ifdef	RFC_MIME

char	*At_parameters[] =
{
	"charset",
	"boundary",
	"conversions",
	NULL,
};

char	DO_7_BIT[] = "7bit";	/* 7-bit - no encoding */
char	DO_8_BIT[] = "8bit";	/* 8-bit - no encoding */
char	DO_BINARY[] = "binary";	/* binary - no encoding */

#endif	RFC_MIME

char	At_marker[12]	= "----------\n";

#define	ATTACHMENT_DASH_LEN	(sizeof(At_marker)-1)

/* Macro to determine if it is RFC-MIME multipart format */
#define	is_multipart(at)	(at->at_msg && (at->at_msg->mo_attachment == MSG_MULTIPART))

extern char *dgettext();

/* Use in at_ftype when attachment is being destroyed */
#define	DATA_TMP_FILE  	0	/* always unlink file */
#define	DATA_FILE      	1	/* never unlink file even if marked deleted */
#define	DATA_EXT_FILE	2	/* unlink file if marked deleted */
#define	DATA_REF_FILE  	3	/* never unlink file */

#define	S_CONTENT_LEN	0x1	/* save/submit with content-length field */
#define	S_LINE_COUNT	0x2	/* save/submit with line-count field */
#define	S_DONT_ADD_LF	0x4	/* not to add LF if not terminated by LF */

static void at_delete();
static void at_undelete();
static char *at_init();
static char *at_parse();
static char *at_header();
static struct attach *at_first();
static struct attach *at_next();
static int at_read();
static int at_modified();
static int at_copy();
static int at_save();
static int at_set();
static void * at_get();
static struct attach *at_create();
static struct attach *at_dup();
static int at_destroy();
static int at_read_attachment();
static void at_free_attachment();
static void at_destroy_file();
static int at_decode();
static int at_enumerate();
static void at_rfc2sun();
static void at_sun2rfc();
static void at_set_headers();

extern char *findheader();
extern char *findchar();
extern char *findend_of_field();
extern void *malloc();
extern struct header_obj *header_set_string();
extern struct header_obj *header_set();
extern struct header_obj *header_dup();
extern struct header_obj *header_delete();
extern struct header_obj *header_add();
static void mark_msg_modified();
static char *check_encode();
static char *getheader();
static void deleteheader();
static void replaceheader();
extern char *header_name();
extern int uuencode();
extern int uudecode();
extern char DO_UUENCODE[];
#ifdef	RFC_MIME
extern int b64encode();
extern int b64decode();
extern int qpencode();
extern int qpdecode();
extern char DO_BASE64[];
extern char DO_QUOTED_PRINTABLE[];
#endif	RFC_MIME

struct __attach_methods attach_methods = {
	at_init,
	at_parse,
	at_read,
	at_first,
	at_next,
	at_copy,
	at_modified,
	at_save,
	at_create,
	at_dup,
	at_set,
	at_get,
	at_destroy,
	at_decode,
	at_enumerate,
};

static struct attach *
at_create ()
{
	struct attach *at;

	at = (struct attach *) ck_malloc (sizeof(struct attach));
	if (at == NULL)
		return (NULL);

	memset ((char *) at, '\0', sizeof (*at));
	at->at_style = AT_UNKNOWN;

	DP(("at_create()=%x\n", at));

	return (at);
}

static struct attach *
at_dup (at)
struct attach *at;
{
	int len;
	char *buf;
	struct stat statbuf;
	struct attach *newat;

	/* disallow to duplicate a deleted attachment */
	if (at->at_deleted)
		return (NULL);

	newat = (struct attach *) ck_malloc (sizeof(struct attach));
	memset ((char *) newat, 0, sizeof(struct attach));
	DP(("at_dup: from at=%#x, to newat=%#x\n", at, newat));

	/* copy the headers, type, name, encoding information, and data */
	newat->at_hdr = header_dup (at->at_hdr);
	co_methods.co_copy (&newat->at_ctype, &at->at_ctype);
	newat->at_dtype = ck_strdup (at->at_dtype);
	newat->at_name = ck_strdup (at->at_name);
	newat->at_encode = ck_strdup (at->at_encode);
	newat->at_decode = ck_strdup (at->at_decode);
	newat->at_executable = at->at_executable;
	newat->at_style = at->at_style;

	DP(("at_dup: get from memory, encode_info='%s', decode_info='%s'\n",
		at->at_encode ? at->at_encode : "<null>", 
		at->at_decode ? at->at_decode : "<null>"));

	/* get the data from memory if data is not externalized and the file
	 * has not be changed.
	 */
	if ((!at_is_modified(at, &len) || (at->at_file == NULL)) && (len != 0))
	{
		DP(("at_dup: copy from at_buffer len=%d, file=%s\n",
			len, at->at_file ? at->at_file : "<null>"));

		/* the data from memory is usable, copy from memory */
		if ((buf = ck_zmalloc (len)) == NULL)
		{
			at_destroy (newat);
			return (NULL);
		}
		bm_copy (buf, at->at_buffer);
		newat->at_buffer = bm_alloc (buf, len);
		newat->at_mtype = AT_MMAP;
	}
	else if (len != 0)
	{
		DP(("at_dup: get from file %s\n", 
			at->at_file ? at->at_file : "<null>"));

		/* file has been modified: copy raw data from file */
		if (at_read_attachment (at->at_file, newat) != 0)
		{
			at_destroy (newat);
			return (NULL);
		}
	}

	return (newat);
}

static void *
at_get (at, attr, arg)
struct attach *at;
Attach_attr attr;
void *arg;
{
	int	size;
	int	type;
	char	*buf;

	switch (attr)
	{
	case ATTACH_DATA_TYPE:
		/* Get the V3 DeskSet type */
		if (!is_multipart(at))
		{
			/* Body part is in V3 format: dtype (from at_set) or
			 * type (from existing msg)
			 */
			if (at->at_dtype)
				return ((void *) at->at_dtype);
			else
				return ((void *) at->at_type);
		}
		/* Convert the RFC-MIME type/subtype to V3 DeskSet type */
		if (at->at_dtype == NULL)
		{
			if (maillib_methods.ml_rfc2ds == NULL)
				return (NULL);
			maillib_methods.ml_rfc2ds(at->at_type, at->at_subtype,
						&at->at_dtype);
		}
		return ((void *) at->at_dtype);

	case ATTACH_DATA_CLASS:
		/* RFC-MIME type */
#ifdef	RFC_MIME
		if (at->at_type == NULL)
		{
			/* Given the deskset type, get RFC-MIME type */
			if (at->at_dtype != NULL)
			{
				maillib_methods.ml_ds2rfc(at->at_dtype,
					&at->at_type, &at->at_subtype);
			}
		}
#endif	RFC_MIME
		return ((void *) at->at_type);

	case ATTACH_DATA_SUBCLASS:
		/* RFC-MIME subtype */
#ifdef	RFC_MIME
		if (at->at_type == NULL)
		{
			/* Given the deskset type, get RFC-MIME subtype */
			if (at->at_dtype != NULL)
			{
				maillib_methods.ml_ds2rfc(at->at_dtype,
					&at->at_type, &at->at_subtype);
			}
		}
#endif	RFC_MIME
		return ((void *) at->at_subtype);

	case ATTACH_DATA_DESC:
		return ((void *) at->at_comment);

	case ATTACH_DATA_NAME:
		return ((void *) at->at_name);

	case ATTACH_DATA_FILE:
		if (at->at_ftype == DATA_FILE)
			return ((void *) at->at_file);
		else
			return ((void *) NULL);

	case ATTACH_DATA_TMP_FILE:
		if (at->at_ftype == DATA_TMP_FILE)
			return ((void *) at->at_file);
		else
			return ((void *) NULL);

	case ATTACH_DATA_EXT_FILE:
		if (at->at_ftype == DATA_EXT_FILE)
			return ((void *) at->at_file);
		else
			return ((void *) NULL);

	case ATTACH_DATA_REF_FILE:
		if (at->at_ftype == DATA_REF_FILE)
			return ((void *) at->at_file);
		else
			return ((void *) NULL);

	case ATTACH_ENCODE_INFO:
		return ((void *) at->at_encode);

	case ATTACH_CONTENT_LEN:
		/* external file has been modified, remmap the file */
		if (at->at_file && at->at_fromfile && at_is_modified(at, &size))
			mmap_at_file (at);
		return ((void *) bm_size(at->at_buffer));

	case ATTACH_BODY:
		if (at->at_buffer == NULL)
			return ((void *) NULL);
		/* external file has been modified, remmap the file */
		if (at->at_file && at->at_fromfile && at_is_modified(at, &size))
			mmap_at_file (at);
		if (at->at_buffer->bm_next != NULL)
		{
			/* put the buffers into a contiguous memory block */
			size = bm_size (at->at_buffer);
			buf = ck_zmalloc (size);
			bm_copy (buf, at->at_buffer);
			at_free_attachment (at);
			at->at_buffer = bm_alloc (buf, size);
			at->at_mtype = AT_MMAP;
			at->at_fromfile = 0;
		}
		return ((void *) at->at_buffer->bm_buffer);

	case ATTACH_HEADER:
		return ((void *) at_header (at, arg));

	case ATTACH_DELETED:
		return ((void *) at->at_deleted);

	case ATTACH_MODIFIED:
		return ((void *) at->at_modified);

	case ATTACH_CLIENT_DATA:
		return (at->at_client_data);

	case ATTACH_LINE_COUNT:
		return ((void *) at->at_lines);

	case ATTACH_MSG:
		return ((void *) at->at_msg);

	case ATTACH_FILE_TYPE:
		if (at->at_ftype == DATA_TMP_FILE)
			return ((void *) ATTACH_DATA_TMP_FILE);
		if (at->at_ftype == DATA_FILE)
			return ((void *) ATTACH_DATA_FILE);
		if (at->at_ftype == DATA_EXT_FILE)
			return ((void *) ATTACH_DATA_EXT_FILE);
		else
			return ((void *) ATTACH_DATA_REF_FILE);

	case ATTACH_EXECUTABLE:
		return ((void *) at->at_executable);

	case ATTACH_NUM_BYTES:
		/* A blank line between headers and contents is considered.
		 * ZZZ: this number is not very accurate.
		 */
		return ((void *) (header_length(at->at_hdr) + 1 +
			bm_size(at->at_buffer)));

	case ATTACH_IS_TEXT:
		if (at->at_dtype != NULL)
		{
			/* in V3 format, check deskset type */
			return ((void *) (strcasecmp(at->at_dtype,
						ATTACH_TEXT_TYPE) == 0));
		}
		else if (at->at_type == NULL) 
		{
			/* default to plain text */
			return ((void *) TRUE);
		}
		else
		{
			/* in RFC format, check type and subtype */
			if (strcasecmp(at->at_type, ATTACH_TEXT_TYPE) != 0)
				return ((void *) FALSE);

			/* default to text if subtype is missing */
			if (at->at_subtype == NULL)
				return ((void *) TRUE);

			return ((void *) (strcasecmp(at->at_subtype,
					ATTACH_PLAIN_SUBTYPE) == 0));
		}

	case ATTACH_IS_MULTIPART:
		type = msg_type(at->at_type ? at->at_type : at->at_dtype);
		return ((void *)((type == MSG_MULTIPART) ||
				 (type == MSG_ATTACHMENT)));

	case ATTACH_IS_MESSAGE:
		/* A message includes ordinary 822 message and
		 * Multipart/Attachment message.
		 */
		type = msg_type(at->at_type ? at->at_type : at->at_dtype);
		return ((void *)
			(type == MSG_MULTIPART || type == MSG_ATTACHMENT ||
			(at->at_type &&
			 strcasecmp(at->at_type, ATTACH_MESSAGE_TYPE) == 0) ||
			(at->at_dtype &&
			 strcasecmp(at->at_dtype, "sun-deskset-message")==0) ||
			(at->at_dtype &&
			 strcasecmp(at->at_dtype, "mail-message") == 0)));

	default:
		return (NULL);
	}
}

static void
mark_msg_modified(at)
struct attach *at;
{
	struct msg *m;
	struct folder_obj *fo;

	if (m = at->at_msg)
	{
		m->mo_modified = 1;
		if (fo = m->mo_folder)
			fo->fo_changed = 1;
	}
}

static void
set_attach_buf (at, type, bm)
struct attach *at;
int type;
struct buffer_map *bm;
{
	at_free_attachment (at);
	at->at_buffer = bm;
	at->at_mtype = type;
}

static
at_set (at, attr, arg1, arg2)
struct attach *at;
Attach_attr attr;
char *arg1;
char *arg2;
{
	int	type;
	register char *name = NULL;

	switch (attr)
	{
	case ATTACH_DATA_TYPE:
		/* This is a deskset data type, not RFC type.  But it will be
		 * mapped to RFC type/subtype in at_get() or at_save() depend.
		 * on if it is V3 or RFC format.
		 */
		if (at->at_dtype)
			ck_free (at->at_dtype);
		at->at_dtype = ck_strdup (arg1);
		if (at->at_type)
		{
			ck_free (at->at_type);
			at->at_type = NULL;
		}
		if (at->at_subtype)
		{
			ck_free (at->at_subtype);
			at->at_subtype = NULL;
		}
		break;

	case ATTACH_DATA_CLASS:
		/* Delay the header setting until at_save() because we
		 * have to support V3 and RFC formats and we are not sure
		 * what the proper header is.
		 */
		if (at->at_type)
			ck_free (at->at_type);
		at->at_type = ck_strdup (arg1);
		break;

	case ATTACH_DATA_SUBCLASS:
		/* Delay the header setting until at_save() because we
		 * have to support V3 and RFC formats and we are not sure
		 * what the proper header is.
		 */
		if (at->at_subtype)
			ck_free (at->at_subtype);
		at->at_subtype = ck_strdup (arg1);
		break;

	case ATTACH_DATA_PARAM:
		co_methods.co_set(&at->at_ctype, arg1, arg2);
		break;

	case ATTACH_DATA_DESC:
		/* Delay the header setting until at_save() because we
		 * have to support V3 and RFC formats and we are not sure
		 * what the proper header is.
		 */
		if (at->at_comment)
			ck_free (at->at_comment);
		at->at_comment = ck_strdup (arg1);
		break;

	case ATTACH_DATA_NAME:
		/* Delay the header setting until at_save() because we
		 * have to support V3 and RFC formats and we are not sure
		 * what the proper header is.
		 */
		if (at->at_name)
			ck_free (at->at_name);
		at->at_name = ck_strdup (arg1);
		break;

	case ATTACH_DATA_FILE:
		/* no attachment header is set; this is for submission,
		 * forwarding or add new attachment from file to existing msg
		 */
		type = DATA_FILE;
		goto Read_File;

	case ATTACH_DATA_TMP_FILE:
		/* no attachment header is set; this is for submission only */
		type = DATA_TMP_FILE;
Read_File:	ck_free (at->at_file);
		at->at_file = NULL;
		at->at_ftype = type;
		if (at_read_attachment((char *) arg1, at))
			return (-1);
		/* if it is a tmp file, remove it */
		if (type == DATA_TMP_FILE)
			unlink ((char *) arg1);
		break;

	case ATTACH_DATA_EXT_FILE:
		/* attachment header is set; add ext. file to existing msg */
		name = header_name (at, AT_DATA_FILE);
		type = DATA_EXT_FILE;
		goto Set_File;

	case ATTACH_DATA_REF_FILE:
		/* attachment header is set; this is for submission only.
		 * Reference file does not need any data, just send the link
		 */
		name = header_name (at, AT_REF_FILE);
		type = DATA_REF_FILE;
Set_File:	ck_free (at->at_file);
		at->at_file = ck_strdup (arg1);
		at->at_ftype = type;
		at_free_attachment (at);
		break;

	case ATTACH_ENCODE_INFO:
		if ((char *) arg1 == NULL)
		{
			/* special case to reset runtime encoding info */
			ck_free (at->at_decode);
			at->at_decode = NULL;
		}
		else if (at->at_decode == NULL)
			at->at_decode = ck_strdup ((char *)arg1);
		else
		{
			/* normal operation is to append encoding info */
			at->at_decode = (char *) realloc (at->at_decode,
						 strlen(at->at_decode) +
						 strlen((char *)arg1) + 3);
			strcat (at->at_decode, ", ");
			strcat (at->at_decode, (char *)arg1);
		}
		break;

	case ATTACH_CONTENT_LEN:
		/* Note, make sure that attachment body must be set before
		 * setting content-length.  This assumes the data is in
		 * a single contiguous memory.
		 */
		if (at->at_buffer == NULL)
			return (-1);
		at->at_buffer->bm_size = (int) arg1;
		break;

	/* Note, make sure that content-length must be set after setting the
	 * attachment body.  This assumes the data is in a single contiguous
	 * memory.  This attribute is provided for backward compatibility.
	 */
	case ATTACH_BODY:
		type = AT_USER;
		goto Set_Body;

	case ATTACH_MALLOC_BODY:
		type = AT_MALLOC;
		goto Set_Body;

	case ATTACH_MMAP_BODY:
		type = AT_MMAP;
Set_Body:	at_free_attachment (at);
		at->at_buffer = bm_alloc ((char *) arg1, 0);
		at->at_mtype = type;
		ck_free (at->at_encode);
		at->at_encode = NULL;
		at->at_fromfile = 0;
		/* obsolete the original data */
		bm_free (at->at_odata, NULL);
		at->at_odata = NULL;
		mark_msg_modified(at);
		break;

	case ATTACH_HEADER:
		name = arg1;
		arg1 = arg2;
		break;

	case ATTACH_DELETED:
		/* this attribute should not be used in submission */
		mark_msg_modified(at);
		at->at_deleted = (int) arg1;
		break;

	case ATTACH_MODIFIED:
		mark_msg_modified(at);
		break;

	case ATTACH_CLIENT_DATA:
		at->at_client_data = (void *) arg1;
		break;

	case ATTACH_LINE_COUNT:
		at->at_lines = (int) arg1;
		break;

	case ATTACH_MSG:
		at->at_msg = (struct msg *) arg1;
		break;

	/* Note, no need to set content-length after setting this block
	 * buffer body.  These attributes are for external use because they
	 * obsolete the original data.  set_attach_buf() is for internal use.
	 */
	case ATTACH_BODY_BUF:
		type = AT_USER;
		goto Set_Buffer;

	case ATTACH_MALLOC_BUF:
		type = AT_MALLOC;
		goto Set_Buffer;

	case ATTACH_MMAP_BUF:
		type = AT_MMAP;
Set_Buffer:	set_attach_buf (at, type, (struct buffer_map *) arg1);
		at->at_fromfile = 0;
		/* obsolete the original data */
		bm_free (at->at_odata, NULL);
		at->at_odata = NULL;
		mark_msg_modified (at);
		break;

	case ATTACH_EXECUTABLE:
		at->at_executable = (int)arg1 ? 1 : 0;
		break;

	default:
		return (-1);
	}

	if (name != NULL)
	{
		if (header_set (&at->at_hdr, name, arg1) == NULL)
			return (-1);
		mark_msg_modified(at);
	}

	return (0);
}


static struct attach *
at_first (msg)
struct msg *msg;
{
	if (msg == NULL)
		return (NULL);
	return (msg->mo_first_at);
}

static struct attach *
at_next (at)
struct attach *at;
{
	if (at == NULL)
		return (NULL);
	return (at->at_next);
}

static char *
at_header(at, name)
struct attach *at;
char *name;
{
	char	*v;
	struct header_obj *p_hdr;

	p_hdr = at->at_hdr;
	while (p_hdr)
	{
		header_find(p_hdr->hdr_start, p_hdr->hdr_end, name, &v, 0);
		if (v) return (v);

		p_hdr = p_hdr->hdr_next;
	}

	return (NULL);
}

static int
get_counts (at, buf, eoh, bufend)
struct attach *at;
char *buf;
char *eoh;
char *bufend;
{
	char *length;
	char *lines;
	register int len;
	register char *eob;
	register int nlines;

	/* Get the content-length */
	length = getheader (AT_LEN, buf, eoh);
	if (length == NULL)
		len = -1;
	else
	{
		len = atoi (length);
		ck_free (length);

		eob = eoh + 1 + len;
#ifdef	RFC_MIME
		/* There is an extra LF before the RFC-MIME boundary marker */
		if (is_multipart(at))
			++eob;
#endif	RFC_MIME

		/* check if content-length is good */
		if (((eob == bufend) && (*eob == '\n')) || ((eob <= bufend) &&
		     at_is_boundary(at, eob)))
			bufend = eob;
		else
			len = -1;
	}

#ifdef	RFC_MIME
	if (is_multipart(at))
	{
		/* if byte count is absent or no good, use magic cookie */
		if (len != -1)
			return (len);
	}
	else
#endif	RFC_MIME
	{
		/* Get the line-count */
		lines = getheader (AT_LINES, buf, eoh);
		if (lines == NULL)
		{
			/* Line-count is missing here */

			/* Content-length is incorrect or missing too!  */
			if (len == -1)
				goto RECOVERY;

			/* use the content-length to calculate the line-count */
			at->at_lines = count_lines (eoh+1, len);
			mark_msg_modified (at);
		}
		else
		{
			/* Line-count exists */

			at->at_lines = nlines = atoi (lines);
			ck_free (lines);

			if (len == -1)
			{
				/* Content-length is missing or incorrect, use
				 * line-count to calculate it.  ZZZ: it
				 * doesn't work if the the content is binary.
				 */
				buf = eoh;
				while ((++buf < bufend) && (--nlines >= 0))
				{
					buf = findchar ('\n', buf, bufend);
				}

				if ((nlines <= 0) && ((*buf == '\n') ||
				     at_is_boundary(at, buf)))
				{
					/* Line-count is correct */
					len = buf - eoh - 1;
				}
				else
				{
					/* Line-count is wrong! */
					goto RECOVERY;
				}
				mark_msg_modified (at);
			}

			/* ZZZ: if content-length is correct, we assume that the
			 * line-count is also correct.  We make this assumption
			 * to save time to validate the line-count.
			 */
		}
		return (len);
	}

RECOVERY:
	nlines = 0;
	buf = eoh;
	while (++buf < bufend)
	{
		if ((*buf == '-') && (at_is_boundary (at, buf)))
			break;
		buf = findchar ( '\n', buf, bufend );
		nlines++;
	}
	if (buf > bufend)
		buf = bufend;

#ifdef	RFC_MIME
	/* Exclude the blank line before the boundary marker. */
	if (is_multipart(at))
	{
		len = buf - eoh - 2;
		at->at_lines = --nlines;
	}
	else
#endif	RFC_MIME
	{
		len = buf - eoh - 1;
		at->at_lines = nlines;
	}
	mark_msg_modified (at);
	return (len);
}

static int
mmap_at_file (at)
struct attach *at;
{
	void	*buf;
	int	length;
	struct buffer_map *bm;

	buf = ck_mmap (at->at_file, &length);
	if (buf == NULL)
		return (-1);

	bm = bm_alloc (buf, length);
	set_attach_buf (at, AT_MMAP, bm);
	at->at_fromfile = 1;
	return (0);
}

static char *
at_init (at, buf, bufend)
struct attach *at;
char *buf;
char *bufend;
{
	char	*bufstart;

	DP(("at_init(at=%x)\n", at));

	/* Skip until the boundary marker */
	while (buf < bufend)
	{
		bufstart = findchar ( '\n', buf, bufend ) + 1;
		if ((*buf == '-') && at_is_boundary(at, buf))
			break;
		buf = bufstart;
	}

	/* The boundary marker is not found; possibly corrupted. */
	if (buf >= bufend)
	{
		/* ZZZ: some data in this attachment was lost during the
		 * transmission; the next attachment may be affected (e.g.
		 * won't show up.)
		 */
		at->at_garbage = 1;
		return (buf);
	}
	/* The last optional boundary marker is not there: end of message */
	if (bufstart >= bufend)
	{
		at->at_garbage = 1;
		return (bufstart);
	}

	/* parse the headers excluding the boundary marker, and the body */
	return (at_parse (at, bufstart, bufend));
}

static char *
at_parse (at, bufstart, bufend)
struct attach *at;
char *bufstart;
char *bufend;
{
	int	len;
	char	*end;
	char	*buf;
	char	*type;
	struct stat statbuf;

	/* find the end of the headers section; the first header excludes
	 * the boundary marker.  Put all headers into a linked list.  All
	 * header strings end at LF.  We need to take a special case to
	 * detect if the header is empty.
	 */
	end = buf = bufstart;
	while ((end < bufend) && (*end != '\n'))
	{
		bufstart = end;
		end = findend_of_field(end, bufend);

		header_set_string (&at->at_hdr, bufstart, end);
	}

	/* if type is missing, it is defaulted to "text". */
	if ((type = getheader (AT_CONTENT_TYPE, buf, end)) == NULL)
		type = ck_strdup(ATTACH_TEXT_TYPE);

	co_methods.co_read (&at->at_ctype, type, type+strlen(type));
	ck_free (type);

	if (at->at_comment == NULL)
		at->at_comment = getheader (AT_COMMENT, buf, end);
	at->at_name = getheader (AT_LABEL, buf, end);
	at->at_encode = getheader (AT_ENCODING, buf, end);
	at->at_decode = NULL;

	if (at->at_file = findheader(AT_SUN_FIELD(AT_REF_FILE), buf, end))
	{
		/* reference data file is used; data is not stored in folder.
		 * ZZZ: it is not fully implemented.
		 */
		at->at_ftype = DATA_REF_FILE;
	}
	else if (at->at_file = findheader(AT_SUN_FIELD(AT_DATA_FILE), buf, end))
	{
		/* external data file is used; data is not stored in folder.
		 * file can be unlinked if the attachment is marked deleted
		 */
		at->at_ftype = DATA_EXT_FILE;
	}

	if ((at->at_file != NULL) && (stat(at->at_file, &statbuf) == 0))
	{
		/* contents were externally stored in file system */
		at->at_lines = 0;
		at->at_decode = at->at_encode;
		at->at_encode = NULL;
		mmap_at_file (at);
		at->at_mtype = AT_MMAP;
		at->at_odata = NULL;
		at->at_mod_time = statbuf.st_mtime;
		/* Bugid 1065651 */
		if ((len = get_counts (at, buf, end, bufend)) < 0)
			len = 0;
	}
	else
	{
		/* Get the content length and line count.  We also validate both
		 * values.  If they are both wrong or missing, it tries to do
		 * a simple error recovery.  The attachment body from folder
		 * starts after the newline
		 */
		len = get_counts (at, buf, end, bufend);
		if (len > 0)
		{
			at->at_buffer = bm_alloc (end + 1, len);
			/* cache the original data for save after decoding */
			at->at_odata = bm_alloc (end + 1, len);
		}
		at->at_mtype = AT_NONE;
		at->at_fromfile = 0;
	}

#ifdef	RFC_MIME
	if (is_multipart(at))
		at->at_style = AT_RFC;
	else
	{
		at->at_dtype = at->at_type;
		at->at_type = NULL;
		at->at_subtype = NULL;
		at->at_style = AT_SUN;
	}

	/* advance to next attachment; add an extra byte to include the blank
	 * line before the boundary marker.
	 */
	if (is_multipart(at))
		return (end + 2 + len);
#else
	at->at_dtype = at->at_type;
	at->at_type = NULL;
	at->at_subtype = NULL;
	at->at_style = AT_SUN;
#endif	RFC_MIME

	/* advance to next attachment */
	return (end + 1 + len);
}

static void
at_destroy_file(at)
struct attach *at;
{
	DP(("at_destroy_file(%x), at_next=%x\n", at, at->at_next));

	/* remove the file iff it is a temporary file, or it is externalized
	 * when the attachment is marked deleted or the msg is marked deleted
	 */
	if (at->at_file && ((at->at_ftype == DATA_TMP_FILE) ||
	    ((at->at_ftype == DATA_EXT_FILE) && (at->at_deleted ||
	     (at->at_msg && at->at_msg->mo_deleted)))))
	{
		unlink (at->at_file);
	}

	ck_free (at->at_file);	at->at_file = NULL;
}


static int
at_destroy (at)
struct attach *at;
{
	DP(("at_destroy(%x), at_next=%x\n", at, at->at_next));

	co_methods.co_destroy(&at->at_ctype);
	ck_free(at->at_dtype);		at->at_dtype = NULL;
	ck_free(at->at_name);		at->at_name = NULL;
	ck_free(at->at_encode);		at->at_encode = NULL;
	ck_free(at->at_decode);		at->at_decode = NULL;

	/* free up the attachment body part if it is mmapped or malloced */
	at_free_attachment (at);
	if (at->at_odata)
	{
		/* free up the cache */
		bm_free (at->at_odata, NULL);
		at->at_odata = NULL;
	}

	at_destroy_file(at);

	/* destroy the allocated headers only */
	DP(("at_destroy: header_destroy(%x)\n", at->at_hdr));
	header_destroy (at->at_hdr);
	at->at_hdr = NULL;

	ck_free (at);
	return (0);
}

static void *
map_code (code, encode, isfunc, at)
char *code;
bool encode;
bool *isfunc;
struct attach *at;
{
	void *p;

	if (strcasecmp (code, DO_UUENCODE) == 0)
	{
		*isfunc = TRUE;
		return (encode ? (void *) uuencode : (void *) uudecode);
	}
#ifdef	RFC_MIME
	else if (strcasecmp (code, DO_BASE64) == 0)
	{
		*isfunc = TRUE;
		return (encode ? (void *) b64encode : (void *) b64decode);
	}
	else if (strcasecmp (code, DO_QUOTED_PRINTABLE) == 0)
	{
		*isfunc = TRUE;
		return (encode ? (void *) qpencode : (void *) qpdecode);
	}
	else if ((strcasecmp (code, DO_7_BIT) == 0) ||
		 (strcasecmp (code, DO_8_BIT) == 0))
	{
		/* To perform no-op, "isfunc" must be set to FALSE. */
		*isfunc = FALSE;
		return ("");
	}
#endif	RFC_MIME
	else if (strcasecmp (code, "compress") == 0)
	{
		*isfunc = FALSE;
		return (encode ? (void *) "compress" : (void *) "uncompress");
	}
	else
	{
		*isfunc = FALSE;
		if (encode)
		{
			if (maillib_methods.ml_encode != NULL)
			{
				p = (void *)maillib_methods.ml_encode(code, at);
				if ((p != NULL) && (*(char *)p == '\0'))
					p = NULL;
				return (p);
			}
		}
		else
		{
			if (maillib_methods.ml_decode != NULL)
			{
				return((void *) maillib_methods.ml_decode(code,
									  at));
			}
		}
		return (NULL);
	}
}

static int
at_decode(at)
struct attach *at;
{
	void *func;
	int len;
	int ecode;
	int isfunc;
	char cmd[BUFSIZ];
	char encode[256];
	register char *ptr;
	register char *code;
	struct buffer_map *bm;

#ifdef	I18N
	if ((int) at_get(at, ATTACH_IS_TEXT))
	{
		/* if charset is ISO-2022-xxx-7, convert it into EUC.
		 * ZZZZ: somehow we have to remember that the conversion has
		 * been done, so we won't do it more than once.  Should we
		 * remove the "charset" parameter?
		 */
		code = co_methods.co_find(&at->at_ctype, AT_PARM_CHARSET);
		if ((code != NULL) && (strncasecmp(code, "iso-2022", 8) == 0))
		{
			bm = dd_methods.dd_conv( , TRUE, at->at_buffer, NULL);
			set_attach_buf (at, AT_MMAP, bm);
			ck_free (code);
		}
	}
#endif	I18N

	/* if this is not encoded, then just return. */
	if (at->at_encode == NULL)
		return (0);

	ecode = 0;
	cmd[0] = '\0';
	strcpy (encode, at->at_encode);
	code = strchr (encode, '\0');
	for (;;)
	{
		/* get a token from right to left */
		if (cmd[0] == '\0')
			ptr = code;
		while ((--code >= encode) && (isspace(*code) || (*code == ',')))
			*code = '\0';
		if (code < encode)
			break;
		do
		{ 
			if (isspace(*code) || (*code == ','))
				break;
		} while (--code >= encode);
		code++;

		func = map_code (code, FALSE, &isfunc, at);
		if (func == NULL)
		{
			code = ptr;
			ecode = -1;
			break;
		}

		if (!isfunc)
		{
			/* if decoding is done by a process, construct the
			 * pipe and delay the execution until a decoding
			 * performed by a function is needed.
			 */
			if (cmd[0] != '\0')
				strcat (cmd, " | ");
			strcat (cmd, (char *) func);
			continue;
		}
			
		if (cmd[0] != '\0')
		{
			/* perform a decoding done by processes */
			bm = dd_methods.dd_conv(cmd,FALSE,at->at_buffer,NULL);
			DP(("at_decode: %s %s/%s new length is %d\n", 
				cmd ? cmd : "<null>",
				at->at_name ? at->at_name : "<null>", 
				at_get(at, ATTACH_DATA_TYPE) ? 
					at_get(at, ATTACH_DATA_TYPE) : "<null>",
				bm_size(bm)));
			if (bm == NULL)
			{
				code = ptr;
				ecode = -1;
				break;
			}
			cmd[0] = '\0';

			/* now reassign the attachment */
			set_attach_buf (at, AT_MMAP, bm);
		}

		/* perform a decoding done by a function */
		bm = dd_methods.dd_conv (func, TRUE, at->at_buffer, NULL);
		if (bm == NULL)
		{
			code = ptr;
			ecode = -1;
			break;
		}

		/* now reassign the attachment */
		set_attach_buf (at, AT_MMAP, bm);

		DP(("at_decode: %s %s/%s new length is %d\n", 
			code ? code : "<null>",
			at->at_name ? at->at_name : "<null>", 
			at_get(at,ATTACH_DATA_TYPE) ?
				at_get(at,ATTACH_DATA_TYPE) : "<null>", 
			bm_size(bm)));
	}

	if ((ecode == 0) && (cmd[0] != '\0'))
	{
		bm = dd_methods.dd_conv(cmd, FALSE, at->at_buffer, NULL);
		DP(("at_decode: %s %s/%s new length is %d\n", 
			cmd ? cmd : "<null>",
			at->at_name ? at->at_name : "<null>", 
			at_get(at,ATTACH_DATA_TYPE) ?
				at_get(at,ATTACH_DATA_TYPE) : "<null>", 
			bm_size(bm)));
		if (bm == NULL)
		{
			code = ptr;
			ecode = -1;
		}
		else
		{
			cmd[0] = '\0';
			/* now reassign the attachment */
			set_attach_buf (at, AT_MMAP, bm);
		}
	}

	/* remove the encode info string, save the decoded info string */
	if (code < encode)
		code = encode;
	len = strlen (&at->at_encode[code - encode]);
	if (ptr = at->at_decode)
		len += strlen (ptr);
	at->at_decode = ck_malloc (len + 1);
	strcpy (at->at_decode, &at->at_encode[code - encode]);
	if (ptr != NULL)
	{
		strcat (at->at_decode, ptr);
		ck_free (ptr);
	}
	at->at_encode[code - encode] = '\0';
	
	if (at->at_encode[0] == '\0')
	{
		ck_free(at->at_encode);
		at->at_encode = NULL;
	}

	DP(("at_decode: encode:%s, decode=%s\n", 
		at->at_encode ? at->at_encode : "<null>", 
		at->at_decode ? at->at_decode : "<null>"));

	/* don't mark the attachment as modified which is different from
	 * decoded.
	 */

	return (ecode);
}

/*
 * Read an attachment from a message, then put it into a file.  There are 3
 * favors of file (filetype):
 *	ATTACH_DATA_FILE -	copy it into a file; user is responsible for it
 *	ATTACH_DATA_TMP_FILE -	copy it into a temporary file (default)
 *	ATTACH_DATA_EXT_FILE -	copy it into a file; the attachment is no longer
 *				lives in the message
 */
static int
at_read (at, tmpfile, filetype)
struct attach *at;
char *tmpfile;
Attach_attr filetype;
{
	struct stat	statbuf;
	register int	ecode;
	register FILE	*fp;
	int		fd;
	int		mode;


	if (at->at_garbage)
	{
		maillib_methods.ml_warn (NULL, dgettext("maillib",
			"This attachment is corrupted!\nPlease delete it."));
		return (-1);
	}

	/* attachment resides in the external file; pass back the file path */
	if ((filetype != ATTACH_DATA_FILE) && (at->at_file != NULL))
	{
		/* make sure the file exist */
		strcpy(tmpfile, at->at_file);
		if (stat(tmpfile, &statbuf) == 0)
			return (0);

		/* file does not exist, write the data to file again */
	}

	/* attachment has not been externalized; write it to external file */
	mode = at->at_executable ? 0700 : 0600;
	fd = open(tmpfile, O_WRONLY|O_CREAT, mode);
	if (fd < 0) {
		maillib_methods.ml_perror(NULL, errno, 
			"could not open %s", tmpfile);
		return (errno);
	}
	if ((fp = fdopen(fd, "w")) == NULL) {
		maillib_methods.ml_perror(NULL, errno, 
			"could not open %s", tmpfile);
		return (errno);
	}

	if (bm_size(at->at_buffer) > 0)
	{
		ecode = at_decode(at);

		if (ecode) {
			maillib_methods.ml_warn(NULL, dgettext("maillib",
		"Could not decode attachment %s\nIgnoring that attachment"),
				at->at_name ?
					(int) at->at_name :
					(int) at_get(at,ATTACH_DATA_TYPE));
			fclose (fp);
			unlink (tmpfile);
			return (ecode);
		}

		mode = AT_BODY;

#ifdef	RFC_MIME
		/* Normally, we only write out the contents.  But if it is
		 * RFC-MIME's multipart or V3 attachment, we need to copy out
		 * the header because it looks like a message and content-type
		 * is very important.
		 */
		if ((bool) at_get(at, ATTACH_IS_MULTIPART))
			mode |= AT_HEADER;
#endif	RFC_MIME

		ecode = at_copy (at, mode, msg_methods.mm_write_bytes, fp);

		if (ecode) {
			maillib_methods.ml_perror(NULL, ecode == 1 ? errno : 0,
		dgettext("maillib", "Could not save attachment %s to %s"),
				at->at_name ? 
					(int) at->at_name :
					(int) at_get(at,ATTACH_DATA_TYPE),
			tmpfile);
			fclose (fp);
			unlink (tmpfile);
			return (ecode);
		}

	}

	if (fclose (fp) != 0)
	{
		maillib_methods.ml_perror(NULL, errno,
			dgettext("maillib", "error while closing %s"), tmpfile);
		unlink (tmpfile);
		return (-1);
	}

	if (stat (tmpfile, &statbuf) != 0)
	{
		unlink (tmpfile);
		return (-1);
	}

	/* export the attachment to user's filesystem and the user owns it */
	if (filetype == ATTACH_DATA_FILE)
		return (0);

	/* copy out the attachment to either a temp file or externalize
	 * the attachment data for a viewer.  always save the last mod time.
	 */
	at->at_file = strdup (tmpfile);
	at->at_mod_time = statbuf.st_mtime;
	if (filetype == ATTACH_DATA_TMP_FILE)
	{
		/* attachment was written to a tmp file */
		at->at_ftype = DATA_TMP_FILE;
	}
	else
	{
		/* wants to retain the tmp file as external file, mark
		 * the attachment, message and folder been changed.
		 */
		at->at_ftype = DATA_EXT_FILE;
		mark_msg_modified(at);
	}

	/* discard the memory data, get data by mmapping the file.
	 * Note, at_odata may still contain the original data.
	 */
	return (mmap_at_file (at));
}

/*
 * Copy the in-memory attachment using specified function.
 * Note, at_buffer may be obsolete if the contents have been written to a file
 * and modified.  In such case, call mmap_at_file() to re-mmap the file.
 */
static int
at_copy (at, section, func, param)
struct attach *at;
int section;
int (*func)();
void *param;
{
	int	len;
	int	error = 0;
	char	*cookie;
	char	*fmt;
	struct msg *msg;
	struct header_obj *p_hdr;
	char	marker[80];

	if (section & (AT_MARKER|AT_END_MARKER))
	{
#ifdef	RFC_MIME
		msg = at->at_msg;
		if ((msg != NULL) && (msg->mo_parameter != NULL) && (cookie =
		     co_methods.co_find(&msg->mo_ctype, AT_PARM_BOUNDARY)))
		{
			/* AT_MARKER and AT_END_MARKER are mutually exclusive */
			if (section & AT_MARKER)
				fmt = "\n--%s\n";
			else
				fmt = "\n--%s--\n";
			sprintf(marker, fmt, cookie);
			len = strlen (marker);
			ck_free (cookie);
		}
		else
#endif	RFC_MIME
		{
			/* V3 mail format: it includes LF already. */
			strcpy (marker, At_marker);
			len = ATTACHMENT_DASH_LEN;
		}

		if (error = (*func)(marker, len, param))
			return (error);
	}

	if (section & AT_HEADER)
	{
		p_hdr = at->at_hdr;
		while (p_hdr)
		{
			error = (*func) (p_hdr->hdr_start, (p_hdr->hdr_end -
					 p_hdr->hdr_start), param);
			if (error)
				return (error);
			p_hdr = p_hdr->hdr_next;
		}

		/* write out the LF between attachment header and body */
		if (error = (*func) ("\n", 1, param))
			return (error);
	}

	if (section & AT_BODY)
	{
		/* loop through all data buffers and write them out */
		error = at_enumerate (at, func, param);
	}

	return (error);
}

static int
at_is_modified (at, p_size)
struct attach *at;
int *p_size;
{
	register int modified;
	struct stat statbuf;

	*p_size = bm_size (at->at_buffer);
	modified = (at->at_modified || at->at_deleted);

	/* data is not externalized, but it may be changed in memory */
	if (at->at_file == NULL)
		return (modified);

	/* assuming no change if attachment ext file is mysteriously removed */
	if (stat (at->at_file, &statbuf))
		return (modified);

	/* attachment has been marked modified or deleted, save modified time */
	if (modified)
	{
		at->at_mod_time = statbuf.st_mtime;
		*p_size = statbuf.st_size;
		return (1);
	}

	/* attachment tmp file has not been changed. */
	if (at->at_mod_time == statbuf.st_mtime)
		return (0);
	else
	{
		at->at_mod_time = statbuf.st_mtime;
		at->at_modified = 1;
		*p_size = statbuf.st_size;
		return (1);
	}
}

static int
at_modified (at)
struct attach *at;
{
	int	len;

	if (at_is_modified (at, &len))
		return (1);
	return (0);
}

static int
at_enumerate (at, func, a, b, c, d)
struct attach *at;
int (*func)();
{
	struct buffer_map *next;
	register int ecode;
	register struct buffer_map *bm;

	if (at == NULL)
		return (0);
	
	bm = at->at_buffer;
	while (bm != NULL)
	{
		next = bm->bm_next;
		ecode = (*func) (bm->bm_buffer, bm->bm_size, a, b, c, d);
		if (ecode != 0)
			return (ecode);
		bm = next;
	}
	return (0);
}

static int
at_count_lines (at)
struct attach *at;
{
	register char *buf;
	register int len;
	register int lines;
	register struct buffer_map *bm;

	lines = 0;
	bm = at->at_buffer;
	while (bm != NULL)
	{
		buf = bm->bm_buffer;
		len = bm->bm_size;
		lines += count_lines (buf, len);

		/* is it a last buffer? */
		if ((bm = bm->bm_next) != NULL)
		{
			/* it is O.K. to have an incomplete line */
			if (buf[len-1] != '\n')
				--lines;
		}
	}
	return (lines);
}

/*
 * This function is to save an attachment to a file for either submission or
 * saving to a folder.
 *
 * There are 5 possible cases:
 * 1.	to externalize an attachment for Save, or save/submit refereneced
 *	attachment
 * 2.	attachment is never read from folder, attachment is read/decoded but
 *	never modified
 * 3.	D&D to add a raw attachment but never re-modified
 * 4.	modified read attachment from folder, or modified read attachament
 *	from D&D, or externalized attachment for Submission
 * 5.	D&D modifies a raw attachment which is externally stored.
 *
 * Action:
 * 1.	just write out the headers with updated information
 * 2.	get data from at_odata directly
 * 3.	get data from at_buffer, but may need encoding
 * 4.	remmap at_file to at_buffer which may need encoding
 * 5.	get data from at_buffer, write out to the external file
 */

static int
at_save (at, ofp, submit)
struct attach *at;
FILE *ofp;
bool submit;
{
	int	stype;
	int	ecode;
	bool	modified;
	void	*argv[2];
	bool	istext;
	char	*charset = NULL;
	char	*encode = NULL;
	register bool v3fmt = TRUE;
	bool	suppressencode = FALSE;		/* for submission only */
	struct buffer_map *bm;

	DP(("at_save: deleted %d, mtype %d\n", at->at_deleted, at->at_mtype));

	/* Don't submit or save any deleted attachment */
	if (at->at_deleted)
		return (0);

#ifdef	RFC_MIME
	/* Headers may be saved in RFC-MIME, but values depends on the msg */
	v3fmt = !is_multipart(at);
#endif	RFC_MIME

	istext = (int) at_get(at, ATTACH_IS_TEXT);

	/*************************************************************
	 * Case 1: to save the externalized file, or save/submit
	 * a referenced attachment.  Save the attachment headers only.
	 *************************************************************/
	if (at->at_file && ((at->at_ftype == DATA_REF_FILE) ||
			   ((at->at_ftype == DATA_EXT_FILE) && !submit)))
	{
		DP(("at_save: submit=%d external/reference file %s\n",
			submit, at->at_file ? at->at_file : "<null>"));

		/* if the message will be in V3 format, convert all headers
		 * of this attachment to V3 format.  Otherwise, convert them
		 * to RFC format.
		 */
#ifdef	RFC_MIME
		if (v3fmt)
			at_rfc2sun(at);
		else
			at_sun2rfc(at);
#else
		at_set_headers(at);
#endif	RFC_MIME

		/* Always save the externalized filename in case it
		 * has been changed.
		 */
		if (at->at_ftype == DATA_EXT_FILE)
		{
			header_set(&at->at_hdr, AT_SUN_FIELD(AT_DATA_FILE),
				at->at_file);
		}
		
		if (v3fmt)
			header_set(&at->at_hdr, header_name(at, AT_LINES), "0");
		else
			deleteheader(&at->at_hdr, AT_LINES);
		at->at_lines = 0;

		/* Set the length in attachment header to 0 bytes. */
		header_set (&at->at_hdr, header_name(at, AT_LEN), "0");

		ecode = at_copy(at, AT_HEADER|AT_MARKER,
				msg_methods.mm_write_bytes, ofp);
		if (ecode == 0)
		{
			/*****************************************************
			 * Case 5: data was stored externally, but it had been
			 * modified (at_buffer is not mmapped from at_file.)
			 *****************************************************/
			if (!at->at_fromfile)
			{
				if ((ofp = fopen (at->at_file, "w")) != NULL)
				{
					ecode = at_copy(at, AT_BODY,
						msg_methods.mm_write_bytes,ofp);
					fclose (ofp);
				}
			}
		}

		/* Free up the content */
		at_free_attachment (at);

		return (ecode);
	}

	/* Caching this information */
	modified = at_modified (at);

	/* Determine which header field to be saved or submitted */
	if (v3fmt)
		stype = submit ? S_LINE_COUNT : S_LINE_COUNT|S_CONTENT_LEN;
	else
		stype = submit ? S_DONT_ADD_LF  : S_CONTENT_LEN|S_DONT_ADD_LF;

	/*************************************************************
	 * Case 2: there is no change to the attachment, use the
	 * original data from folder.
	 *************************************************************/
	if (!modified && (at->at_odata != NULL))
	{
		DP(("at_save: no change; use at_odata=%x, at_buffer=%x\n",
			at->at_odata, at->at_buffer));

#ifdef	RFC_MIME
		/* if the message will be in V3 format, convert all headers
		 * of this attachment to V3 format.  Otherwise, convert them
		 * to RFC format.
		 */
		if (v3fmt)
			at_rfc2sun(at);
		else
			at_sun2rfc(at);
#else
		at_set_headers(at);
#endif	RFC_MIME

		/* Temporary switch to the original data */
		bm = at->at_buffer;
		at->at_buffer = at->at_odata;
		/* Don't add any LF to make it same as in folder. */
		ecode = write_attachment (at, ofp, (stype|S_DONT_ADD_LF));
		at->at_buffer = bm;
		return (ecode);
	}

	DP(("at_save: Case 3/4: at_file=%s, modified=%d, submit=%d, mtype=%d\n",
		at->at_file ? at->at_file : "<null>", 
		modified, 
		submit, 
		at->at_mtype));

	if (modified && at->at_file)
	{
		/*************************************************************
		 * Case 4: Data in the file has been modified.  Remmap the
		 * file to get the modified raw data and it may need encoding.
		 *************************************************************/
		if (mmap_at_file (at) == 0)
		{
			bm_free (at->at_odata, NULL);
			at->at_odata = NULL;
			ck_free (at->at_encode);
			at->at_encode = NULL;

			DP(("at_save: Case 4: mmap file=%s\n", 
				at->at_file ? at->at_file : "<null>"));
		}
	}

	/*************************************************************
	 * Case 3 or 4: Encoding the attachment data from mapped memory.
	 *************************************************************/
	/* suppress encoding for X.400 submission */
	suppressencode = submit && get_bool("suppressencode");

	/* preform any Content-Encoding such as compression, (and possibly
	 * transfer-encoding from previously decoding).
	 */
	if (!suppressencode)
	{
		argv[0] = (void *) 0600;
		if ((argv[1] = (void *) at->at_name) == NULL)
			argv[1] = (void *) at_get(at, ATTACH_DATA_TYPE);

		if (at_encode(at, argv) != 0)
			goto post_encode;
	}

	/*
	 * if the content was never encoded with Transfer-Encoding,
	 * check if it should be encoded.
	 */
#ifdef	RFC_MIME
	if (at->at_encode && ((strstr(at->at_encode, DO_BASE64) != NULL) ||
			(strstr(at->at_encode, DO_QUOTED_PRINTABLE) != NULL) ||
			(strstr(at->at_encode, DO_UUENCODE) != NULL)))
		goto post_encode;
#else
	if (at->at_encode && strstr(at->at_encode, DO_UUENCODE) != NULL)
		goto post_encode;
#endif	RFC_MIME

	/* construct the transfer encoding information if not 7-bit ASCII,
	 * or need encoding if it is not text and "From " starts at BOL.
	 */
	if ((encode = (char *)at_enumerate(at, check_encode, !istext, v3fmt,
	     &charset)) && !suppressencode)
	{
		char buf[256];

		DP(("at_save: encode is needed\n"));

		/* Default uuencode permission is 600 */
		argv[0] = (void *) 0600;
		if ((argv[1] = (void *) at->at_name) == NULL)
			argv[1] = (void *) at_get(at, ATTACH_DATA_TYPE);

		if (at->at_decode != NULL)
		{
			sprintf (buf, "%s, %s", at->at_decode, encode);
			ck_free (at->at_decode);
			encode = buf;
		}

		at->at_decode = ck_strdup (encode);
		if (at_encode(at, argv) != 0)
			goto post_encode;

		DP(("at_save: buffer is %d bytes long\n",
			bm_size(at->at_buffer)));
	}

post_encode:

	/* if the message means to be in V3 format, convert all headers of this
	 * attachment to V3 format.  Otherwise, convert them to RFC format.
	 */
#ifdef	RFC_MIME
	if (v3fmt)
	{
		if (charset)
			replaceheader(&at->at_hdr, AT_CHARSET, charset);
		at_rfc2sun(at);
	}
	else
	{
		deleteheader (&at->at_hdr, AT_CHARSET);
		if (charset)
			at_set(at, ATTACH_DATA_PARAM, AT_PARM_CHARSET, charset);
		at_sun2rfc(at);
	}
#else
	at_set_headers(at);
#endif	RFC_MIME

	/* add encoding information, if any, to the header */
	if (at->at_encode)
	{
		replaceheader(&at->at_hdr, AT_ENCODING, at->at_encode);
	}

	/*
	 * For X.400 submission only, it requests to send the content-length
	 * header field instead of the line-count field.
	 */
	if (suppressencode)
	{
		stype = S_CONTENT_LEN;

		/* If unencoded binary data is being sent and its last line is
		 * not terminated by LF, don't pad the line with any LF.
		 */
		if (encode)
			stype |= S_DONT_ADD_LF;
	}

	if (v3fmt && (stype & S_LINE_COUNT))
	{
		/* get the line-count. */
		at->at_lines = at_count_lines (at);
	}

	ecode = write_attachment (at, ofp, stype);
	return (ecode);
}

static struct buffer_map *
last_bm (bm)
struct buffer_map *bm;
{
	if (bm != NULL)
	{
		while (bm->bm_next != NULL)
			bm = bm->bm_next;
	}
	return (bm);
}

static
write_attachment (at, ofp, stype)
struct attach *at;
FILE *ofp;
int stype;
{
	int	len;
	int	ecode;
	int	add_newline;
	char	buf[16];
	char	*field;
	struct buffer_map *bm;

	/* Copy data from memory.  Assume that data is ready be sent (i.e.
	 * encoded and compression were done) and the attachment structure is
	 * accurate.  Here we may adjust the byte-count and line-count if
	 * the attachment does not a trailing LF.
	 */

	/* If the attachment body is not terminated by a newline and not
	 * sending binary data, add one
	 */
	if (!(stype & S_DONT_ADD_LF) && (bm = last_bm(at->at_buffer)) &&
	    (bm->bm_size > 0) && (bm->bm_buffer[bm->bm_size-1] != '\n'))
		add_newline = 1;
	else
		add_newline = 0;

	len = bm_size (at->at_buffer);
	DP(("write_attachment: total bytes=%d, total lines=%d\n",
		len + add_newline, at->at_lines));

	if (stype & S_CONTENT_LEN)
	{
		/* Save or submit the byte-count header field.  */
		sprintf (buf, "%d", len + add_newline);
		header_set (&at->at_hdr, header_name(at, AT_LEN), buf);
	}
	else
	{
		deleteheader (&at->at_hdr, AT_LEN);
	}

	if (stype & S_LINE_COUNT)
	{
		/* Save or submit the line-count header field */
		sprintf (buf, "%d", at->at_lines);
		header_set (&at->at_hdr, header_name(at, AT_LINES), buf);
	}
	else
	{
		deleteheader (&at->at_hdr, AT_LINES);
	}

	ecode = at_copy(at, AT_MARKER|AT_HEADER|AT_BODY,
			msg_methods.mm_write_bytes, ofp);
	if (ecode == 0)
		at->at_modified = 0;

	if (add_newline)
		fputs ("\n", ofp);

	return (ecode);
}

static char *
charset_name (locale)
char *locale;
{
#ifdef	I18N
	static char *charset = NULL;
	register struct mcent **entries, **p;
	extern struct mcent **getmclist();
	extern void freemclist();

	if (charset == NULL)
	{
		if (locale == NULL)
			*charset = "iso-8859-1";
		else
		{
			entries = getmclist();
			for (p = entries; *p != NULL; p++)
			{
				if (strcasecmp(locale, p->cn_locale) == 0)
				{
					charset = strdup(p->cn_extcode);
					break;
				}
			}
			freemclist(entries);
		}
	}
	return (charset);
#else
	return ("iso-8859-1");
#endif	I18N
}

/*
 * check to see if the attachment can be transmitted by sendmail,
 * or if it needs to be uuencoded...  "enc_from" is to encode the "From "
 * when the data is not text.
 */
static char *
check_encode(buf, len, enc_from, v3fmt, charset)
register char *buf;
register int len;
register bool enc_from;
register bool v3fmt;
register char **charset;
{
	register int count = 0;
	register u_char c;
	int maxcount = 900;
	char *from = "From ";
	int fromlen = strlen(from);
	register bool is8bit = FALSE;
#ifdef	RFC_MIME
	register bool needqp = FALSE;
#endif	RFC_MIME

#ifdef DEBUG
	int largest = 0;
#endif

	*charset = NULL;

	/* the buffer starts with "From ".  its needs encoding... */
	if (enc_from && len > fromlen && !strncmp(buf, from, fromlen)) {
		DP(("check_encode: first line is From\n"));

#ifdef	RFC_MIME
		needqp = TRUE;
		if (v3fmt)
#endif	RFC_MIME
			return (DO_UUENCODE);
	}

	while (--len >= 0) {
		switch (c = *buf++) {
		case '\n':
#ifdef DEBUG
			if (count > largest) largest = count;
#endif
			count = 0;

			/* look to see if the next line begins with "From ".
			 * if it does, then we need to encode the attachment.
			 */
			if (enc_from && (len >= fromlen) &&
			    !strncmp(buf, from, fromlen)) {
				DP(("check_encode: has a \\nFrom\n"));

#ifdef	RFC_MIME
				needqp = TRUE;
				if (v3fmt)
#endif	RFC_MIME
					return (DO_UUENCODE);
			}
			break;

		case '\0':
			/* nulls mean it must be encoded */
#ifdef	RFC_MIME
			if (!v3fmt)
			{
				DP(("check_encode: NULLs seen.  BASE64\n"));
				return (DO_BASE64);
			}
			else
#endif	RFC_MIME
			{
				DP(("check_encode: NULLs seen.  UUENCODE\n"));
				return (DO_UUENCODE);
			}

		default:
			if (++count >= maxcount)
			{
#ifdef	RFC_MIME
				if (!v3fmt)
				{
					needqp = TRUE;
					break;
				}
				else
#endif	RFC_MIME
				{
					DP(("check_encode: line too long. UUENCODE\n"));
					return (DO_UUENCODE);
				}
			}
#ifdef	RFC_MIME
			if (!v3fmt)
			{
				if ((isascii(c) && !isspace(c) && !isprint(c))
				     || (c >= 0177 && c <= 0240))
					return (DO_BASE64);
			}
#endif	RFC_MIME
			if (c >= 0241 && c <= 0377)
			{
				is8bit = TRUE;
#ifdef	RFC_MIME
				needqp = TRUE;
#endif	RFC_MIME
			}
		}
	}

	if (is8bit)
		*charset = charset_name(getenv("LOCALE"));
	else
		*charset = "us-ascii";

#ifdef	RFC_MIME
	if (!v3fmt)
	{
		if (needqp)
		{
			DP(("check_encode: returning QUOTED_PRINTABLE\n"));
			return (DO_QUOTED_PRINTABLE);
		}
		else
		{
			DP(("check_encode: returning DO_7_BIT\n"));
			return (DO_7_BIT);
		}
	}
#endif	RFC_MIME

	DP(("check_encode: returning NULL.  largest line is %d\n", count));
	return (NULL);
}


/*
 * Get the boolean value from either envirnoment variable whose value starts
 * with (t)rue, (y)es, 1, or from in .mailrc whose key may by preceeded
 * with "no" to negate the value.
 */
static
get_bool (key)
char *key;
{
	char	*not_to;

	not_to = (char *) mt_value (key);
	return (not_to && strpbrk (not_to, "YyTt1"));
}


/* read a copy of the attachment into mapped memory */
static
at_read_attachment(path, at)
char *path;
struct attach *at;
{
	int fd;
	int ecode;
	char *buf;
	struct stat statbuf;

	DP(("at_read_attachment: reading in %s\n", 
		path ? path : "<null>"));

	at_free_attachment (at);

	fd = open(path, O_RDONLY);
	if (fd < 0) {
		DP(("at_read_attachment: can't open %s: %d\n",
			at->at_file ? at->at_file : "<null>", errno));
		return (-1);
	}

	if (fstat(fd, &statbuf) < 0) return (-1);

	if ((buf = ck_zmalloc (statbuf.st_size)) == NULL)
	{
		DP(("at_read_attachment: can't ck_zmalloc(%d)\n",
			statbuf.st_size));
		ecode = -1;
	}
	else
	{
		at->at_buffer = bm_alloc (buf, statbuf.st_size);
		at->at_buffer->bm_size = read (fd, buf, statbuf.st_size);
		at->at_mtype = AT_MMAP;
		ecode = 0;
	}

	close(fd);
	return (ecode);
}

/* free the copy of attachment which is either memory mapped or malloc-ed */
static void
at_free_attachment (at)
struct attach *at;
{
	if (at->at_mtype == AT_MMAP)
		bm_free (at->at_buffer, (void (*)()) ck_zfree);
	else if (at->at_mtype == AT_MALLOC)
		bm_free (at->at_buffer, (void (*)()) ck_free);
	else
		bm_free (at->at_buffer, NULL);

	at->at_buffer = NULL;
	at->at_mtype = AT_NONE;
}

char *
header_name (at, field)
struct attach *at;
int field;
{
#ifdef	RFC_MIME
	char *value;

	if (at != NULL && is_multipart(at))
	{
		if (((value = AT_RFC_FIELD(field)) != NULL) && (*value != '\0'))
			return (value);
	}
#endif	RFC_MIME

	return (AT_SUN_FIELD(field));
}

static char *
getheader (field, buf, bufend)
int field;
char *buf;
char *bufend;
{
	char	*sunv3;
	char	*gen;
	char	*rfc;
	char	*svalue = NULL;
	char	*gvalue = NULL;
	char	*rvalue = NULL;

	sunv3 = AT_SUN_FIELD(field);
	gen = AT_GEN_FIELD(field);
#ifdef	RFC_MIME
	rfc = AT_RFC_FIELD(field);
#endif	RFC_MIME

	/* ZZZ: the superset of headers must be first. */
	header_find(buf, bufend,
		sunv3, &svalue,
		gen, &gvalue,
#ifdef	RFC_MIME
		rfc, &rvalue,
#endif	RFC_MIME
		0);

	if (svalue != NULL)
	{
		ck_free (gvalue);
		ck_free (rvalue);
		return (svalue);
	}
	if (gvalue != NULL)
	{
		ck_free (svalue);
		ck_free (rvalue);
		return (gvalue);
	}
	if (rvalue != NULL)
	{
		ck_free (svalue);
		ck_free (gvalue);
		return (rvalue);
	}
	return (NULL);
}

static void
deleteheader (hdr, field)
struct header_obj **hdr;
int	field;
{
	char	*buf;

	buf = AT_SUN_FIELD(field);
	if (header_delete (hdr, buf, strlen(buf)) != (struct header_obj *) EOF)
		return;
	buf = AT_GEN_FIELD(field);
	if (header_delete (hdr, buf, strlen(buf)) != (struct header_obj *) EOF)
		return;
#ifdef	RFC_MIME
	buf = AT_RFC_FIELD(field);
	header_delete (hdr, buf, strlen(buf));
#endif	RFC_MIME
}

static void
replaceheader (at, field, value)
struct attach *at;
int field;
char *value;
{
	deleteheader (&at->at_hdr, field);
	header_set (&at->at_hdr, header_name(at, field), value);
}

static int
at_is_boundary (at, buf)
struct attach *at;
char *buf;
{
	int result;
	char *marker;
	struct msg *msg;

	/* All boundary marker must start with 2 dashes. */
	if ((*buf++ != '-') || (*buf++ != '-'))
		return (0);

#ifdef	RFC_MIME
	msg = at->at_msg;
	if ((msg != NULL) && (msg->mo_parameter != NULL) &&
	    (marker = co_methods.co_find(&msg->mo_ctype, AT_PARM_BOUNDARY)))
	{
		result = strncmp(buf, marker, strlen(marker));
		ck_free(marker);
	}
	else
#endif	RFC_MIME
	{
		result = strncmp(buf, At_marker+2, ATTACHMENT_DASH_LEN-2);
	}

	/* magic cookie is "--cookie" */
	return (result == 0);
}

static int
at_encode (at, argv)
struct attach *at;
void *argv[];
{
	int len;
	int isfunc;
	void *func;
	char buf[256];
	char cmd[BUFSIZ];
	char encode[256];
	register char *ptr;
	register char *code;
	struct buffer_map *bm;


#ifdef	I18N
	if ((int) at_get(at, ATTACH_IS_TEXT))
	{
		/* if charset is EUC, convert it into ISO-2022-xxx-7.
		 * ZZZZ: somehow we have to remember that the conversion has
		 * been done, so we won't do it more than once.
		 */
		code = co_methods.co_find(&at->at_ctype, AT_PARM_CHARSET);
		if ((code != NULL) && (strncasecmp(code, "iso-2022", 8) == 0))
		{
			bm = dd_methods.dd_conv( , TRUE, at->at_buffer, NULL);
			set_attach_buf (at, AT_MMAP, bm);
			ck_free (code);
		}
	}
#endif	I18N

	/* if there is nothing to encode, just return */
	if ((ptr = at->at_decode) == NULL)
		return (0);

	cmd[0] = '\0';
	buf[0] = '\0';
	encode[0] = '\0';

	while (isspace(*ptr) || (*ptr == ','))
		ptr++;
	while ((code = ptr) && (*code != '\0'))
	{
		if ((ptr = strpbrk (code, " ,\t\n")) != NULL)
		{
			*ptr++ = '\0';
			while (isspace(*ptr) || (*ptr == ','))
				ptr++;
		}

		func = map_code (code, TRUE, &isfunc, at);
		if (func == NULL)
		{
			/* ZZZ: ignore the code if can't map to a program */
			continue;
		}

		if (!isfunc)
		{
			/* if decoding is done by a process, construct the
			 * pipe and delay the execution until a decoding
			 * performed by a function is needed.
			 */
			if (cmd[0] != '\0')
				strcat (cmd, " | ");
			strcat (cmd, (char *) func);
			if (buf[0] != '\0')
				strcat (buf, ", ");
			strcat (buf, code);
			continue;
		}
			
		if (cmd[0] != '\0')
		{
			/* perform an encoding by processes */
			bm = dd_methods.dd_conv(cmd,FALSE,at->at_buffer,argv);
			DP(("at_encode: %s %s/%s new length is %d\n", 
				cmd ? cmd : "<null>",
				at->at_name ? at->at_name : "<null>", 
				at_get(at,ATTACH_DATA_TYPE) ?
					at_get(at,ATTACH_DATA_TYPE) : "<null>", 
				bm_size(bm)));
			if (bm != NULL)
			{
				if (encode[0] != '\0')
					strcat (encode, ", ");
				strcat (encode, buf);

				/* now reassign the attachment */
				set_attach_buf (at, AT_MMAP, bm);
			}

			cmd[0] = '\0';
			buf[0] = '\0';
		}

		/* perform a decoding done by a function */
		bm = dd_methods.dd_conv (func, TRUE, at->at_buffer, argv);
		if (bm != NULL)
		{
			/* save the encoded information */
			if (encode[0] != '\0')
				strcat (encode, ", ");
			strcat (encode, code);

			/* now reassign the attachment */
			set_attach_buf (at, AT_MMAP, bm);
		}

		DP(("at_encode: %s %s/%s new length is %d\n", 
			code ? code : "<null>",
			at->at_name ? at->at_name : "<null>", 
			at_get(at,ATTACH_DATA_TYPE) ?
				at_get(at,ATTACH_DATA_TYPE) : "<null>", 
			bm_size(bm)));
	}

	if (cmd[0] != '\0')
	{
		/* perform the final encoding by processes */
		bm = dd_methods.dd_conv(cmd, FALSE, at->at_buffer, argv);
		DP(("at_encode: %s %s/%s new length is %d\n", 
			cmd ? cmd : "<null>",
			at->at_name ? at->at_name : "<null>", 
			at_get(at,ATTACH_DATA_TYPE) ?
				at_get(at,ATTACH_DATA_TYPE) : "<null>", 
			bm_size(bm)));
		if (bm != NULL)
		{
			if (encode[0] != '\0')
				strcat (encode, ", ");
			strcat (encode, buf);

			/* now reassign the attachment */
			set_attach_buf (at, AT_MMAP, bm);
		}

		cmd[0] = '\0';
		buf[0] = '\0';
	}

	/* update the encoded info string and remove the decode info string */
	code = "";
	len = strlen (encode);
	if ((ptr = at->at_encode) && (*ptr != '\0'))
	{
		len += strlen (ptr);
		/* if the string is not terminated by comma, add one */
		if ((code = strrchr (ptr, ',')) == NULL)
			code = ", ";
		else
		{
			code++;
			while (*code == ' ')
				code++;
			if (*code != '\0')
				code = ", ";
		}
	}
	at->at_encode = (char *) ck_malloc (len + strlen(code) + 1);
	if (ptr == NULL)
		at->at_encode[0] = '\0';
	else
	{
		strcpy (at->at_encode, ptr);
		strcat (at->at_encode, code);
		ck_free (ptr);
	}
	strcat (at->at_encode, encode);
	ck_free (at->at_decode);
	at->at_decode = NULL;

	DP(("at_encode: encode=%s, decode=%s\n", 
		at->at_encode ? at->at_encode : "<null>", 
		at->at_decode ? at->at_decode : "<null>"));

	return (0);
}

#ifdef	RFC_MIME
/*
 * Convert an Internet multipart format to Sun's V3 format
 */
static void
at_rfc2sun (at)
struct attach *at;
{
	struct header_obj *p_hdr;
	struct header_obj *p_prev;

	if (at->at_style == AT_SUN)
		return;
	at->at_style = AT_SUN;

	/* Map the RFC-MIME type/subtype to V3 type */
	p_prev = header_delete (&at->at_hdr, AT_RFC_FIELD(AT_CONTENT_TYPE),
			strlen(AT_RFC_FIELD(AT_CONTENT_TYPE)));
	p_hdr = header_add (&at->at_hdr, p_prev, AT_SUN_FIELD(AT_CONTENT_TYPE),
			(char *) at_get(at, ATTACH_DATA_TYPE));
	
	p_hdr = header_add (&at->at_hdr, p_hdr, AT_SUN_FIELD(AT_COMMENT),
			at->at_comment);
	
	p_prev = header_delete (&at->at_hdr, AT_RFC_FIELD(AT_LABEL),
			strlen(AT_RFC_FIELD(AT_LABEL)));
	p_hdr = header_add (&at->at_hdr, p_prev, AT_SUN_FIELD(AT_LABEL),
			at->at_name);

	p_prev = header_delete (&at->at_hdr, AT_RFC_FIELD(AT_ENCODING),
			strlen(AT_RFC_FIELD(AT_ENCODING)));
	p_hdr = header_add (&at->at_hdr, p_prev, AT_SUN_FIELD(AT_ENCODING),
			at->at_encode);
}

/*
 * Convert Sun's V3 format to Internet multipart format
 */
static void
at_sun2rfc (at)
struct attach *at;
{
	char	type_buf[256];
	struct header_obj *p_hdr;
	struct header_obj *p_prev;

	if (at->at_style == AT_RFC)
		return;
	at->at_style = AT_RFC;

	/* sync V3 type with RFC-MIME type/subtype */
	(void) at_get(at, ATTACH_DATA_CLASS);
	type_buf[0] = '\0';
	co_methods.co_write (&at->at_ctype, co_methods.co_concat, type_buf);

	p_prev = header_delete (&at->at_hdr, AT_SUN_FIELD(AT_CONTENT_TYPE),
			strlen(AT_SUN_FIELD(AT_CONTENT_TYPE)));
	p_hdr = header_add (&at->at_hdr, p_prev, AT_RFC_FIELD(AT_CONTENT_TYPE),
			type_buf);

	p_prev = header_delete (&at->at_hdr, AT_SUN_FIELD(AT_COMMENT),
			strlen(AT_SUN_FIELD(AT_COMMENT)));

	p_prev = header_delete (&at->at_hdr, AT_SUN_FIELD(AT_LABEL),
			strlen(AT_SUN_FIELD(AT_LABEL)));
	p_hdr = header_add (&at->at_hdr, p_prev, AT_RFC_FIELD(AT_LABEL),
				at->at_name);

	p_prev = header_delete (&at->at_hdr, AT_SUN_FIELD(AT_ENCODING),
			strlen(AT_SUN_FIELD(AT_ENCODING)));
	p_hdr = header_add (&at->at_hdr, p_prev, AT_RFC_FIELD(AT_ENCODING),
				at->at_encode);
}

#else

static void
at_set_headers(at)
struct attach *at;
{
	header_set(&at->at_hdr, AT_SUN_FIELD(AT_CONTENT_TYPE), at->at_dtype);
	header_set(&at->at_hdr, AT_SUN_FIELD(AT_COMMENT), at->at_comment);
	header_set(&at->at_hdr, AT_SUN_FIELD(AT_LABEL), at->at_name);
	header_set(&at->at_hdr, AT_SUN_FIELD(AT_ENCODING), at->at_encode);
}

#endif	RFC_MIME
