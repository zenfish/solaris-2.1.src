#ifndef lint
static 	char sccsid[] = "@(#)attach_ce.c 2.37 92/01/22 Copyr 1990 Sun Micro";
#endif

/*
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#ifdef SVR4
#include <string.h>
#else
#include <strings.h>
#endif SVR4
#include <sys/stat.h>
#include <sys/param.h>
#include <fcntl.h>

#include <xview/xview.h>
#include <xview/canvas.h>
#include <xview/panel.h>
#include <xview/font.h>
#include <xview/svrimage.h>

#include <desktop/ce.h>

#include "attach.h"
#include "../maillib/obj.h"


#define DEBUG_FLAG mt_debugging
extern int DEBUG_FLAG;
#include "debug.h"

/* TRUE if mode describes a file which is executable by somebody */
#define MT_ISEXEC(mode)	((mode & (S_IRWXU | S_IRWXG | S_IRWXO)) & \
			 (S_IXUSR | S_IXGRP | S_IXOTH))

/* Default icon images */
unsigned short	document_image[] = {
#include "document.icon"
};

unsigned short	application_image[] = {
#include "application.icon"
};

static Server_image	document_icon;
static Server_image	application_icon;

extern	char	*strrchr();
extern	char	*ce_get_attribute();
extern	char	*mt_attach_name();

Server_image mt_get_icon_image_from_file();

/* 
 * Magic tokens required for calls to the classing engine
 */
static CE_NAMESPACE File_Namespace;
static CE_NAMESPACE Type_Namespace;
static CE_ATTRIBUTE Type_Icon;
static CE_ATTRIBUTE Type_Open;
static CE_ATTRIBUTE Type_BGColor;
static CE_ATTRIBUTE File_Type;
static CE_ATTRIBUTE Type_Open_Tt;
static CE_ATTRIBUTE Type_Executable;

/* Attributes from the Compression name space */
static CE_ATTRIBUTE Type_Compression;
static CE_ATTRIBUTE Type_Encode;
static CE_ATTRIBUTE Type_Decode;
static CE_ATTRIBUTE Type_Minsize;

mt_init_ce()

{
	/*
	 * Initialize stuff we need to use with the Classing Engine
	 */

	if(ce_begin(0)) return(-1);

	/* turn strings into magic attribute tokens */
	File_Namespace = ce_get_namespace_id("Files");
	Type_Namespace = ce_get_namespace_id("Types");

	if (!File_Namespace || !Type_Namespace) {
		return(-1);
	}

	Type_Icon    = ce_get_attribute_id(Type_Namespace, "TYPE_ICON");
	Type_Open    = ce_get_attribute_id(Type_Namespace, "TYPE_OPEN");
	Type_BGColor = ce_get_attribute_id(Type_Namespace, "TYPE_BGCOLOR");
	Type_Open_Tt = ce_get_attribute_id(Type_Namespace, "TYPE_OPEN_TT");
	Type_Compression =
		ce_get_attribute_id(Type_Namespace, "TYPE_COMPRESSION_METHOD");
	Type_Executable =
		ce_get_attribute_id(Type_Namespace, "TYPE_EXECUTABLE");

	File_Type    = ce_get_attribute_id(File_Namespace, "FNS_TYPE");

	Type_Encode = ce_get_attribute_id(Type_Namespace, "TYPE_ENCODE");
	Type_Decode = ce_get_attribute_id(Type_Namespace, "TYPE_DECODE");
	Type_Minsize = ce_get_attribute_id(Type_Namespace, "TYPE_MINSIZE");

	return(0);
}

/* mt_get_encode() and mt_get_decode() are needed since we don't want libmail
 * to know about the classing engine.  When it needs the encode/decode strings
 * from the classing engine it calls us
 */
char *
mt_get_encode(compression_token, at)

	char	*compression_token;
	struct attach *at;

{
	char	*encode_str, *minsize_str;
	int	n = 0;
	CE_ENTRY	entry;
	
	DP(("mt_get_encode: called for %s\n", compression_token));

	entry = ce_get_entry(Type_Namespace, 1, compression_token);

	if (entry == NULL)
		return(NULL);

	encode_str = ce_get_attribute(Type_Namespace, entry, Type_Encode);
	minsize_str = ce_get_attribute(Type_Namespace, entry, Type_Minsize);

	if (minsize_str != NULL) {
		n = atoi(minsize_str);
	}

