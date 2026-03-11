/*	Copyright (c) 1988 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)place.c	1.5	92/07/14 SMI"	/* SVR4.0 6.2/18.2 */

/*
 * Map file parsing and input section to output segment mapping.
 */
#include	<string.h>
#include	"globals.h"
#include	"debug.h"

extern	List ecrit_list;

static CONST char
	* Errmsg_shut = "section %s has unknown type %x";

/*
 * Place a section into the mapfile structure.
 */
void
#ifdef	__STDC__
place_section(Ofl_desc * ofl, Is_desc * isp)
#else
place_section(ofl, isp)
	Ofl_desc *	ofl;
	Is_desc	*	isp;		/* section to place */
#endif
{
	Listnode *	lnp1;		/* node pointer */
	Listnode *	lnp2;		/* node pointer */
	Ent_crit *	entcr;		/* entrance criteria node pointer */
	Sg_desc	*	sgp;		/* segment descriptor pointer */
	Os_desc	*	osp;		/* output section descriptor pointer */
	char *		file;		/* file names */
	int		src_type; 	/* sort type of the input section */
	int		dst_type; 	/* sort type of an existing section */

	/*
	 * Traverse the entrance criteria list searching for a segment that
	 * matches the input section we have.  If an entrance criterion is set
	 * then there must be an exact match.  If we complete the loop without
	 * finding a segment, then sgp will be NULL.
	 */
	DBG_CALL((DBG_SEC_1, isp));
	sgp = NULL;
	for (LIST_TRAVERSE(&ecrit_list, lnp1, entcr)) {
		if (entcr->ec_name != NULL &&
		    strcmp(entcr->ec_name, isp->is_name) != SAME)
			continue;
		if (entcr->ec_type != SHT_NULL &&
		    entcr->ec_type != isp->is_shdr->sh_type)
			continue;
		if (entcr->ec_attrmask != 0 &&
		    (entcr->ec_attrmask & entcr->ec_attrbits) !=
		    (entcr->ec_attrmask & isp->is_shdr->sh_flags))
			continue;
		if (entcr->ec_files.head != NULL) {
			int ffound = 0;
			if (isp->is_file != NULL) {
				for (LIST_TRAVERSE(&(entcr->ec_files), lnp2,
				    file)) {
					if (file[0] == '*') {
						CONST char* basename;
						if ((basename =
						    strrchr(isp->
						    is_file->ifl_name, '/'))
						    == NULL)
							basename =
							    isp->is_file->
							    ifl_name;
						else if (basename[1] != '\0')
							basename++;

						if (strcmp(&file[1], basename)
						    == SAME)
							ffound = 1;
					} else {
						if (strcmp(file,
						    isp->is_file->ifl_name)
						    == SAME)
							ffound = 1;
					}
				}
				if (!ffound)
					goto contin;
			}
		}
		sgp = entcr->ec_segment;
		/*
		 *  Strip out the % from the section name in all cases
		 *  except when '-r' is used without '-M', and '-r' is used
		 *  with '-M' without the ?O flag.
		 */
		if ((rflag && (sgp->sg_order)) || Gflag || !rflag) {
			char *	cp;
			if ((cp = strchr(isp->is_name, '%')) != NULL) {
				char *	name;
				int	size = cp - isp->is_name;
				name = mymalloc(size + 1);
				(void) strncpy(name, isp->is_name, size);
				cp = name + size;
				*cp = '\0';
				isp->is_name = name;
			}
			isp->is_txtndx = entcr->ec_ndx;
		}
		if (sgp->sg_order)
			entcr->ec_used = TRUE;
		break;
contin:		/* CSTYLED */
		;
	}
	if (sgp == NULL)
		sgp = ((Ent_crit*) (ecrit_list.tail->data))->ec_segment;

	switch (isp->is_shdr->sh_type) {
	case SHT_DYNAMIC:
		src_type = 11;
		break;
	case SHT_PROGBITS:
		if (strcmp(isp->is_name, ".init") == SAME)
			src_type = 7;
		else if (strcmp(isp->is_name, ".got") == SAME)
			src_type = 10;
		else if (strcmp(isp->is_name, ".plt") == SAME)
			src_type = 8;
		else if (strcmp(isp->is_name, ".interp") == SAME)
			src_type = 0;
		else
			src_type = 9;
		break;
	case SHT_SYMTAB:
	case SHT_DYNSYM:
		src_type = 2;
		break;
	case SHT_STRTAB:
		if (strcmp(isp->is_name, ".strtab") == SAME)
			src_type = 3;
		else
			src_type = 4;
		break;
	case SHT_RELA:
		src_type = 5;
		break;
	case SHT_REL:
		src_type = 6;
		break;
	case SHT_HASH:
		src_type = 1;
		break;
	case SHT_SHLIB:
		src_type = 12;
		break;
	case SHT_NOTE:
		src_type = 13;
		break;
	case SHT_NOBITS:
		src_type = 14;
		break;
	default:
		if ((isp->is_shdr->sh_type >= SHT_LOUSER) &&
		    (isp->is_shdr->sh_type <= SHT_HIUSER))
			src_type = 1;
		else
			lderror(ERR_FATAL, Errmsg_shut, isp->is_name,
				isp->is_shdr->sh_type);
	}

	lnp2 = NULL;
	for (LIST_TRAVERSE(&(sgp->sg_osdescs), lnp1, osp)) {
		if (strcmp(isp->is_name, osp->os_name) == SAME &&
		    isp->is_shdr->sh_type == osp->os_shdr->sh_type &&
		    isp->is_shdr->sh_flags == osp->os_shdr->sh_flags) {
			/*
			 *  If is_txtndx == 0 then this section was not
			 *  seen in mapfile, so put it at the end.  If
			 *  is_txtndx != 0 and ?O turned on then check
			 *  to see where this section should be inserted.
			 */
			if ((sgp->sg_order) && (isp->is_txtndx != 0)) {
				Listnode *tlist;
				tlist = list_where(&(osp->os_isdescs),
				    isp->is_txtndx);
				if (tlist != NULL)
					(void) list_insert(tlist, isp);
				else
					(void) list_prepend(&(osp->os_isdescs),
					    isp);
			} else
				list_append(&(osp->os_isdescs), isp);
			isp->is_osdesc = osp;
			DBG_CALL((DBG_SEC_2, osp, sgp));
			return;
		}

		switch (osp->os_shdr->sh_type) {
		case SHT_DYNAMIC:
			dst_type = 11;
			break;
		case SHT_PROGBITS:
			if (strcmp(osp->os_name, ".init") == SAME)
				dst_type = 7;
			else if (strcmp(osp->os_name, ".got") == SAME)
				dst_type = 10;
			else if (strcmp(osp->os_name, ".plt") == SAME)
				dst_type = 8;
			else if (strcmp(osp->os_name, ".interp") == SAME)
				dst_type = 0;
			else
				dst_type = 9;
			break;
		case SHT_SYMTAB:
		case SHT_DYNSYM:
			dst_type = 2;
			break;
		case SHT_STRTAB:
			if (strcmp(osp->os_name, ".strtab") == SAME)
				dst_type = 3;
			else
				dst_type = 4;
			break;
		case SHT_RELA:
			dst_type = 5;
			break;
		case SHT_REL:
			dst_type = 6;
			break;
		case SHT_HASH:
			dst_type = 1;
			break;
		case SHT_SHLIB:
			dst_type = 12;
			break;
		case SHT_NOTE:
			dst_type = 13;
			break;
		case SHT_NOBITS:
			dst_type = 14;
			break;
		default:
			if ((osp->os_shdr->sh_type >= SHT_LOUSER) &&
			    (osp->os_shdr->sh_type <= SHT_HIUSER))
				dst_type = 1;
			else
				lderror(ERR_FATAL, Errmsg_shut, isp->is_name,
					isp->is_shdr->sh_type);
		}
		if (src_type < dst_type)
			break;
		lnp2 = lnp1;
	}

	/*
	 * We are adding a new output section.  Update the section header
	 * count and associated string size.
	 */
	ofl->ofl_shdrcnt++;
	ofl->ofl_shdrstrsz += strlen(isp->is_name) + 1;

	/*
	 * Create a new output section descriptor.
	 */
	osp = NEWZERO(Os_desc);
	osp->os_shdr = NEWZERO(Shdr);
	osp->os_shdr->sh_type = isp->is_shdr->sh_type;
	osp->os_shdr->sh_flags = isp->is_shdr->sh_flags;
	osp->os_shdr->sh_entsize = isp->is_shdr->sh_entsize;
	osp->os_name = isp->is_name;
	list_append(&(osp->os_isdescs), isp);
	DBG_CALL((DBG_SEC_3, osp, sgp));
	isp->is_osdesc = osp;
	if (lnp2 == NULL)
		(void) list_prepend(&(sgp->sg_osdescs), osp);
	else
		(void) list_insert(lnp2, osp);
}
