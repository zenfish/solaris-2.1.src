#include <pwd.h>
#include <shadow.h>

#ifdef C2_DEBUG
#define dprintf(x) {printf x;}
#else
#define dprintf(x)
#endif

/*ARGSUSED*/
void
audit_passwd_main(argc,argv)
	int   argc;
	char *argv[];
{
#ifdef C2_DEBUG
	int i;
	printf("audit_passwd_main(%d",argc);
	for(i=0;i<argc;i++)
		printf(",%s",argv[i]);
	printf(")\n");
#endif
}

/*ARGSUSED*/
void
audit_passwd_main1(pwd, sp)
	struct passwd *pwd;
	struct spwd   *sp;
{
	dprintf(("audit_passwd_main1(%x,%x)\n",pwd,sp));
}

void
audit_passwd_main2()
{
	dprintf(("audit_passwd_main2()\n"));
}

/*ARGSUSED*/
void
audit_passwd_main3(flag, retval)
	int flag;
	int retval;
{
	dprintf(("audit_passwd_main3(%d,%d)\n",flag,retval));
}

/*ARGSUSED*/
void
audit_passwd_main4(flag,retval)
	int flag;
	int retval;
{
	dprintf(("audit_passwd_main4(%d,%d)\n",flag,retval));
}

/*ARGSUSED*/
void
audit_passwd_main5(insist)
	int insist;
{
	dprintf(("audit_passwd_main5(%d)\n",insist));
}

void
audit_passwd_main6()
{
	dprintf(("audit_passwd_main6()\n"));
}

void
audit_passwd_main7()
{
	dprintf(("audit_passwd_main7()\n"));
}

void
audit_passwd_main8()
{
	dprintf(("audit_passwd_main8()\n"));
}

void
audit_passwd_main9()
{
	dprintf(("audit_passwd_main9()\n"));
}

/*ARGSUSED*/
void
audit_passwd_main10(retval)
	int retval;
{
	dprintf(("audit_passwd_main10(%d)\n",retval));
}

void
audit_passwd_ck_passwd()
{
	dprintf(("audit_passwd_ck_passwd()\n"));
}

void
audit_passwd_ck_passwd1()
{
	dprintf(("audit_passwd_ck_passwd1()\n"));
}


void
audit_passwd_ck_passwd2()
{
	dprintf(("audit_passwd_ck_passwd2()\n"));
}

void
audit_passwd_ck_passwd3()
{
	dprintf(("audit_passwd_ck_passwd3()\n"));
}