	/* If there is no encoding method or the attachment is smaller than the
	 * minimum size to encode then we don't encode
	 */
	if (encode_str == NULL ||
	    (int)attach_methods.at_get(at, ATTACH_CONTENT_LEN) < n)
		encode_str = "";

	DP(("mt_get_encode: returning %s\n", encode_str));
	return(encode_str);

}

char *
mt_get_decode(compression_token, at)

	char	*compression_token;
	struct attach *at;

{
	char	*decode_str;
	int	n = 0;
	CE_ENTRY	entry;
	
	DP(("mt_get_decode: called for %s\n", compression_token));

	entry = ce_get_entry(Type_Namespace, 1, compression_token);

	if (entry == NULL)
		return(NULL);

	decode_str = ce_get_attribute(Type_Namespace, entry,
				  Type_Decode);
	if (decode_str == NULL)
		decode_str = "";

	DP(("mt_get_decode: returning %s\n", decode_str));

	return(decode_str);
}

char *
mt_get_data_type(label, buf, bufsize)
char *label;
void *buf;
int bufsize;
{
	CE_ENTRY	entry;	/* CE entry for file */
	char		*type;

	/* set up the default return value */
	type = MT_CE_DEFAULT_TYPE;

	/* Get the CE entry for the file */
	entry = NULL;
	if (File_Namespace != NULL) {
		entry = ce_get_entry(File_Namespace, 3, label, buf, bufsize);

		if (entry) {

			/* Find out what type of file we have */
			type = ce_get_attribute(File_Namespace, entry,
				File_Type);

			if (type == NULL) {
				type = MT_CE_DEFAULT_TYPE;
			}
		}
	}

	return (type);
}

char *
mt_get_compression_type(type)
char *type;
{
	CE_ENTRY	entry;	/* CE entry for type */
	char		*compression;

	compression = NULL;

	/* Get the CE entry for the file */
	entry = NULL;
	if (Type_Namespace != NULL) {
		entry = ce_get_entry(Type_Namespace, 1, type);

		if (entry) {

			/* Find out the compression method for the type */
			compression = ce_get_attribute(Type_Namespace, entry,
				Type_Compression);
		}
	}

	return (compression);
}

struct attach *
mt_create_at(file, label, tmpfile)

	char	*file;
	char	*label;
	int	tmpfile;	/* TRUE if file is a temporary file */
{
	char	buf[64];	/* First n bytes of file */
	int	bufsize;	/* how many chars we actually got */
	int	fd;
	struct attach	*at;
	char	*type;
	FILE	*fp;
	int	rcode;

	/* 
	 * Create an attachment object used with back end
	 */

	/*
	 * If no label is specified use last component of file path
	 */
	if (label != NULL) {
		while (isspace (*label))
			label++;
		if (*label == '\0')
			label = NULL;
	}
	if (label == NULL) {
		if ((label = strrchr(file, '/')) == NULL)
			label = file;
		else
			label++;
	}

	/*  Get first part of file.  */
	bufsize = 0;
	if ((fd = open(file, O_RDONLY)) >= 0) {
		bufsize = read(fd, buf, sizeof(buf));
		if (bufsize < -1)
			bufsize = 0;
		close(fd);
	} else {
		return(NULL);
	}

	type = mt_get_data_type(file, buf, bufsize);
	
	/* Create the attachment handle */
	if ((at = attach_methods.at_create()) == NULL)
		return(NULL);

	attach_methods.at_set(at, ATTACH_DATA_TYPE, type);
	attach_methods.at_set(at, ATTACH_DATA_DESC, type);
	attach_methods.at_set(at, ATTACH_DATA_NAME, label);

	attach_methods.at_set(at, ATTACH_ENCODE_INFO,
				mt_get_compression_type(type));

	/*
	 * ATTACH_DATA_TMP_FILE causes the file to be removed
	 * when the at is destroyed.
	 */
	if (tmpfile)
		rcode = attach_methods.at_set(at, ATTACH_DATA_TMP_FILE, file);
	else
		rcode = attach_methods.at_set(at, ATTACH_DATA_FILE, file);

	if (rcode < 0) {
		/* at_set failed */
		attach_methods.at_destroy(at);
		at = NULL;
	}

	return(at);
}

Attach_node *
mt_init_attach_node(list, node, at, statb)

	Attach_list	*list;
	Attach_node	*node;
	struct attach	*at;
	struct stat	*statb;

