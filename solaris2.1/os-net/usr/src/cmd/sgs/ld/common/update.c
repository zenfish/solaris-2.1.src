/*	Copyright (c) 1988 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)update.c	1.10	92/07/21 SMI"	/* SVR4 6.2/18.2 */

/*
 * Virtual address, offset and displacement calculations
 */
#include	"globals.h"
#include	"debug.h"

static CONST char
	* Errmsg_sovr =	"%s: segment address overlap;\n"
			"\tprevious segment ending at address %#x overlaps\n"
			"\tuser defined segment `%s' starting at address %#x",
	* Errmsg_ssiz =	"%s: segment %s calculated size %#x\n"
			"\tis larger than user-defined size %#x";

/*
 * Global function definitions
 */
void
#ifdef	__STDC__
update_outfile(Ofl_desc * ofl)
#else
update_outfile(ofl)
	Ofl_desc *	ofl;
#endif
{
	Addr		vaddr;			/* Current virtual address */
	Addr		end;			/* True end address */
	Phdr *		phdr;
	Listnode *	np1, * np2, * np3;
	Sg_desc *	sgp;
	Sg_desc *	dynsgp = NULL;
	Sg_desc *	shlibsgp = NULL;
	Os_desc *	osp;
	Is_desc *	isp;
	int		segcount = 0;
	int		seccount = 0;

	if (Gflag || rflag)
		vaddr = 0;
	else
		vaddr = firstseg_origin;

	DBG_CALL((DBG_SEG_1));

	for (LIST_TRAVERSE(&seg_list, np1, sgp)) {

		Off	offset;		/* offset of section in output file */
		Off	offPHDR;	/* offset of first loadable seg */

		segcount++;

		phdr = &(sgp->sg_phdr);
		if ((dmode && !Gflag) && (phdr->p_type == PT_PHDR)) {
			phdr->p_offset	= offset = ofl->ofl_ehdr->e_phoff;
			phdr->p_vaddr	= vaddr + phdr->p_offset;
			phdr->p_filesz	= phdr->p_memsz = sizePHDR;
			offPHDR = phdr->p_offset;
			DBG_CALL((DBG_SEG_2, segcount, sgp));
			continue;
		}

		if (phdr->p_type == PT_INTERP) {
			phdr->p_vaddr	= 0;
			phdr->p_memsz	= 0;
			if (ofl->ofl_isinterp != NULL) {
				Shdr *	shdr;
				shdr = ofl->ofl_isinterp->is_osdesc->os_shdr;

				phdr->p_offset = shdr->sh_offset;
				phdr->p_filesz = shdr->sh_size;
			}
			DBG_CALL((DBG_SEG_2, segcount, sgp));
			continue;
		}

		/*
		 * We will fill in the dynamic stuff later.
		 */
		if ((phdr->p_type == PT_DYNAMIC) && dmode) {
			dynsgp = sgp;
			DBG_CALL((DBG_SEG_2, segcount, sgp));
			continue;
		}
		if (phdr->p_align == 0)
			if (phdr->p_type == PT_SHLIB) {
				shlibsgp = sgp;
				DBG_CALL((DBG_SEG_2, segcount, sgp));
				continue;
			} else if (phdr->p_type != PT_PHDR)
				phdr->p_align = CHUNK_SIZE;

		if (sgp->sg_osdescs.head == NULL) {
			continue;
		}

		/*
		 * Get segment offset from offset of first
		 * outsection in segment.
		 */
		if (dmode && !Gflag && (phdr->p_type == PT_LOAD) && offPHDR) {
			/*
			 * If first loadable segment, adjust by
			 * size of program headers.
			 */
			phdr->p_offset = offPHDR;
			offPHDR = (Off)0;
			phdr->p_filesz = phdr->p_memsz = sizePHDR;
		} else {
			phdr->p_offset =
			    ((Os_desc*)(sgp->sg_osdescs.head->data))->
			    os_shdr->sh_offset;
			phdr->p_filesz = phdr->p_memsz = 0;
		}

		/*
		 * If a virtual address has been specifed for this segment
		 * (presumably from a map file), make sure the previous
		 * segment does not run into this segment.
		 */
		if (BIT_TEST(sgp->sg_flags, SGA_VADDR)) {
			if ((vaddr != 0) && (vaddr != firstseg_origin) &&
			    (vaddr > phdr->p_vaddr))
				lderror(ERR_WARNING, Errmsg_sovr,
				    ofl->ofl_name, (unsigned long)vaddr,
				    sgp->sg_name, (unsigned long)phdr->p_vaddr);
			vaddr = phdr->p_vaddr;
		} else {
			vaddr = phdr->p_vaddr = ROUND(vaddr, phdr->p_align) +
			    (phdr->p_offset % phdr->p_align);
		}

		DBG_CALL((DBG_SEG_2, segcount, sgp));

		/*
		 * Save the address of the first executable segment for
		 * default use as the execution entry point.
		 */
		if ((phdr->p_flags | PF_X) && !ofl->ofl_ehdr->e_entry)
			ofl->ofl_ehdr->e_entry = phdr->p_vaddr;

		offset = phdr->p_offset;
		seccount = 0;

		/*
		 * Traverse the output section descriptors for this segment
		 */
		for (LIST_TRAVERSE(&(sgp->sg_osdescs), np2, osp)) {
			Addr 		bssvaddr;
			Elf_Data *	data;
			Shdr *		oshdr = osp->os_shdr;

			if (!rflag && (oshdr->sh_flags & SHF_ALLOC)) {
				vaddr = oshdr->sh_addr =
				    (vaddr + oshdr->sh_offset - offset);
			}
			seccount++;
			DBG_CALL((DBG_SEG_4, osp, seccount));
			offset = oshdr->sh_offset;
			data = NULL;
			bssvaddr = vaddr;

			/*
			 * Traverse the input section descriptors for this
			 * output section.
			 */
			for (LIST_TRAVERSE(&(osp->os_isdescs), np3, isp)) {
				Shdr *	ishdr = isp->is_shdr;

				bssvaddr = ROUND(bssvaddr, ishdr->sh_addralign);
				data = isp->is_indata;
				isp->is_offset = data->d_off + offset;

				if (!rflag && (oshdr->sh_flags & SHF_ALLOC)) {
					if (ishdr->sh_type == SHT_NOBITS) {
						isp->is_vaddr = bssvaddr;
						bssvaddr +=
						    isp->is_shdr->sh_size;
					} else
						isp->is_vaddr =
						    vaddr + data->d_off;
				}
				DBG_CALL((DBG_SEG_5, isp));
				isp->is_displ = data->d_off;

			}
			/*
			 * input sections for this output section complete
			 */
			end = ROUND(offset, oshdr->sh_addralign) +
			    oshdr->sh_size;
			if (oshdr->sh_type != SHT_NOBITS)
				phdr->p_filesz = end - phdr->p_offset;
			phdr->p_memsz = end - phdr->p_offset;
			if (sgp->sg_sizesym != NULL)
				sgp->sg_sizesym->ls_sym->st_value =
				    phdr->p_memsz;
		}
		/*
		 * output sections for this segment complete.
		 * Adjust for last section size.
		 */
		vaddr += end - offset;
		if ((sgp->sg_length != 0) && (sgp->sg_length < phdr->p_memsz))
			lderror(ERR_FATAL, Errmsg_ssiz, ofl->ofl_name,
				sgp->sg_name, phdr->p_memsz, sgp->sg_length);

		if (phdr->p_type == PT_NOTE) {
			phdr->p_vaddr = 0;
			phdr->p_paddr = 0;
			phdr->p_align = 0;
			phdr->p_memsz = 0;
		}
	}
	/*
	 * segment traversal complete
	 */
	if (dynsgp) {
		Is_desc *	isc = ofl->ofl_isdynamic;
		if (isc) {
			phdr = &(dynsgp->sg_phdr);
			phdr->p_vaddr = isc->is_vaddr;
			phdr->p_offset = isc->is_offset;
			phdr->p_filesz = isc->is_indata->d_size;
			phdr->p_flags = PF_R | PF_W | PF_X;
		}
	}

	if (shlibsgp->sg_osdescs.head != NULL) {
		phdr = &(shlibsgp->sg_phdr);
		phdr->p_offset = ((Os_desc *)shlibsgp->sg_osdescs.head->data)->
			os_shdr->sh_offset;
		phdr->p_filesz = ((Os_desc *)shlibsgp->sg_osdescs.head->data)->
			os_shdr->sh_size;
	}

}

