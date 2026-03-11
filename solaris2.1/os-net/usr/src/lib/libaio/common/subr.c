#ident	"@(#)subr.c	1.3	92/07/14 SMI"

#define DEBUG 1
#include <sys/reg.h>

void _panic();

void
_halt()
{
	while (1) ;
	/*
	if (lwp_kill (0, SIGSTOP) == -1) {
		fprintf(stderr,"really hosed\n");
		exit(1);
	}
	*/
}

int _halted = 0;

void
_panic(s)
char *s;
{

	_halted = 1;
	_halt();

}

assfail(a, f, l)
	char *a;
	char *f;
	int l;
{	
	printf("assertion failed: %s, file: %s, line:%d\n", a, f, l);
	_panic("assertion failed");
}

