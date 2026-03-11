/*	@(#)cg5io.h	1.2 4/5/89 SMI	*/

/*
 *  Copyright 1988 by Sun Microsystems, Inc.
 */

#ifndef	cg5io_DEFINED
#define	cg5io_DEFINED

/*
 *	Structure for passing data in and out of the accelerator using
 *	the host port
 */
struct cg5_data_buf
{
	u_short count;		/* size (<50) */
	u_short addrl;		/* start address low */
	u_short addrh;		/* start address high */
	u_short data[50];	/* data buffer */
};

/*
 *	Structure used to pass the cursor routines addresses to the window
 *	driver.
 */
struct	cg5_cursor
{
	int	flags;			/* flags */
	int	(*draw_cursor)();	/* address of cursor draw routine */
	int	(*remove_cursor)();	/* address of cursor removal routine */
};

/*
 *  Ioctls
 */
#define	CG5IO_RESTART_GP	_IOW(C, 0, int)	/* Restart the gp	*/
#define	CG5IO_SET_HC		_IOW(C, 1, int)	/* Write host control	*/
#define	CG5IO_GET_HC		_IOR(C, 2, int)	/* Read host control	*/
#define	CG5IO_SET_ADDR		_IOW(C, 3, int)	/* Write address reg	*/
#define	CG5IO_WRITE_DATA	_IOWR(C, 4, struct cg5_data_buf) /* Write data*/
#define	CG5IO_READ_DATA		_IOWR(C, 5, struct cg5_data_buf) /* Read data */
#define	CG5IO_GET_STATIC	_IOW(C, 6, int) /* Get static block	*/
#define	CG5IO_FREE_STATIC	_IOR(C, 7, int) /* Free static block	*/
#define	CG5IO_GET_CURSOR	_IOR(C, 8, struct cg5_cursor) /* Cursor control */
#define	CG5IO_GET_REV		_IOR(C, 9, u_char) /* Hardware revision number */

#define	CG5_TIMEOUT		0x1
#define	CG5_MEMORY		0x2
#define	CG5_POST_LOCK		0x4
#define	CG5_ALLOC_LOCK		0x8
#define	CG5_OFFSET_LOCK		0x10

#define CG5_IOCTL_MASK		CG5_TIMEOUT | CG5_CONTEXT | CG5_POST_LOCK | CG5_ALLOC_LOCK | CG5_OFFSET_LOCK

#define	CG5_SYNC		0x80000000
#define	CG5_POST		0x40000000
#define	CG5_POST_CONT		0x20000000
#define	CG5_ALLOC_4		0x10000000
#define	CG5_ALLOC_1		0x08000000
#define	CG5_CONTEXT		0x04000000

#endif	cg5io_DEFINED
