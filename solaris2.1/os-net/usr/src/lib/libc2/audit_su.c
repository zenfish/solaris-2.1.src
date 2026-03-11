#include <sys/types.h>
#include <pwd.h>
#include <shadow.h>

#ifdef C2_DEBUG
#define dprintf(x) {printf x;}
#else
#define dprintf(x)
#endif

/*ARGSUSED*/
void
audit_su_main(argc,argv)
	int   argc;
	char *argv[];
{
#ifdef C2_DEBUG
	int i;
	printf("audit_su_main(%d",argc);
	for(i=0;i<argc;i++)
		printf(",%s",argv[i]);
	printf(")\n");
#endif
}

/*ARGSUSED*/
void
audit_su_main1(nptr)
	char *nptr;
{
	dprintf(("audit_su_main1(%s)\n",nptr));
}

/*ARGSUSED*/
void
audit_su_main2(pwd,sp)
	struct passwd *pwd;
	struct spwd   *sp;
{
	dprintf(("audit_su_main2(%x,%x)\n",pwd,sp));
}

/*ARGSUSED*/
void
audit_su_main3(ttyn)
	char *ttyn;
{
	dprintf(("audit_su_main3(%s)\n",ttyn));
}

void
audit_su_main4()
{
	dprintf(("audit_su_main4()\n"));
}

/*ARGSUSED*/
void
audit_su_main5(uid)
	uid_t uid;
{
	dprintf(("audit_su_main5(%d)\n",uid));
}

/*ARGSUSED*/
void
audit_su_main6(uid)
	uid_t uid;
{
	dprintf(("audit_su_main6(%d)\n",uid));
}

