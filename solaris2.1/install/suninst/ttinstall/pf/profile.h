/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#ident	 "@(#)profile.h 1.3 92/06/25"

struct pf_sw_def
{
    char		*name;
    int			delta;
    struct pf_sw_def	*next;
};

struct profile_disk
{
    int	    	partitioning;
    struct fs	*filesys;
    struct fs	*swapfile;
};


struct profile_sw
{
    char 		*meta;
    struct pf_sw_def	*cluster;
    struct pf_sw_def	*pkg;
};


struct profile_gen
{
    char 		*inst_type;
    char 		*sys_type;
    Product 		*prod;
};

struct swapvfy
{
    struct fs		*filesys;
    struct fs		*swapfile;
    struct swapvfy	*next;
};

