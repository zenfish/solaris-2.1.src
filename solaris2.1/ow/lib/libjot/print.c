/*
 *	@(#)print.c 1.9 92/08/31 Copyright 1990-91 Sun Microsystems
 *
 * This file is a product of Sun Microsystems, Inc. and is provided for
 * unrestricted use provided that this legend is included on all tape
 * media and as a part of the software program in whole or part.  Users
 * may copy or modify this file without charge, but are not authorized to
 * license or distribute it to anyone else except as part of a product
 * or program developed by the user.
 * 
 * THIS FILE IS PROVIDED AS IS WITH NO WARRANTIES OF ANY KIND INCLUDING THE
 * WARRANTIES OF DESIGN, MERCHANTIBILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE, OR ARISING FROM A COURSE OF DEALING, USAGE OR TRADE PRACTICE.
 * 
 * This file is provided with no support and without any obligation on the
 * part of Sun Microsystems, Inc. to assist in its use, correction,
 * modification or enhancement.
 * 
 * SUN MICROSYSTEMS, INC. SHALL HAVE NO LIABILITY WITH RESPECT TO THE
 * INFRINGEMENT OF COPYRIGHTS, TRADE SECRETS OR ANY PATENTS BY THIS FILE
 * OR ANY PART THEREOF.
 * 
 * In no event will Sun Microsystems, Inc. be liable for any lost revenue
 * or profits or other special, indirect and consequential damages, even
 * if Sun has been advised of the possibility of such damages.
 * 
 * Sun Microsystems, Inc.
 * 2550 Garcia Avenue
 * Mountain View, California  94043
 */

#include <stdio.h>
#include <jot/jot.h>

/* Font style sheets.  Basically, to more closely conform to the
   adobe structured document format, we need to keep track of the
   fonts that we use on each page, as well as overall in the
   document.  Sizes don't matter here, just font names.  So we
   implement this as an array of pointers to fonts (using
   Bytestings of course).

   As the that postscript is generated we build up the list of
   fonts used.  When a font is used (JotView_usefont) that calls
   the JotPrint_usefont.  It checks to see if that particular font
   has been used on the current page, and if not,
   fontfont/scalefont's that font for the first time and gives it
   a unique name on the printer.  It also adds the font to the
   list of fonts families used on the page, for the page header.
   At the end of a page this list is output in the page trailer.  */

/* Font and its corresponding name, on the current page. */

struct page_font {
    Jot_font	*font;	/* font we're talking about */
    int		name;	/* postscript name /Fn, where n = name */
};

#define named_font_ref(i) \
    ((struct page_font *) &Bytestring_CharAt(&named_page_fonts, \
					     (i) * sizeof(struct page_font)))

static Bytestring   named_page_fonts;
static int	    n_named_page_fonts = -1;

struct font_sheet {
    Bytestring	*fonts;
    int		nfonts;
};

static struct font_sheet    page_fonts = {0}, total_fonts = {0};

#define font_ref(s, i) \
    (* ((Jot_font **) &Bytestring_CharAt((s)->fonts, i * sizeof (Jot_font *))))

static void
clear_named_fonts()
{
    if (n_named_page_fonts == -1) {
	Bytestring_Initialize(&named_page_fonts, sizeof (struct page_font));
	n_named_page_fonts = 0;
    } else {
	Bytestring_Delete(&named_page_fonts, 0,
			  Bytestring_Length(&named_page_fonts));
	n_named_page_fonts = 0;
    }
}

static void
deffont(JotView *v, struct page_font *pf)
{
    FILE    *fp = JotView_File(v);

    fprintf(fp, "/F%d %d /%s DF\n", pf->name, pf->font->size, pf->font->name);
}

static void
usefont(JotView *v, struct page_font *pf)
{
    FILE	*fp = JotView_File(v);
    static char	*setfont = 0;

    if (setfont == 0)
	setfont = JotPrint_OpEncoding("setfont");

    fprintf(fp, "F%d %s\n", pf->name, setfont);
}

static void
add_font_internal(Jot_font *font, struct font_sheet *sheet)
{
    Jot_font	*f;
    int		i;

    for (i = 0; i < sheet->nfonts; i++) {
	f = font_ref(sheet, i);
	if (strcmp(f->name, font->name) == 0)
	    return;
    }
    Bytestring_Insert(sheet->fonts, 0, (char *) &font, sizeof (font));
    sheet->nfonts += 1;
}

static void
addfont(Jot_font *f)
{
    add_font_internal(f, &page_fonts);
    add_font_internal(f, &total_fonts);
}

static void
clear_font_sheet(struct font_sheet *s)
{
    if (s->fonts == 0)
	s->fonts = Bytestring_New(24);
    else {
	Bytestring_Delete(s->fonts, 0, Bytestring_Length(s->fonts));
	s->nfonts = 0;
    }
}

