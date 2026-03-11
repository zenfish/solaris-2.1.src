#ifndef lint
static char     sccsid[] = "@(#)@(#)diagscrnprnt.c 2.9 92/05/26 Copyright 1987-1990 Sun Microsystems Inc.";
#endif /*not lint*/

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 * All Rights Reserved
 */

/*
 * syntax % diagscrnprnt <filename> [v] 
 * 				     v = verbose mode
 */
#include "diagscrnprnt.h"
#ifdef SVR4
#include <pixrect/rasterfile.h>
#else
#include <rasterfile.h>
#endif SVR4

#define	MAX_MAP_LENGTH	256

main(argc, argv)
int	argc;
char	**argv;
{
    extern int	optind;
    extern char		*getenv();
    u_char		display_name[25];
    char		*disp_name;
    char		*printer;
    char		*openwin_path;
    u_char		r[256], g[256], b[256];
    int			i, map_length, get_cmap,
                        xloc, yloc, width, height, verbose;
    FILE		*file;
    Window		xid;
    Display		*display;
    XImage		*ximage;
    Colormap		cmap;
    XColor		xcolors[256];
    u_char    		hostname[30];
    u_char    		printbuf[120];
    char 		*tmpname="/tmp/sundiag.XXXXXX";
    char 		*trpname="/tmp/sundiag.XXXXXX";


    if( (gethostname(hostname, 29) == -1) )
	fprintf(stderr, "couldn't get hostname\n");

    /* get DISPLAY environment variable */ 
    disp_name = getenv("DISPLAY"); 
    if (disp_name == '\0') 
      sprintf((char *)display_name, "%s:0", hostname); 

    else if (*disp_name == ':') 
      sprintf((char *)display_name,"%s:0", hostname); 
    else 
    { 
      for ( i=0 ; *disp_name != '\0' ; disp_name++, i++) 
	display_name[i] = *disp_name ; 
      display_name[++i] = '\0'; 
    }

    /* Open up the Display, and get the root window */
    if ((display = XOpenDisplay((char *)display_name)) == NULL) 
    { 
      fprintf(stderr,"Could not open the display %s.0\n", display_name); 
      exit(-1);
    }
    xid = RootWindow(display, DefaultScreen(display));

    /* Set the defaults */
    xloc = yloc = 0;
    width = DisplayWidth(display, DefaultScreen(display));
    height = DisplayHeight(display, DefaultScreen(display));

    /* Get the printer name and check for the verbose flag */
    printer = argv[1] ;
    verbose = 0; 
    if ( (argv[2]) != NULL && *argv[2] == 'v') 
      verbose++;

    /* Use intermediate temp files */
    mktemp(tmpname);
    file = fopen(tmpname, "w");
    mktemp(trpname);

    /* Grab the server, get the section of the frame buffer, then release it */
    XGrabServer(display) ;
    ximage = XGetImage(display, xid,
		       xloc, yloc, width, height, AllPlanes, ZPixmap);
    XUngrabServer(display) ;

    if (ximage->depth == 8) 
    { 
      /* Get the frame buffer default colormap */ 
      cmap = DefaultColormap(display, DefaultScreen(display)); 
      for(i=0; i<MAX_MAP_LENGTH ; i++) 
        xcolors[i].pixel = i; 
      XQueryColors(display, cmap, xcolors, MAX_MAP_LENGTH); 

      /* Convert to u_char arrays */
      xcol2uchar(xcolors, MAX_MAP_LENGTH, r, g, b);

      /* Compress the colormap */
      map_length = cmap_compress(ximage, r, g, b, MAX_MAP_LENGTH);

      /* Save the image to a file */ 
      dump_ximage_to_file(file, ximage, r, g, b, map_length); 
    }
    else 
    {
      dump_ximage_to_file(file, ximage, NULL, NULL, NULL, 0); 
    }

    if (verbose) 
      prnt_info(xloc, yloc, ximage, map_length);	
    XDestroyImage(ximage);
    fclose(file);
    XCloseDisplay(display);
    
    /* get $OPENWINHOME path so we can get to where ras2ps lives */
    openwin_path = getenv("OPENWINHOME"); 

    /* $OPENWINHOME should always be defined */
    if (openwin_path != NULL)
    {
      /* scale and send the file to a tmp file */
      sprintf((char *)printbuf, "%s/bin/xview/rash -s7.5in 5.5in -m %s > %s ", openwin_path, tmpname, trpname);
      system((char *)printbuf);

      /* send the file to the printer */
#ifdef SVR4
      sprintf((char *)printbuf, "lp -c -d%s %s", printer, trpname);
#else
      sprintf((char *)printbuf, "lpr -s -r -P%s %s", printer, trpname);
#endif SVR4
      system((char *)printbuf);
    }
    if (verbose)
      fprintf(stderr, "printbuf contents = %s\n", printbuf);

    printbuf[0] = '\0';
#ifdef SVR4
    sprintf((char *)printbuf, "/bin/rm %s %s", tmpname, trpname);
#else
    sprintf((char *)printbuf, "/bin/rm %s", tmpname);
#endif SVR4
    system((char *)printbuf);
    exit(0);
}

/*
 * Dump the specified ximage and colour map to a file
 */
