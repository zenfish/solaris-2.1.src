#ifndef lint
static  char sccsid[] = "@(#)stubs.c 1.3 92/04/22 Copyr 1990 Sun Micro";
#endif

#define _IOCPARM_MASK   0xff            /* parameters must be < 256 bytes */
#define _IOC_VOID       0x20000000      /* no parameters */
#define _IOC_OUT        0x40000000      /* copy out parameters */
#define _IOC_IN         0x80000000      /* copy in parameters */
#define _IOC_INOUT      (_IOC_IN|_IOC_OUT)

sigblock(){ return (-1);}
minor(){ return (-1);}
sigsetmask(){ return (-1);}
sigvec(){ return (-1);}

_IO(x,y)
int x,y;
{
	return(_IOC_VOID|('x'<<8)|y);
}

_IOR(x,y,t)
int x,y,t;
{
	return(_IOC_OUT|((sizeof(t)&_IOCPARM_MASK)<<16)|('x'<<8)|y);
}

_IOW(x,y,t)
int x,y,t;
{
	return(_IOC_IN|((sizeof(t)&_IOCPARM_MASK)<<16)|('x'<<8)|y);
}

_IOWR(x,y,t)
int x,y,t;
{
	return(_IOC_INOUT|((sizeof(t)&_IOCPARM_MASK)<<16)|('x'<<8)|y);
}
