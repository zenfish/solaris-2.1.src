char	copyrite[] = 
"This file is a product of Sun Microsystems, Inc. and is provided for \n\
unrestricted use provided that this legend is included on all tape media \n\
and as a part of the software program in whole or part. Users may copy, \n\
modify or distribute this file at will. \n\
 \n\
THIS FILE IS PROVIDED AS IS WITH NO WARRANTIES OF ANY KIND INCLUDING THE \n\
WARRANTIES OF DESIGN, MERCHANTIBILITY AND FITNESS FOR A PARTICULAR \n\
PURPOSE, OR ARISING FROM A COURSE OF DEALING, USAGE OR TRADE PRAC- TICE. \n\
 \n\
This file is provided with no support and without any obligation on the part \n\
of Sun Microsystems, Inc. to assist in its use, correction, modification \n\
or enhancement. \n\
 \n\
SUN MICROSYSTEMS, INC. SHALL HAVE NO LIABILITY WITH RESPECT TO THE \n\
INFRINGEMENT OF COPYRIGHTS, TRADE SECRETS OR ANY PATENTS BY THIS FILE OR \n\
ANY PART THEREOF. \n\
 \n\
In no event will Sun Microsystems, Inc. be liable for any lost revenue or \n\
profits or other special, indirect and consequential damages, even if Sun \n\
has been advised of the possibility of such damages. \n\
 \n\
Sun Microsystems, Inc. 2550 Garcia Avenue Mountain View, California 94043 \n\
 \n\
Copyright (C) 1991 by Sun Microsystems. All rights reserved. \n\
";

/* cc -o xview_dnd2 xview_dnd2.c -I$(OPENWINHOME)/include -lxview -lolgx -lX11      */
/* if you use /usr/5bin/cc on 4.x.y you need to add the  -DSVR4 flag  */


#define MAX_ATOM_NAME_LEN 256

#include <sys/file.h>
#include <sys/param.h>
#include <xview/xview.h>
#include <xview/textsw.h>
#include <xview/panel.h>
#include <xview/dragdrop.h>	/* Must be included to use the drag and drop
				 * package */

char	*find_config_file();
char	*search_for();

int             natoms;
char		*filename = NULL;
int             getopt();
extern char	*optarg;
extern int      optind, opterr;
extern	char	*strrchr();
extern	char	*strdup();

Xv_opaque       frame;
Xv_opaque       panel;
Xv_opaque       textpane;
Xv_opaque       drag_object;
Xv_Server       My_server;
Display		*dpy;

typedef	struct	sel_request
{
	char	*name;
	Atom	atom;
	int	length;
	int	format;
	void	*data;
} Request;

get_info(sel, req)
Selection_requestor 	sel;
Request			*req;
{
	char	*name;

	if(req->name == NULL && req->atom == NULL)
	{
		return(FALSE);
	}

	if(req->name == NULL)
	{
		fflush(stdout);
		name = XGetAtomName(dpy, req->atom);
		req->name = strdup(name);
		XFree(name);		
	}
	
	if(req->atom == NULL)
	{
		req->atom = xv_get(My_server, SERVER_ATOM, req->name);
	}

	if(strcmp(req->name, "DELETE") == 0 ||
	   strcmp(req->name, "_SUN_DRAGDROP_DONE") == 0 ||
	   strcmp(req->name, "_SUN_SELECTION_END") == 0)
	{
		req->length = 0;
		req->format = 32;
		return(TRUE);
	}

	xv_set(sel, SEL_TYPE, req->atom, NULL);
	req->data = (void *)xv_get(sel, SEL_DATA, &req->length, &req->format);
	if (req->length == SEL_ERROR || req->data == NULL)
	{
		return(FALSE);
	}
	else
	{
		return(TRUE);
	}
}

/*
 * Display appropriate information to the text subwindow
 * regarding type of data
 */
void
display_info(req)
Request	*req;
{
	unsigned short		*fmt16;
	unsigned long		*fmt32;
	int			i;
	char			buffer[1000];

	sprintf(buffer, "\n%s\n", req->name);
	textsw_insert(textpane, buffer, strlen(buffer));

	sprintf(buffer, "\tlength = %ld\n", req->length);
	textsw_insert(textpane, buffer, strlen(buffer));

	sprintf(buffer, "\tformat = %d\n", req->format);
	textsw_insert(textpane, buffer, strlen(buffer));

	sprintf(buffer, "\tdata:");
	textsw_insert(textpane, buffer, strlen(buffer));
	switch(req->format)
	{
	case	0:
	case	8:
		textsw_insert(textpane, req->data, req->length);
		break;
	case	16:
		fmt16 = (unsigned short *)req->data;
		for(i = 0; i < req->length; i++)
		{
			sprintf(buffer, "%04X ", fmt16[i]);
			textsw_insert(textpane, buffer, strlen(buffer));
		}
		break;
	case	32:
		fmt32 = (unsigned long *)req->data;
		for(i = 0; i < req->length; i++)
		{
			sprintf(buffer, "%08X ", fmt32[i]);
			textsw_insert(textpane, buffer, strlen(buffer));
		}
		break;
	default:
		sprintf(buffer, "Unknown format %d", req->format);
		textsw_insert(textpane, buffer, strlen(buffer));
	}
	textsw_insert(textpane, "\n", 1);
}

