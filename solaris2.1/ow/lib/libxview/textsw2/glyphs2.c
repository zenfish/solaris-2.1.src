/*
 *	glyphs.c	-- example program to use glyphs on lines in textsw
 *
 *	this is a program that creates a textsw and renders some glyphs into 
 *	the content of it. the glyphs rendered are simple 16x16 images that
 *	started their lives as cursors in SunView land and have been grabbed 
 *	for this demo program. 
 *
 *	editoral comment: the glyphs that were put into the textsw apparently
 *	were designed for somewhat limited purposes. these purposes appear to
 *	be for dbxtool, mailtool and sched. the functionality allows the user
 *	to position glyphs at the beginning of the line or the start of the 
 *	first word in the line. although there is a documented method to render
 *	the glyphs at the end of the line my tests of this functionality did
 *	not work correctly for me.
 *
 *	Jim Becker	2/27/90
 */

#include <stdio.h>
#include <ctype.h>
#include <strings.h>
#include <sys/types.h>
#include <xview/attr.h>
#include <xview/defaults.h>
#include <xview/xview.h>
#include <xview/scrollbar.h>
/*#include <xview/tty.h> */
/*#include <xview/termsw.h> */
/*#include <xview/textsw.h> */
#include <xview/textsw2.h>
/*#include <xview_private/txt2_impl.h> */


#define	MAX_GLYPHS	30

/*
 *	static data structures for some of the arrows to use
 */
static short image_data10[] = {
        0x0F00, 0x30C0, 0x4020, 0x4020, 0x8010, 0x8610, 0x8610, 0x8010,
        0x4020, 0x4020, 0x30C0, 0x0F00, 0x0000, 0x0000, 0x0000, 0x0000
};

static short image_data12[] = {
        0x7FFE, 0x4002, 0x200C, 0x1A38, 0x0FF0, 0x07E0, 0x03C0, 0x0180,
        0x0180, 0x0240, 0x0520, 0x0810, 0x1108, 0x23C4, 0x47E2, 0x7FFE
};

static short image_data14[] = {
        0x01F8, 0x0206, 0x7FF1, 0x8008, 0xB148, 0xB228, 0xB148, 0xB228,
        0xB148, 0xB228, 0xB148, 0x8008, 0x8008, 0x8008, 0x8008, 0xFFF8
};

static short image_data16[] = {
        0xFFFF, 0x8889, 0xA223, 0xA223, 0x8889, 0x8889, 0xA223, 0xA223,
        0x8889, 0x8889, 0xA223, 0xA223, 0x8889, 0x8889, 0xA223, 0xFFFF
};

mpr_static(image16, 16, 16, 1, image_data16);
mpr_static(image14, 16, 16, 1, image_data14);
mpr_static(image12, 16, 16, 1, image_data12);
mpr_static(image10, 16, 16, 1, image_data10);

static struct pixrect *imagearr[4] = {
	&image16, &image14, &image12, &image10
};

/*
 *	create some text to insert into buffer.. might as well be 
 *	something interesting..
 */

static	char	*message[]	= {

"\n		     Declaration of Independence\n\n",
"		  (Adopted in Congress 4 July 1776)\n\n",
"   The Unanimous Declaration of the Thirteen United States of America\n",
"\n",

"When, in the course of human events, it becomes necessary for one ",
"people to dissolve the political bonds which have connected them with ",
"another, and to assume among the powers of the earth, the separate and ",
"equal station to which the laws of nature and of nature's God entitle ",
"them, a decent respect to the opinions of mankind requires that they ",
"should declare the causes which impel them to the separation. ",
"\n\n",
"We hold these truths to be self-evident, that all men are created ",
"equal, that they are endowed by their Creator with certain unalienable ",
"rights, that among these are life, liberty and the pursuit of ",
"happiness. That to secure these rights, governments are instituted ",
"among men, deriving their just powers form the consent of the ",
"governed. That whenever any form of government becomes destructive to ",
"these ends, it is the right of the people to alter or to abolish it, ",
"and to institute new government, laying its foundation on such ",
"principles and organizing its powers in such form, as to them shall ",
"seem most likely to effect their safety and happiness. Prudence, ",
"indeed, will dictate that governments long established should not be ",
"changed for light and transient causes; and accordingly all experience ",
"hath shown that mankind are more disposed to suffer, while evils are ",
"sufferable, than to right themselves by abolishing the forms to which ",
"they are accustomed. But when a long train of abuses and usurpations, ",
"pursuing invariably the same object evinces a design to reduce them ",
"under absolute despotism, it is their right, it is their duty, to ",
"throw off such government, and to provide new guards for their future ",
"security. --Such has been the patient sufferance of these colonies; ",
"and such is now the necessity which constrains them to alter their ",
"former systems of government. The history of the present King of ",
"Great Britain is a history of repeated injuries and usurpations, all ",
"having in direct object the establishment of an absolute tyranny over ",
"these states. To prove this, let facts be submitted to a candid ",
"world.",
"\n\n",
"<rest deleted>\n",
NULL };


static 	struct pixrect 	*image;
static	Textsw_mark 	glyph[MAX_GLYPHS];
static 	Frame 		base_frame;
static 	Textsw		textsw;
static	char		**nextline;
static	int		line;

static	Textsw_mark	textsw2_add_glyph_on_line();

main(argc, argv)
int argc;
char **argv;
{
/*        xv_init(NULL, XV_INIT_ARGC_PTR_ARGV, &argc, argv, 0);  */
        xv_init( XV_INIT_ARGC_PTR_ARGV, &argc, argv, 0); 

        base_frame = xv_create(NULL, FRAME,
			WIN_HEIGHT,		600,
			WIN_WIDTH,		800,
			0);

	if( base_frame == NULL ) {
		printf("xv_create returned NULL pointer for base frame create!!!\n");
		exit(1);
	}

        textsw = xv_create(base_frame, TEXTSW, WIN_IS_CLIENT_PANE, 0 );

	if( textsw == NULL ) {
		printf("xv_create returned NULL pointer for textsw create!!!\n");
		exit(1);
	}

	window_fit(textsw);

	/* insert the text that we have into the buffer, line at a time */
	for( nextline	= message;
	     *nextline != NULL;
	     nextline++ ){

		textsw2_insert( textsw, *nextline, strlen(*nextline) );
	}

	/* insert some glyphs into the buffer */
	for( line = 0; line < 2/*MAX_GLYPHS*/; line++ ) {

		image 		= imagearr[line%4];

		glyph[line]	= textsw2_add_glyph_on_line(textsw,
					   line+1, image, PIX_SRC^PIX_DST,
					   -image->pr_size.x, 0, 
					   TEXTSW_GLYPH_DISPLAY);
	}

	/* remove example, removes every third glyph */
/*	for( line = 0; line < MAX_GLYPHS; line += 3 ) {

		textsw2_remove_glyph(textsw, glyph[line], 1);

	}
*/
	/* enter main dispatch */
        window_main_loop(base_frame);

        exit(0);
}




