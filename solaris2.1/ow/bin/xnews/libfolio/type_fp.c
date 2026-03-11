#ident "@(#)type_fp.c	1.6 91/08/01 LIBFOLIO SMI"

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


#include	<server/server.h>
#include	<portable/portable.h>
#include	<portable/c_varieties.h>
#include	<server/osi.h>  

/*
 * Check if passed font has protection.
 */

#include <stdio.h>
#include <sys/param.h>
#include <sys/stat.h>
#include <sys/types.h>
#include "cdefs.h"
#include "frmath.h"
#include "f3io.h"
#include "font_prot.h"
#include "type_fp.h"

/* Externals */
extern sd_struct		*psd;
extern font_struct		*pfinfo;
extern PPSTR			pptag;

/* Function declarations */
enum return_types	is_font_accessible( /* char *fname, char *class, char *device */ );
enum return_types	is_licensed( /* char *fname, FILE *fp, char *class */ );
PSTR get_PSname( /* FILE *fp */ );
PSTR find_corresp_fname( /* PSTR tag */ );

/* External function declarations */
extern char	get_lic_state();

/* Alias for core 57 F3 outline fonts */
PSTR	NP_fonts[65] = {
			(PSTR)"np_fonts",
			(PSTR)"AvantGarde-Book",
			(PSTR)"AvantGarde-BookOblique",
			(PSTR)"AvantGarde-Demi",
			(PSTR)"AvantGarde-DemiOblique",
			(PSTR)"Bembo-Bold",
			(PSTR)"Bembo-BoldItalic",
			(PSTR)"Bembo-Italic",
			(PSTR)"Bembo",
			(PSTR)"Bookman-Demi",
			(PSTR)"Bookman-DemiItalic",
			(PSTR)"Bookman-Light",
			(PSTR)"Bookman-LightItalic",
			(PSTR)"Courier-Bold",
			(PSTR)"Courier-BoldOblique",
			(PSTR)"Courier-Oblique",
			(PSTR)"Courier",
			(PSTR)"GillSans-Bold",
			(PSTR)"GillSans-BoldItalic",
			(PSTR)"GillSans-Italic",
			(PSTR)"GillSans",
			(PSTR)"Helvetica-Bold",
			(PSTR)"Helvetica-BoldOblique",
			(PSTR)"Helvetica-Narrow-Bold",
			(PSTR)"Helvetica-Narrow-BoldOblique",
			(PSTR)"Helvetica-Narrow-Oblique",
			(PSTR)"Helvetica-Narrow",
			(PSTR)"Helvetica-Oblique",
			(PSTR)"Helvetica",
			(PSTR)"LucidaBright-Demi",
			(PSTR)"LucidaBright-DemiItalic",
			(PSTR)"LucidaBright-Italic",
			(PSTR)"LucidaBright",
			(PSTR)"Lucida-BrightDemiBold",
			(PSTR)"Lucida-BrightDemiBoldItalic",
			(PSTR)"Lucida-BrightItalic",
			(PSTR)"Lucida-Bright",
			(PSTR)"LucidaSans-Bold",
			(PSTR)"LucidaSans-BoldItalic",
			(PSTR)"LucidaSans-Italic",
			(PSTR)"LucidaSans-Typewriter",
			(PSTR)"LucidaSans-TypewriterBold",
			(PSTR)"LucidaSansTypewriter",
			(PSTR)"LucidaSansTypewriter-Bold",
			(PSTR)"LucidaSans",
			(PSTR)"NewCenturySchlbk-Bold",
			(PSTR)"NewCenturySchlbk-BoldItalic",
			(PSTR)"NewCenturySchlbk-Italic",
			(PSTR)"NewCenturySchlbk-Roman",
			(PSTR)"Palatino-Bold",
			(PSTR)"Palatino-BoldItalic",
			(PSTR)"Palatino-Italic",
			(PSTR)"Palatino-Roman",
			(PSTR)"Rockwell-Bold",
			(PSTR)"Rockwell-BoldItalic",
			(PSTR)"Rockwell-Italic",
			(PSTR)"Rockwell",
			(PSTR)"Symbol",
			(PSTR)"Times-Bold",
			(PSTR)"Times-BoldItalic",
			(PSTR)"Times-Italic",
			(PSTR)"Times-Roman",
			(PSTR)"ZapfChancery-MediumItalic",
			(PSTR)"ZapfDingbats",
			(PSTR)0
};

#ifdef STANDALONE
main(argc, argv)
int		argc;
char	**argv;
{
	int status = 0;

	if (argc < 3)
	{
		fprintf(stderr, "Usage: %s <font> <class> <device>\n", argv[0]);
		status = 1;
	}
	else
		status = (int)is_font_accessible(argv[1], argv[2], argv[3]);

	exit (status);
}
#endif