{
	Font_string_dims	font_size;
	CE_ENTRY	entry;	/* CE entry for file */
	char	*type;
	char	*label;
	char	*p;
	Server_image	icon;
	int	executable;

	executable = (int) attach_methods.at_get(at, ATTACH_EXECUTABLE);
	type = (char *) attach_methods.at_get(at, ATTACH_DATA_TYPE);
	label = mt_attach_name(at);

	node->an_at = at;

	if (statb) {
		executable = ((S_ISREG(statb->st_mode) ||
				S_ISLNK(statb->st_mode)) &&
				MT_ISEXEC(statb->st_mode));
	} 

	/* Default icons in case CE calls fail */
	if (executable) {
		node->an_icon = application_icon;

		if (!strcmp(type, MT_CE_DEFAULT_TYPE)) {
			/* change the default name to an "executable" */
			attach_methods.at_set(at, ATTACH_DATA_TYPE,
				MT_CE_APPLICATION_TYPE);
			type = attach_methods.at_get(at, ATTACH_DATA_TYPE);
		}
	} else {
		node->an_icon = document_icon;
	}

	node->an_label_length = strlen(label);

	if (list) {
		xv_get(list->al_font, FONT_STRING_DIMS, label, &font_size);
		node->an_label_width  = font_size.width;
	}

	/* Get the entry for the type of file we have */
	if (Type_Namespace == NULL)
		return(node);

	if ((entry = ce_get_entry(Type_Namespace, 1, type)) == NULL)
		return(node);

	/* Get the application and icon for the type of file we have */
	if ((p = ce_get_attribute(Type_Namespace, entry, Type_Open)) != NULL)
	{
		node->an_application = (char *)strdup(p);
	}

	/* Get the TT open method */
	if ((p = ce_get_attribute(Type_Namespace, entry, Type_Open_Tt))
		!= NULL)
	{
		node->an_open_tt = (char *)strdup(p);
	}

	/* get the executable type */
	if ((p = ce_get_attribute(Type_Namespace, entry, Type_Executable))
		!= NULL)
	{
		if (! statb) {
			executable = 1;
		}
	}

	/* Generate icon image from the icon file */
	if ((p = ce_get_attribute(Type_Namespace, entry, Type_Icon)) != NULL) {
		if ((icon = mt_get_icon_image_from_file(p)) != NULL) {
			node->an_icon = icon;
		}
	}

	attach_methods.at_set(at, ATTACH_EXECUTABLE, executable);

	return(node);
}



/*
 * figure out if this is a text message or not.  We will mildly cheat,
 * and call anything "text" that does not have too many chars between
 * newlines.
 */
#ifdef NOTUSED
mt_is_text(buf, bufsize)

	char	*buf;
	int	bufsize;

{
	int count = 0;
	int maxcount = 900;	/* from RFC's -- mail line is at least 900 */

#ifdef DEBUG
	int largest = 0;
#endif

	while (bufsize-- > 0) {
		if (*buf++ == '\n') {
#ifdef DEBUG
			if (count > largest) largest = count;
#endif
			count = 0;
		} else {
			if (++count >= maxcount) return (FALSE);
		}
	}

DP(("mt_is_text: returning true.  largest line is %d\n", largest));

	return(TRUE);
}
#endif NOTUSED


Server_image
mt_get_icon_image_from_file(icon_file)

	char	*icon_file;

{
	char	fullpath[MAXPATHLEN + 1];
	char	errmsg[80];
	Server_image	image;

	/*
	 * Generate a server image from an iconedit file
	 */

	ds_expand_pathname(icon_file, fullpath);
	image = (Server_image) icon_load_svrim(fullpath, errmsg);

	return(image);
}

mt_init_default_attach_icons()

{
	/*
	 * Get the default document and executable icons
	 */
	document_icon = (Server_image)xv_create(NULL, SERVER_IMAGE,
		SERVER_IMAGE_BITS,      document_image,
		SERVER_IMAGE_DEPTH,     1,
		XV_WIDTH,               MT_ATTACH_ICON_W,
		XV_HEIGHT,              MT_ATTACH_ICON_H,
		0);

	application_icon = (Server_image)xv_create(NULL, SERVER_IMAGE,
		SERVER_IMAGE_BITS,      application_image,
		SERVER_IMAGE_DEPTH,     1,
		XV_WIDTH,               MT_ATTACH_ICON_W,
		XV_HEIGHT,              MT_ATTACH_ICON_H,
		0);
}