static void
mention_fonts(FILE *fp, struct font_sheet *fs, char *heading)
{
    Jot_font	*f;
    int		i, len = 0;

    fputs(heading, fp);
    len = strlen(heading);
    for (i = 0; i < fs->nfonts; i++) {
	int slen;

	f = font_ref(fs, i);
	slen = strlen(f->name);
	if (len + slen >= 80 && len != 0) {
	    fputs("\n%%+ ", fp);
	    len = 0;
	}
	fprintf(fp, "%s ", f->name);
	len += 1 + slen;
    }
    putc('\n', fp);
}

/* Printing is a JotView method.  The way printing works is by
   creating a new canvas of type Jot_Printer, reshaping it to
   the size specified by the printer dialogue box, and then
   formatting pages one at a time to a file, instead of to a
   NeWS connection.  The print_view copies the default formatter
   information from the view we're printing, so that it gets the
   font and default line style, etc., right. */

static struct prolog_operator {
    char    *op, *sname;	    /* operator and short name */
} Operators[] = {
    "show", "S",
    "widthshow", "WS",
    "setrgbcolor", "SC",
    "setfont", "SF",
    "moveto", "M",
    "lineto", "L",
    "stroke", "ST",
    0
};

extern char *getenv(char *name);

static void
Printer_Prolog(FILE *fp)
{
    time_t  now;
    char    *user;
    int	    i;

    (void) time(&now);
    fputs("%!PS-Adobe-2.0\n", fp);
    fputs("%%Creator: Jot-1.0\n", fp);
    fprintf(fp, "%%%%CreationDate: %s", ctime(&now));
    if ((user = getenv("USER")) != 0)
	fprintf(fp, "%%%%For: %s\n", user);
    fputs("%%Pages: (atend)\n"
	  "%%DocumentFonts: (atend)\n"
	  "%%EndComments\n"
/*	  "/PROLOGUE 128 dict dup begin def\n" */
	  "/bdef{bind def}bind def\n"
	  "/BP{/pagesave save def}bdef\n"
	  "/EP{pagesave restore showpage}bdef\n"
	  "/encodefont where{pop}{\n"
	  "/ISOLatin1Encoding[StandardEncoding 0 45 getinterval aload pop\n"
	  " /minus StandardEncoding 46 98 getinterval aload pop\n"
	  " /dotlessi/grave/acute/circumflex/tilde/macron/breve/dotaccent/dieresis/.notdef\n"
	  " /ring/cedilla/.notdef/hungarumlaut/ogonek/caron/space/exclamdown/cent/sterling\n"
	  " /currency/yen/brokenbar/section/dieresis/copyright/ordfeminine/guillemotleft\n"
	  " /logicalnot/hyphen/registered/macron/degree/plusminus/twosuperior\n"
	  " /threesuperior/acute/mu/paragraph/periodcentered/cedilla/onesuperior\n"
	  " /ordmasculine/guillemotright/onequarter/onehalf/threequarters/questiondown\n"
	  " /Agrave/Aacute/Acircumflex/Atilde/Adieresis/Aring/AE/Ccedilla/Egrave/Eacute\n"
	  " /Ecircumflex/Edieresis/Igrave/Iacute/Icircumflex/Idieresis/Eth/Ntilde/Ograve\n"
	  " /Oacute/Ocircumflex/Otilde/Odieresis/multiply/Oslash/Ugrave/Uacute/Ucircumflex\n"
	  " /Udieresis/Yacute/Thorn/germandbls/agrave/aacute/acircumflex/atilde/adieresis\n"
	  " /aring/ae/ccedilla/egrave/eacute/ecircumflex/edieresis/igrave/iacute\n"
	  " /icircumflex/idieresis/eth/ntilde/ograve/oacute/ocircumflex/otilde/odieresis\n"
	  " /divide/oslash/ugrave/uacute/ucircumflex/udieresis/yacute/thorn/ydieresis]def\n"
	  "/encodefont{load exch dup length dict begin{1\n"
	  " index/FID ne{def}{pop pop}ifelse}forall/Encoding exch def\n"
	  " currentdict end/jottemp exch definefont}bdef\n"
	  "}ifelse\n"
	  "/DF{findfont exch scalefont\n"
	  " dup/Encoding get StandardEncoding eq{/ISOLatin1Encoding encodefont}if\n"
	  " def}bdef\n"
	  "/ldef{load def}bdef\n"
	  ,fp);
    for (i = 0; Operators[i].op != 0; i++)
	fprintf(fp, "/%s/%s ldef\n", Operators[i].sname, Operators[i].op);
    fputs("%%EndProlog\n", fp);
}

char *
JotPrint_OpEncoding(char *op)
{
    int	i;

    for (i = 0; Operators[i].op != 0; i++)
	if (strcmp(op, Operators[i].op) == 0)
	    return Operators[i].sname;
    return 0;
}

static void
Printer_BeginPage(FILE *fp, int page)
{
    fprintf(fp, "%%%%Page: %d %d\n", page, page);
    fputs("%%PageFonts: (atend)\n", fp);
    fprintf(fp, "BP\n");
    clear_font_sheet(&page_fonts);
    clear_named_fonts();
}

