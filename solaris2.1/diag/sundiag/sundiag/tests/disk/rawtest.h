 
/*
 * @(#)rawtest.h - Rev 1.8 - 11/5/91
 *
 * rawtest.h:  header file for rawtest.c.
 *
 */
/* 
 * Copyright (c) 1989 by Sun Microsystems, Inc. 
 */

/* 
 * error numbers, Sundiag gets 1 and 2
 */
#define BAD_DEVICE_NAME		3
#define OPEN_ERROR              81
#define CLOSE_ERROR             82
#define WRITE_ERROR             84
#define READ_ERROR              85
#define CHECK_ERROR             86
#define MOUNTED_ERROR           87
#define IOCTL_ERROR             88

/*
 * other rawtest defines
 */
#define BLOCKSIZE       	512
#define NBLOCKS   		126

extern int      	process_rawdisk_args();
extern int		routine_usage();

static int		diskfd = 0;
static long		blkno = 0;

static  		unsigned nblks 	= -1;	/* initialized to MAXINT */

static char		*which_io;
static char		device_diskname[32]="";
static char		device_file[20]="";
static char 		*device;
static char		ok_to_write = 0;
static char		need_to_restore = 0;

static u_char		*backup_buf;
static u_char		*dev_buf;

static u_long		lcheck();
static u_long		filepos;
static u_long 		pattern;

int	spec_size = -1;
#ifdef  SVR4
char	partition = '2' ;
#else
char	partition = 'c' ;
#endif
int	maj,min ;