/*
 * Do this when receive a drop
 */
static void
drop_proc(item, value, event)
Xv_opaque       item;
unsigned int    value;
Event          *event;
{
	Selection_requestor sel;
	Request	req;
	Request	targets;
	Request	*target_list;
	Request	*t_item;
	char		atom_name[MAX_ATOM_NAME_LEN];
	char		buffer[1024];
	int		i, j, k;
	FILE		*fd, *fopen();
	int		found;

	/*
	 * allocate memory
         */
	memset(&req, '\0', sizeof(req));
	memset(&targets, '\0', sizeof(targets));

	/* 
	 * Get pointer to the drop selection
         */
	sel = xv_get(item, PANEL_DROP_SEL_REQ);

	/*
         * Reset the text subwindow
         */
	textsw_reset(textpane, 0, 0);

	/* 
	 * Perform the appropriate action
	 */
	switch (event_action(event))
	{
	case ACTION_DRAG_MOVE:	/* they are moving the object */
		sprintf(buffer, "Drag MOVE\n");
		textsw_insert(textpane, buffer, strlen(buffer));
		break;
	case ACTION_DRAG_COPY:	/* they are copying the object */
		sprintf(buffer, "Drag COPY\n");
		textsw_insert(textpane, buffer, strlen(buffer));
		break;
	default:
		printf("unknown event %d\n", event_action(event));
		return;
	}

	/* A request to get the list of items and print it out */
	targets.name = "TARGETS";
	if(!get_info(sel, &targets))
	{
		sprintf(buffer, "*** Unable to get TARGETS list.\n");
		textsw_insert(textpane, buffer, strlen(buffer));
		return;
	}
	sprintf(buffer, "TARGETS contains %d atom%s\n",
			targets.length, (targets.length == 1)?"":"s");
	textsw_insert(textpane, buffer, strlen(buffer));

	/*
	 * Allocate space for target list
         */
	target_list = (Request *)malloc(targets.length*sizeof(Request));
	memset(target_list, '\0', targets.length*sizeof(Request));

	/*
	 * Get the appropriate atoms from the target data
	 * and print them in the text subwindow
         */
	t_item = target_list;
	for(i = 0; i < targets.length; i++)
	{
		t_item->atom = ((Atom *)targets.data)[i];
		if(!get_info(sel, t_item))
		{
			sprintf(buffer, "NOT FOUND->\t%s\n", t_item->name);
			textsw_insert(textpane, buffer, strlen(buffer));
		}
		else
		{
			sprintf(buffer, "\t\t%s\n", t_item->name);
			textsw_insert(textpane, buffer, strlen(buffer));
		}
		t_item++;
	}

	for(i = 0; i < targets.length; i++)
	{
		display_info(target_list[i]);
	}

	if ((fd = fopen(filename, "r")) != NULL)
	{
		sprintf(buffer, "\n\nThe atoms you specified are:\n");
		textsw_insert(textpane, buffer, strlen(buffer));
	
		while ((fgets(atom_name, MAX_ATOM_NAME_LEN - 1, fd)) != NULL)
		{
			atom_name[strlen(atom_name)-1] = '\0';
			found = FALSE;
			for(i = 0; i < targets.length; i++)
			{
				if(strcmp(atom_name, target_list[i].name) == 0)
				{
					found = TRUE;
					break;
				}
			}
			if(!found)
			{
				req.name = atom_name;
				if(get_info(sel, req))
				{
					display_info(req);
				}
				else
				{
					sprintf(buffer, "Not found %s\n", 
							req.name);
					textsw_insert(textpane, buffer, 
							strlen(buffer));
				}
			}	
		}
		fclose(fd);
	}

	for(i = 0; i < targets.length; i++)
	{
		free(target_list[i].name);
	}
	free(target_list);
}

/* 
 * Do the proper cleanup and destoying 
 */
Notify_value
destroy_func(client, status)
Notify_client   client;
Destroy_status  status;
{
	switch(status)
	{
	case	DESTROY_CHECKING:
		break;
	case	DESTROY_CLEANUP:
		textsw_reset(textpane, 0, 0);
		return(notify_next_destroy_func(client, status));
		break;
	case	DESTROY_SAVE_YOURSELF:
		break;
	case	DESTROY_PROCESS_DEATH:
		break;
	}
	return(NOTIFY_DONE);
}