enum return_types
is_font_accessible(fname, class, device)
char	*fname;
char	*class;
char	*device;
{
	int			i, j;
	FILE		*fp;
	sd_struct	sd_buf;
	font_struct	fontinfo_buf[MAX_FONTS];
	spool_rec	*pspool;
	int			pv_exists = FALSE;
	STR			PS_name[MAXPATHLEN];
	enum return_types	is_font_licensed, retval = FONT_NOT_OK;

	psd = &sd_buf;
	pfinfo = fontinfo_buf;

	/*
	 * First, check to see whether or not the font file exists.  If is does,
	 * see if it requires a license for the passed device class.  If not,
	 * it's OK so we return FONT_OK.
	 *
	 */
	if (!is_font_there(fname))
		retval = CANNOT_STAT;
	else if ((fp = F3OPEN((char *)fname, "r")) == NULL) 
		retval = CANNOT_READ;
	else
	{
		if ((is_font_licensed = is_licensed(fname, fp, class)) == LICENSED)
		{
			/*
			 * Check the printer_validation file to first capture all valid fonts
			 * which require a license.  These fonts have already been licensed via
			 * fl and pv.
			 *
			 */
			pv_exists = is_pv_there();
			if (pv_exists && strcmp(class, dev_type[ANY]))
			{
				if (!parse_pv_info())
				{
					for (i = 0; i < psd->no_of_sds; i++)
						if (!strcmp(device, psd->spool_info[i].spool_dir))
							break;

					if (i == psd->no_of_sds)
						retval = FONT_NOT_OK;
					else
					{
						PSTR	tag_to_match, use_fname;
			
						strcpy(PS_name, get_PSname(fp));
						tag_to_match = psd->spool_info[i].spool_tag;
						pfinfo = fontinfo_buf;
						while (pfinfo->font_name)
						{
							use_fname = find_corresp_fname(tag_to_match);
							if (!strcmp(use_fname, (PSTR)PS_name))
								retval = FONT_OK;
							else
							{
								i = 0;
								while (NP_fonts[++i])
									if (!strcmp((PSTR)PS_name, NP_fonts[i]))
									{
										retval = FONT_OK;
										break;
									}
							}

							pfinfo++;
						}
					}
				}
				else
					retval = FONT_NOT_OK;
			}
			else
				retval = FONT_NOT_OK;
		}
		else
			retval = FONT_OK;

		if (pv_exists)
		{
			/* Free spool_dir, spool_tag and taglist memory allocations. */
			pspool = psd->spool_info;
			for (i = 0; i < psd->no_of_sds; i++, pspool++)
			{
				free(pspool->spool_dir);
				free(pspool->spool_tag);
				pspool->spool_dir = pspool->spool_tag = NULL;
			}
			for (pfinfo = fontinfo_buf; pfinfo->font_name; pfinfo++, pptag++)
			{
				pptag = (PPSTR)pfinfo->spool_tag;
				while (*pptag)
				{
					free(*pptag);
					*pptag++ = NULL;
				}
			}
		}

		F3CLOSE(fp);
	}

	return (retval);
}

enum return_types
is_licensed(fname, fp, class)
char	*fname;
FILE	*fp;
char	*class;
{
	int		i;
	ushort	lic_short;
	char	lic_flag;
	enum return_types	retval = NOT_LICENSED;

	lic_flag = get_lic_state(fp, fname);
	if (lic_flag != '\0')
	{
		lic_short = (ushort)(lic_flag - '0');
		/* Don't need to check - font is "free" */
		if (lic_short == 0 || !strcmp(class, dev_type[NONE]))
			retval = NOT_LICENSED;
		else if (!strcmp(class, dev_type[ANY]))
				retval = LICENSED;
		else
			for (i = 0; license_mask[i] > 0; i++)
			{
				if (lic_short & license_mask[i])
					switch ((char)(lic_short & license_mask[i]) + '0')
					{
						case PRINTER_LIC_ON:
							if (!strcmp(class, dev_type[PRINTER]))
								retval = LICENSED;
							break;

						case SCREEN_LIC_ON:
							if (!strcmp(class, dev_type[SCREEN]))
								retval = LICENSED;
							break;

						default:
							retval = LICENSED;
							break;
					}
			}
	}
	else
		retval = LICENSED;

	return (retval);
}

static PSTR
find_corresp_fname(tag)
PSTR	tag;
{
	int		i = 0;
	PPSTR	pptag;
	PSTR	retname = NULL;

	pptag = pfinfo->spool_tag;
	while (pptag[i])
		if (!strcmp((char *)pptag[i++], tag))
		{
			retname = pfinfo->font_name;
			break;
		}

	return (retname);
}

static
is_font_there(font)
char	*font;
{
	struct	stat	statbuf;
	int		retval = FALSE;
	extern	errno;

	if (stat(font, &statbuf) == 0)
		retval = TRUE;

	return(retval);
}

static
is_pv_there()
{
	PSTR	full_name = NULL;
	struct	stat	statbuf;
	int		retval = FALSE;

	full_name = build_filename(LIC_DIR, printer_valid);
	if (full_name != NULL)
	{
		if (stat((char *)full_name, &statbuf) == 0)
		{
			register off_t size = statbuf.st_size;

			if (size != 0)
				retval = TRUE;
		}

		free(full_name);
	}

	return(retval);
}

static PSTR
get_PSname(fp)
FILE	*fp;
{
	unsigned char	fontname[MAXPATHLEN];
	unsigned char	*pfname;

	pfname = fontname;

	/* go to beginning of output file */
	F3SEEK(fp, 0L, 0);

	/* go to beginning of comment section of header to grab 'true' font name */
	F3SEEK(fp, 2 * sizeof(long) + 1, 0);

	while (*(pfname - 1) != '\n')
		*pfname++ = getc(fp);

	*(pfname - 1) = '\0';

	return(fontname);
}
