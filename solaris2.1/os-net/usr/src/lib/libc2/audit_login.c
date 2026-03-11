#include <sys/types.h>
#include <utmpx.h>
#include <pwd.h>
#include <shadow.h>

#ifdef C2_DEBUG
#define dprintf(x) {printf x;}
#else
#define dprintf(x)
#endif

/*ARGSUSED*/
void
audit_login_main(argc,argv,renvp)
	int   argc;
	char *argv[];
	char *renvp[];
{
#ifdef C2_DEBUG
	int i;
	printf("audit_login_main(%d",argc);
	for(i=0;i<argc;i++)
		printf(",%s",argv[i]);
	for(i=0;renvp[i];i++)
		printf(",%s",renvp[i]);
	printf(")\n");
#endif
}

/*ARGSUSED*/
void
audit_login_main1(ttyn)
	char *ttyn;
{
	dprintf(("audit_login_main1(%s)\n",ttyn));
}

/*ARGSUSED*/
void
audit_login_main2(rflag, hflag, utmp)
	int rflag;
	int hflag;
	struct utmpx *utmp;
{
	dprintf(("audit_login_main2(%d,%d,%x)\n",rflag,hflag,utmp));
}

void
audit_login_main3()
{
	dprintf(("audit_login_main3()\n"));
}

void
audit_login_main4()
{
	dprintf(("audit_login_main4()\n"));
}

void
audit_login_main5()
{
	dprintf(("audit_login_main5()\n"));
}

/*ARGSUSED*/
void
audit_login_main6(pwd,shpwd)
	struct passwd *pwd;
	struct spwd   *shpwd;
{
	dprintf(("audit_login_main6(%x,%x)\n",pwd,shpwd));
}

void
audit_login_main7()
{
	dprintf(("audit_login_main7()\n"));
}

void
audit_login_main8()
{
	dprintf(("audit_login_main8()\n"));
}

void
audit_login_main9()
{
	dprintf(("audit_login_main9()\n"));
}

void
audit_login_main10()
{
	dprintf(("audit_login_main10()\n"));
}

void
audit_login_main11()
{
	dprintf(("audit_login_main11()\n"));
}

void
audit_login_main12()
{
	dprintf(("audit_login_main12()\n"));
}

void
audit_login_main13()
{
	dprintf(("audit_login_main13()\n"));
}

void
audit_login_main14()
{
	dprintf(("audit_login_main14()\n"));
}

void
audit_login_main15()
{
	dprintf(("audit_login_main15()\n"));
}

/*ARGSUSED*/
void
audit_login_main16(n)
	int n;
{
	dprintf(("audit_login_main16(%d)\n",n));
}

void
audit_login_main17()
{
	dprintf(("audit_login_main17()\n"));
}

void
audit_login_main18()
{
	dprintf(("audit_login_main18()\n"));
}

/*ARGSUSED*/
void
audit_login_main19(n)
	int n;
{
	dprintf(("audit_login_main19(%d)\n",n));
}

void
audit_login_main20()
{
	dprintf(("audit_login_main20()\n"));
}

/*ARGSUSED*/
void
audit_login_exec_pass(uid)
	uid_t uid;
{
	dprintf(("audit_login_pass(%x)\n",uid));
}

void
audit_login_get_options()
{
	dprintf(("audit_login_get_options()\n"));
}