/*
 * After all the basic input file processing, all data pointers are referencing
 * two types of memory:
 *	o	allocated memory, ie. elf structures, internal link editor
 *		structures, and any new sections that have been created.
 *	o	original input file mmap'ed memory, ie. the actual data
 *		sections of the input file images.
 *
 * Up until now, the only memory modifications have been carried out on the
 * allocated memory.  Before carrying out any relocations, write the new
 * output file and reassign any necessary data pointers to the output files
 * memory image.  This insures that any relocation modifications are made to
 * the output file image and not to the input file image, thus preventing the
 * creation of dirty pages and reducing the overall swap space requirement.
 */
void
#ifdef	__STDC__
remap_outfile(Ofl_desc * ofl)
#else
remap_outfile(ofl)
	Ofl_desc *	ofl;
#endif
{
	Listnode *	lnp1, * lnp2;
	Os_desc *	osp;
	Sg_desc *	sgp;
	size_t		ndx = 0;

	/*
	 * Write out the elf structure so as to create the new file image
	 */
	if (elf_update(ofl->ofl_elf, ELF_C_WRITE) == -1)
		lderror(ERR_ELF, Errmsg_eupd, ofl->ofl_name);

	/*
	(void) elf_end(ofl->ofl_elf);
	*/

	/*
	 * Reinitialize all the necessary elf pointers.
	 */
	if ((ofl->ofl_elf = elf_begin(ofl->ofl_fd, ELF_C_RDWR, NULL)) == NULL)
		lderror(ERR_ELF, Errmsg_ebgn, ofl->ofl_name);

	if ((ofl->ofl_ehdr = elf_getehdr(ofl->ofl_elf)) == NULL)
		lderror(ERR_ELF, Errmsg_egeh, ofl->ofl_name);

	DBG_CALL((DBG_ELF_3, ofl->ofl_ehdr));

	/*
	 * Reinitialize the section descriptors, section headers and obtain new
	 * output data buffer pointers (these will be used to perform any
	 * relocations).
	 */
	for (LIST_TRAVERSE(&seg_list, lnp1, sgp)) {
		for (LIST_TRAVERSE(&(sgp->sg_osdescs), lnp2, osp)) {
			if ((osp->os_scn = elf_getscn(ofl->ofl_elf, ++ndx)) ==
				NULL)
				lderror(ERR_ELF, Errmsg_egsc, ofl->ofl_name);
			if ((osp->os_shdr = elf_getshdr(osp->os_scn)) ==
				NULL)
				lderror(ERR_ELF, Errmsg_egsh, ofl->ofl_name);

			if ((osp->os_outdata =
				elf_getdata(osp->os_scn, NULL)) == NULL)
				lderror(ERR_ELF, Errmsg_egdt, ofl->ofl_name);

			DBG_CALL((DBG_ELF_2, osp));
		}
	}
}