static void
Printer_EndPage(FILE *fp)
{
    fputs("EP\n%%PageTrailer\n", fp);
    mention_fonts(fp, &page_fonts, "%%PageFonts: ");
}

static void
Printer_Trailer(FILE *fp, int pages)
{
    fputs("%%Trailer\n", fp);
    fprintf(fp, "%%%%Pages: %d\n", pages);
    mention_fonts(fp, &total_fonts, "%%DocumentFonts: ");
/*  fprintf(fp, "end\n"); */
}

void
JotView_Print(JotView *v, FILE *fp)
{
    JotView		*print_view;
    JotText		*text;
    int			pos, limit, page;

    text = JotView_Text(v);
    print_view = JotView_New(text, FALSE);
    JotView_SetMargins(print_view, v->borders.left, v->borders.right,
		       v->borders.top, v->borders.bottom);
    JotView_SetShape(print_view, v->width, v->height);
    JotView_File(print_view) = fp;
    print_view->printer_match = TRUE;

    clear_font_sheet(&total_fonts);
    pos = 0;
    page = 0;
    limit = JotText_Characters(text);
    Printer_Prolog(fp);
    while (pos < limit) {
	JotSpan_QuickSetP(print_view->top, pos);
	page += 1;
	Printer_BeginPage(fp, page);
	JotView_Redisplay(print_view, FALSE);
	Printer_EndPage(fp);
	JotView_DamageView(print_view);
	pos = print_view->bottom + 1;
    }
    Printer_Trailer(fp, page);
    JotView_Free(print_view);
}

static void
decode_ps_string(FILE *fp, char *string, int length)
{
    int	c;

    putc('(', fp);
    while (--length >= 0) {
	c = *(unsigned char *) string++;
	if (c >= 128)
	    fprintf(fp, "\\%03o", c);
	else {
	    if (c == ')' || c == '(' || c == '\\')
		putc('\\', fp);
	    putc(c, fp);
	}
    }
    putc(')', fp);
}

static void
JotPrint_show(JotView *v, char *string, int length)
{
    static char	*show = 0;
    FILE	*fp = JotView_File(v);

    if (show == 0)
	show = JotPrint_OpEncoding("show");

    decode_ps_string(fp, string, length);
    fprintf(fp, " %s\n", show);
}

static void
JotPrint_widthshow(JotView *v, char *string, int length, fixed spshim)
{
    static char	*widthshow = 0;
    FILE	*fp = JotView_File(v);

    if (widthshow == 0)
	widthshow = JotPrint_OpEncoding("widthshow");
    fprintf(fp, "%g 0 32 ", floatfr(spshim));
    decode_ps_string(fp, string, length);
    fprintf(fp, " %s\n", widthshow);
}

static void
JotPrint_setcolor(JotView *v, JotColor *c)
{
    static char	*setcolor = 0;
    FILE	*fp = JotView_File(v);

    if (setcolor == 0)
	setcolor = JotPrint_OpEncoding("setrgbcolor");
    fprintf(fp, "%g %g %g %s\n", (float) c->r / 255,
	    (float) c->g / 255, (float) c->b / 255,
	    setcolor);
}

static void
JotPrint_usefont(JotView *v, Jot_font *f)
{
    struct page_font	*pf, new;
    int			i;

    addfont(f);
    for (i = 0; i < n_named_page_fonts; i++) {
	pf = named_font_ref(i);
	if (pf->font == f) {
	    usefont(v, pf);
	    return;
	}
    }
    new.font = f;
    new.name = n_named_page_fonts++;
    Bytestring_Insert(&named_page_fonts, 0, (char *) &new, sizeof (new));
    pf = named_font_ref(0);
    deffont(v, pf);
    usefont(v, pf);
}

static void
JotPrint_moveto(JotView *v, fixed x, fixed y)
{
    static char	*moveto = 0;
    FILE	*fp = JotView_File(v);

    if (moveto == 0)
	moveto = JotPrint_OpEncoding("moveto");
    fprintf(fp, "%g %g %s\n", floatfr(x), floatfr(y), moveto);
}

static void
JotPrint_lineto(JotView *v, fixed x, fixed y)
{
    static char	*lineto = 0;
    FILE	*fp = JotView_File(v);

    if (lineto == 0)
	lineto = JotPrint_OpEncoding("lineto");
    fprintf(fp, "%g %g %s\n", floatfr(x), floatfr(y), lineto);
}

static void
JotPrint_stroke(JotView *v)
{
    static char	*stroke = 0;
    FILE	*fp = JotView_File(v);

    if (stroke == 0)
	stroke = JotPrint_OpEncoding("stroke");
    fprintf(fp, "%s\n", stroke);
}

Jot_device_ops JotPrint_Ops = {
    &JotPrint_show, &JotPrint_widthshow,
    &JotPrint_setcolor, &JotPrint_usefont,
    &JotPrint_moveto, &JotPrint_lineto, &JotPrint_stroke
};