dump_ximage_to_file(file, ximage, r, g, b, map_length)
FILE	*file;
XImage	*ximage;
u_char	*r, *g, *b;
int	map_length;
{
    struct rasterfile rh;
    int offset;
    int rc;		/* Lint complains about this useful for
			 * debugging so I'll leave it in
			 */
    if(!ximage)
	return(-1);

    /* open the file for writing */
    rh.ras_magic = RAS_MAGIC;
    rh.ras_width = ximage->width;
    rh.ras_height = ximage->height;
    if (ximage->depth == 24)
	rh.ras_depth = 32;
    else
	rh.ras_depth = ximage->depth;
    rh.ras_type = RT_STANDARD;
    if(map_length == 0) { 
	rh.ras_maptype = RMT_NONE;
	rh.ras_maplength = 0;
    } else {
	rh.ras_maptype = RMT_EQUAL_RGB;
	rh.ras_maplength = 3*map_length;
    }

    /* 
     * Dump everything to the file 
     * 1. Calculate the amount of image data to be dumped
     * 2. The rasterfile header
     * 3. the colour map if there is one
     * 4. the image data
     */

    /* Keep the value of rc around for debugging purposes */
    rh.ras_length = ximage->bytes_per_line * ximage->height;
    rc = fwrite(&rh, sizeof(struct rasterfile), 1, file);
    if(rh.ras_maptype == RMT_EQUAL_RGB) {
	rc = fwrite(r, sizeof(u_char), map_length, file);
	rc = fwrite(g, sizeof(u_char), map_length, file);
	rc = fwrite(b, sizeof(u_char), map_length, file);
    }
    rc = fwrite(ximage->data, sizeof(char), rh.ras_length, file);
    return(0);
}

/*
 * convert an xcolor array to 3 u_char r,g,b arrays
 */
int
xcol2uchar(xcol, length, r, g, b)
XColor	*xcol;
int 	length;
u_char	*r, *g, *b;
{
    register int i;
    
    if(!xcol || !r || !g || !b)
	return(-1);
	
    for(i=0; i<length; i++) {
	r[i] = xcol[i].red>>8;
	g[i] = xcol[i].green>>8;
	b[i] = xcol[i].blue>>8;
    }
    return(0);
}

/*
 * Compress the color map of an 8-bit color image.
 * The value returned will be the new colormap length
 */
int
cmap_compress(ximage, rmap, gmap, bmap, cmap_length)
XImage	*ximage;
u_char	*rmap;
u_char	*gmap;
u_char	*bmap;
{
    register int		i,j;
    int			new_map_length, linebytes;
    register u_char	*pr_data;
    u_char		*r_in, *b_in, *g_in;
    u_char	      	histogram_in[MAX_MAP_LENGTH],
                        map_out[MAX_MAP_LENGTH];

    if(!ximage->data || !rmap || !gmap || !bmap)
	return(-1);

    /* Clear out the histogram array */
    bzero((u_char *)histogram_in, MAX_MAP_LENGTH);

    /* 
     * Copy the input colormaps to a tmp location and
     * then clear them out. The compressed maps will
     * then be returned to the caller
     */
    r_in = (u_char *)malloc(cmap_length);
    bcopy(rmap, r_in, cmap_length);
    bzero(rmap, cmap_length);

    g_in = (u_char *)malloc(cmap_length);
    bcopy(gmap, g_in, cmap_length);
    bzero(gmap, cmap_length);

    b_in = (u_char *)malloc(cmap_length);
    bcopy(bmap, b_in, cmap_length);
    bzero(bmap, cmap_length);
  
    /* build a histogram of the current image contents */
    pr_data = (u_char *)ximage->data;
    linebytes = ximage->bytes_per_line;
    for(i=0; i<ximage->height; i++) {
	for(j=0; j<ximage->width; j++)
	    histogram_in[pr_data[j]] = 1;
	pr_data += linebytes;
    }
  
    /* rebuild the colormap tables */
    for(i=0, j=0; i<cmap_length; i++) {
	if(histogram_in[i]) {
	    map_out[i] = j;
	    rmap[j] = r_in[i];
	    gmap[j] = g_in[i];
	    bmap[j] = b_in[i];
	    j++;
	}
    }
    new_map_length = j;
    free(r_in);
    free(g_in);
    free(b_in);

    /* Now rebuild the image according to the new map */
    pr_data = (u_char *)ximage->data;
    r_in = (u_char *)malloc(linebytes);
    for(i=0; i<ximage->height; i++) {
	g_in = r_in;
	bcopy(pr_data, r_in, linebytes);
	for(j=0; j<ximage->width; j++)
	    pr_data[j] = map_out[*g_in++];
	pr_data += linebytes;
    }
    free(r_in);
    return(new_map_length);
}

prnt_info(x, y, ximage, map_length)
int	x, y;
XImage	*ximage;
int	map_length;
{
    fprintf(stderr, "Frame buffer contents at %d %d,", x, y);
    fprintf(stderr, " width = %d, height = %d, depth = %d\n",
	    ximage->width, ximage->height, ximage->depth);
    fprintf(stderr, "dumped to a Sun rasterfile.\n");
    return;
}

