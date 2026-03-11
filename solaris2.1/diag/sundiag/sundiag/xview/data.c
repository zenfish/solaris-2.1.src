#ifndef lint
static	char sccsid[] = "@(#)data.c 2.60 92/10/14 Copyright Sun Micro";
#endif

/*
 * Copyright (c) 1987 by Sun Microsystems, Inc.
 */
#include "sundiag.h"
#include "struct.h"

/******************************************************************************
 * Internal data structure of all possible tests.		      	      *
 * Note: should be initialized in the sequence of test i.d.(defined in	      *
 * struct.h).								      *
 ******************************************************************************/
struct	test_info tests_base[]=
{

/***** physical memory test *****/
  MEMGROUP,			/* group */
  PMEM,				/* id */
  -1,				/* unit, single */
  0,				/* selection type */
  1,				/* testno */
  ENABLE,			/* enable */
  0,				/* pass */
  0,				/* error */
  0,				/* swap */
  1,				/* satisfied */
  "10",				/* priority */
  0,				/* pid */
  "Physical Memory",		/* label */
  "mem",			/* devname */
  "pmem",			/* testname */
  NULL,				/* tail */
  NULL,				/* environ */
  NULL,				/* env */
  NULL,				/* special */
  NULL,				/* conf */
  NULL,				/* select */
  NULL,				/* option */
  NULL,				/* msg */
  NULL,				/* data */
  1,				/* scalable */
  1,				/* my_inst, first instance */
  1,				/* all_inst */
  0x0001,			/* pam */
  0,				/* tmp_pam */

/***** virtual memory test *****/
  MEMGROUP,			/* group */
  VMEM,				/* id */
  -1,				/* unit, single */
  0,				/* selection type */
  1,				/* testno */
  ENABLE,			/* enable */
  0,				/* pass */
  0,				/* error */
  0,				/* swap */
  1,				/* satisfied */
  "10",				/* priority */
  0,				/* pid */
  "Virtual Memory",		/* label */
  "kmem",			/* devname */
  "vmem",			/* testname */
  NULL,				/* tail */
  NULL,				/* environ */
  NULL,				/* env */
  NULL,				/* special */
  NULL,				/* conf */
  NULL,				/* select */
  NULL,				/* option */
  NULL,				/* msg */
  NULL,				/* data */
  1,				/* scalable */
  1,				/* my_inst, first instance */
  1,				/* all_inst */
  0x0001,			/* pam */
  0,				/* tmp_pam */

/***** SCSI disk tests(read only) *****/
  DISKGROUP,			/* group */
  SCSIDISK1,			/* id */
  0,				/* unit */
  0,				/* selection type */
  1,				/* testno */
  ENABLE,			/* enable */
  0,				/* pass */
  0,				/* error */
  0,				/* swap */
  1,				/* satisfied */
  "10",				/* priority */
  0,				/* pid */
  "SCSI Disk #\0\0",		/* label */
  "sd\0\0",			/* devname */
  "rawtest",			/* testname */
  NULL,				/* tail */
  NULL,				/* environ */
  NULL,				/* env */
  NULL,				/* special */
  NULL,				/* conf */
  NULL,				/* select */
  NULL,				/* option */
  NULL,				/* msg */
  (caddr_t)0x28,
  /* data(defaults to Test Mode = Readonly, Partition = 'c' , size = "entire" */
  1,				/* scalable */
  1,				/* my_inst, first instance */
  1,				/* all_inst */
  0x0001,			/* pam */
  0,				/* tmp_pam */

/***** SCSI disk tests(read/write) *****/
  DISKGROUP,			/* group */
  SCSIDISK2,			/* id */
  0,				/* unit */
  0,				/* selection type */
  2,				/* testno */
  ENABLE,			/* enable */
  0,				/* pass */
  0,				/* error */
  0,				/* swap */
  1,				/* satisfied */
  "10",				/* priority */
  0,				/* pid */
  "SCSI Disk #\0\0",		/* label */
  "sd\0\0",			/* devname */
  "fstest",			/* testname */
  NULL,				/* tail */
  NULL,				/* environ */
  NULL,				/* env */
  NULL,				/* special */
  NULL,				/* conf */
  NULL,				/* select */
  NULL,				/* option */
  NULL,				/* msg */
  (caddr_t)0x8,                 /* data(defaults Partition = "random") */
  1,				/* scalable */
  1,				/* my_inst, first instance */
  1,				/* all_inst */
  0x0001,			/* pam */
  0,				/* tmp_pam */

/****** XY disk tests(read only) *****/
  DISKGROUP,			/* group */
  XYDISK1,			/* id */
  0,				/* unit */
  0,				/* selection type */
  1,				/* testno */
  ENABLE,			/* enable */
  0,				/* pass */
  0,				/* error */
  0,				/* swap */
  1,				/* satisfied */
  "10",				/* priority */
  0,				/* pid */
  "XY Disk #\0\0",		/* label */
  "xy\0\0",			/* devname */
  "rawtest",			/* testname */
  NULL,				/* tail */
  NULL,				/* environ */
  NULL,				/* env */
  NULL,				/* special */
  NULL,				/* conf */
  NULL,				/* select */
  NULL,				/* option */
  NULL,				/* msg */
  (caddr_t)0x28,
  /* data(defaults to Test Mode = Readonly, Partition = 'c' , size = "entire" */
  1,				/* scalable */
  1,				/* my_inst, first instance */
  1,				/* all_inst */
  0x0001,			/* pam */
  0,				/* tmp_pam */

/***** XY disk tests(read/write) *****/
  DISKGROUP,			/* group */
  XYDISK2,			/* id */
  0,				/* unit */
  0,				/* selection type */
  2,				/* testno */
  ENABLE,			/* enable */
  0,				/* pass */
  0,				/* error */
  0,				/* swap */
  1,				/* satisfied */
  "10",				/* priority */
  0,				/* pid */
  "XY Disk #\0\0",		/* label */
  "xy\0\0",			/* devname */
  "fstest",			/* testname */
  NULL,				/* tail */
  NULL,				/* environ */
  NULL,				/* env */
  NULL,				/* special */
  NULL,				/* conf */
  NULL,				/* select */
  NULL,				/* option */
  NULL,				/* msg */
  (caddr_t)0x8,                 /* data(defaults Partition = "random") */
  1,				/* scalable */
  1,				/* my_inst, first instance */
  1,				/* all_inst */
  0x0001,			/* pam */
  0,				/* tmp_pam */

/****** XD disk tests(read only) *****/
  DISKGROUP,			/* group */
  XDDISK1,			/* id */
  0,				/* unit */
  0,				/* selection type */
  1,				/* testno */
  ENABLE,			/* enable */
  0,				/* pass */
  0,				/* error */
  0,				/* swap */
  1,				/* satisfied */
  "10",				/* priority */
  0,				/* pid */
  "XD Disk #\0\0",		/* label */
  "xd\0\0",			/* devname */
  "rawtest",			/* testname */
  NULL,				/* tail */
  NULL,				/* environ */
  NULL,				/* env */
  NULL,				/* special */
  NULL,				/* conf */
  NULL,				/* select */
  NULL,				/* option */
  NULL,				/* msg */
  (caddr_t)0x28,
  /* data(defaults to Test Mode = Readonly, Partition = 'c' , size = "entire" */
  1,				/* scalable */
  1,				/* my_inst, first instance */
  1,				/* all_inst */
  0x0001,			/* pam */
  0,				/* tmp_pam */

/***** XD disk tests(read/write) *****/
  DISKGROUP,			/* group */
  XDDISK2,			/* id */
  0,				/* unit */
  0,				/* selection type */
  2,				/* testno */
  ENABLE,			/* enable */
  0,				/* pass */
  0,				/* error */
  0,				/* swap */
  1,				/* satisfied */
  "10",				/* priority */
  0,				/* pid */
  "XD Disk #\0\0",		/* label */
  "xd\0\0",			/* devname */
  "fstest",			/* testname */
  NULL,				/* tail */
  NULL,				/* environ */
  NULL,				/* env */
  NULL,				/* special */
  NULL,				/* conf */
  NULL,				/* select */
  NULL,				/* option */
  NULL,				/* msg */
  (caddr_t)0x8,                 /* data(defaults Partition = "random") */
  1,				/* scalable */
  1,				/* my_inst, first instance */
  1,				/* all_inst */
  0x0001,			/* pam */
  0,				/* tmp_pam */

/****** IPI disk tests(read only) *****/
  DISKGROUP,			/* group */
  IPIDISK1,			/* id */
  0,				/* unit */
  0,				/* selection type */
  1,				/* testno */
  ENABLE,			/* enable */
  0,				/* pass */
  0,				/* error */
  0,				/* swap */
  1,				/* satisfied */
  "10",				/* priority */
  0,				/* pid */
  "IPI Disk #\0\0",		/* label */
  "ip\0\0",			/* devname */
  "rawtest",			/* testname */
  NULL,				/* tail */
  NULL,				/* environ */
  NULL,				/* env */
  NULL,				/* special */
  NULL,				/* conf */
  NULL,				/* select */
  NULL,				/* option */
  NULL,				/* msg */
  (caddr_t)0x28,
  /* data(defaults to Test Mode = Readonly, Partition = 'c' , size = "entire" */
  1,				/* scalable */
  1,				/* my_inst, first instance */
  1,				/* all_inst */
  0x0001,			/* pam */
  0,				/* tmp_pam */

/***** IPI disk tests(read/write) *****/
  DISKGROUP,			/* group */
  IPIDISK2,			/* id */
  0,				/* unit */
  0,				/* selection type */
  2,				/* testno */
  ENABLE,			/* enable */
  0,				/* pass */
  0,				/* error */
  0,				/* swap */
  1,				/* satisfied */
  "10",				/* priority */
  0,				/* pid */
  "IPI Disk #\0\0",		/* label */
  "ip\0\0",			/* devname */
  "fstest",			/* testname */
  NULL,				/* tail */
  NULL,				/* environ */
  NULL,				/* env */
  NULL,				/* special */
  NULL,				/* conf */
  NULL,				/* select */
  NULL,				/* option */
  NULL,				/* msg */
  (caddr_t)0x8,                 /* data(defaults Partition = "random") */
  1,				/* scalable */
  1,				/* my_inst, first instance */
  1,				/* all_inst */
  0x0001,			/* pam */
  0,				/* tmp_pam */

/****** ID disk tests(read only) *****/
  DISKGROUP,			/* group */
  IDDISK1,			/* id */
  0,				/* unit */
  0,				/* selection type */
  1,				/* testno */
  ENABLE,			/* enable */
  0,				/* pass */
  0,				/* error */
  0,				/* swap */
  1,				/* satisfied */
  "10",				/* priority */
  0,				/* pid */
  "ID Disk #\0\0\0\0\0",	/* label */
  "id\0\0\0\0\0",		/* devname */
  "rawtest",			/* testname */
  NULL,				/* tail */
  NULL,				/* environ */
  NULL,				/* env */
  NULL,				/* special */
  NULL,				/* conf */
  NULL,				/* select */
  NULL,				/* option */
  NULL,				/* msg */
  (caddr_t)0x28,
  /* data(defaults to Test Mode = Readonly, Partition = 'c' , size = "entire" */
  1,				/* scalable */
  1,				/* my_inst, first instance */
  1,				/* all_inst */
  0x0001,			/* pam */
  0,				/* tmp_pam */

/***** ID disk tests(read/write) *****/
  DISKGROUP,			/* group */
  IDDISK2,			/* id */
  0,				/* unit */
  0,				/* selection type */
  2,				/* testno */
  ENABLE,			/* enable */
  0,				/* pass */
  0,				/* error */
  0,				/* swap */
  1,				/* satisfied */
  "10",				/* priority */
  0,				/* pid */
  "ID Disk #\0\0\0\0\0",	/* label */
  "id\0\0\0\0\0",		/* devname */
  "fstest",			/* testname */
  NULL,				/* tail */
  NULL,				/* environ */
  NULL,				/* env */
  NULL,				/* special */
  NULL,				/* conf */
  NULL,				/* select */
  NULL,				/* option */
  NULL,				/* msg */
  (caddr_t)0x8,                 /* data(defaults Partition = "random") */
  1,				/* scalable */
  1,				/* my_inst, first instance */
  1,				/* all_inst */
  0x0001,			/* pam */
  0,				/* tmp_pam */

/****** SCSI floppy disk tests( raw write/read) *****/
  DISKGROUP,			/* group */
  SFDISK1,			/* id */
  0,				/* unit */
  0,				/* selection type */
  1,				/* testno */
  ENABLE,			/* enable */
  0,				/* pass */
  0,				/* error */
  0,				/* swap */
  1,				/* satisfied */
  "10",				/* priority */
  0,				/* pid */
  "SCSI Floppy Disk #\0\0",	/* label */
  "sf\0\0",			/* devname */
  "rawtest",			/* testname */
  NULL,				/* tail */
  NULL,				/* environ */
  NULL,				/* env */
  NULL,				/* special */
  NULL,				/* conf */
  NULL,				/* select */
  NULL,				/* option */
  NULL,				/* msg */
  (caddr_t)0x28,
  /* data(defaults to Test Mode = Readonly, Partition = 'c' , size = "entire" */
  1,				/* scalable */
  1,				/* my_inst, first instance */
  1,				/* all_inst */
  0x0001,			/* pam */
  0,				/* tmp_pam */

/***** SCSI floppy disk tests( file system read/write) *****/
  DISKGROUP,			/* group */
  SFDISK2,			/* id */
  0,				/* unit */
  1,				/* selection type */
  2,				/* testno */
  DISABLE,			/* enable */
  0,				/* pass */
  0,				/* error */
  0,				/* swap */
  1,				/* satisfied */
  "10",				/* priority */
  0,				/* pid */
  "SCSI Floppy Disk #\0\0",	/* label */
  "sf\0\0",			/* devname */
  "fstest",			/* testname */
  NULL,				/* tail */
  NULL,				/* environ */
  NULL,				/* env */
  NULL,				/* special */
  NULL,				/* conf */
  NULL,				/* select */
  NULL,				/* option */
  NULL,				/* msg */
  (caddr_t)0x8,                 /* data(defaults Partition = "random") */
  1,				/* scalable */
  1,				/* my_inst, first instance */
  1,				/* all_inst */
  0x0001,			/* pam */
  0,				/* tmp_pam */

/****** on-board floppy disk tests(raw write/read) *****/
  DISKGROUP,			/* group */
  OBFDISK1,			/* id */
  0,				/* unit */
  0,				/* selection type */
  1,				/* testno */
  ENABLE,			/* enable */
  0,				/* pass */
  0,				/* error */
  0,				/* swap */
  1,				/* satisfied */
  "10",				/* priority */
  0,				/* pid */
  "OB Floppy Disk #\0\0",	/* label */
  "fd\0\0",			/* devname */
  "rawtest",			/* testname */
  NULL,				/* tail */
  NULL,				/* environ */
  NULL,				/* env */
  NULL,				/* special */
  NULL,				/* conf */
  NULL,				/* select */
  NULL,				/* option */
  NULL,				/* msg */
  (caddr_t)0x28,
  /* data(defaults to Test Mode = Readonly, Partition = 'c' , size = "entire" */
  1,				/* scalable */
  1,				/* my_inst, first instance */
  1,				/* all_inst */
  0x0001,			/* pam */
  0,				/* tmp_pam */

/***** on-board floppy disk tests(file system read/write) *****/
  DISKGROUP,			/* group */
  OBFDISK2,			/* id */
  0,				/* unit */
  1,				/* selection type */
  2,				/* testno */
  DISABLE,			/* enable */
  0,				/* pass */
  0,				/* error */
  0,				/* swap */
  1,				/* satisfied */
  "10",				/* priority */
  0,				/* pid */
  "OB Floppy Disk #\0\0",	/* label */
  "fd\0\0",			/* devname */
  "fstest",			/* testname */
  NULL,				/* tail */
  NULL,				/* environ */
  NULL,				/* env */
  NULL,				/* special */
  NULL,				/* conf */
  NULL,				/* select */
  NULL,				/* option */
  NULL,				/* msg */
  (caddr_t)0x8,                 /* data(defaults Partition = "random") */
  1,				/* scalable */
  1,				/* my_inst, first instance */
  1,				/* all_inst */
  0x0001,			/* pam */
  0,				/* tmp_pam */

/***** CD_ROM test *****/
  DISKGROUP,			/* group */
  CDROM,			/* id */
  0,				/* unit */
  0,				/* selection type */
  1,				/* testno */
  ENABLE,			/* enable */
  0,				/* pass */
  0,				/* error */
  0,				/* swap */
  1,				/* satisfied */
  "10",				/* priority */
  0,				/* pid */
  "SCSI CD-ROM #\0\0",		/* label */
  "sr\0\0",			/* devname */
  "cdtest",			/* testname */
  NULL,				/* tail */
  NULL,				/* environ */
  NULL,				/* env */
  (char *)255,			/* special(volume defaults to 255) */
  NULL,				/* conf */
  NULL,				/* select */
  NULL,				/* option */
  NULL,				/* msg */
  (char *)(4+(100<<8)),		/* data(type default to "other") */
  0,				/* scalable */
  1,				/* my_inst, first instance */
  1,				/* all_inst */
  0x0001,			/* pam */
  0,				/* tmp_pam */

/***** mptest (mp-4) test *****/
  CPUGROUP,                     /* group */
  MP4,                          /* id */
  -1,				/* unit, single(with non-zero device number) */
  1,                            /* selection type */
  1,				/* testno */
  ENABLE,                       /* enable */
  0,                            /* pass */
  0,                            /* error */
  0,				/* swap */
  1,				/* satisfied */
  "10",                         /* priority */
  0,                            /* pid */
  "Multiprocessors\0\0",	/* label */
  "mp\0\0",                     /* devname */
  "mptest",                     /* testname */
  NULL,                         /* tail */
  NULL,                         /* environ */
  NULL,                         /* env */
  (char *)0x0f,                 /* special */
  NULL,                         /* conf */
  NULL,                         /* select */
  NULL,                         /* option */
  NULL,                         /* msg */
  NULL,                         /* data - test all functions */
  0,				/* scalable */
  1,				/* my_inst, first instance */
  1,				/* all_inst */
  0x0001,			/* pam */
  0,				/* tmp_pam */

/***** MC68881 test *****/
  CPUGROUP,			/* group */
  MC68881,			/* id */
  -1,				/* unit, single */
  0,				/* selection type */
  1,				/* testno */
  ENABLE,			/* enable */
  0,				/* pass */
  0,				/* error */
  0,				/* swap */
  1,				/* satisfied */
  "10",				/* priority */
  0,				/* pid */
  "Floating Point Processor(68881)",	/* label */
  "68881",			/* devname */
  "mc68881",			/* testname */
  NULL,				/* tail */
  NULL,				/* environ */
  NULL,				/* env */
  NULL,				/* special */
  NULL,				/* conf */
  NULL,				/* select */
  NULL,				/* option */
  NULL,				/* msg */
  NULL,				/* data */
  0,				/* scalable */
  1,				/* my_inst, first instance */
  1,				/* all_inst */
  0x0001,			/* pam */
  0,				/* tmp_pam */

/***** MC68882 test *****/
  CPUGROUP,			/* group */
  MC68882,			/* id */
  -1,				/* unit, single */
  0,				/* selection type */
  1,				/* testno */
  ENABLE,			/* enable */
  0,				/* pass */
  0,				/* error */
  0,				/* swap */
  1,				/* satisfied */
  "10",				/* priority */
  0,				/* pid */
  "Floating Point Processor(68882)",		/* label */
  "68882",			/* devname */
  "mc68881",			/* testname */
  NULL,				/* tail */
  NULL,				/* environ */
  NULL,				/* env */
  NULL,				/* special */
  NULL,				/* conf */
  NULL,				/* select */
  NULL,				/* option */
  NULL,				/* msg */
  NULL,				/* data */
  0,				/* scalable */
  1,				/* my_inst, first instance */
  1,				/* all_inst */
  0x0001,			/* pam */
  0,				/* tmp_pam */

/***** FPU test *****/
  CPUGROUP,			/* group */
  FPUTEST,			/* id */
  -1,				/* unit, single */
  0,				/* selection type */
  1,				/* testno */
  ENABLE,			/* enable */
  0,				/* pass */
  0,				/* error */
  0,				/* swap */
  1,				/* satisfied */
  "10",				/* priority */
  0,				/* pid */
  "Floating Point Unit",	/* label */
  "fpu",			/* devname */
  "fputest",			/* testname */
  NULL,				/* tail */
  NULL,				/* environ */
  NULL,				/* env */
  NULL,				/* special */
  NULL,				/* conf */
  NULL,				/* select */
  NULL,				/* option */
  NULL,				/* msg */
  NULL,				/* data */
  1,				/* scalable */
  1,				/* my_inst, first instance */
  1,				/* all_inst */
  0x0001,			/* pam */
  0,				/* tmp_pam */

/***** FPU test *****/
  CPUGROUP,			/* group */
  FPU2,				/* id */
  -1,				/* unit, single */
  0,				/* selection type */
  1,				/* testno */
  ENABLE,			/* enable */
  0,				/* pass */
  0,				/* error */
  0,				/* swap */
  1,				/* satisfied */
  "10",				/* priority */
  0,				/* pid */
  "Floating Point Unit 2",	/* label */
  "fpu",			/* devname */
  "fputest",			/* testname */
  NULL,				/* tail */
  NULL,				/* environ */
  NULL,				/* env */
  NULL,				/* special */
  NULL,				/* conf */
  NULL,				/* select */
  NULL,				/* option */
  NULL,				/* msg */
  NULL,				/* data */
  1,				/* scalable */
  1,				/* my_inst, first instance */
  1,				/* all_inst */
  0x0001,			/* pam */
  0,				/* tmp_pam */

/***** des test *****/
  CPUGROUP,			/* group */
  DES,				/* id */
  0,				/* unit */
  0,				/* selection type */
  1,				/* testno */
  ENABLE,			/* enable */
  0,				/* pass */
  0,				/* error */
  0,				/* swap */
  1,				/* satisfied */
  "10",				/* priority */
  0,				/* pid */
  "DCP Chip #\0\0",		/* label */
  "des\0\0",			/* devname */
  "dcptest",			/* testname */
  NULL,				/* tail */
  NULL,				/* environ */
  NULL,				/* env */
  NULL,				/* special */
  NULL,				/* conf */
  NULL,				/* select */
  NULL,				/* option */
  NULL,				/* msg */
  NULL,				/* data */
  0,				/* scalable */
  1,				/* my_inst, first instance */
  1,				/* all_inst */
  0x0001,			/* pam */
  0,				/* tmp_pam */

/***** on board ethernet test(ie0) *****/
  CPUGROUP,			/* group */
  ENET0,			/* id */
  0,				/* unit */
  0,				/* selection type */
  1,				/* testno */
  ENABLE,			/* enable */
  0,				/* pass */
  0,				/* error */
  0,				/* swap */
  1,				/* satisfied */
  "10",				/* priority */
  0,				/* pid */
  "Ethernet(ie) #\0\0",		/* label */
  "ie\0\0",			/* devname */
  "nettest",			/* testname */
  NULL,				/* tail */
  NULL,				/* environ */
  NULL,				/* env */
  (char *)"",			/* special */
  NULL,				/* conf */
  NULL,				/* select */
  NULL,				/* option */
  NULL,				/* msg */
  (caddr_t)0x070a0e,            /* data */
  1,				/* scalable */
  1,				/* my_inst, first instance */
  1,				/* all_inst */
  0x0001,			/* pam */
  0,				/* tmp_pam */

/***** on board ethernet test(le0) *****/
  CPUGROUP,			/* group */
  ENET1,			/* id */
  0,				/* unit */
  0,				/* selection type */
  1,				/* testno */
  ENABLE,			/* enable */
  0,				/* pass */
  0,				/* error */
  0,				/* swap */
  1,				/* satisfied */
  "10",				/* priority */
  0,				/* pid */
  "Ethernet(le) #\0\0",		/* label */
  "le\0\0",			/* devname */
  "nettest",			/* testname */
  NULL,				/* tail */
  NULL,				/* environ */
  NULL,				/* env */
  (char *)"",			/* special */
  NULL,				/* conf */
  NULL,				/* select */
  NULL,				/* option */
  NULL,				/* msg */
  (caddr_t)0x070a0e,            /* data */
  1,                            /* scalable */
  1,				/* my_inst, first instance */
  1,				/* all_inst */
  0x0001,			/* pam */
  0,				/* tmp_pam */

/***** sp(ttya & ttyb) test *****/
  CPUGROUP,			/* group */
  CPU_SP,			/* id */
  0,				/* unit */
  2,				/* selection type */
  1,				/* testno */
  DISABLE,			/* enable */
  0,				/* pass */
  0,				/* error */
  0,				/* swap */
  1,				/* satisfied */
  "10",				/* priority */
  0,				/* pid */
  "OB Serial Port #\0\0",	/* label */
  "zs\0\0",			/* devname */
  "sptest",			/* testname */
  NULL,				/* tail */
  NULL,				/* environ */
  NULL,				/* env */
  NULL,				/* special */
  NULL,				/* conf */
  NULL,				/* select */
  NULL,				/* option */
  NULL,				/* msg */
  (caddr_t)3,			/* data(defaults to a-b) */
  0,				/* scalable */
  1,				/* my_inst, first instance */
  1,				/* all_inst */
  0x0001,			/* pam */
  0,				/* tmp_pam */

/***** on-board printer port test(pp) *****/
  CPUGROUP,			/* group */
  PP,				/* id */
  0,				/* unit */
  2,				/* selection type */
  1,				/* testno */
  DISABLE,			/* enable */
  0,				/* pass */
  0,				/* error */
  0,				/* swap */
  1,				/* satisfied */
  "10",				/* priority */
  0,				/* pid */
  "OB Printer Port #\0\0",	/* label */
  "pp\0\0",			/* devname */
  "pptest",			/* testname */
  NULL,				/* tail */
  NULL,				/* environ */
  NULL,				/* env */
  NULL,				/* special */
  NULL,				/* conf */
  NULL,				/* select */
  NULL,				/* option */
  NULL,				/* msg */
  NULL,				/* data */
  0,				/* scalable */
  1,				/* my_inst, first instance */
  1,				/* all_inst */
  0x0001,			/* pam */
  0,				/* tmp_pam */

/***** on-board audio port test(audio) *****/
  CPUGROUP,			/* group */
  AUDIO,			/* id */
#ifdef SVR4
  0,				/* unit, single */
#else SVR4
  -1,				/* unit, single */
#endif SVR4
  0,				/* selection type */
  1,				/* testno */
  ENABLE,			/* enable */
  0,				/* pass */
  0,				/* error */
  0,				/* swap */
  1,				/* satisfied */
  "10",				/* priority */
  0,				/* pid */
#ifdef SVR4
  "Audio #\0\0",		/* label */
  "audio\0\0\0\0",		/* devname */
#else SVR4
  "Audio Port",			/* label */
  "audio",			/* devname */
#endif SVR4
  "autest",			/* testname */
  NULL,				/* tail */
  NULL,				/* environ */
  NULL,				/* env */
  (char *)100,			/* special(volume) */
  NULL,				/* conf */
  NULL,				/* select */
  NULL,				/* option */
  NULL,				/* msg */
  NULL,				/* data */
  0,				/* scalable */
  1,				/* my_inst, first instance */
  1,				/* all_inst */
  0x0001,			/* pam */
  0,				/* tmp_pam */

/***** on-board isdn test *****/
  CPUGROUP,			/* group */
  ISDN,				/* id */
  0,				/* unit, single */
  2,				/* selection type */
  1,				/* testno */
  DISABLE,			/* enable */
  0,				/* pass */
  0,				/* error */
  0,				/* swap */
  1,				/* satisfied */
  "10",				/* priority */
  0,				/* pid */
  "ISDN #\0\0",			/* label */
  "isdn\0\0\0\0",		/* devname */
  "isdntest",			/* testname */
  NULL,				/* tail */
  NULL,				/* environ */
  NULL,				/* env */
  (char *)0x400,		/* special(volume) */
  NULL,				/* conf */
  NULL,				/* select */
  NULL,				/* option */
  NULL,				/* msg */
  (char *)0x2a,			/* data(B1 Data Mode default to "T") */
  0,				/* scalable */
  1,				/* my_inst, first instance */
  1,				/* all_inst */
  0x0001,			/* pam */
  0,				/* tmp_pam */

/*****  audbri test *****/
  CPUGROUP,			/* group */
  DBRI,				/* id */
#ifdef SVR4
  0,				/* unit, single */
#else SVR4
  -1,				/* unit, single */
#endif SVR4
  2,				/* selection type */
  1,				/* testno */
  DISABLE,			/* enable */
  0,				/* pass */
  0,				/* error */
  0,				/* swap */
  1,				/* satisfied */
  "10",				/* priority */
  0,				/* pid */
#ifdef SVR4
  "DBRI #\0\0",			/* label */
  "sound\0\0\0\0",		/* devname */
#else SVR4
  "DBRI Port",			/* label */
  "audio",			/* devname */
#endif SVR4
  "audbri",			/* testname */
  NULL,				/* tail */
  NULL,				/* environ */
  NULL,				/* env */
  (caddr_t)"",			/* special */
  NULL,				/* conf */
  NULL,				/* select */
  NULL,				/* option */
  NULL,				/* msg */
  (caddr_t)0x40,		/* data */
  0,				/* scalable */
  1,				/* my_inst, first instance */
  1,				/* all_inst */
  0x0001,			/* pam */
  0,				/* tmp_pam */

/***** monochrome test(bwtwo0) *****/
  CPUGROUP,                     /* group */
  BW2,                          /* id */
  0,                            /* unit */
  0,                            /* selection type */
  1,				/* testno */
  ENABLE,                       /* enable */
  0,                            /* pass */
  0,                            /* error */
  0,				/* swap */
  1,				/* satisfied */
  "10",                         /* priority */
  0,                            /* pid */
  "Monochrome FB #\0\0",        /* label */
  "bwtwo\0\0",                  /* devname */
#ifdef	SVR4
  "fbtest",			/* testname */
#else	SVR4
  "mono",                       /* testname */
#endif	SVR4
  NULL,                         /* tail */
  NULL,                         /* environ */
  NULL,                         /* env */
  NULL,                         /* special */
  NULL,                         /* conf */
  NULL,                         /* select */
  NULL,                         /* option */
  NULL,                         /* msg */
  NULL,                         /* data */
  0,				/* scalable */
  1,				/* my_inst, first instance */
  1,				/* all_inst */
  0x0001,			/* pam */
  0,				/* tmp_pam */
 
/***** color test(cgfour0) *****/
  CPUGROUP,			/* group */
  COLOR4,			/* id */
  0,				/* unit */
  0,				/* selection type */
  1,				/* testno */
  ENABLE,			/* enable */
  0,				/* pass */
  0,				/* error */
  2,				/* swap */
  1,				/* satisfied */
  "10",				/* priority */
  0,				/* pid */
  "Color FB(cg4) #\0\0",	/* label */
  "cgfour\0\0",			/* devname */
#ifdef	SVR4
  "fbtest",			/* testname */
#else	SVR4
  "color",			/* testname */
#endif	SVR4
  NULL,				/* tail */
  NULL,				/* environ */
  NULL,				/* env */
  NULL,				/* special */
  NULL,				/* conf */
  NULL,				/* select */
  NULL,				/* option */
  NULL,				/* msg */
  NULL,				/* data */
  0,				/* scalable */
  1,				/* my_inst, first instance */
  1,				/* all_inst */
  0x0001,			/* pam */
  0,				/* tmp_pam */

/***** color test(cgsix0) *****/
  CPUGROUP,                     /* group */
  COLOR6,                       /* id */
  0,                            /* unit */
  0,                            /* selection type */
  1,				/* testno */
  ENABLE,                       /* enable */
  0,                            /* pass */
  0,                            /* error */
  6,				/* swap */
  1,				/* satisfied */
  "10",                         /* priority */
  0,                            /* pid */
  "Color FB(cg6) #\0\0",        /* label */
  "cgsix\0\0",                  /* devname */
  "cg6test",                    /* testname */
  NULL,                         /* tail */
  NULL,                         /* environ */
  NULL,                         /* env */
  NULL,                         /* special */
  NULL,                         /* conf */
  NULL,                         /* select */
  NULL,                         /* option */
  NULL,                         /* msg */
  NULL,                         /* data */
  0,				/* scalable */
  1,				/* my_inst, first instance */
  1,				/* all_inst */
  0x0001,			/* pam */
  0,				/* tmp_pam */
 
/***** c24 test(cgeight) *****/
  CPUGROUP,			/* group */
  COLOR8,			/* id */
  0,				/* unit */
  0,				/* selection type */
  1,				/* testno */
  ENABLE,			/* enable */
  0,				/* pass */
  0,				/* error */
  6,				/* swap */
  1,				/* satisfied */
  "10",				/* priority */
  0,				/* pid */
  "Color FB(cg8) #\0\0",	/* label */
  "cgeight\0\0",		/* devname */
#ifdef	SVR4
  "fbtest",			/* testname */
#else	SVR4
  "c24",			/* testname */
#endif	SVR4
  NULL,				/* tail */
  NULL,				/* environ */
  NULL,				/* env */
  NULL,				/* special */
  NULL,				/* conf */
  NULL,				/* select */
  NULL,				/* option */
  NULL,				/* msg */
  NULL,				/* data */
  0,				/* scalable */
  1,				/* my_inst, first instance */
  1,				/* all_inst */
  0x0001,			/* pam */
  0,				/* tmp_pam */

/***** spif test *****/
  SBUSGROUP,                    /* group */
  SPIF,				/* id */
  0,				/* unit */
  2,				/* selection type */
  1,				/* testno */
  DISABLE,			/* enable */
  0,				/* pass */
  0,				/* error */
  0,				/* swap */
  1,				/* satisfied */
  "10",				/* priority */
  0,				/* pid */
  "SPC/S #\0\0",		/* label */
  "stc\0\0",			/* devname */
  "spiftest",			/* testname */
  NULL,				/* tail */
  NULL,				/* environ */
  NULL,				/* env */
  NULL,				/* special */
  NULL,				/* conf */
  NULL,				/* select */
  NULL,				/* option */
  NULL,				/* msg */
  (char *)0x103601,		/* data */
  0,				/* scalable */
  1,				/* my_inst, first instance */
  1,				/* all_inst */
  0x0001,			/* pam */
  0,				/* tmp_pam */

/***** S-Bus token ring  *****/
  SBUSGROUP,                    /* group */
  TRNET,			/* id */
  0,				/* unit */
  0,				/* selection type */
  1,				/* testno */
  ENABLE,			/* enable */
  0,				/* pass */
  0,				/* error */
  0,				/* swap */
  1,				/* satisfied */
  "10",				/* priority */
  0,				/* pid */
  "Token Ring #\0\0",		/* label */
  "tr\0\0",			/* devname */
  "nettest",			/* testname */
  NULL,				/* tail */
  NULL,				/* environ */
  NULL,				/* env */
  (char *)"",			/* special */
  NULL,				/* conf */
  NULL,				/* select */
  NULL,				/* option */
  NULL,				/* msg */
  (caddr_t)0x070a0e,            /* data */
  1,                            /* scalable */
  1,				/* my_inst, first instance */
  1,				/* all_inst */
  0x0001,			/* pam */
  0,				/* tmp_pam */

/***** S-BUS HSI(SunLink)test *****/
  SBUSGROUP,                    /* group */
  SBUS_HSI,                     /* id */
  0,                            /* unit */
  2,                            /* selection type */
  1,				/* testno */
  DISABLE,                      /* enable */
  0,                            /* pass */
  0,                            /* error */
  0,				/* swap */
  1,				/* satisfied */
  "10",                         /* priority */
  0,                            /* pid */
  "SunLink (HSI) #\0\0",        /* label */
  "HSI\0\0",                    /* devname */
  "sunlink",                    /* testname */
  NULL,                         /* tail */
  NULL,                         /* environ */
  NULL,                         /* env */
  NULL,                         /* special */
  NULL,                         /* conf */
  NULL,                         /* select */
  NULL,                         /* option */
  NULL,                         /* msg */
  (caddr_t)0x40,                /* data(defaults to "0 1 2 3" loopback, */
                                /* no internal loopback and on-board clock) */
  0,				/* scalable */
  1,				/* my_inst, first instance */
  1,				/* all_inst */
  0x0001,			/* pam */
  0,				/* tmp_pam */

/***** Crowbar  *****/
  SBUSGROUP,                    /* group */
  CBR,                          /* id */
  0,                            /* unit, single */
  0,                            /* selection type */
  1,                            /* testno */
  ENABLE,                       /* enable */
  0,                            /* pass */
  0,                            /* error */
  16,                            /* swap */
  1,                            /* satisfied */
  "10",                         /* priority */
  0,                            /* pid */
  "Crowbar #\0\0",              /* label */
  "cbr\0\0",                    /* devname */
  "cbrtest",                    /* testname */
  NULL,                         /* tail */
  NULL,                         /* environ */
  NULL,                         /* env */
  (char *)0x7,                  /* special */
  NULL,                         /* conf */
  NULL,                         /* select */
  NULL,                         /* option */
  NULL,                         /* msg */
  (char *)0x08010180,           /* data */
  0,                            /* scalable */
  1,                            /* my_inst, first instance */
  1,                            /* all_inst */
  0x0001,                       /* pam */
  0,                            /* tmp_pam */

/***** Sbus monochrome test(bwtwo0) *****/
  SBUSGROUP,                    /* group */
  SBUS_BW2,                     /* id */
  0,                            /* unit */
  0,                            /* selection type */
  1,				/* testno */
  ENABLE,                       /* enable */
  0,                            /* pass */
  0,                            /* error */
  0,				/* swap */
  1,				/* satisfied */
  "10",                         /* priority */
  0,                            /* pid */
  "Monochrome FB #\0\0",        /* label */
  "bwtwo\0\0",                  /* devname */
#ifdef	SVR4
  "fbtest",			/* testname */
#else	SVR4
  "mono",                       /* testname */
#endif	SVR4
  NULL,                         /* tail */
  NULL,                         /* environ */
  NULL,                         /* env */
  NULL,                         /* special */
  NULL,                         /* conf */
  NULL,                         /* select */
  NULL,                         /* option */
  NULL,                         /* msg */
  NULL,                         /* data */
  0,				/* scalable */
  1,				/* my_inst, first instance */
  1,				/* all_inst */
  0x0001,			/* pam */
  0,				/* tmp_pam */
 
/***** color test(cgthree0) *****/
  SBUSGROUP,                    /* group */
  COLOR3,			/* id */
  0,				/* unit */
  0,				/* selection type */
  1,				/* testno */
  ENABLE,			/* enable */
  0,				/* pass */
  0,				/* error */
  2,				/* swap */
  1,				/* satisfied */
  "10",				/* priority */
  0,				/* pid */
  "Color FB(cg3) #\0\0",	/* label */
  "cgthree\0\0",		/* devname */
#ifdef	SVR4
  "fbtest",			/* testname */
#else	SVR4
  "color",			/* testname */
#endif	SVR4
  NULL,				/* tail */
  NULL,				/* environ */
  NULL,				/* env */
  NULL,				/* special */
  NULL,				/* conf */
  NULL,				/* select */
  NULL,				/* option */
  NULL,				/* msg */
  NULL,				/* data */
  0,				/* scalable */
  1,				/* my_inst, first instance */
  1,				/* all_inst */
  0x0001,			/* pam */
  0,				/* tmp_pam */

/***** Sbus color test(cgsix0) *****/
  SBUSGROUP,                    /* group */
  SBUS_COLOR6,                  /* id */
  0,                            /* unit */
  0,                            /* selection type */
  1,				/* testno */
  ENABLE,                       /* enable */
  0,                            /* pass */
  0,                            /* error */
  6,				/* swap */
  1,				/* satisfied */
  "10",                         /* priority */
  0,                            /* pid */
  "Color FB(cg6) #\0\0",        /* label */
  "cgsix\0\0",                  /* devname */
  "cg6test",                    /* testname */
  NULL,                         /* tail */
  NULL,                         /* environ */
  NULL,                         /* env */
  NULL,                         /* special */
  NULL,                         /* conf */
  NULL,                         /* select */
  NULL,                         /* option */
  NULL,                         /* msg */
  NULL,                         /* data */
  0,				/* scalable */
  1,				/* my_inst, first instance */
  1,				/* all_inst */
  0x0001,			/* pam */
  0,				/* tmp_pam */
 
/***** egret (cg12) test *****/
  SBUSGROUP,                    /* group */
  CG12,                         /* id */
  0,                            /* unit */
  0,                            /* selection type */
  1,				/* testno */
  ENABLE,                       /* enable */
  0,                            /* pass */
  0,                            /* error */
  3,				/* swap */
  1,				/* satisfied */
  "10",                         /* priority */
  0,                            /* pid */
  "Color FB(cg12) #\0\0",       /* label */
  "cgtwelve\0\0",               /* devname */
  "cg12",                       /* testname */
  NULL,                         /* tail */
  NULL,                         /* environ */
  NULL,                         /* env */
  (char *) 1,                   /* special - 1 loop per board test*/
  NULL,                         /* conf */
  NULL,                         /* select */
  NULL,                         /* option */
  NULL,                         /* msg */
  (char *) (1<<12),             /* data - 1 loop per function test */
  0,				/* scalable */
  1,				/* my_inst, first instance */
  1,				/* all_inst */
  0x0001,			/* pam */
  0,				/* tmp_pam */

/***** Hawk (gttest) *****/
  SBUSGROUP,                    /* group */
  GT,                           /* id */
  0,                            /* unit */
  0,                            /* selection type */
  1,				/* testno */
  ENABLE,                       /* enable */
  0,                            /* pass */
  0,                            /* error */
  0,				/* swap */
  1,				/* satisfied */
  "10",                         /* priority */
  0,                            /* pid */
  "Graphics Tower(GT) #\0\0",   /* label */
  "gt\0\0",                     /* devname */
  "gttest",                     /* testname */
  NULL,                         /* tail */
  NULL,                         /* environ */
  NULL,                         /* env */
  (char *) 1,                   /* special - 1 loop per board test*/
  NULL,                         /* conf */
  NULL,                         /* select */
  NULL,                         /* option */
  NULL,                         /* msg */
  (char *) (0x1E7FFFF),         /* data - 1 loop per function test, 1023 is max */ 
  0,				/* scalable */
  1,				/* my_inst, first instance */
  1,				/* all_inst */
  0x0001,			/* pam */
  0,				/* tmp_pam */

/***** snapshot test *****/
  SBUSGROUP,                    /* group */
  VFC,                          /* id */
  0,                            /* unit */
  0,                            /* selection type */
  1,				/* testno */
  ENABLE,                       /* enable */
  0,                            /* pass */
  0,                            /* error */
  0,				/* swap */
  1,				/* satisfied */
  "10",                         /* priority */
  0,                            /* pid */
  "Video Frame Capturer #\0\0", /* label */
  "vfc\0\0",                    /* devname */
  "vfctest",                    /* testname */
  NULL,                         /* tail */
  NULL,                         /* environ */
  NULL,                         /* env */
  NULL,                         /* special */
  NULL,                         /* conf */
  NULL,                         /* select */
  NULL,                         /* option */
  NULL,                         /* msg */
  NULL,                         /* data */
  0,				/* scalable */
  1,				/* my_inst, first instance */
  1,				/* all_inst */
  0x0001,			/* pam */
  0,				/* tmp_pam */

/***** Zebra (SBus Printer) bpp test - Bidirectional Parallel port *****/
  SBUSGROUP,                    /* group */
  ZEBRA1,                       /* id */
  0,                            /* unit */
  2,                            /* selection type */
  1,				/* testno */
  DISABLE,                       /* enable */
  0,                            /* pass */
  0,                            /* error */
  0,				/* swap */
  1,				/* satisfied */
  "10",                         /* priority */
  0,                            /* pid */
  "Parallel Port #\0\0",        /* label */
  "bpp\0\0",                    /* devname */
  "bpptest",                    /* testname */
  NULL,                         /* tail */
  NULL,                         /* environ */
  NULL,                         /* env */
  NULL,                         /* special */
  NULL,                         /* conf */
  NULL,                         /* select */
  NULL,                         /* option */
  NULL,                         /* msg */
  (char *) (0<<2),              /* data - fast mode */
  0,				/* scalable */
  1,				/* my_inst, first instance */
  1,				/* all_inst */
  0x0001,			/* pam */
  0,				/* tmp_pam */

/***** Zebra (SBus Printer) lpvi test - Serial Video port *****/
  SBUSGROUP,                    /* group */
  ZEBRA2,                       /* id */
  0,                            /* unit */
  2,                            /* selection type */
  1,				/* testno */
  DISABLE,                       /* enable */
  0,                            /* pass */
  0,                            /* error */
  1,				/* swap */
  1,				/* satisfied */
  "10",                         /* priority */
  0,                            /* pid */
  "Video Port #\0\0",           /* label */
  "lpvi\0\0",                   /* devname */
  "lpvitest",                     /* testname */
  NULL,                         /* tail */
  NULL,                         /* environ */
  NULL,                         /* env */
  NULL,                         /* special */
  NULL,                         /* conf */
  NULL,                         /* select */
  NULL,                         /* option */
  NULL,                         /* msg */
  (char *) (0<<2),              /* data - fast mode */
  0,				/* scalable */
  1,				/* my_inst, first instance */
  1,				/* all_inst */
  0x0001,			/* pam */
  0,				/* tmp_pam */

/***** Xbox/Xboard test (xb) *****/
  SBUSGROUP,                    /* group */
  XB,                           /* id */
  0,                            /* unit */
  0,                            /* selection type */
  1,                            /* testno */
  ENABLE,                       /* enable */
  0,                            /* pass */
  0,                            /* error */
  0,                            /* swap */
  1,                            /* satisfied */
  "10",                         /* priority */
  0,                            /* pid */
  "XB(xb) #\0\0",               /* label */
  "xbox\0\0",                   /* devname */
  "xbtest",                     /* testname */
  NULL,                         /* tail */
  NULL,                         /* environ */
  NULL,                         /* env */
  (char *)6,                    /* special */
  NULL,                         /* conf */
  NULL,                         /* select */
  NULL,                         /* option */
  NULL,                         /* msg */
  NULL,                         /* data */
  0,                            /* scalable */
  1,                            /* my_inst, first instance */
  1,                            /* all_inst */
  0x0001,                       /* pam */
  0,                            /* tmp_pam */

/***** Sdos/SunPC test (sdos) *****/
  SBUSGROUP,                    /* group */
  SDOS,                           /* id */
  0,                            /* unit */
  0,                            /* selection type */
  1,                            /* testno */
  ENABLE,                       /* enable */
  0,                            /* pass */
  0,                            /* error */
  10,                           /* swap */
  1,                            /* satisfied */
  "10",                         /* priority */
  0,                            /* pid */
  "SunPC(sdos) #\0\0",          /* label */
  "sdos\0\0",                   /* devname */
  "pctest",                     /* testname */
  NULL,                         /* tail */
  NULL,                         /* environ */
  NULL,                         /* env */
  NULL,                    	/* special */
  NULL,                         /* conf */
  NULL,                         /* select */
  NULL,                         /* option */
  NULL,                         /* msg */
  NULL,                         /* data */
  0,                            /* scalable */
  1,                            /* my_inst, first instance */
  1,                            /* all_inst */
  0x0001,                       /* pam */
  0,                            /* tmp_pam */

/***** 2nd ethernet test(ie1) *****/
  DEVGROUP,			/* group */
  ENET2,			/* id */
  -1,				/* unit, single(with non-zero device number) */
  2,				/* selection type */
  1,				/* testno */
  DISABLE,			/* enable */
  0,				/* pass */
  0,				/* error */
  0,				/* swap */
  1,				/* satisfied */
  "10",				/* priority */
  0,				/* pid */
  "Ethernet(ie) #\0\0",		/* label */
  "ie\0\0",			/* devname */
  "nettest",			/* testname */
  NULL,				/* tail */
  NULL,				/* environ */
  NULL,				/* env */
  (char *)"",			/* special */
  NULL,				/* conf */
  NULL,				/* select */
  NULL,				/* option */
  NULL,				/* msg */
  (caddr_t)0x070a0e,            /* data */
  1,                            /* scalable */
  1,				/* my_inst, first instance */
  1,				/* all_inst */
  0x0001,			/* pam */
  0,				/* tmp_pam */

/***** Interfaces's Network Coprocessor: OMNI board ethernet test(ne0) *****/
  DEVGROUP,                     /* group */
  OMNI_NET,                     /* id */
  0,                            /* unit */
  0,                            /* selection type */
  1,				/* testno */
  ENABLE,                       /* enable */
  0,                            /* pass */
  0,                            /* error */
  0,				/* swap */
  1,				/* satisfied */
  "10",                         /* priority */
  0,                            /* pid */
  "Ethernet(ne) #\0\0",         /* label */
  "ne\0\0",                     /* devname */
  "nettest",                    /* testname */
  NULL,                         /* tail */
  NULL,                         /* environ */
  NULL,                         /* env */
  (char *)"",                   /* special */
  NULL,                         /* conf */
  NULL,                         /* select */
  NULL,                         /* option */
  NULL,                         /* msg */
  (caddr_t)0x070a0e,            /* data */
  1,                            /* scalable */
  1,				/* my_inst, first instance */
  1,				/* all_inst */
  0x0001,			/* pam */
  0,				/* tmp_pam */


/***** fddi *****/
  DEVGROUP,                     /* group */
  FDDI_SBUS,                    /* id */
  0,                            /* unit */
  2,                            /* selection type */
  1,                            /* testno */
  DISABLE,                      /* enable */
  0,                            /* pass */
  0,                            /* error */
  0,                            /* swap */
  1,                            /* satisfied */
  "10",                         /* priority */
  0,                            /* pid */
  "FDDI #\0\0",                 /* label */
  "fddi\0\0",                   /* devname */
  "nettest",                    /* testname */
  NULL,                         /* tail */
  NULL,                         /* environ */
  NULL,                         /* env */
  (char *)"",                   /* special */
  NULL,                         /* conf */
  NULL,                         /* select */
  NULL,                         /* option */
  NULL,                         /* msg */
  (caddr_t)0x070a0e,            /* data */
  1,                            /* scalable */
  1,                            /* my_inst, first instance */
  1,                            /* all_inst */
  0x0001,                       /* pam */
  0,                            /* tmp_pam */

/***** sbus fddi *****/
  DEVGROUP,                     /* group */
  FDDI_SBUS,                    /* id */
  0,                            /* unit */
  2,                            /* selection type */
  1,                            /* testno */
  DISABLE,                      /* enable */
  0,                            /* pass */
  0,                            /* error */
  0,                            /* swap */
  1,                            /* satisfied */
  "10",                         /* priority */
  0,                            /* pid */
  "FDDI #\0\0",                 /* label */
  "bf\0\0",                     /* devname */
  "nettest",                    /* testname */
  NULL,                         /* tail */
  NULL,                         /* environ */
  NULL,                         /* env */
  (char *)"",                   /* special */
  NULL,                         /* conf */
  NULL,                         /* select */
  NULL,                         /* option */
  NULL,                         /* msg */
  (caddr_t)0x070a0e,            /* data */
  1,                            /* scalable */
  1,                            /* my_inst, first instance */
  1,                            /* all_inst */
  0x0001,                       /* pam */
  0,                            /* tmp_pam */

/***** flamingo test(tvone0) *****/
  DEVGROUP,			/* group */
  TV1,				/* id */
  0,				/* unit */
  0,				/* selection type */
  1,				/* testno */
  ENABLE,			/* enable */
  0,				/* pass */
  0,				/* error */
  2,				/* swap */
  1,				/* satisfied */
  "10",				/* priority */
  0,				/* pid */
  "SunVideo #\0\0",		/* label */
  "tvone\0\0",			/* devname */
  "tv1test",			/* testname */
  NULL,				/* tail */
  NULL,				/* environ */
  NULL,				/* env */
  NULL,				/* special */
  NULL,				/* conf */
  NULL,				/* select */
  NULL,				/* option */
  NULL,				/* msg */
  NULL,				/* data */
  0,				/* scalable */
  1,				/* my_inst, first instance */
  1,				/* all_inst */
  0x0001,			/* pam */
  0,				/* tmp_pam */

/***** color test(cgtwo) *****/
  DEVGROUP,			/* group */
  COLOR2,			/* id */
  0,				/* unit */
  0,				/* selection type */
  1,				/* testno */
  ENABLE,			/* enable */
  0,				/* pass */
  0,				/* error */
  2,				/* swap */
  1,				/* satisfied */
  "10",				/* priority */
  0,				/* pid */
  "Color FB(cg2) #\0\0",	/* label */
  "cgtwo\0\0",			/* devname */
#ifdef	SVR4
  "fbtest",			/* testname */
#else	SVR4
  "color",			/* testname */
#endif	SVR4
  NULL,				/* tail */
  NULL,				/* environ */
  NULL,				/* env */
  NULL,				/* special */
  NULL,				/* conf */
  NULL,				/* select */
  NULL,				/* option */
  NULL,				/* msg */
  NULL,				/* data */
  0,				/* scalable */
  1,				/* my_inst, first instance */
  1,				/* all_inst */
  0x0001,			/* pam */
  0,				/* tmp_pam */

/***** color test(cgfive) *****/
  DEVGROUP,			/* group */
  COLOR5,			/* id */
  0,				/* unit */
  0,				/* selection type */
  1,				/* testno */
  ENABLE,			/* enable */
  0,				/* pass */
  0,				/* error */
  4,				/* swap */
  1,				/* satisfied */
  "10",				/* priority */
  0,				/* pid */
  "Double Color FB(cg2) #\0\0",	/* label */
  "cgtwo\0\0",			/* devname */
  "cg5test",			/* testname */
  NULL,				/* tail */
  NULL,				/* environ */
  NULL,				/* env */
  NULL,				/* special */
  NULL,				/* conf */
  NULL,				/* select */
  NULL,				/* option */
  NULL,				/* msg */
  NULL,				/* data */
  0,				/* scalable */
  1,				/* my_inst, first instance */
  1,				/* all_inst */
  0x0001,			/* pam */
  0,				/* tmp_pam */

/***** gp2 test *****/
  DEVGROUP,			/* group */
  GP2,				/* id */
  0,				/* unit */
  1,				/* selection type */
  1,				/* testno */
  DISABLE,			/* enable */
  0,				/* pass */
  0,				/* error */
  5,				/* swap */
  1,				/* satisfied */
  "10",				/* priority */
  0,				/* pid */
  "GP2 #\0\0",			/* label */
  "gpone\0\0",			/* devname */
  "gp2test",			/* testname */
  NULL,				/* tail */
  NULL,				/* environ */
  NULL,				/* env */
  NULL,				/* special */
  NULL,				/* conf */
  NULL,				/* select */
  NULL,				/* option */
  NULL,				/* msg */
  NULL,				/* data */
  0,				/* scalable */
  1,				/* my_inst, first instance */
  1,				/* all_inst */
  0x0001,			/* pam */
  0,				/* tmp_pam */

/***** color test(cgnine0) *****/
  DEVGROUP,                     /* group */
  COLOR9,                       /* id */
  0,                            /* unit */
  0,                            /* selection type */
  1,				/* testno */
  ENABLE,                       /* enable */
  0,                            /* pass */
  0,                            /* error */
  6,				/* swap */
  1,				/* satisfied */
  "10",                         /* priority */
  0,                            /* pid */
  "Color FB(cg9) #\0\0",        /* label */
  "cgnine\0\0",                 /* devname */
#ifdef	SVR4
  "fbtest",			/* testname */
#else	SVR4
  "c24",			/* testname */
#endif	SVR4
  NULL,                         /* tail */
  NULL,                         /* environ */
  NULL,                         /* env */
  NULL,                         /* special */
  NULL,                         /* conf */
  NULL,                         /* select */
  NULL,                         /* option */
  NULL,                         /* msg */
  NULL,                         /* data */
  0,				/* scalable */
  1,				/* my_inst, first instance */
  1,				/* all_inst */
  0x0001,			/* pam */
  0,				/* tmp_pam */
 
/***** FPA test *****/
  DEVGROUP,			/* group */
  FPA,				/* id */
  0,				/* unit */
  0,				/* selection type */
  1,				/* testno */
  ENABLE,			/* enable */
  0,				/* pass */
  0,				/* error */
  0,				/* swap */
  1,				/* satisfied */
  "10",				/* priority */
  0,				/* pid */
  "Floating Point Accelerator #\0\0",	/* label */
  "fpa\0\0",			/* devname */
  "fpatest",			/* testname */
  NULL,				/* tail */
  NULL,				/* environ */
  NULL,				/* env */
  NULL,				/* special */
  NULL,				/* conf */
  NULL,				/* select */
  NULL,				/* option */
  NULL,				/* msg */
  NULL,				/* data */
  1,				/* scalable */
  1,				/* my_inst, first instance */
  1,				/* all_inst */
  0x0001,			/* pam */
  0,				/* tmp_pam */

/***** FPA3X test *****/
  DEVGROUP,                     /* group */
  FPA3X,                        /* id */
  0,                            /* unit */
  0,                            /* selection type */
  1,				/* testno */
  ENABLE,                       /* enable */
  0,                            /* pass */
  0,                            /* error */
  0,				/* swap */
  1,				/* satisfied */
  "10",                         /* priority */
  0,                            /* pid */
  "Floating Point Accelerator 3x #\0\0", /* label */
  "fpa\0\0",                    /* devname */
  "fpatest",                    /* testname */
  NULL,                         /* tail */
  NULL,                         /* environ */
  NULL,                         /* env */
  NULL,                         /* special */
  NULL,                         /* conf */
  NULL,                         /* select */
  NULL,                         /* option */
  NULL,                         /* msg */
  NULL,                         /* data */
  1,				/* scalable */
  1,				/* my_inst, first instance */
  1,				/* all_inst */
  0x0001,			/* pam */
  0,				/* tmp_pam */

/***** sky test *****/
  DEVGROUP,			/* group */
  SKY,				/* id */
  0,				/* unit */
  0,				/* selection type */
  1,				/* testno */
  ENABLE,			/* enable */
  0,				/* pass */
  0,				/* error */
  0,				/* swap */
  1,				/* satisfied */
  "10",				/* priority */
  0,				/* pid */
  "SKY Board #\0\0",		/* label */
  "sky\0\0",			/* devname */
  "ffpusr",			/* testname */
  NULL,				/* tail */
  NULL,				/* environ */
  NULL,				/* env */
  NULL,				/* special */
  NULL,				/* conf */
  NULL,				/* select */
  NULL,				/* option */
  NULL,				/* msg */
  NULL,				/* data */
  0,				/* scalable */
  1,				/* my_inst, first instance */
  1,				/* all_inst */
  0x0001,			/* pam */
  0,				/* tmp_pam */

/***** gp&b test *****/
  DEVGROUP,			/* group */
  GP,				/* id */
  0,				/* unit */
  1,				/* selection type */
  1,				/* testno */
  DISABLE,			/* enable */
  0,				/* pass */
  0,				/* error */
  0,				/* swap */
  1,				/* satisfied */
  "10",				/* priority */
  0,				/* pid */
  "GP/GB #\0\0",		/* label */
  "gpone\0\0",			/* devname */
  "gpmtest",			/* testname */
  NULL,				/* tail */
  "SYSDIAG_DIRECTORY=.",	/* environ */
  "SYSDIAG_DIRECTORY=.",	/* env */
  NULL,				/* special */
  NULL,				/* conf */
  NULL,				/* select */
  NULL,				/* option */
  NULL,				/* msg */
  NULL,				/* data */
  0,				/* scalable */
  1,				/* my_inst, first instance */
  1,				/* all_inst */
  0x0001,			/* pam */
  0,				/* tmp_pam */

/***** mti(ALM) test *****/
  DEVGROUP,			/* group */
  MTI,				/* id */
  0,				/* unit */
  2,				/* selection type */
  1,				/* testno */
  DISABLE,			/* enable */
  0,				/* pass */
  0,				/* error */
  0,				/* swap */
  1,				/* satisfied */
  "10",				/* priority */
  0,				/* pid */
  "ALM #\0\0",			/* label */
  "mti\0\0",			/* devname */
  "sptest",			/* testname */
  NULL,				/* tail */
  NULL,				/* environ */
  NULL,				/* env */
  NULL,				/* special */
  NULL,				/* conf */
  NULL,				/* select */
  NULL,				/* option */
  NULL,				/* msg */
  NULL,				/* data */
  0,				/* scalable */
  1,				/* my_inst, first instance */
  1,				/* all_inst */
  0x0001,			/* pam */
  0,				/* tmp_pam */

/***** mcp(ALM2, SCP2, printer) test *****/
  DEVGROUP,			/* group */
  MCP,				/* id */
  0,				/* unit */
  2,				/* selection type */
  1,				/* testno */
  DISABLE,			/* enable */
  0,				/* pass */
  0,				/* error */
  0,				/* swap */
  1,				/* satisfied */
  "10",				/* priority */
  0,				/* pid */
  "ALM2 #\0\0",			/* label */
  "mcp\0\0",			/* devname */
  "sptest",			/* testname */
  NULL,				/* tail */
  NULL,				/* environ */
  NULL,				/* env */
  NULL,				/* special */
  NULL,				/* conf */
  NULL,				/* select */
  NULL,				/* option */
  NULL,				/* msg */
  NULL,				/* data */
  0,				/* scalable */
  1,				/* my_inst, first instance */
  1,				/* all_inst */
  0x0001,			/* pam */
  0,				/* tmp_pam */

/***** printer test *****/
  DEVGROUP,			/* group */
  PRINTER,			/* id */
  0,				/* unit */
  2,				/* selection type */
  1,				/* testno */
  DISABLE,			/* enable */
  0,				/* pass */
  0,				/* error */
  0,				/* swap */
  1,				/* satisfied */
  "10",				/* priority */
  0,				/* pid */
  "MCP Printer #\0\0",		/* label */
  "mcpp\0\0",			/* devname */
  "printer",			/* testname */
  NULL,				/* tail */
  NULL,				/* environ */
  NULL,				/* env */
  NULL,				/* special */
  NULL,				/* conf */
  NULL,				/* select */
  NULL,				/* option */
  NULL,				/* msg */
  NULL,				/* data */
  0,				/* scalable */
  1,				/* my_inst, first instance */
  1,				/* all_inst */
  0x0001,			/* pam */
  0,				/* tmp_pam */

/***** SCP2(SunLink) test *****/
  DEVGROUP,			/* group */
  SCP2,				/* id */
  0,				/* unit */
  2,				/* selection type */
  1,				/* testno */
  DISABLE,			/* enable */
  0,				/* pass */
  0,				/* error */
  0,				/* swap */
  1,				/* satisfied */
  "10",				/* priority */
  0,				/* pid */
  "SunLink(MCP) #\0\0",		/* label */
  "mcph\0\0",			/* devname */
  "sunlink",			/* testname */
  NULL,				/* tail */
  NULL,				/* environ */
  NULL,				/* env */
  NULL,				/* special */
  NULL,				/* conf */
  NULL,				/* select */
  NULL,				/* option */
  NULL,				/* msg */
  NULL,				/* data */
  0,				/* scalable */
  1,				/* my_inst, first instance */
  1,				/* all_inst */
  0x0001,			/* pam */
  0,				/* tmp_pam */

/***** DCP(SunLink)test *****/
  DEVGROUP,			/* group */
  SCP,				/* id */
  0,				/* unit */
  2,				/* selection type */
  1,				/* testno */
  DISABLE,			/* enable */
  0,				/* pass */
  0,				/* error */
  0,				/* swap */
  1,				/* satisfied */
  "10",				/* priority */
  0,				/* pid */
  "SunLink(DCP) #\0\0",		/* label */
  "dcp\0\0",			/* devname */
  "sunlink",			/* testname */
  NULL,				/* tail */
  NULL,				/* environ */
  NULL,				/* env */
  NULL,				/* special */
  NULL,				/* conf */
  NULL,				/* select */
  NULL,				/* option */
  NULL,				/* msg */
  NULL,				/* data */
  0,				/* scalable */
  1,				/* my_inst, first instance */
  1,				/* all_inst */
  0x0001,			/* pam */
  0,				/* tmp_pam */

/***** HSI(SunLink)test *****/
  DEVGROUP,			/* group */
  HSI,				/* id */
  0,				/* unit */
  2,				/* selection type */
  1,				/* testno */
  DISABLE,			/* enable */
  0,				/* pass */
  0,				/* error */
  0,				/* swap */
  1,				/* satisfied */
  "10",				/* priority */
  0,				/* pid */
  "SunLink(HSI) #\0\0",		/* label */
  "hs\0\0",			/* devname */
  "sunlink",			/* testname */
  NULL,				/* tail */
  NULL,				/* environ */
  NULL,				/* env */
  NULL,				/* special */
  NULL,				/* conf */
  NULL,				/* select */
  NULL,				/* option */
  NULL,				/* msg */
  (caddr_t)3,			/* data(defaults to 0-1, 2-3 loopback) */
  0,				/* scalable */
  1,				/* my_inst, first instance */
  1,				/* all_inst */
  0x0001,			/* pam */
  0,				/* tmp_pam */

/***** TAAC test *****/
  DEVGROUP,			/* group */
  TAAC,				/* id */
  0,				/* unit */
  1,				/* selection type */
  1,				/* testno */
  DISABLE,			/* enable */
  0,				/* pass */
  0,				/* error */
  9,				/* swap */
  1,				/* satisfied */
  "10",				/* priority */
  0,				/* pid */
  "TAAC #\0\0",			/* label */
  "taac\0\0",			/* devname */
  "taactest",			/* testname */
  NULL,				/* tail */
  NULL,				/* environ */
  NULL,				/* env */
  NULL,				/* special */
  NULL,				/* conf */
  NULL,				/* select */
  NULL,				/* option */
  NULL,				/* msg */
  NULL,				/* data */
  0,				/* scalable */
  1,				/* my_inst, first instance */
  1,				/* all_inst */
  0x0001,			/* pam */
  0,				/* tmp_pam */

/***** prestoserve test *****/
  DEVGROUP,                     /* group */
  PRESTO,                       /* id */
  0,                            /* unit */
  0,                            /* selection type */
  1,				/* testno */
  ENABLE,                      /* enable */
  0,                            /* pass */
  0,                            /* error */
  0,				/* swap */
  1,				/* satisfied */
  "10",                         /* priority */
  0,                            /* pid */
  "NFS Accelerator #\0\0",      /* label */
  "pr\0\0",                     /* devname */
  "pstest",                     /* testname */
  NULL,                         /* tail */
  NULL,                         /* environ */
  NULL,                         /* env */
  NULL,                         /* special */
  NULL,                         /* conf */
  NULL,                         /* select */
  NULL,                         /* option */
  NULL,                         /* msg */
  NULL,                         /* data */
  0,				/* scalable */
  1,				/* my_inst, first instance */
  1,				/* all_inst */
  0x0001,			/* pam */
  0,				/* tmp_pam */

/***** magnetic tape test(mt) *****/
  TAPEGROUP,			/* group */
  MAGTAPE1,			/* id */
  0,				/* unit */
  2,				/* selection type */
  1,				/* testno */
  DISABLE,			/* enable */
  0,				/* pass */
  0,				/* error */
  0,				/* swap */
  1,				/* satisfied */
  "10",				/* priority */
  0,				/* pid */
  "Mag Tape #\0\0",		/* label */
  "mt\0\0\0\0\0",		/* devname */
  "tapetest",			/* testname */
  NULL,				/* tail */
  NULL,				/* environ */
  NULL,				/* env */
  (char *)25300,		/* special, 200 big blocks + 100 small blocks */
  NULL,				/* conf */
  NULL,				/* select */
  NULL,				/* option */
  NULL,				/* msg */
  (char *)0x190040,		/* data */
  0,				/* scalable */
  1,				/* my_inst, first instance */
  1,				/* all_inst */
  0x0001,			/* pam */
  0,				/* tmp_pam */

/***** magnetic tape test(xt) *****/
  TAPEGROUP,			/* group */
  MAGTAPE2,			/* id */
  0,				/* unit */
  2,				/* selection type */
  1,				/* testno */
  DISABLE,			/* enable */
  0,				/* pass */
  0,				/* error */
  0,				/* swap */
  1,				/* satisfied */
  "10",				/* priority */
  0,				/* pid */
  "Mag Tape #\0\0",		/* label */
  "xt\0\0\0\0\0",		/* devname */
  "tapetest",			/* testname */
  NULL,				/* tail */
  NULL,				/* environ */
  NULL,				/* env */
  (char *)25300,		/* special, 200 big blocks + 100 small blocks */
  NULL,				/* conf */
  NULL,				/* select */
  NULL,				/* option */
  NULL,				/* msg */
  (char *)0x190040,		/* data */
  0,				/* scalable */
  1,				/* my_inst, first instance */
  1,				/* all_inst */
  0x0001,			/* pam */
  0,				/* tmp_pam */

/***** SCSI tape test *****/
  TAPEGROUP,			/* group */
  SCSITAPE,			/* id */
  0,				/* unit */
  2,				/* selection type */
  1,				/* testno */
  DISABLE,			/* enable */
  0,				/* pass */
  0,				/* error */
  0,				/* swap */
  1,				/* satisfied */
  "10",				/* priority */
  0,				/* pid */
  "SCSI Tape #\0\0",		/* label */
  "st\0\0\0\0\0",		/* devname */
  "tapetest",			/* testname */
  NULL,				/* tail */
  NULL,				/* environ */
  NULL,				/* env */
  (char *)25300,		/* special, 200 big blocks + 100 small blocks */
  NULL,				/* conf */
  NULL,				/* select */
  NULL,				/* option */
  NULL,				/* msg */
  (char *)0xa0042,		/* data */
  0,				/* scalable */
  1,				/* my_inst, first instance */
  1,				/* all_inst */
  0x0001,			/* pam */
  0,				/* tmp_pam */

/***** ipc test *****/
  IPCGROUP,			/* group */
  IPC,				/* id */
  0,				/* unit */
  1,				/* selection type */
  1,				/* testno */
  DISABLE,			/* enable */
  0,				/* pass */
  0,				/* error */
  4,				/* swap */
  1,				/* satisfied */
  "10",				/* priority */
  0,				/* pid */
  "Sun-IPC #\0\0",		/* label */
  "pc\0\0",			/* devname */
  "ipctest",			/* testname */
  NULL,				/* tail */
  NULL,				/* environ */
  NULL,				/* env */
  NULL,				/* special */
  NULL,				/* conf */
  NULL,				/* select */
  NULL,				/* option */
  NULL,				/* msg */
  NULL,				/* data */
  0,				/* scalable */
  1,				/* my_inst, first instance */
  1,				/* all_inst */
  0x0001,			/* pam */
  0,				/* tmp_pam */

/***** user-defined tests *****/
  USRGROUP,			/* group */
  USER,				/* id */
  -1,				/* unit, single */
  1,				/* selection type */
  1,				/* testno */
  DISABLE,			/* enable */
  0,				/* pass */
  0,				/* error */
  0,				/* swap */
  1,				/* satisfied */
  "10",				/* priority */
  0,				/* pid */
  NULL,				/* label */
  "user",			/* devname */
  NULL,				/* testname */
  NULL,				/* tail */
  NULL,				/* environ */
  NULL,				/* env */
  NULL,				/* special */
  NULL,				/* conf */
  NULL,				/* select */
  NULL,				/* option */
  NULL,				/* msg */
  NULL,				/* data */
  0,				/* scalable */
  1,				/* my_inst, first instance */
  1,				/* all_inst */
  0x0001,			/* pam */
  0,				/* tmp_pam */
};