main(argc, argv)
int             argc;
char          **argv;
{
	int             i, errflg;
	char            c;

	/*
	 * check for options
	 */
	errflg = 0;

	while ((c = getopt(argc, argv, "f:")) != -1)
		switch (c)
		{
		case 'f':	/* filename */
			filename = find_config_file(optarg,"DND_TEST",argv[0]);
			break;
		case '?':
			errflg++;
			break;
		}
	if (errflg)
	{
		fprintf(stderr, "usage: %s [-f filename]\n", argv[0]);
		exit(2);
	}

	if (filename == NULL)
	{			/* use the default */
		filename =find_config_file("selected.atoms","DND_TEST",argv[0]);
	}

	/*
         * Initialize XView
         */
	My_server = xv_init(XV_INIT_ARGC_PTR_ARGV, &argc, argv, NULL);

	/*
	 * Create a Frame
         */
	frame = xv_create(NULL, FRAME,
			  XV_WIDTH, 584,
			  XV_HEIGHT, 688,
			  XV_LABEL, "Drag-n-Drop Demo",
			  FRAME_SHOW_FOOTER, FALSE,
			  FRAME_SHOW_RESIZE_CORNER, TRUE,
			  NULL);

	/*
         * Get display pointer
         */
	dpy = (Display *) xv_get(frame, XV_DISPLAY);

	/* 
	 * Create a panel
         */
	panel = xv_create(frame, PANEL,
			  XV_X, 0,
			  XV_Y, 0,
			  XV_WIDTH, WIN_EXTEND_TO_EDGE,
			  XV_HEIGHT, 68,
			  WIN_BORDER, FALSE,
			  NULL);

	/*
	 * Create a text subwindow
         */
	textpane = xv_create(frame, TEXTSW,
			     XV_X, 0,
			     XV_Y, 66,
			     XV_WIDTH, WIN_EXTEND_TO_EDGE,
			     XV_HEIGHT, WIN_EXTEND_TO_EDGE,
			     OPENWIN_SHOW_BORDERS, TRUE,
			     TEXTSW_CONTENTS,	copyrite,
			     NULL);

	window_fit(frame);

	notify_interpose_destroy_func(frame, destroy_func);

	/*
	 * Create drag object
	 */
	drag_object = xv_create(panel, DRAGDROP, NULL);

	/*
	 * Create panel drop targe
	 */
	xv_create(panel, PANEL_DROP_TARGET,
		  XV_X, 50,
		  PANEL_DROP_DND, drag_object,
		  PANEL_NOTIFY_PROC, drop_proc,
		  PANEL_DROP_FULL, FALSE,
		  NULL);

	/*
	 * Turn control over to XView.
	 */
	xv_main_loop(frame);
	exit(0);
}

/*
 * search for a directory in a path.  This is a simplified version of
 * search.c
 * 
 * search_for(name,path,path,path...,NULL)
 *	char	*name ;
 *	char	*path... ;
 * 
 * This function accepts one or more directory paths in the formats
 *	"path:path:path"
 *	"$NAME"
 * and returns the first directory that can be
 * found. In the second form (path starts with '$'), the variable is taken as
 * the name of an evironment variable (such as $PATH, $MANPATH, etc.) to be
 * checked.
 */

char *
search_for(va_alist)
va_dcl
{
	char           *file, *cur_path;
	register char  *beg_ptr, *end_ptr;
	char           *getenv();
	int             len;
	static char     path[MAXPATHLEN];
	struct stat     buf;
	va_list         args;

	va_start(args);

	file = va_arg(args, char *);

	cur_path = va_arg(args, char *);
	while (cur_path != NULL)
	{
		if (*cur_path == '$')
			cur_path = getenv(cur_path + 1);
		while (cur_path != NULL)
		{
			end_ptr = strchr(cur_path, ':');
			if(end_ptr)
			{
				strncpy(path, cur_path, end_ptr-cur_path);
				path[end_ptr-cur_path] = 0;
				end_ptr++;
			}
			else
			{
				strcpy(path, cur_path);
			}
			strcat(path, "/");
			strcat(path, file);

			if (access(path, R_OK) == 0)
				return path;
			cur_path = end_ptr;
		}
		cur_path = va_arg(args, char *);
	}

	va_end(args);
	return NULL;
}

char	*
find_config_file(file_name, env_var, arg0)
char	*file_name;
char	*env_var;
char	*arg0;
{
	char	*path;
	char	buff[MAXPATHLEN];
	char	*c;

	/* if environment variable is set */
	if((path = (char *)search_for(file_name, env_var, 0)) != NULL)
	{
	}
	else if (arg0[0] == '/') /* if absolute path */
	{
		strcpy(buff, arg0);
		c = strrchr(buff, '/');
		c++;
		strcpy(c, file_name);
		path = buff;
	}
	else if(c = strrchr(arg0, '/')) /* if relative path */
	{
		if(!getcwd(buff, sizeof(buff)))
		{
			perror("pwd");
			return(NULL);
		}
		strcat(buff, "/");
		strcat(buff, arg0);
		c = strrchr(buff, '/');
		c++;
		strcpy(c, file_name);
		path = buff;
	}
	else /* look in the path env. var. (where this prg. was found) */
	{
		path = (char *)search_for(arg0, "$PATH", 0);
		c = strrchr(path, '/');
		c++;
		strcpy(c, file_name);
	}

	if(access(path, R_OK) == 0) /* file does exist */
	{
		return(strdup(path));
	}
	else
	{
		return(NULL); /* file not  either */
	}
}