#define	NTESTS	sizeof(tests_base)/sizeof(struct test_info)


/******************************************************************************
 * Internal data structure of all possible test groups.			      *
 ******************************************************************************/
struct	group_info groups[]=
{

/***** memory tests group(group id: 0) *****/
  "MEMORY DEVICES",		/* c_label */
  "MEMORY DEVICE TESTS:",	/* s_label */
  2,				/* max */
  0,				/* no_tests */
  DISABLE,			/* enable */
  -1,				/* first */
  -1,				/* last */
  NULL,				/* select */
  NULL,				/* msg */

/***** disk tests group(goup id: 1) *****/
  "DISK DEVICES",		/* c_label */
  "DISK DEVICE TESTS:",		/* s_label */
  2,				/* max */
  0,				/* no_tests */
  DISABLE,			/* enable */
  -1,				/* first */
  -1,				/* last */
  NULL,				/* select */
  NULL,				/* msg */

/***** CPU devices group(group id: 2) *****/
  "CPU DEVICES",		/* c_label */
  "CPU DEVICE TESTS:", 		/* s_label */
  2,				/* max */
  0,				/* no_tests */
  DISABLE,			/* enable */
  -1,				/* first */
  -1,				/* last */
  NULL,				/* select */
  NULL,				/* msg */

/***** Sbus device tests group(group id: 3) *****/
  "SBUS DEVICES",		/* c_label */
  "SBUS DEVICE TESTS:", 	/* s_label */
  2,				/* max */
  0,				/* no_tests */
  DISABLE,			/* enable */
  -1,				/* first */
  -1,				/* last */
  NULL,				/* select */
  NULL,				/* msg */

/***** other device tests group(group id: 4) *****/
  "OTHER DEVICES",		/* c_label */
  "OTHER DEVICE TESTS:", 	/* s_label */
  2,				/* max */
  0,				/* no_tests */
  DISABLE,			/* enable */
  -1,				/* first */
  -1,				/* last */
  NULL,				/* select */
  NULL,				/* msg */

/***** tape drive tests group(group id: 5) *****/
  "TAPE DEVICES",		/* c_label */
  "TAPE DEVICE TESTS:", 	/* s_label */
  2,				/* max */
  0,				/* no_tests */
  DISABLE,			/* enable */
  -1,				/* first */
  -1,				/* last */
  NULL,				/* select */
  NULL,				/* msg */

/***** IPC board tests group(group id: 6) *****/
  "IPC BOARDS",			/* c_label */
  "IPC BOARD TESTS:", 		/* s_label */
  2,				/* max */
  0,				/* no_tests */
  DISABLE,			/* enable */
  -1,				/* first */
  -1,				/* last */
  NULL,				/* select */
  NULL,				/* msg */

/***** user-defined tests group(group id: 7) *****/
  "USER TESTS",			/* c_label */
  "USER TESTS:", 		/* s_label */
  2,				/* max */
  0,				/* no_tests */
  DISABLE,			/* enable */
  -1,				/* first */
  -1,				/* last */
  NULL,				/* select */
  NULL,				/* msg */
};

#define	NGROUPS	sizeof(groups)/sizeof(struct group_info)
int	ngroups=NGROUPS;	/* total # of defined groups */
