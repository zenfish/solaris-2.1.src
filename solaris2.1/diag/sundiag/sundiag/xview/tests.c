#ifndef	lint
static	char sccsid[] = "@(#)tests.c 2.118 92/10/16 Copyright Sun Micro";
#endif

/*
 * Copyright (c) 1987 by Sun Microsystems, Inc.
 */


#include <sys/fcntl.h>
#include <sys/ioctl.h>
#include <sys/file.h>
#include <sys/param.h>
#include <kvm.h>
#include <nlist.h>
#include <vm/anon.h>
#include <sys/stat.h>
#include <sys/wait.h>
#ifndef SVR4
#undef WEXITSTATUS 		/* 2.0 Notifier already defines this */
#undef WTERMSIG 		/* 2.0 Notifier already defines this */
#endif  SVR4
#undef WSTOPSIG 		/* 2.0 Notifier already defines this */
#include "sundiag.h"
#include <sys/resource.h>
#include <signal.h>
#ifdef SVR4
#include <sys/fbio.h>
#include <sys/swap.h>
#else
#include <sun/fbio.h>
#endif
#ifndef SVR4
#include <vfork.h>
#endif
#include <pixrect/pr_dblbuf.h>
#include "../../lib/include/libonline.h"
#include "../../lib/include/probe_sundiag.h"
#include "struct.h"
#include "procs.h"
#include "sundiag_ats.h"
#include "sundiag_msg.h"
#include <sys/mtio.h>

#define MAX_ARG		17		/* max. # of arg's for child + 2 */

#define	GROUP_COL	1		/* group toggle starting column */
#define	SEL_COL		4		/* test select toggle starting column */
#define	OPT_COL		34		/* option panel item starting column */
#define	FB_WAIT		30
/* seconds to be wait before restart the frame buffer tests */

struct	test_info	**tests;	/* test's data base */
int	exist_tests=0;			/* total # of existing tests */
char	*cpuname;			/* CPU type of the tested machine */
char    *vmem_waittime[] = {"0","5","10","15","30","60","90","random"};
int	fb_delay=0;   /* # of seconds to be delayed between fb tests */
char	*sp_src= "0,1,3,5,8,9,b,d";	/* default ALM loopback source */
char	*sp_des= "7,2,4,6,f,a,c,e";	/* default ALM loopback destination */
char	*sp2_src= "0,2,4,6,8,a,c,e";	/* default ALM2 loopback source */
char	*sp2_des= "1,3,5,7,9,b,d,f";	/* default ALM2 loopback destination */
char	*scsisp_src= "0,2";	/* default SCSI serial port loopback source */
char	*scsisp_des= "1,3";/* default SCSI serial port loopback destination */
char	*sunlink_src[]=		/* default SunLink loopback source */
	{"0,2","4,6","8,10","12,14"};
char	*sunlink_des[]=		/* default SunLink loopback destination */
	{"1,3","5,7","9,11","13,15"};
char    *bpp_mode[] = {"fast", "medium", "extended"};
char    *lpvi_mode[] = {"fast", "medium", "extended"};
char    *lpvi_image[] = {"default", "57fonts", "u_image"};
char    *lpvi_resolution[] = {"400", "300"};
Frame	option_frame=NULL;	/* used to keep the frame of the option popup */
FILE	*conf_fp;
int	processors_mask;
int	number_processors;		/* number of processors found */
int	max_instances=0;		/* max. number of allowed instances */
int	vmem_sync;		/* flag to indicate a VMEM sync is needed */

extern	select_test();			/* forward external declaration */
extern	Panel	init_opt_panel();	/* declared in option.c */
extern	frame_destroy_proc();		/* declared in panelprocs.c */
#ifndef SVR4
extern	char *malloc();
#endif SVR4
extern	char	*strtok();
extern	char	*strcpy();
extern	char	*strcat();
#ifndef SVR4
extern	char	*sprintf();
#endif
extern	char	*mktemp();
extern	FILE	*fopen();
extern	char	*getenv();
extern	multi_tests();		/* forward declaration */
extern	Pixrect	*pr_open();
extern	Pixrect	*start_button, *reset_button;		/* defined in panel.c */
extern	int	config_file_only;	/* defined in sundiag.c */
extern	int	cpu_num[];		/* in libonlines.a */

char    toni_msg[82];
static	char	*child_arg[MAX_ARG];	/* argument array of pointers */
static	int	start_row=0;	/* beginning row of the test selection items */
static	int	ipcs=0;		/* keep # of IPC's */
static	int	fb_inuse=0;   /* flag to tell whether frame buffer is in use */
static	int	fb_id= -1;    /* to keep track of who is using the fb */
static	int	dcp_kernel[4]={0,0,0,0}; /* dcp kernel(ucode) been loaded? */
static	int	mcp_flag[8]={0,0,0,0,0,0,0,0};
				/* up to 8 mcp boards in a machine */
static	int	last_group;		 /* the group id of lastly-run test */
static	int	vmem_free;	/* total free space(MB) to be tested by VMEM */
static	int	init_vmem_free;	/* initial(before tests are forked) free space */
static	int	*vmem_wait;		/* vmem wait time counter */
static	int     *vmem_waitvar;	/* to store the wait period for each instance */

/******************************************************************************
 * check_dblbuf(), returns TRUE if the frame device is double buffered.       *
 *	This code was extracted from cg5test.c.				      *
 * Note: this function(checking double frame buffer) should be moved to probe.*
 ******************************************************************************/
static	int	check_dblbuf()
{
#ifndef SVR4
  Pixrect *prfd;
  struct  fbtype  fb_type;
  int tmpfd;

  /* first test for console type */
  if ((tmpfd=open("/dev/fb", O_RDONLY)) != -1)
  {
    (void)ioctl(tmpfd, FBIOGTYPE, &fb_type);
    (void)close(tmpfd);
  }
  else
    return(FALSE);

  /* check if cg driver is there */
  if (access("/dev/cgtwo0", 0) == 0)
  {
    /* first check if going through gp2 */
    if (fb_type.fb_type == FBTYPE_SUN2GP )
    {
	if (access("/dev/gpone0a", 0) == 0)
	{
	  if ((prfd=pr_open("/dev/gpone0a")) == (Pixrect *)0)
	    return(FALSE);
	}
	else
	  return(FALSE);
    }
    else if (fb_type.fb_type == FBTYPE_SUN2COLOR)
    {
	if ((prfd=pr_open("/dev/fb")) == (Pixrect *)0)
	  return(FALSE);
    }
    else
    {
	if ((prfd=pr_open("/dev/cgtwo0")) == (Pixrect *)0)
	  return(FALSE);
    }

    /* We have a device.  Check for single or double buffer */
    (void)pr_dbl_set(prfd, PR_DBL_WRITE, PR_DBL_B, 0);
    (void)pr_put(prfd, 0, 0, 0x55);

    (void)pr_dbl_set(prfd, PR_DBL_WRITE, PR_DBL_A, 0);
    (void)pr_put(prfd, 0, 0, 0xAA);

    (void)pr_dbl_set(prfd, PR_DBL_READ, PR_DBL_B, 0);
    if (pr_get(prfd, 0, 0) == 0x55)
    {
	(void)pr_dbl_set(prfd, PR_DBL_DISPLAY, PR_DBL_A,
		   	PR_DBL_READ, PR_DBL_A, PR_DBL_WRITE, PR_DBL_BOTH, 0);
	(void)pr_destroy(prfd);
	return(TRUE);
    }
    else
      (void)pr_dbl_set(prfd, PR_DBL_DISPLAY, PR_DBL_A,
		   	PR_DBL_READ, PR_DBL_A, PR_DBL_WRITE, PR_DBL_BOTH, 0);

    (void)pr_destroy(prfd);
  }

  return(FALSE);
#else	SVR4
  return(FALSE);
#endif	SVR4
}

/******************************************************************************
 * check_probe() checks the device name againt the test data base to determine*
 * which test should be run on this device.				      *
 * Input: dev_ptr, the info. regarding the found device.		      *
 * Output: the test no; -1 if no test supports this device.		      *
 ******************************************************************************/
static int	check_probe(dev_ptr)
struct found_dev	*dev_ptr;
{
  int	i;

  if (dev_ptr->unit > 0)		/* if 2nd(and higher) device */
  {
    if (strcmp(dev_ptr->device_name, "ie") == 0) return(ENET2);
	/* at most 2 ethernet boards!! */

    if (strcmp(dev_ptr->device_name, "zs") == 0)
    {
      if (dev_ptr->unit >= 2)
	return(CPU_SP);
      else
	return(-1);			/* zs1 is for keyboard/mouse */
    }
  }

  for (i=0; i != TEST_NO; ++i)
    if (strcmp(dev_ptr->device_name, tests_base[i].devname) == 0)
    {
      switch (i)
      {
	case BW2:		/* check whether it is SBUS_BW2 */
	  if (has_sbus()) return(SBUS_BW2);
	  break;
	case COLOR6:
	  if (has_sbus()) return(SBUS_COLOR6);
	  break;
	case GP:		/* check whether it is GP2 */
	  if (dev_ptr->u_tag.uval.devinfo.status == 2) return(GP2);
	  break;
	case COLOR2:		/* check whether it's double buffered */
	  if (check_dblbuf()) return(COLOR5);
	  break;
	case FPA:		/* check for fpa-3x board */
          if (dev_ptr->u_tag.uval.devinfo.status == FPA3X_EXIST) return(FPA3X);
	  break;
	case FPUTEST:
	  if (dev_ptr->u_tag.uval.devinfo.status == FPU2_EXIST) return(FPU2);
	  break;
      }
      return(i);
    }

  return(-1);
}

/******************************************************************************
 * make_test() creates a test information data structure to be inserted into  *
 * the tests[].								      *
 * Input: test_no, test number; unit, device unit number.		      *
 * Output: a pointer to created data structure.				      *
 ******************************************************************************/
static struct test_info	*make_test(test_no, unit)
int	test_no;		/* test no(index to tests_base[]) */
int	unit;			/* device unit number */
{
  struct test_info *tmp;

    if (unit != 0)		/* if multiple devices */
    {
      if (tests_base[test_no].unit == -1)
      /* devices with single unit, but with a non-zero UNIX device number */
      {
	tests_base[test_no].unit = unit;   /* change the unit number here */
	return(&tests_base[test_no]);
      }

      tmp = (struct test_info *)malloc(sizeof(struct test_info));
      bcopy((char *)(&tests_base[test_no]), (char *)tmp,
						sizeof(struct test_info));
      tmp->unit = unit;

      tmp->devname = malloc((unsigned)strlen(tmp->devname)+5);
      (void)strcpy(tmp->devname, tests_base[test_no].devname);
      tmp->label = malloc((unsigned)strlen(tmp->label)+5);
      (void)strcpy(tmp->label, tests_base[test_no].label);
    }
    else
      tmp = &tests_base[test_no];

    return(tmp);
}

/******************************************************************************
 * build_user_test(), appends the user-defined tests at the end of the test   *
 * data structure, tests[].						      *
 * Input: global test data structure, tests[].				      * 
 * Output: None, but the test data structure, tests[],  will be modified.     *
 ******************************************************************************/
build_user_tests()
{
  FILE	*user_fp;
  int	i, k;
  struct test_info *tmp;
  char	buff[514], *temp, *temp1;
  char	*param[41];		/* max. to 40 tokens(plus one to store NULL) */
  char	*delimit;

  if ((user_fp=fopen(USER_FILE, "r")) == NULL) return;

  k = 0;			/* initialize the user-defined test number */
  while (fgets(buff, 512, user_fp) != NULL)
  {
    if (buff[0] == '#') continue;	/* skip comment */
    
    i = 0;
    delimit = ",\n";
    if ((temp=strtok(buff, delimit)) != NULL)
    {
      do
	param[i++] = temp;		/* parse out the tokens */
      while ((temp=strtok((char *)NULL, delimit)) != NULL && i < 40);
      param[i] = NULL;
    }
    if (i < 2) continue;		/* format error, skipped for now */

    tmp = (struct test_info *)malloc(sizeof(struct test_info));
    (void)bcopy((char *)(&tests_base[USER]), (char *)tmp,
						sizeof(struct test_info));

    temp = malloc((unsigned)strlen(tmp->devname)+5);
    (void)sprintf(temp, "%s%d", tmp->devname, k);
    tmp->devname = temp;		/* get the device name, userx */

    temp = malloc((unsigned)strlen(param[0])+5);
    (void)strcpy(temp, param[0]);	/* get the label */
    tmp->label = temp;

    temp = malloc((unsigned)strlen(param[1])+2);
    (void)strcpy(temp, param[1]);	/* get the testname */
    while (*temp == ' ' || *temp == '\t') ++temp;	/* skip white spaces */
    tmp->testname = temp;

    if (i > 2)				/* there are command tails */
    {
      temp = param[2];
      while (*temp == ' ' || *temp == '\t') ++temp;	/* skip white spaces */
      if (strncmp(temp, "SCA", 3) == 0)
	tmp->scalable = 1;		/* this is a scalable test */
      else
      {
	temp1 = malloc((unsigned)strlen(param[2])+2);
	(void)strcpy(temp1, temp);	/* ignore the rest of parameters */
	tmp->env = temp1;
	tmp->special = temp1;		/* to be kept as default */
      }
    }

    if (i > 3)
    {
      temp = param[3];
      while (*temp == ' ' || *temp == '\t') ++temp;	/* skip white spaces */
      if (strncmp(temp, "SCA", 3) == 0)
	tmp->scalable = 1;		/* this is a scalable test */
    }

    tests[exist_tests++] = tmp;
    ++k;
  }

  (void)fclose(user_fp);
}

/******************************************************************************
 * Initilaize the test's data base according to whatever the probing routine  *
 * discovered.								      *
 * Input: f_dev_ptr, pointer to the table of information regarding the	      *
 *	  "found" device(built by probing routine).			      *
 * Output: None.							      *
 *									      *
 * Note: The found devices will also be sorted by the group.		      *
 ******************************************************************************/
init_tests(f_dev_ptr)
struct f_devs *f_dev_ptr;		/* info. of found devices */
{
  int	i, j, k, m, n, temp, test_no;
  float amt;
  char	*tmp, buff[82];
  struct found_dev	*dev_ptr;
  struct test_info	**tmp_tests;	/* temporary array */
  struct test_info	*dup_test;
  int	already_log=0;

  if (max_instances == 0)
    max_instances = number_processors * 2;

  max_tests = number_processors*2;  /* set the default "concurrent test # " */
  set_max_tests(max_tests);		/* modify the test data base */
  vmem_wait = (int *)malloc(sizeof(int)*max_instances);
  vmem_waitvar = (int *)malloc(sizeof(int)*max_instances);

  last_group = ngroups - 1;

  if (!ats_nohost || config_file_only == TRUE)
    if ((conf_fp=fopen(conf_file, "w")) == NULL)
    {
      (void)fprintf(stderr, "Sundiag: Can't open %s", conf_file);
      sundiag_exit(-1);
    }

  cpuname = malloc((unsigned)strlen(f_dev_ptr->cpuname)+2);
  (void)strcpy(cpuname, f_dev_ptr->cpuname); 

  if (!ats_nohost || config_file_only == TRUE)
    (void)fprintf(conf_fp, "cpu\t%s\n", cpuname);

  exist_tests = f_dev_ptr->num;
  dev_ptr = f_dev_ptr->found_dev;

  tests = (struct test_info **)malloc((sizeof(struct test_info *)) *
			(max_instances*exist_tests*2+2));
  tmp_tests = (struct test_info **)malloc((sizeof(struct test_info *)) *
			(max_instances*exist_tests*2+2));

  for (i=0, j= -1; i < exist_tests; ++i)
  {
    if ((test_no=check_probe(dev_ptr)) != -1)
    {
      tmp_tests[++j] = make_test(test_no, dev_ptr->unit);

      /* copy the device information into test's data base */
      tmp_tests[j]->conf = (struct u_tag *)malloc(sizeof(struct u_tag));
      bcopy((char *)(&(dev_ptr->u_tag)), (char *)(tmp_tests[j]->conf),
							sizeof(struct u_tag));
      if (dev_ptr->u_tag.utype == DISK_DEV)
      {
	tmp = malloc((unsigned)strlen(dev_ptr->u_tag.uval.diskinfo.ctlr)+2);
	(void)strcpy(tmp, dev_ptr->u_tag.uval.diskinfo.ctlr);
	tmp_tests[j]->conf->uval.diskinfo.ctlr = tmp;
#ifdef	SVR4
	tmp = malloc((unsigned)strlen(dev_ptr->u_tag.uval.diskinfo.logical)+2);
	(void)strcpy(tmp, dev_ptr->u_tag.uval.diskinfo.logical);
	tmp_tests[j]->conf->uval.diskinfo.logical = tmp;
#endif
      }
      else if (dev_ptr->u_tag.utype == TAPE_DEV)
      	{
	  tmp = malloc((unsigned)strlen(dev_ptr->u_tag.uval.tapeinfo.ctlr)+2);
	  (void)strcpy(tmp, dev_ptr->u_tag.uval.tapeinfo.ctlr);
	  tmp_tests[j]->conf->uval.tapeinfo.ctlr = tmp;
        }

      switch (tmp_tests[j]->id)
      {
#ifdef SVR4
	case DBRI:
          if ( dev_ptr->u_tag.uval.devinfo.status == 2 )
          	tmp_tests[j]->data = (caddr_t)0x1;
          break;
#endif SVR4
        case PMEM:
        case VMEM:
	  temp = dev_ptr->u_tag.uval.meminfo.amt/1024;
	  if (dev_ptr->u_tag.uval.meminfo.amt%1024 > (1024/2))
	    ++temp;
	  if (tmp_tests[j]->id == PMEM)
	    temp = ((temp+3)/4)*4;	/* can only be multiple of 4MB */
	  tmp_tests[j]->conf->uval.meminfo.amt = temp;	/* save it */
	  if (!ats_nohost || config_file_only == TRUE)
	  {
	    (void)fprintf(conf_fp, "%s\t%dMB\n", tmp_tests[j]->devname, temp);
	    already_log = 1;
	  }
	  break;

	case CPU_SP:
	  temp = tmp_tests[j]->unit;
	  if (temp > 0) temp = temp*2 - 2;
	  tmp_tests[j]->special = (caddr_t)('a' + temp); /* first device name */
	  break;

        case SCSIDISK1:
        case XYDISK1:
        case XDDISK1:
        case IPIDISK1:
	case IDDISK1:
	case SFDISK1:
	case OBFDISK1:
	  amt = dev_ptr->u_tag.uval.diskinfo.amt;	/* in the unit of MB */
	  if (!ats_nohost || config_file_only == TRUE)
	  {
	    if (tmp_tests[j]->id != IDDISK1)
#ifdef	SVR4
	      (void)fprintf(conf_fp, "%s\t%.1fMB\t%s%d\n",
		tmp_tests[j]->conf->uval.diskinfo.logical, amt/1000,
		tmp_tests[j]->devname, tmp_tests[j]->unit);
#else	SVR4
	      (void)fprintf(conf_fp, "%s%d\t%.1fMB\n", tmp_tests[j]->devname,
		tmp_tests[j]->unit, amt/1000);
#endif	SVR4
	    else
#ifdef	SVR4
	      (void)fprintf(conf_fp, "%s\t%.1fMB\t%s%03x\n",
		tmp_tests[j]->conf->uval.diskinfo.logical, amt/1000,
		tmp_tests[j]->devname, tmp_tests[j]->unit);
#else	SVR4
	      (void)fprintf(conf_fp, "%s%03x\t%.1fMB\n", tmp_tests[j]->devname,
						tmp_tests[j]->unit, amt/1000);
#endif	SVR4
	    already_log = 1;
	  }

	  tmp = (char *)tmp_tests[j]->conf;
	  tmp_tests[++j] = make_test(test_no+1, dev_ptr->unit);
			/* enable the read/write test too */
	  tmp_tests[j]->conf = (struct u_tag *)tmp;
	  break;

	case SCSITAPE:
	  temp = dev_ptr->u_tag.uval.tapeinfo.t_type;	/* get the tape type */
	  if (temp == MT_ISEXABYTE)
	    tmp_tests[j]->data = (caddr_t)0x80060;
	  else if (temp == MT_ISEXB8500)
	    tmp_tests[j]->data = (caddr_t)0x80060;
          else if (temp == MT_ISPYTHON)
            tmp_tests[j]->data = (caddr_t)0x80060;
	  else if (temp == MT_ISHP || temp == MT_ISKENNEDY)
	    tmp_tests[j]->data = (caddr_t)0x190043;
	  else if (temp == MT_ISVIPER1 || temp == MT_ISWANGTEK1)
	    tmp_tests[j]->data = (caddr_t)0xa0040;          /* QIC-150 format */
	  else tmp_tests[j]->data = (caddr_t)0xa0042;	/* to be sure */
	  break;

        case MTI:
        case MCP:
	  tmp = malloc(sizeof(struct loopback));
	  if (tmp_tests[j]->id == MCP)
	  {
	    (void)strcpy(((struct loopback *)tmp)->from, sp2_src);
	    (void)strcpy(((struct loopback *)tmp)->to, sp2_des);
	  }
	  else if (tmp_tests[j]->id == MTI)
	  {
	    (void)strcpy(((struct loopback *)tmp)->from, sp_src);
	    (void)strcpy(((struct loopback *)tmp)->to, sp_des);
	  }
	  else
	  {
	    (void)strcpy(((struct loopback *)tmp)->from, scsisp_src);
	    (void)strcpy(((struct loopback *)tmp)->to, scsisp_des);
	  }

	  tmp_tests[j]->data = (caddr_t)tmp;

	  if (tmp_tests[j]->id == MCP)
	  {
	    if (dev_ptr->u_tag.uval.devinfo.status == IFDDEVONLY)
	    /* SunLink was installed */
	    {
	      tmp_tests[j] = make_test(test_no+2, dev_ptr->unit);
	        /* SCP2 SunLink test, overwrite tty test*/
	      tmp = malloc(sizeof(struct loopback));
	      (void)strcpy(((struct loopback *)tmp)->from,
				sunlink_src[tmp_tests[j]->unit]);
	      (void)strcpy(((struct loopback *)tmp)->to,
				sunlink_des[tmp_tests[j]->unit]);
	      tmp_tests[j]->data = (caddr_t)tmp;
	    }
            if (dev_ptr->u_tag.uval.devinfo.status == MCPOK)
              tmp_tests[++j] = make_test(test_no+1, dev_ptr->unit);
                        /* also enable the MCP printer test */
	  }
	  break;

        case SCP:
	  tmp = malloc(sizeof(struct loopback));
	  (void)strcpy(((struct loopback *)tmp)->from, sunlink_src[0]);
	  (void)strcpy(((struct loopback *)tmp)->to, sunlink_des[0]);
	  tmp_tests[j]->data = (caddr_t)tmp;
	  break;

	case IPC:
	  if (ipcs == 0)			/* do followings only once */
	  {
	    (void)gethostname(buff, 80);		/* get the host name */
	    tmp = malloc((unsigned)strlen(buff)+20);
		/* make sure it is long enough */
	    (void)sprintf(tmp, "SYSDIAG_HOST=%s", buff);
	    (void)putenv(tmp);
	    (void)sprintf(buff, "IPC_MSG_DIR=%s", LOG_DIR);
	    tmp = malloc((unsigned)strlen(buff)+2);
	    (void)strcpy(tmp, buff);
	    (void)putenv(tmp);
	  }
	  ++ipcs;
	  break;

    	case BW2:
    	case COLOR2:
    	case COLOR3:
    	case COLOR4:
    	case COLOR5:
    	case COLOR6:
    	case COLOR8:
    	case SBUS_BW2:
    	case SBUS_COLOR6:
	  if (dev_ptr->unit != 0)
	    tmp_tests[j]->data = (caddr_t)1;	/* disable FB locking */
	  break;

        default:
	  break;
      }

      if ( (!ats_nohost && already_log == 0) || (config_file_only == TRUE && already_log == 0) )
      {
#ifdef	SVR4
	    if (tmp_tests[j]->conf->utype == TAPE_DEV)
	      (void)fprintf(conf_fp, "tape%d\t0\t%s%d\n",
		tmp_tests[j]->unit, tmp_tests[j]->devname, tmp_tests[j]->unit);
            else if (tmp_tests[j]->unit == -1)
	      (void)fprintf(conf_fp, "%s\t0\n", tmp_tests[j]->devname);
            else
	      (void)fprintf(conf_fp, "%s%d\t0\n", tmp_tests[j]->devname,
							tmp_tests[j]->unit);
#else	SVR4
            if (tmp_tests[j]->unit == -1)
	      (void)fprintf(conf_fp, "%s\t0\n", tmp_tests[j]->devname);
            else
	      (void)fprintf(conf_fp, "%s%d\t0\n", tmp_tests[j]->devname,
							tmp_tests[j]->unit);
#endif	SVR4
      }
      else
	already_log = 0;
    }

    ++dev_ptr;
  }

  exist_tests = j+1;			/* total number of tests */

  if (!ats_nohost || config_file_only == TRUE)
    (void)fclose(conf_fp);

  temp = 0;			/* used to keep track of # of "mt" devices */
  for (i=0, k=0; i != TEST_NO; ++i)	/* sort the tests according to group */
  {
    for (j=0; j != exist_tests; ++j)
    {
      if (tmp_tests[j] == (struct test_info *)0) continue;
      if (tmp_tests[j]->id == i)
      {
#ifndef	SVR4
	if (i == MAGTAPE1) ++temp;
	else if (i == MAGTAPE2) tmp_tests[j]->unit += temp;
#endif	SVR4

	n = j-1;
	for (m=j+1; m != exist_tests; ++m)
	/* sorted by the unit number */
	{
	  if (tmp_tests[m] == (struct test_info *)0) continue;
	  if ((tmp_tests[m]->id == i) &&
		(tmp_tests[m]->unit < tmp_tests[j]->unit)) j = m;
	}

	tests[k++] = tmp_tests[j];		/* right spot for it */
	tmp_tests[j] = (struct test_info *)0;	/* mark it as done */
	j = n;					/* restart the checking */
      }
    }
  }

  for (i=0 ; i != exist_tests; ++i)
  /* build the unit # into device name and label */
    if (tests[i]->unit != -1)
#ifdef	SVR4
    {
      if (tests[i]->id != MP4)
	(void)sprintf(tests[i]->label,
			"%s%d", tests[i]->label, tests[i]->unit);
      if (tests[i]->conf->utype == DISK_DEV)	/* use logical device name */
	tests[i]->devname = tests[i]->conf->uval.diskinfo.logical;
      else if (tests[i]->conf->utype == TAPE_DEV) /* special tape device name */
	(void)sprintf(tests[i]->devname, "tape%d", tests[i]->unit);
      else
        (void)sprintf(tests[i]->devname,
			"%s%d", tests[i]->devname, tests[i]->unit);
    }
#else	SVR4
      if (tests[i]->id != IDDISK1 && tests[i]->id != IDDISK2)
      {
        (void)sprintf(tests[i]->devname,
			"%s%d", tests[i]->devname, tests[i]->unit);
	if (tests[i]->id != MP4)
          (void)sprintf(tests[i]->label,
			"%s%d", tests[i]->label, tests[i]->unit);
      }
      else
      {
        (void)sprintf(tests[i]->devname,
			"%s%03x", tests[i]->devname, tests[i]->unit);
        (void)sprintf(tests[i]->label,
			"%s%03x", tests[i]->label, tests[i]->unit);
      }
#endif	SVR4

  if (!ats_nohost)
  {
    intervention = ENABLE;		/* defaults to enabling intervention */
    for (i=0 ; i != exist_tests; ++i)	/* disable all tests */
    {
      tests[i]->enable = DISABLE;
      if (tests[i]->type == 2) tests[i]->type = 12;   /* enable intervention */
    }
  }

  build_user_tests();

  for (i=0, j=0 ; i != exist_tests; ++i)
  /* regroup the tests according to device */
  {
    if (tests[i] == (struct test_info *)0) continue;
    tmp_tests[j++] = tests[i];		/* save the first device always */
    if (tests[i]->unit != -1)	/* this is a multiple-devices test */
    {
      for (m=i+1; m != exist_tests; ++m)
      {
	if (tests[m] == (struct test_info *)0) continue;
	if (strcmp(tests[i]->devname, tests[m]->devname) != 0) continue;
        tmp_tests[j++] = tests[m];
	tests[m] = (struct test_info *)0;
      }
    }
  }

  for (i=0, j=0; j != exist_tests; ++j)	/* expand the scalable tests */
  {
    tests[i++] = tmp_tests[j];		/* keep the first instance */
    if (tmp_tests[j]->scalable)		/* it is a scalable test */
    {
      tmp_tests[j]->all_inst = number_processors;	/* default */
      tmp_tests[j]->pam = 0;
      for (k=2; k <= max_instances; ++k)/* duplicate the instances */
      {
        dup_test = (struct test_info *)malloc(sizeof(struct test_info));
        bcopy((char *)tmp_tests[j], (char *)dup_test, sizeof(struct test_info));
	dup_test->my_inst = k;
	dup_test->pam = 0;		/* default to all processors */
	tests[i++] = dup_test;
      }
    }
    else
      tmp_tests[j]->pam = 0;		/* default to all processors */
  }

  exist_tests = i;
  free(tmp_tests);

  for (i=0; i != MAX_ARG; ++i)
    child_arg[i] = NULL;		/* initialize the test arg's array */
}

/******************************************************************************
 * Build the device label for the device, which is to be displayed in Control *
 * subwindow.								      *
 * Input: test_id, the internal test number of the test label to be built.    *
 * Output: none.							      *
 ******************************************************************************/
char *build_sel_label(test_id)
int	test_id;
{
  static char	label_buf[82];

  if (tests[test_id]->devname != NULL)
  {
    if (!tty_mode)
      (void)sprintf(label_buf, "(%s) %s",
	tests[test_id]->devname, tests[test_id]->testname);
    else
    {
      if (tests[test_id]->testno != 1)
        (void)sprintf(label_buf, "(%s.%d) %s",
	  tests[test_id]->devname, tests[test_id]->testno,
					tests[test_id]->testname);
      else
        (void)sprintf(label_buf, "(%s) %s",
	  tests[test_id]->devname, tests[test_id]->testname);
    }
  }
  else
    (void)strcpy(label_buf, tests[test_id]->label);

  return((char *)label_buf);
}

/******************************************************************************
 * group_sel_proc, the panel notify procedure for the group selection toggle. *
 ******************************************************************************/
static group_sel_proc(item, value)
Panel_item item;
int	value;
{
  int	group_id, test_id;
  int	flag=0, iflag=0;

  group_id = (int)xv_get(item, PANEL_CLIENT_DATA);
  /* get the internal test number */

  groups[group_id].enable = (value & 1);

  test_id = groups[group_id].first;
  /* get the first test number in the group */

  while (test_id != exist_tests)	/* check the entire group */
  {
    if (tests[test_id]->group == group_id)
    {
      if (tests[test_id]->type != 2)/* if not the disabled intervention tests */
      {
        if (value & 1)		/* if the entire group is to be enabled */
	{
	  tests[test_id]->enable = TRUE;

	  flag = 1;

	  if (running == GO || running == SUSPEND)  /* if tests are running */
	    start_log(test_id);
	}
        else			/* if the entire group is to be disabled */
        {
	  tests[test_id]->enable = FALSE;

	  if (tests[test_id]->pid != 0)		/* test is currently running */
	    (void)kill(tests[test_id]->pid, SIGINT);

	  if (running == GO || running == SUSPEND)  /* if tests are running */
	    stop_log(test_id);
        }

	if (tests[test_id]->my_inst == 1)
	/* the toggle item was only kept in the first instance for the test */
          (void)xv_set(tests[test_id]->select, PANEL_TOGGLE_VALUE,
					0, tests[test_id]->enable, 0);
      }
      else if (value & 1)	/* and to enable the entire group */
	iflag = 1;

      ++test_id;	/* next test in the group */
    }
    else
	break;		/* done */
  }

  if ((value & 1) && flag == 0)		/* nothing got enabled */
  {
	(void)xv_set(groups[group_id].select,
				PANEL_TOGGLE_VALUE, 0, FALSE, 0);
	groups[group_id].enable = DISABLE;
	if (iflag == 1) (void)confirm(
	"The 'Intervention' mode was not enabled, no tests selected.", TRUE);
  }
  else
  {
    (void)xv_set(select_item, PANEL_FEEDBACK, PANEL_NONE, 0);
    /* no test slections mark */
    selection_flag = FALSE;
    print_status();		/* update the status */
  }
}

/******************************************************************************
 * test_sel_proc, the panel notify procedure for the test selection toggle.   *
 ******************************************************************************/
static test_sel_proc(item, value)
Panel_item item;
int	value;
{
  int	test_id;
  int	group_id;

  test_id = (int)xv_get(item, PANEL_CLIENT_DATA);
  /* get the internal test number */

  if (tests[test_id]->type == 2)
  {
	(void)xv_set(tests[test_id]->select,
				PANEL_TOGGLE_VALUE, 0, FALSE, 0);
	(void)confirm(
	"Please enable the 'Intervention' mode before select this test.", TRUE);
	return;	/* return if disabled intervention/manufacturing tests */
  }

  (void)xv_set(select_item, PANEL_FEEDBACK, PANEL_NONE, 0);
  /* no test slections mark */
  selection_flag = FALSE;

  if (tests[test_id]->scalable)
    multi_tests(test_id, value);  /* handle multiple instances for a test */
  else
  {
    tests[test_id]->enable = (value & 1);

    if (tests[test_id]->enable)		/* if test is to be enabled */
    {
      print_status();			/* display it on status subwindow */

      if (running == GO || running == SUSPEND)	/* if tests are running */
      {
	if (tests[test_id]->swap != 0)
	{
	  tests[test_id]->satisfied = FALSE;
	  vmem_sync = TRUE;
	}
        start_log(test_id);		/* log to information file */
      }
    }
    else				/* if test is to be disabled */
    {
      if (tests[test_id]->pid == 0)	/* if test is not currently running */
	print_status();			/* just remove it */
      else
	(void)kill(tests[test_id]->pid, SIGINT);

      if (running == GO || running == SUSPEND)	/* if tests are running */
        stop_log(test_id);		/* log to information file */
    }
  }

  group_id = tests[test_id]->group;	/* get the group number of the test */
  test_id = groups[group_id].first;	/* get the first test in the group */
  for (; test_id != exist_tests; ++test_id)
  {
    if (tests[test_id]->group != group_id) break;	/* none was enabled */

    if (tests[test_id]->enable && tests[test_id]->type != 2 &&
	(tests[test_id]->my_inst <= tests[test_id]->all_inst))
    {
	if (!groups[group_id].enable)
	{
	  groups[group_id].enable = TRUE;
	  (void)xv_set(groups[group_id].select, PANEL_TOGGLE_VALUE,
					0, TRUE, 0);
	}
	return;				/* done */
    }
  }

  if (groups[group_id].enable)
  {
    groups[group_id].enable = FALSE;
    (void)xv_set(groups[group_id].select, PANEL_TOGGLE_VALUE,
					0, FALSE, 0);
  }
}

/******************************************************************************
 * ats_start_test was called when ATS tried to select a test by passing in    *
 * the desired test name and device name.				      *
 * Input: testname, test name; devname, device name.			      *
 * Output: none.							      *
 ******************************************************************************/
ats_start_test(testname, devname)
char	*testname, *devname;
{
  int	test_id;
  int	group_id;
  int	id;

  for (test_id=0; test_id != exist_tests; ++test_id)
					/* gone through all existing devices */
    if (strcmp(devname, tests[test_id]->devname) == 0 &&
	strcmp(testname, tests[test_id]->testname) == 0) break;

  if (test_id == exist_tests)		/* unknown test */
  {
    send_test_msg(SUNDIAG_ATS_ERROR, 0, testname, devname, "unknown test");
    return;
  }

  if (tests[test_id]->type == 2)
  {
	send_test_msg(SUNDIAG_ATS_ERROR, 0, testname, devname, 
			"disabled intervention test");
	return;	/* return if disabled intervention/manufacturing tests */
  }

  if (!tty_mode)			/* remove test slections mark */
    (void)xv_set(select_item, PANEL_FEEDBACK, PANEL_NONE, 0);

  selection_flag = FALSE;  

  if (tests[test_id]->enable == ENABLE) return;	/* already enabled */

  tests[test_id]->enable = ENABLE;

  if (tests[test_id]->my_inst == 1)
  {
    if (!tty_mode)
      (void)xv_set(tests[test_id]->select, PANEL_TOGGLE_VALUE, 0, TRUE, 0);
    else
      display_enable(test_id, TRUE);
  }

  if (running == GO || running == SUSPEND)	/* tests are running */
    start_log(test_id);			/* log to information file */

  print_status();			/* display it */

  group_id = tests[test_id]->group;	/* update the group toggle too */
  if (!groups[group_id].enable)
  {
    groups[group_id].enable = ENABLE;
    if (!tty_mode)
      (void)xv_set(groups[group_id].select, PANEL_TOGGLE_VALUE, 0, TRUE, 0);
  }
}

/******************************************************************************
 * ats_stop_test was called when ATS tried to disselect a test by passing in  *
 * the desired test name and device name.				      *
 * Input: testname, test name; devname, device name.			      *
 * Output: none.							      *
 ******************************************************************************/
ats_stop_test(testname, devname)
char	*testname, *devname;
{
  int	test_id;
  int	group_id;
  int	id, tmp;

  for (test_id=0; test_id != exist_tests; ++test_id)
					/* gone through all existing devices */
    if (strcmp(devname, tests[test_id]->devname) == 0 &&
	strcmp(testname, tests[test_id]->testname) == 0) break;

  if (test_id == exist_tests)		/* unknown test */
  {
    send_test_msg(SUNDIAG_ATS_ERROR, 0, testname, devname, "unknown test");
    return;
  }

  if (!tty_mode)			/* remove test slections mark */
    (void)xv_set(select_item, PANEL_FEEDBACK, PANEL_NONE, 0);

  selection_flag = FALSE;

  if (tests[test_id]->enable == DISABLE) return;	/* already disabled */

  tests[test_id]->enable = DISABLE;

  if (tests[test_id]->my_inst == 1)
  {
    if (!tty_mode)
      (void)xv_set(tests[test_id]->select, PANEL_TOGGLE_VALUE, 0, FALSE, 0);
    else
      display_enable(test_id, FALSE);
  }

  if (tests[test_id]->pid == 0)	/* test is not currently running */
    print_status();		/* just remove it */
  else
    (void)kill(tests[test_id]->pid, SIGINT);

  if (running == GO || running == SUSPEND)	/* tests are running */
    stop_log(test_id);		/* log to information file */

  group_id = tests[test_id]->group;
  test_id = groups[group_id].first;
  for (; test_id != exist_tests; ++test_id)
  {
    if (tests[test_id]->group != group_id) break;	/* none was enabled */

    if (tests[test_id]->enable && tests[test_id]->type != 2 &&
	(tests[test_id]->my_inst <= tests[test_id]->all_inst))
	return;		/* at least one is still enabled */
  }

  if (groups[group_id].enable)
  {
    groups[group_id].enable = DISABLE;
    if (!tty_mode)
      (void)xv_set(groups[group_id].select, PANEL_TOGGLE_VALUE, 0, FALSE, 0);
  }
}

/******************************************************************************
 * Initialize the group select toggle on the control subwindow.		      *
 * Input: group_id, the internal group number of the group to be initialized. *
 * Output: none.							      *
 ******************************************************************************/
static	init_group_tog(group_id)
int		group_id;		/* group number, index to groups[] */
{
  Panel_item	handle;
  static char	help_buf[82];
  char		*temp;

  /* attach help text to group object */
  (void)sprintf(help_buf, "sundiag:%s", groups[group_id].c_label);
  temp = (char *)malloc(strlen(help_buf)+2);
  strcpy(temp, help_buf);

  handle = xv_create(sundiag_control, PANEL_TOGGLE,
		PANEL_CHOICE_STRINGS,	groups[group_id].c_label, 0,
		PANEL_TOGGLE_VALUE,	0, groups[group_id].enable,
		PANEL_NOTIFY_PROC,	group_sel_proc,
		PANEL_CLIENT_DATA,	group_id,
		XV_X,			xv_col(sundiag_control, GROUP_COL),
		XV_Y,			xv_row(sundiag_control, start_row++),
  		XV_HELP_DATA, 		temp, 
		0);
  groups[group_id].select = handle;	/* keep the panel item handle */
}

/******************************************************************************
 * Initialize the test select toggle on the control subwindow.		      *
 * Input: test_id, the internal test number of the group to be initialized.   *
 * Output: none.							      *
 ******************************************************************************/
static	init_test_tog(test_id)
int		test_id;		/* test number, index to tests[] */
{
  Panel_item	handle;
  int		toggle_value=0;
  static char	help_buf[82];
  char		*temp;

  toggle_value = (tests[test_id]->enable && tests[test_id]->type != 2);

  /* attach help text to group object */
  (void)sprintf(help_buf, "sundiag:%s", tests[test_id]->testname);
  temp = (char *)malloc(strlen(help_buf)+2);
  strcpy(temp, help_buf);

  handle = xv_create(sundiag_control, PANEL_TOGGLE,
		PANEL_CHOICE_STRINGS,	build_sel_label(test_id), 0,
		PANEL_TOGGLE_VALUE,	0, toggle_value,
		PANEL_NOTIFY_PROC,	test_sel_proc,
		PANEL_CLIENT_DATA,	test_id,
		XV_X,			xv_col(sundiag_control, SEL_COL),
		XV_Y,			xv_row(sundiag_control, start_row++),
  		XV_HELP_DATA, 		temp, 
		0);
  tests[test_id]->select = handle;	/* keep the panel item handle */
}

/******************************************************************************
 * opt_sel_proc, option button notify procedure.			      *
 ******************************************************************************/
/*ARGSUSED*/
static opt_sel_proc(item, value, event)
Panel_item item;
int	value;
Event	*event;
{
  int	test_id;
  Panel	panel_handle;

  if (option_frame != NULL)
  {
    (void)xv_set(option_frame, XV_SHOW, TRUE, 0);  /* bring it to the top */
    return(NOTIFY_DONE);			   /* already up */
  }

  option_frame = xv_create(sundiag_frame, FRAME_CMD,
	    FRAME_SHOW_LABEL,	TRUE,
#ifdef SVR4
	    XV_X,		xv_col(sundiag_frame, 91),
#else
	    WIN_X,		(int)((STATUS_WIDTH+PERFMON_WIDTH)*frame_width)+8,
#endif SVR4
	    XV_Y,		xv_row(sundiag_frame, 13),
            FRAME_DONE_PROC, 	frame_destroy_proc, 0);

  test_id = (int)xv_get(item, PANEL_CLIENT_DATA);
  /* get the internal test number of the test */

  panel_handle = init_opt_panel(test_id);
	/* initialize rest of the control subwindow */
	/* return popup panel's handle */

  window_fit(panel_handle);
  window_fit(option_frame);
  (void)xv_set(option_frame, WIN_SHOW, TRUE, 0);
}

/******************************************************************************
 * Initialize the test option button on the control subwindow.		      *
 * Input: test_id, the internal test number of the option button to be	      *
 *	initialized.							      *
 * Output: none.							      *
 ******************************************************************************/
static	init_opt_button(test_id)
int	test_id;			/* index to tests[] */
{
  Panel_item	handle;
  int		cur_row;

  cur_row = (int)xv_get(tests[test_id]->select, XV_Y) + 2;
	/* get the row to display the option button on */

  handle = xv_create(sundiag_control, PANEL_BUTTON,
		PANEL_LABEL_STRING, 	"Options...",
		PANEL_NOTIFY_PROC,      opt_sel_proc,
		XV_X,			xv_col(sundiag_control, OPT_COL),
		XV_Y,			cur_row,
		PANEL_CLIENT_DATA,	test_id,
  	    	XV_HELP_DATA, 		"sundiag:OptionPopUp", 
		0);
  tests[test_id]->option = handle;
}

/******************************************************************************
 * test_items() creates and initializes all of the select toggles on control  *
 * panel.								      *
 ******************************************************************************/
test_items()
{
  int	group, i;			/* current group id(index to groups[] */
  int	cur_test_i;			/* current test index(to tests[]) */

  for (i=0; i != ngroups; ++i)
    groups[i].enable = DISABLE;

  for (cur_test_i=0; cur_test_i != exist_tests; ++cur_test_i)
					/* gone through all existing devices */
  {
    group = tests[cur_test_i]->group;	/* get the current group */

    if (tests[cur_test_i]->enable && tests[cur_test_i]->type != 2 &&
	(tests[cur_test_i]->my_inst <= tests[cur_test_i]->all_inst))
	  groups[group].enable = ENABLE;
  }

  if (!tty_mode)
  {
    for (cur_test_i=0; cur_test_i != exist_tests;)
    /* gone through all existing devices */
    {
      group = tests[cur_test_i]->group;	/* get the current group */
      groups[group].first = cur_test_i;	/* keep the first test in the group */

      init_group_tog(group);		/* display the group's toggle item */

      while (tests[cur_test_i]->group == group)
      {
        if (tests[cur_test_i]->my_inst == 1)
        {
	  init_test_tog(cur_test_i);
		/* display the test's select toggle item */
		/* also initialize the selection panel item handle */
	  init_opt_button(cur_test_i);
		/* display the test's option item(e.g. vmem wait time) if any */
		/* also initialize the option panel item handle if needed */
        }

        if (++cur_test_i == exist_tests) break;		/* no more */
      }
    }

    (void)scrollbar_paint(control_bar);		/* update the bubble */
  }
}

/******************************************************************************
 * get_vmem_free() calculates the total free swap space can be tested by vmem *
 *, and store the value in vmem_free variable.				      *
 ******************************************************************************/
#ifdef	SVR4
#define	VMEM_OTHERS	6
#else	SVR4
#define	VMEM_OTHERS	4	/* MB's reserved for other processes */
#endif	SVR4
void	get_vmem_free()
{
  int	reserved, index;
  int	fb=0;

  for (index=0, reserved=0; index != exist_tests; ++index)
    if (tests[index]->enable && tests[index]->type != 2 &&
	tests[index]->my_inst <= tests[index]->all_inst &&
	tests[index]->swap != 0)
	switch (tests[index]->id)
	{
	  case COLOR2:
	  case COLOR5:
	  case GP2:
	  case COLOR9:
		fb = tests[index]->id;
		break;
	  default:
		reserved += tests[index]->swap;
	}


  if (fb != 0)		/* one of the cg2, cg5, cg9 or gp2 was found */
    reserved += tests_base[fb].swap;

  vmem_free = init_vmem_free - reserved - VMEM_OTHERS;
}

/******************************************************************************
 * before_test(), checks to see whether the specified test can be run at this *
 * time. If not, return 1, otherwise, build the command line arguments(tail)  *
 * according to the user-specified options.				      *
 * Input: test_id, internal test number.				      *
 * Output: 1, if failed; 0, if succeed.					      *
 *	   Also, command line arguments will be built in tests[]->tail.	      *
 ******************************************************************************/
static	int	before_test(test_id)
{
  static	int	done_clean[48]={0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
					0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
					0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0};
			/* up to 16 tape drives for st, mt and xt */
  static	char	opt_code[122];
  char		unit, *loopback, clock, rawtest_part, rawtest_size[10];
  int		type, i, j, k;
  char		dev_name[8], tmp_buf[82];
  int           internal_loopback;   /* interal loopback for Sbus HSI */

  /* stop testing if exceeded error limit/finished one pass for all tests */
  if ((max_errors != 0 && sys_error >= max_errors) ||
				(single_pass && sys_pass >= 1))
  {
    stop_proc();			/* stop all tests */
    return(1);				/* do not start anymore tests */
  }

  if (!run_error && tests[test_id]->error >= 1) return(1);
  /* this test has failed at least once and run-on-error is not enabled */

  if (single_pass && tests[test_id]->pass >= 1) return(1);
  /* this test has been run more than once */

  if (!tests[test_id]->satisfied) return(1);
  /* the swap space dependency isn't cleared yet */

  tests[test_id]->tail = opt_code;

  (void)strcpy(opt_code, "s ");		/* pass "s" to tests as default */

  switch (tests[test_id]->id)		/* check which test it is */
  {
    case MAGTAPE1:
    case MAGTAPE2:
    case SCSITAPE:
	if (tests[test_id]->id == MAGTAPE1) type = 1;
	else if (tests[test_id]->id == MAGTAPE2) type = 2;
	else type = 0;
	type = type*16;			/* up to 16 drives per tape type */
	if (!((int)tests[test_id]->data & 0x400) &&
			((unsigned)tests[test_id]->data>>16) != 0)
	if (tests[test_id]->pass != 0 && 
	    tests[test_id]->pass%((unsigned)tests[test_id]->data>>16) == 0)
	{				/* it's time to clean the head */
	  if (!done_clean[tests[test_id]->unit+type])
	  /* user hasn't responded yet */
	  {
	    if (!tty_mode)
	    {
	      sprintf(tmp_buf,
		"Clean the head of %s, then click \"Done\" to continue.",
		tests[test_id]->devname);
	      (void)popup_info(tmp_buf, &done_clean[tests[test_id]->unit+type]);
	      return(1);			/* can't run it yet */
	    }
	    else
	    {
	      sprintf(tmp_buf, "Clean the head of %s, then reselect the test.",
				tests[test_id]->devname);
	      tty_message(tmp_buf);
	      /* disable the test here */
	      tty_test_sel_proc(tests[test_id]->devname);
	      done_clean[tests[test_id]->unit+type] = TRUE;
	      return(1);			/* can't run it yet */
	    }
	  }
	  else
	    done_clean[tests[test_id]->unit+type] = FALSE;	/* reset */
	}

	if (tests[test_id]->conf->uval.tapeinfo.t_type == MT_ISEXABYTE)
	{
	  tests[test_id]->data = (caddr_t)((int)tests[test_id]->data | 0x200);
	  /* always skip retension */
	  /* NOTE! (int)tests[test_id]->data |= 0x200
				wouldn't pass ANSI-C HAI 5/18/90 */
	  tests[test_id]->data = (caddr_t)((int)tests[test_id]->data &
								0xffffff7f);
	  /* always disable recon */
	}

	if (tests[test_id]->conf->uval.tapeinfo.t_type == MT_ISEXB8500)
	{
	  tests[test_id]->data = (caddr_t)((int)tests[test_id]->data | 0x200);
	  /* always skip retension */
	  tests[test_id]->data = (caddr_t)((int)tests[test_id]->data &
								0xffffff7f);
	  /* always disable recon */
	}
        if (tests[test_id]->conf->uval.tapeinfo.t_type == MT_ISPYTHON)
        {
          tests[test_id]->data = (caddr_t)((int)tests[test_id]->data | 0x200);
          /* always skip retension */
          tests[test_id]->data = (caddr_t)((int)tests[test_id]->data &
                                                                0xffffff7f);
          /* always disable recon */
        }

#ifdef	SVR4
	(void)sprintf(opt_code, "s D=%d op=%d", tests[test_id]->unit,
					(int)tests[test_id]->data);
#else	SVR4
	(void)sprintf(opt_code, "s D=%s op=%d", tests[test_id]->devname,
					(int)tests[test_id]->data);
#endif	SVR4

	if ((((int)tests[test_id]->data & 0x18) >> 3) == 1)	/* specified */
	  (void)sprintf(opt_code, "%s b=%u",
			opt_code, (unsigned)(tests[test_id]->special));
	break;

    case CDROM:			/* CD-ROM test */
	(void)sprintf(opt_code, "s D=%s V=%d P=%d",
		tests[test_id]->devname, (int)tests[test_id]->special,
		(int)tests[test_id]->data >> 8);
	type = (int)tests[test_id]->data & 7;
	if (type == 1) strcat(opt_code, " T=sony2");
	else if (type == 2) strcat(opt_code, " T=hitachi4");
	else if (type == 3) strcat(opt_code, " T=pdo");
	else if (type == 4) strcat(opt_code, " T=other");
	else strcat(opt_code, " T=cdassist");

	if ((int)tests[test_id]->data & 8) strcat(opt_code, " S=data1");
	if ((int)tests[test_id]->data & 0x40) strcat(opt_code, " S=data2");
	if ((int)tests[test_id]->data & 0x10) strcat(opt_code, " S=audio");
	if ((int)tests[test_id]->data & 0x20) strcat(opt_code, " R=sequential");
	break;

    case SCSIDISK1:	/* standard format for device entry */
    case XYDISK1:
    case XDDISK1:
    case IPIDISK1:
    case IDDISK1:	/* Check for a Write/Read  raw disk test */
    case SFDISK1:
    case OBFDISK1:
        rawtest_part = (unsigned char)'a' +
		(((int)tests[test_id]->data & 0x70)>>4);
        type = ((int)tests[test_id]->data & 0xf);
	if (type != 8)
	{
          sprintf(rawtest_size, "%d", type == 0 ? 100 : type*200);
          (void)sprintf(opt_code, "s D=%s P=%c S=%s", tests[test_id]->devname,
					rawtest_part, rawtest_size);
	}
	else
	  (void)sprintf(opt_code, "s D=%s P=%c", tests[test_id]->devname,
					rawtest_part);
	if ((int)tests[test_id]->data & 0x80) strcat(opt_code, " W");
	break;

    case SCSIDISK2:
    case XYDISK2:
    case XDDISK2:
    case IPIDISK2:
    case IDDISK2:
    case SFDISK2:
    case OBFDISK2:
	if (((int)tests[test_id]->data & 0xf) < 8)
	{
          rawtest_part = (unsigned char)'a' + ((int)tests[test_id]->data & 0xf);
	  (void)sprintf(opt_code, "s D=%s P=%c", tests[test_id]->devname,
					rawtest_part);
	}
	else
	  (void)sprintf(opt_code, "s D=%s", tests[test_id]->devname);
	break;

    case VMEM:				/* take care of vmem wait time here */
	i = tests[test_id]->my_inst-1;	/* get the current instance */
	if (elapse_count - *(vmem_wait+i) >= *(vmem_waitvar+i)*60 && !vmem_sync)
	{
	  if (vmem_free == 0 || tests[test_id]->my_inst == 1) get_vmem_free();

          if(strcmp(vmem_waittime[(int)tests[test_id]->data], "random") == 0)
	  {
            srand(elapse_count);
            *(vmem_waitvar+i) =  (rand() >> 12) % 90;
	  }
          else
            *(vmem_waitvar+i) = atoi(vmem_waittime[(int)tests[test_id]->data]);

	  j = test_id-i;		/* testid of the first VMEM instance */
	  for (k=0 ; j != exist_tests; ++j)
	    if (tests[j]->id == VMEM && tests[j]->my_inst <= tests[j]->all_inst)
		k += (int)tests[j]->special;
	    else
		break;

	  i = (vmem_free-k)/(int)tests[test_id]->all_inst;
	  if (i < 1) i = 1;		/* at least 1 MB */

	  (void)sprintf(opt_code,"s F=%d M=%d",i,(int)(tests[test_id]->pass+1));

	  break;
	}
	else
	  return(1);			/* can't run it yet */

    case AUDIO:

#ifndef SVR4
	(void)sprintf(opt_code, "s O=%s V=%d",
#else SVR4
	(void)sprintf(opt_code, "s D=/dev/sound/%d O=%s V=%d",
		(int)tests[test_id]->unit,
#endif SVR4
		((int)tests[test_id]->data&1)?"jack":"speaker",
		(int)tests[test_id]->special);
	break;

    case DBRI:

	if (tests[test_id]->conf->uval.devinfo.status == 2)
	{
#ifdef SVR4
		(void)sprintf(opt_code, "s D=/dev/sound/%d",
			(int)tests[test_id]->unit);
#else SVR4
		(void)sprintf(opt_code, "s D=/dev/%s",
			(int)tests[test_id]->devname);
#endif SVR4
		if ( ((int)tests[test_id]->data & 0x1) != 0 )
			strcat(opt_code, " M");
		else
			strcat(opt_code, " X");
	}
	else
	{
		i = (int)tests[test_id]->data&0x1;
#ifdef SVR4
		(void)sprintf(opt_code, "s T=%d D=/dev/sound/%d F=%s",
			i+1,
			(int)tests[test_id]->unit,
#else SVR4
		(void)sprintf(opt_code, "s T=%d D=/dev/%s F=%s",
			i+1,
			(int)tests[test_id]->devname,
#endif SVR4
			(int)tests[test_id]->special);
		if ( (((int)tests[test_id]->data & 0x4) >> 2) != 0 )
			strcat(opt_code, " L");
		if ( (((int)tests[test_id]->data & 0x8) >> 3) != 0 )
			strcat(opt_code, " C");
		if ( (((int)tests[test_id]->data & 0x10) >> 4) != 0 )
			strcat(opt_code, " X");
		if ( (((int)tests[test_id]->data & 0x20) >> 5) != 0 )
			strcat(opt_code, " S");
		if ( (((int)tests[test_id]->data & 0x40) >> 6) != 0 )
			strcat(opt_code, " M");
	}
	break;

    case CPU_SP:		/* on board tty's */
	loopback = tmp_buf;
	switch ((int)tests[test_id]->data)
	{
#ifdef	SVR4
	  case 0:
	    sprintf(loopback,"/dev/term/%c",(char)tests[test_id]->special);
	    break;
	  case 1:
	    sprintf(loopback,"/dev/term/%c",(char)tests[test_id]->special+1);
	    break;
	  case 2:
	    sprintf(loopback,"/dev/term/%c,%c",(char)tests[test_id]->special,
					(char)tests[test_id]->special+1);
	    break;
	  case 3:
	  default:
	    sprintf(loopback,"/dev/term/%c /dev/term/%c",
		(char)tests[test_id]->special, (char)tests[test_id]->special+1);
	    break;
#else	SVR4
	  case 0:
	    sprintf(loopback,"/dev/tty%c",(char)tests[test_id]->special);
	    break;
	  case 1:
	    sprintf(loopback,"/dev/tty%c",(char)tests[test_id]->special+1);
	    break;
	  case 2:
	    sprintf(loopback,"/dev/tty%c,%c",(char)tests[test_id]->special,
					(char)tests[test_id]->special+1);
	    break;
	  case 3:
	  default:
	    sprintf(loopback,"/dev/tty%c /dev/tty%c",
		(char)tests[test_id]->special, (char)tests[test_id]->special+1);
	    break;
#endif	SVR4
	}

	(void)sprintf(opt_code, "s D=%s %s", tests[test_id]->devname, loopback);
	break;

    case ENET0:
    case ENET1:
    case ENET2:
    case OMNI_NET:
    case FDDI:
    case FDDI_SBUS:
    case TRNET:
	  (void)sprintf(opt_code, "s IF=%s", tests[test_id]->devname);
          (void)sprintf(opt_code, "%s TARGET=%s TEST=%ld T=%d R=%ld %c", 
                        opt_code,
                        tests[test_id]->special,
                        ((long)tests[test_id]->data & 0x0e)>>1,
                        ((unsigned long)tests[test_id]->data & 0xff00)>>8,
                        ((long)tests[test_id]->data & 0xff0000)>>16,
                        ((long)tests[test_id]->data & 0x1)?'W':' ');
    break;

    case IPC:
	(void)sprintf(opt_code, "s ipc%d", tests[test_id]->unit);
	if ((int)tests[test_id]->data & 1)	/* test floppy drive too */
	  (void)strcat(opt_code, " D");
	if ((int)tests[test_id]->data & 2)	/* test printer port too */
	  (void)strcat(opt_code, " P");
	break;

    case BW2:
    case SBUS_BW2:
#ifdef	SVR4
	(void)sprintf(opt_code, "s D=%s", tests[test_id]->devname);
#else	SVR4
	(void)sprintf(opt_code, "s /dev/%s", tests[test_id]->devname);
#endif	SVR4
	 if ((int)tests[test_id]->data & 1) (void)strcat(opt_code, " L");
	break;

    case COLOR3:
#ifdef	SVR4
	(void)sprintf(opt_code, "s D=%s", tests[test_id]->devname);
#else	SVR4
	(void)sprintf(opt_code, "s /dev/%s", tests[test_id]->devname);
#endif
	 if ((int)tests[test_id]->data & 1) (void)strcat(opt_code, " L");
	if (fb_delay != 0) return(1);
	break;

    case COLOR4:
#ifdef	SVR4
	(void)sprintf(opt_code, "s D=%s",tests[test_id]->devname);
#else	SVR4
	(void)strcat(opt_code, " /dev/cgfour0");
#endif	SVR4
	 if ((int)tests[test_id]->data & 1) (void)strcat(opt_code, " L");
	if (fb_delay != 0) return(1);
	break;

    case COLOR6:
    case SBUS_COLOR6:
        (void)sprintf(opt_code, "s D=%s", tests[test_id]->devname);
	 if ((int)tests[test_id]->data & 1) (void)strcat(opt_code, " L");
	if (fb_delay != 0) return(1);
	break;

    case COLOR8:
#ifdef	SVR4
        (void)sprintf(opt_code, "s D=%s", tests[test_id]->devname);
	 if ((int)tests[test_id]->data & 1) (void)strcat(opt_code, " L");
#endif	SVR4
	if (fb_delay != 0) return(1);
	break;

    case COLOR2:
    case COLOR5:
#ifdef	SVR4
	(void)sprintf(opt_code, "s D=%s", tests[test_id]->devname);
#else	SVR4
	(void)sprintf(opt_code, "s /dev/%s", tests[test_id]->devname);
#endif
	 if ((int)tests[test_id]->data & 1) (void)strcat(opt_code, " L");
    case COLOR9:
    case GP2:
	if (fb_inuse != 0) return(1);		/* can't run it now */
	if (fb_delay != 0 && fb_id == tests[test_id]->id) return(1);
	if (fb_delay > FB_WAIT/2 && fb_id > tests[test_id]->id) return(1);
	/* give other fb tests a chance to start */

	++fb_inuse;
	fb_id = tests[test_id]->id;		/* keep track who is using it */

	if (tests[test_id]->id == COLOR9)
	  (void)strcat(opt_code, " 9");
	break;

    case TV1:
	if ((int)tests[test_id]->data & 1)	/* NTSC loopback mode */
	  (void)strcat(opt_code, " ntsc");
	if ((int)tests[test_id]->data & 2)	/* YC loopback mode */
	  (void)strcat(opt_code, " yc");
	if ((int)tests[test_id]->data & 4)	/* YUV loopback mode */
	  (void)strcat(opt_code, " yuv");
	if ((int)tests[test_id]->data & 8)	/* RGB loopback mode */
	  (void)strcat(opt_code, " rgb");
	break;

    case GP:
	if ((int)tests[test_id]->data & 1)	/* run the gb test too */
	  (void)strcat(opt_code, " gb");
	break;

    case PRESTO:
	if ((int)tests[test_id]->data & 1)	/* run the presto test too */
	  (void)strcat(opt_code, " e");
        break;

    case MTI:
    case MCP:
	if (tests[test_id]->id == MCP)
	{
	  if (mcp_flag[tests[test_id]->unit] != 0) return(1);	/* can't run */
	  mcp_flag[tests[test_id]->unit] = 1;
	  unit = (unsigned int)'h' + tests[test_id]->unit;
	}
	else
	  unit = (unsigned int)'0' + tests[test_id]->unit;
	
	(void)sprintf(opt_code, "s D=%s /dev/tty%c%s /dev/tty%c%s",
		tests[test_id]->devname,
		unit, ((struct loopback *)(tests[test_id]->data))->from,
		unit, ((struct loopback *)(tests[test_id]->data))->to);
	break;

    case SCP:
    case SCP2:
	if (tests[test_id]->id == SCP)
	{
	  unit = (unsigned int)'a' + tests[test_id]->unit;
	  (void)sprintf(dev_name, "dcp%c", unit);
	}
	else
	{
	  if (mcp_flag[tests[test_id]->unit] != 0) return(1);	/* can't run */
	  mcp_flag[tests[test_id]->unit] = 1;
	  (void)strcpy(dev_name, "mcp");
	}

	(void)sprintf(opt_code, "s %s%s %s%s",
		dev_name, ((struct loopback *)(tests[test_id]->data))->from,
		dev_name, ((struct loopback *)(tests[test_id]->data))->to);

	if (tests[test_id]->id == SCP && dcp_kernel[tests[test_id]->unit] == 0)
	  (void)strcat(opt_code, " k");		/* load the dcp kernel too */
	break;

    case SPIF:
	(void)sprintf(opt_code, "s ");
	if (type = (( (int)tests[test_id]->data & 0xf000000) >> 24) )
	for (i = 0; i < 8; i++) {
	    if (type == i) {
		if ( (int)tests[test_id]->unit < 2 ) {
	    	    sprintf(tmp_buf, " D=/dev/ttyz0%x ", 
			(int)tests[test_id]->unit * 8 + i);
		} else {
	    	    sprintf(tmp_buf, " D=/dev/ttyz%x ", 
			(int)tests[test_id]->unit * 8 + i);
		} 
	    }
	}
	if (type == 0) 
	{
	  if ( (int)tests[test_id]->unit < 2 ) {
		sprintf(tmp_buf, " D=/dev/ttyz0%x ", 
			(int)tests[test_id]->unit * 8);
	  } else {
		sprintf(tmp_buf, " D=/dev/ttyz%x ", 
			(int)tests[test_id]->unit * 8);
	  } 
	} 
	else if (type == 8) 
	{
	        sprintf(tmp_buf, " D=sb%d ", (int)tests[test_id]->unit + 1);
	}
	else
	{
	  if (type = (( (int)tests[test_id]->data & 2) >> 1) ) 
		sprintf(tmp_buf, "D=/dev/stclp%d ", (int)tests[test_id]->unit);
	}

	/* build in the device arguement */ 
	strcat(opt_code, tmp_buf);

	/* Set the test selected */
	i = 0 ;
	if (type = ((int)tests[test_id]->data & 1) ) 
		i=1;
	if (type = (( (int)tests[test_id]->data & 2) >> 1) ) 
		i += 2;
	if (type = (( (int)tests[test_id]->data & 4) >> 2 ) )
		i += 4;
	if (type = (( (int)tests[test_id]->data & 8) >> 3) ) 
		i += 8;
	if (type = (( (int)tests[test_id]->data & 0x10) >> 4) )
		i += 16;
	if (i == 0)
	    strcat(opt_code, " T=1 ");
	else {
	    sprintf(tmp_buf, "T=%d ", i);
	    strcat(opt_code, tmp_buf);
	}

	type = (( (int)tests[test_id]->data & 0xf00) >> 8);
	switch (type)
	{
	  case 0:
		strcat(opt_code, " B=110");
		break;
	  case 1:
		strcat(opt_code, " B=300");
		break;
	  case 2:
		strcat(opt_code, " B=600");
		break;
	  case 3:
		strcat(opt_code, " B=1200");
		break;
	  case 4:
		strcat(opt_code, " B=2400");
		break;
	  case 5:
		strcat(opt_code, " B=4800");
		break;
	  case 6:
		strcat(opt_code, " B=9600");
		break;
	  case 7:
		strcat(opt_code, " B=19200");
		break;
	  case 8:
		strcat(opt_code, " B=38400");
		break;
	  default:
		strcat(opt_code, " B=9600");
		break;
	}

	type = (( (int)tests[test_id]->data & 0xf000) >> 12);
	switch (type)
	{
	  case 0:
		strcat(opt_code, " C=5");
		break;
	  case 1:
		strcat(opt_code, " C=6");
		break;
	  case 2:
		strcat(opt_code, " C=7");
		break;
	  case 3:
		strcat(opt_code, " C=8");
		break;
	  default:
		strcat(opt_code, " C=8");
		break;
	}

	type = (( (int)tests[test_id]->data & 0x20) >> 5); /* stop bit */
	switch (type)
	{
	  case 0:
		strcat(opt_code, " S=1");
		break;
	  case 1:
		strcat(opt_code, " S=2");
		break;
	  default:
		strcat(opt_code, "S=1");
		break;
	}

	type = (( (int)tests[test_id]->data & 0xf0000) >> 16); /* Parity */
	switch (type)
	{
	  case 0:
		strcat(opt_code, " P=none"); 	/* none */
		break;
	  case 1:
		strcat(opt_code, " P=odd"); 	/* odd */
		break;
	  case 2:
		strcat(opt_code, " P=even"); 	/* even */
		break;
	  default:
		strcat(opt_code, " P=none");
		break;
	}

	type = (( (int)tests[test_id]->data & 0xf00000) >> 20); /* flow ctl */
	switch (type)
	{
	  case 0:
		strcat(opt_code, " F=xonoff");
		break;
	  case 1:
		strcat(opt_code, " F=rtscts");
		break;
	  case 2:
		strcat(opt_code, " F=both");
		break;
	  default:
		strcat(opt_code, " F=rtscts");
		break;
	}

	type = ((int)((int)tests[test_id]->data & 0xf0000000) >> 28); /* pattern */
	switch (type)
	{
	  case 0:
		strcat(opt_code, " I=5");
		break;
	  case 1:
		strcat(opt_code, " I=a");
		break;
	  case 2:
		strcat(opt_code, " I=r");
		break;
	  default:
		strcat(opt_code, " I=5");
		break;
	}

	/*
	printf("spiftest Command args= %s\n", opt_code);
	*/
	break;

    case HSI:
	if ((int)tests[test_id]->data & 16) clock = 'e';
	else clock = 'o';
	unit = (int)tests[test_id]->data & 3;
	type = ((int)tests[test_id]->data & 12) >> 2;

	switch (unit)
	{
	  case 0:			/* 0, 2 */
	  case 1:			/* 1, 3 */
		unit += tests[test_id]->unit*2;
		switch (type)
		{
		  case 1:
			(void)sprintf(opt_code, "s hss%c%dv", clock, unit);
			break;
		  case 2:
			(void)sprintf(opt_code, "s hss%c%dr,%c%dv",
					clock, unit, clock, unit);
			break;
		  default:
			(void)sprintf(opt_code, "s hss%c%dr", clock, unit);
			break;
		}
		break;

	  case 2:			/* 0 1, 2 3 */
		unit = tests[test_id]->unit*2;
		switch (type)
		{
		  case 1:
			(void)sprintf(opt_code, "s hss%c%dv,%c%dv",
					clock, unit, clock, unit+1);
			break;
		  case 2:
			(void)sprintf(opt_code,
				"s hss%c%dr,%c%dr,%c%dv,%c%dv",
				clock, unit, clock, unit+1,
				clock, unit, clock, unit+1);
			break;
		  default:
			(void)sprintf(opt_code, "s hss%c%dr,%c%dr",
					clock, unit, clock, unit+1);
			break;
		}
		break;

	  case 3:			/* 0-1, 2-3 */
	  default:
		unit = tests[test_id]->unit*2;
		switch (type)
		{
		  case 1:
			(void)sprintf(opt_code, "s hss%c%dv hss%c%dv",
					clock, unit, clock, unit+1);
			break;
		  case 2:
			(void)sprintf(opt_code,
				"s hss%c%dr,%c%dv hss%c%dr,%c%dv",
				clock, unit, clock, unit,
				clock, unit+1, clock, unit+1);
			break;
		  case 3:
			(void)sprintf(opt_code,
				"s hss%c%dr,%c%dv hss%c%dv,%c%dr",
				clock, unit, clock, unit,
				clock, unit+1, clock, unit+1);
			break;
		  default:
			(void)sprintf(opt_code, "s hss%c%dr hss%c%dr",
					clock, unit, clock, unit+1);
			break;
		}
		break;
	}
	break;

    case SBUS_HSI:
        if ((int)tests[test_id]->data & 1)
            clock = 'e';  /* in order to use external clock source, the user */
        else              /* must physically loopback xmit & recv pins and */
            clock = 'o';  /* provide external clock source */

        unit = ((int)tests[test_id]->data & 0x070) >> 4;   /* loopback type */

        internal_loopback = (((int)tests[test_id]->data & 2) >> 1);

        switch (unit)
        {
          case 0:                       /* 0, 4, 8  */
          case 1:                       /* 1, 5, 9  */
          case 2:                       /* 2, 6, 10 */
          case 3:                       /* 3, 7, 11 */
                unit += tests[test_id]->unit*4;
                        (void)sprintf(opt_code, "s hih%c%d", clock, unit);
                break;
                 
          case 4:                       /* 0 1 2 3 */
                unit = tests[test_id]->unit*4;
                        (void)sprintf(opt_code, "s hih%c%d,%c%d,%c%d,%c%d",
                              clock, unit  , clock, unit+1,
                              clock, unit+2, clock, unit+3);
                break;
 
          case 5:                       /* 0-1, 2-3 */
          default:
                unit = tests[test_id]->unit*4;
                        (void)sprintf(opt_code,"s i%d hih%c%d,%c%d %s%c%d,%c%d",
                              clock, unit  , clock, unit+2,
                              clock, unit+1, clock, unit+3);
                break;   
                 
          case 6:                       /* 0-2, 1-3 */
                unit = tests[test_id]->unit*4;
                        (void)sprintf(opt_code,"s i%d hih%c%d,%c%d %s%c%d,%c%d",
                              clock, unit  , clock, unit+1,
                              clock, unit+2, clock, unit+3);
                break;
                
          case 7:                       /* 0-3, 1-2 */
                unit = tests[test_id]->unit*4;
                        (void)sprintf(opt_code,"s i%d hih%c%d,%c%d %s%c%d,%c%d",
                              clock, unit  , clock, unit+1,
                              clock, unit+3, clock, unit+2);
                break;
        }        
        if (internal_loopback)
                    (void)strcat(opt_code, " I");
        break;

    case CBR:
        j = 0;
        k = (int)tests[test_id]->special;
        for (i=0; i != 3; ++i)
          if (k & (1 << i)) j |= (1 << i); 

#ifdef SVR4
        (void)sprintf(opt_code, "s D=/dev/%s M=%d P=%d V=%d C=%d A=%d",
              tests[test_id]->devname,
              j,
              ((int)tests[test_id]->data & 0xff),
              ((int)tests[test_id]->data & 0xff00) >> 8,
              ((int)tests[test_id]->data & 0x3ff0000) >> 16,
              ((unsigned int)tests[test_id]->data & 0xE0000000) >> 29);
#else SVR4
        (void)sprintf(opt_code, "s D=/dev/%s M=%d P=%d V=%d C=%d L=%d A=%d",
              tests[test_id]->devname,
              j,
              ((int)tests[test_id]->data & 0xff),
              ((int)tests[test_id]->data & 0xff00) >> 8,
              ((int)tests[test_id]->data & 0x3ff0000) >> 16,
              (((int)tests[test_id]->data & 0x1C000000) >> 26)+1,
              ((unsigned int)tests[test_id]->data & 0xE0000000) >> 29);
#endif SVR4
	break;

    case PRINTER:
	(void)sprintf(opt_code, "s p%d", tests[test_id]->unit);
	break;

    case CG12:                 /* Egret graphic accelerator test */
        (void)sprintf(opt_code, "s D=/dev/%s F=%d B=%d S=%d",
                tests[test_id]->devname, (int)tests[test_id]->data >> 12,
                (int)tests[test_id]->special,
                ~(int)tests[test_id]->data & 0x7FF); /* bit 1/0 == on/off */
        break;

    case GT:                 /* Hawk graphic accelerator test */
#ifdef	SVR4
        (void)sprintf(opt_code, "s D=%s S=%d F=%d B=%d",
#else
        (void)sprintf(opt_code, "s D=/dev/%s S=%d F=%d B=%d",
#endif	SVR4
                tests[test_id]->devname, (int)tests[test_id]->data & 0x1FFFFF,
                (int)tests[test_id]->data >> 24,
                (int)tests[test_id]->special); /* bit 1/0 == on/off */

	if (( ((int)tests[test_id]->data & 0x200000) >> 21) == 0)
		(void)strcat(opt_code, " L");
	if (fb_delay != 0) return(1);
        break;

    case MP4:                   /* Multiple processors (Galaxy) */
	j = 0;
	k = (int)tests[test_id]->special;
	for (i=0; i != number_processors; ++i)
	  if (k & (1 << i)) j |= (1 << cpu_num[i]);
	
        (void)sprintf(opt_code, "s T=%d C=%d",
              ~((int)tests[test_id]->data) & 0xf, j);
        break;


    case ZEBRA1:                /* Sbus bidirectional parallel (printer) port */        (void)sprintf(opt_code, "s D=/dev/%s W M=%s",
                tests[test_id]->devname,
                bpp_mode[(int)tests[test_id]->data >> 2]);
        break;
    case ZEBRA2:                /* SBus serial video port */
        (void)sprintf(opt_code, "s D=/dev/%s W M=%s I=%s R=%s",
                tests[test_id]->devname,
                lpvi_mode[((int)tests[test_id]->data & 0xC)>> 2],
                lpvi_image[((int)tests[test_id]->data & 0x30)>> 4],
                lpvi_resolution[((int)tests[test_id]->data & 0xC0)>> 6]);
        break;

    case XB:
	if ( (int)tests[test_id]->data & 1 )
	   (void)sprintf(opt_code, "s D=%s SD",
                tests[test_id]->devname);
	else
           (void)sprintf(opt_code, "s D=%s WE T=%d",
                tests[test_id]->devname,
                (int)tests[test_id]->special);
    	break;

    case SDOS:
	(void)sprintf(opt_code, "s /dev/sdos%d", tests[test_id]->unit);
    	break;

    case USER:
	if (tests[test_id]->env != NULL)
	  (void)strcat(opt_code, tests[test_id]->env);	/* get command tail */
	break;

    case ISDN:
        (void)sprintf(opt_code, "s D=%d S=%d C=%d M1=%s M2=%s",
                (int)tests[test_id]->unit,
                (int)tests[test_id]->special,
                (int)tests[test_id]->data >> 2,
                (int)tests[test_id]->data&0x2?"T":"H",
                (int)tests[test_id]->data&0x1?"T":"H");
        break;

    default:
	break;
  }

  if (tests[test_id]->all_inst > 1)
  {
    (void)sprintf(opt_code, "%s i=%d", opt_code, tests[test_id]->all_inst);
    if (tests[test_id]->my_inst > 1)
	(void)sprintf(opt_code, "%s w=%d", opt_code, tests[test_id]->my_inst);
  }
  if (core_file) (void)strcat(opt_code, " c");	/* generate core files */
  if (single_pass) (void)strcat(opt_code, " p");/* single pass mode */
  if (verbose) (void)strcat(opt_code, " v");	/* verbose mode */
  if (trace) (void)strcat(opt_code, " t");	/* trace mode */
  if (quick_test) (void)strcat(opt_code, " q"); /* quick test mode */
  if (run_error) (void)strcat(opt_code, " r");  /* run_on_error mode */

  return(0);				/* the test is O.K. to be run */
}

/******************************************************************************
 * after_test(), checks to see whether there is anything needs to be done to  *
 * clean up after the specified test is done.				      *
 * Input: test_id, internal test number.				      *
 * Output: none.							      *
 ******************************************************************************/
static	int	after_test(test_id)
{
  switch (tests[test_id]->id)		/* check which test it is */
  {
    case VMEM:
	*(vmem_wait+tests[test_id]->my_inst-1) = elapse_count;
	/* remember when did VMEM exit */
	break;

    case COLOR3:
    case COLOR4:
    case COLOR6:
    case SBUS_COLOR6:
    case COLOR8:
	fb_delay = FB_WAIT;
	/* delay at least FB_WAIT seconds before it can be restarted */
	break;

    case COLOR2:
    case COLOR5:
    case COLOR9:
    case GP2:
	if (fb_inuse > 0)
	  if (--fb_inuse == 0)
	    fb_delay = FB_WAIT;
	    /* delay at least FB_WAIT seconds before it can be restarted */
	break;

    case MCP:
    case SCP2:
	mcp_flag[tests[test_id]->unit] = 0;	/* reset the occupied flag */
	break;

    case SCP:
	dcp_kernel[tests[test_id]->unit] = 1;
	/* don't need to load kernel next time */
	break;

    default:				/* nothing to be done */
	break;
  }
}

/******************************************************************************
 * The child process termination notify procedure, to be called when one of   *
 * the forked tests exits.						      *
 ******************************************************************************/
/*ARGSUSED*/
static	Notify_value wait_child(me, pid, status, rusage)
int *me;
int pid;
#ifdef SVR4
int *status ;
#else
union wait *status;
#endif SVR4
struct rusage *rusage;
{
  int	idx;
  char	tmp_msg[82];
  char	corename[82];			/* new name of the core file */

	if (sundiag_done) return(NOTIFY_IGNORED);	/* quitting sundiag */

        /* Note: Could handle child stopping differently from child death */
        /* Break out of notification loop */

        if (WIFSTOPPED(*status)) return(NOTIFY_IGNORED);

        if ((idx = get_pid(pid)) == -1)
	{
	  if (running != KILL && running != IDLE)
	  {
		(void)sprintf(tmp_msg, pid_valid_error, pid);
		logmsg(tmp_msg, 2, PID_VALID_ERROR); /* "pid %d is not valid" */
	  }
          return(NOTIFY_IGNORED);
	}
	else
	{
		if (tests[idx]->pid == 0) return(NOTIFY_IGNORED);

#ifdef          SVR4
                if (WCOREDUMP(*status))
#else
                if (status->w_coredump)
#endif          SVR4
		{
		  (void)sprintf(corename,"core.%s.XXXXXX",tests[idx]->testname);
		  (void)mktemp(corename);  /* make temporary file's name */
		  (void)sprintf(tmp_msg, core_dump_error,
                        tests[idx]->devname, tests[idx]->testname, pid);
					/* "(%s) %s(pid %d) dumped core"*/
		  if (rename("core", corename) == 0)
		    (void)sprintf(tmp_msg,"%s Core file= %s",tmp_msg,corename);
		  logmsg(tmp_msg, 2, CORE_DUMP_ERROR);
		  if (!ats_nohost)
		    send_test_msg(SUNDIAG_ATS_ERROR, 0,
		    tests[idx]->testname, tests[idx]->devname,
		    tmp_msg);
		  ++tests[idx]->error;		/* increase the error count */
		  ++sys_error;
		  error_display();		/* refresh total errors */
		  failed_log(idx);		/* log pass and error counts */
		}
#ifdef          SVR4
                else if (WTERMSIG(*status))
                {
                  if (WTERMSIG(*status) != SIGTERM &&
                      WTERMSIG(*status) != SIGINT &&
                      WTERMSIG(*status) != SIGHUP)
#else
                else if (status->w_termsig)
                {
                  if (status->w_termsig != SIGTERM &&
                      status->w_termsig != SIGINT &&
                      status->w_termsig != SIGHUP)
#endif          SVR4
		  {
		    (void)sprintf(tmp_msg,
			term_signal_error,
				/*"(%s) %s(pid %d) died due to signal %d."*/
			tests[idx]->devname, tests[idx]->testname,
#ifdef                  SVR4
                        pid, WTERMSIG(*status));
#else
			pid, status->w_termsig);
#endif                  SVR4
		    logmsg(tmp_msg, 2, TERM_SIGNAL_ERROR);
		    if (!ats_nohost)
			send_test_msg(SUNDIAG_ATS_ERROR, 0,
			tests[idx]->testname, tests[idx]->devname,
			tmp_msg);
		    ++tests[idx]->error;	/* increase the error count */
		    ++sys_error;
		    error_display();		/* refresh total errors */
		    failed_log(idx);		/* log pass and error counts */
		  }
		}
#ifdef          SVR4
                else if (WEXITSTATUS(*status))
                {
                  if (WEXITSTATUS(*status) != 98)       /* == 98, if been killed */
#else
        	else if (status->w_retcode)
		{
		  if (status->w_retcode != 98)	/* == 98, if been killed */
#endif              SVR4
		  {
		    ++tests[idx]->error;	/* increase the error count */
		    ++sys_error;
		    error_display();		/* refresh total errors */

#ifdef              SVR4
		    if (WEXITSTATUS(*status) == 97)/* RPC send_log_msg() failed
		    */
#else
		    if (status->w_retcode == 97)/* RPC send_log_msg() failed */
#endif              SVR4
		    {
			(void)sprintf(tmp_msg,
			  send_message_error,
			  	/*"(%s) %s failed sending message to sundiag."*/
			  tests[idx]->devname, tests[idx]->testname);
	  		logmsg(tmp_msg, 2, SEND_MESSAGE_ERROR);
			/* log to INFO & ERROR files */
			if (!ats_nohost)
			  send_test_msg(SUNDIAG_ATS_ERROR, 0,
				tests[idx]->testname, tests[idx]->devname,
				tmp_msg);
		    }
#ifdef              SVR4
                    else if (WEXITSTATUS(*status) == 94) /* RPC init failed */
#else
                    else if (status->w_retcode == 94) /* RPC init failed */
#endif              SVR4
                    {    
                        (void)sprintf(tmp_msg, rpcinit_error, 
                                /*"(%s) %s failed to initialize RPC."*/
			  tests[idx]->devname, tests[idx]->testname);
                        logmsg(tmp_msg, 2, RPCINIT_ERROR);
			/* log to INFO & ERROR files */
			if (!ats_nohost)
			  send_test_msg(SUNDIAG_ATS_ERROR, 0,
				tests[idx]->testname, tests[idx]->devname,
				tmp_msg);
                    }
#ifdef              SVR4
                    else if (WEXITSTATUS(*status) == 255)
#else
		    else if (status->w_retcode == 255)
#endif              SVR4
		    /* error in forking(lower 8 bits of -1) */
		    {
			(void)sprintf(tmp_msg, fork_error,
				tests[idx]->testname, tests[idx]->devname);
				/* "Failed forking %s for device (%s)" */
	  		logmsg(tmp_msg, 2, FORK_ERROR);	
				/* log to INFO & ERROR files */

			if (!ats_nohost)
			  send_test_msg(SUNDIAG_ATS_ERROR, 0,
				tests[idx]->testname, tests[idx]->devname,
				tmp_msg);
		    }

		    failed_log(idx);	/* log pass and error counts */
		  }
		}
                else
		{
		  ++tests[idx]->pass;		/* increase the pass count */
		  if (!ats_nohost)
		    send_start_stop(SUNDIAG_ATS_STOP, tests[idx]->testname,
				tests[idx]->devname, tests[idx]->pass);
		}

		tests[idx]->pid = 0;

		--groups[tests[idx]->group].tests_no;

		after_test(idx);		/* clean up after testing */

		if (tests[idx]->enable && tests[idx]->type != 2 &&
			(tests[idx]->my_inst <= tests[idx]->all_inst))
		  update_status(idx);  	/* update the status on screen */
		else			/* killed while running */
		  print_status();	/* redisplay the entire status screen */

		return(NOTIFY_IGNORED);
        }
}

/******************************************************************************
 * build_env() sets the environmental variables(if any) to be used by the     *
 *	to-be-forked test.	     					      *
 * Input: test_id, the internal test number.				      *
 * Output: none.							      *
 ******************************************************************************/
static	build_env(test_id)
int	test_id;
{
  char	*tmp;
  char	*env;

  if ((tmp = tests[test_id]->environ) == NULL) return;
				/* no environmental variables to be set */
  env = tests[test_id]->env;

  (void)strcpy(env, tmp);  /* make a new copy of it from tests[]->environ */

  if ((tmp=strtok(env, ",")) != NULL)
  {
    do
	(void)putenv(tmp);
    while ((tmp=strtok((char *)NULL, ",")) != NULL);
  }
}

static char  tmp4[82];
static char  tmp5[8];
/******************************************************************************
 * build_arg() builds the argument array to be used by execvp().	      *
 * Input: test_id, the internal test number.				      *
 * Output: child_arg[] was filled with proper arguments.		      *
 ******************************************************************************/
static	build_arg(test_id)
int	test_id;
{
  int	i, k, pam;
  char	*tmp, *tail;

  i=0;
  child_arg[i++]= tests[test_id]->priority;	/* pass the priority first */

  if (number_processors > 1)		/* followed by pam/"up" */
  {
    k = 0;
    pam = tests[test_id]->pam;
    if (pam != 0)		/* specified processor affinity */
    {
      while (1)
      {
	if (pam & (1 << k)) break;
	++k;
      }

      k = cpu_num[k]+1;		/* converted to CPU#+1 */
    }
    sprintf(tmp5, "%d", k);
  }
  else
    strcpy(tmp5, "up");			/* uni-processor machine*/
  child_arg[i++]= tmp5;

  sprintf(tmp4,"./%s", tests[test_id]->testname);
  child_arg[i++]= tmp4;                 /* followed by test name */

  tail = tests[test_id]->tail;

  if (tail == NULL)			/* no command line tail at all */
  {
    child_arg[i] = NULL;
    return;
  }

  if ((tmp=strtok(tail, " \t")) != NULL)
  {
    do
      child_arg[i++] = tmp;
    while (i != MAX_ARG-1 && (tmp=strtok((char *)NULL, " \t")) != NULL);
  }

  child_arg[i] = NULL;			/* NULL-terminated after the last one */
}

/******************************************************************************
 * fork_test(), forks "dispatcher", which will, in turn, fork the passed test.*
 * Input: test_id, internal test number.				      *
 * Output: 1, if failed; 0, if succeed.					      *
 ******************************************************************************/
static	int	fork_object;
static	int	*fork_handle = &fork_object;

static	int	fork_test(test_id)
int	test_id;		/* the test to be forked, index to tests[] */
{
  int	childpid;
  struct rusage rusage;

	if (before_test(test_id)) return(1);
	/* check the "runnability" of the test, also build the command tail */

	mark_close_on_exec();

	if (!ats_nohost)
	  send_start_stop(SUNDIAG_ATS_START, tests[test_id]->testname,
			tests[test_id]->devname, tests[test_id]->pass);
	childpid = vfork();

	if(childpid == 0)	/* initialize the environment for the tests */
	{
	  childpid = getpid();

	  (void)dup2(tty_fd, 1);    /* redirect stdout & stderr to /dev/null */
	  (void)dup2(tty_fd, 2);

	  build_env(test_id);	/* build the environmental variables(if any) */
	  build_arg(test_id);	/* build the arguments for child */
 
          execvp("./dispatcher", child_arg);
	  perror("Failed EXECVPing dispatcher");	/* execvp() failed */
	  _exit(-1);
    	}

	(void)notify_set_wait3_func((Notify_client)fork_handle,
						wait_child, childpid);

	tests[test_id]->pid = childpid;		/* keep the child's pid */
	update_status(test_id);
	/* indicate the test is running now, on status subwindow */

	if (running == SUSPEND)			/* timing problem */
	  (void)kill(childpid, SIGSTOP);
	else if (running != GO)
	  (void)kill(childpid, SIGINT);
	
	return(0);
}

/******************************************************************************
 * mark_close_on_exec() marks all open files(except 0, 1, and 2) to be closed *
 *	when a child is forked.						      *
 ******************************************************************************/
static	int mark_close_on_exec()
{
  register i;

        /* Mark all fds (other than stds) as close on exec */
        for (i = 3; i < NOFILE; i++)
	  (void)fcntl(i, F_SETFD, 1);	/* -JCH- ignore the error */
}

/******************************************************************************
 * get_pid() returns the internal test number, given the pid.		      *
 * Input: pid, pid of the running test.					      *
 * Output: internal test number of the test; -1, if not a valid pid.	      *
 ******************************************************************************/
static	int get_pid(pid)
int	pid;
{
  int	index;

  for (index=0; index != exist_tests; ++index)
    if (tests[index]->pid == pid) return(index);

  return(-1);				/* not a valid pid */
}

#ifdef SVR4
/******************************************************************************
 * Implement:								      *
 * 	#define ctok(x) ((ctob(x))>>10)					      *
 * in a machine independent way.  (Both assume a click > 1k)		      *
 ******************************************************************************/
static int
ctok(clicks)
int	clicks;
{
    static int factor = -1;

    if (factor == -1)
      factor = sysconf(_SC_PAGESIZE) >> 10;
    return (clicks*factor);
}
#endif SVR4

/******************************************************************************
 * init_vmem() reads the kernel to find the amount of free virtual memory     *
 * available, then store it in init_vmem_free. set vmem_free to zero to force *
 * a recalculation of swap space to be tested by VMEM.			      *
 ******************************************************************************/
void	init_vmem()
{
  kvm_t	*mem;
  struct anoninfo ai;
  int	pageshift=0, i;
  char	*vmunix, *getenv();
static  struct nlist nl[]=
{
#define NL_SANON        0
      { "_anoninfo" },
      { "" }
};

  for (i=0; i < max_instances; ++i)
  {
    *(vmem_wait+i) = 0;		/* initialize the vmem wait counter */
    *(vmem_waitvar+i) =0;
  }
  vmem_sync = FALSE;
  vmem_free = 0;
  init_vmem_free = 0;
#ifdef  SVR4
  if ((swapctl(SC_AINFO, &ai)) != -1) 
  {
    /* virtual memory size convert from KBytes to MB */
    init_vmem_free = ((ctok(ai.ani_max) - ctok(ai.ani_resv))>> 10); 
  }

#else   SVR4
  vmunix = getenv("KERNELNAME");
  if ((mem = kvm_open(vmunix, NULL, NULL, O_RDONLY, NULL)) != NULL)
  {
    if (kvm_nlist(mem, nl) != -1) 
    {
      kvm_read(mem, nl[NL_SANON].n_value, (char *)&ai, sizeof(struct anoninfo));
      for (pageshift = 1; pageshift < 32; pageshift++) 
      if ((getpagesize() >> pageshift) == 1) break; 
	kvm_close(mem);
      init_vmem_free = ((ai.ani_max - ai.ani_resv) << pageshift)>> 20;
      /* in the unit of MB */
    }
  }
#endif  SVR4
}

/******************************************************************************
 * enable_satisfied() enables all swap-dependent tests.			      *
 ******************************************************************************/
static void enable_satisfied()
{
  int	i;

  vmem_sync = FALSE;		/* vmem sync is no longer needed */
  for (i=0; i != exist_tests; ++i)
    tests[i]->satisfied = 1;	/* enable all swap-dependent tests */

  vmem_free = 0;		/* force VMEM test to recalculate free space */
}

/******************************************************************************
 * invoke_tests() checks the test data base to see if there is any test that  *
 * is ready to be forked. It will be called once every second when system     *
 * status was set to "Testing"(by hitting "Start Tests" button).	      *
 ******************************************************************************/
invoke_tests()
{
  int	max_no;			/* max # of tests can be run in a group */
  int	index;			/* the test index currently being checking */
  int	last;			/* the test index, which was lastly forked */
  int	first;			/* the first test index in this group */
  int	i;			/* loop count(the group id too) */

  if (fb_delay != 0) --fb_delay;	/* count down once every instance */
  if (vmem_sync)		/* check whether all vmem tests are stopped */
  {
    for (i=0; i != exist_tests; ++i)
      if (tests[i]->id == VMEM) break;	/* find the head of VMEM tests */

    if (i == exist_tests) enable_satisfied();	/* no VMEM tests */
    else
    {
      if (!tests[i]->enable) enable_satisfied();/* VMEM tests are not enabled */
      else
      {
	for (; tests[i]->id == VMEM &&
			tests[i]->my_inst <= tests[i]->all_inst; ++i)
	  if (tests[i]->pid != 0) break;	/* there is still one running */

	if (tests[i]->id != VMEM || tests[i]->my_inst > tests[i]->all_inst)
	  enable_satisfied();
      }
    }
  }

  i = last_group+1;

  do
  /* check through the group table */
  {
    if (i >= ngroups) i = 0;
    if (!groups[i].enable) continue;	/* the whole group is not enabled */

    max_no = groups[i].max_no;
    if (groups[i].tests_no >= max_no) continue;	/* already full */

    first = groups[i].first;
    last = groups[i].last;

    if (last == -1)			/* the first time since started */
    {
	for (last=first; tests[last]->group == i;)
	  if (++last == exist_tests) break;

	--last;	/* set the last invoked test to the last test in the group */
    }

    index = last;

    while (TRUE)		/* until break */
    {
	if (++index == exist_tests) index = first;
	if (tests[index]->group != i) index = first;  /* hit the end of group */

	if (tests[index]->enable && tests[index]->pid == 0 &&
		tests[index]->type != 2 &&
		(tests[index]->my_inst <= tests[index]->all_inst))
	{
	  groups[i].last = index;

	  if (!fork_test(index))	/* start this test */
	  {
	    ++groups[i].tests_no;
	    last_group = i;
	    return;			/* one test forked at a time */
	  }
	  else if (running == GO)
	    break;			/* skip to next group */
	  else
	    return;			/* stopped by exceeding error count */
	}
	if (index == last) break;	/* one cycle alreday */
    }
  }
  while (i++ != last_group);
}

/******************************************************************************
 * kill_all_tests() kills all currently running tests(by SIGINT).	      *
 ******************************************************************************/
kill_all_tests()
{
  static int killno;
  int	test_id;

  if (running == SUSPEND)			/* restart them first */
    for (test_id=0; test_id != exist_tests; ++test_id)
    {
      if (tests[test_id]->pid != 0)	/* it is loaded */
	(void)kill(tests[test_id]->pid, SIGCONT);
    }

  if (running == KILL)
	killno += 1;			/* Stop button pressed one more time */
  else
  {
	killno = 0;
	running = KILL;
  }

  for (test_id=0; test_id != exist_tests; ++test_id)
  {
    if (tests[test_id]->pid != 0)	/* it is still running */
      if (killno > 1 || kill(tests[test_id]->pid, SIGINT) != 0)
      /* can't kill it, assumed killed */
      {
		tests[test_id]->pid = 0;
		after_test(test_id);	/* clean up after testing */
		if (tests[test_id]->enable && tests[test_id]->type != 2 &&
			(tests[test_id]->my_inst <= tests[test_id]->all_inst))
		  update_status(test_id);  /* update the status on screen */
		else			/* killed while running */
		  print_status();	/* redisplay the entire status screen */
      }
  }
}

/******************************************************************************
 * check_term() checks to see whether all the killed tests are really 	      *
 *	terminated. It will also change the system status when all tests have *
 * 	exited.								      *
 ******************************************************************************/
check_term()
{
  int	test_id, i;

  for (test_id=0; test_id != exist_tests; ++test_id)
    if (tests[test_id]->pid != 0)
	break;				  /* at least one is still running */

  if (test_id == exist_tests)		/* none is running now */
  {
	running = IDLE;			/* idle */
	status_display();
	log_status();	/* also log current status to information file */
	for (i=0; i != ngroups; ++i)
	  groups[i].tests_no = 0;  /* reset the # of tests running in a group */

	if (tty_mode) return;	/* that's it for TTY mode */

	(void)xv_set(test_item,
      	  PANEL_LABEL_STRING, "    Start     ",
	  PANEL_NOTIFY_PROC, 	start_proc, 
	  0);

	(void)xv_set(reset_item,
      	  PANEL_LABEL_STRING, "    Reset     ",
	  PANEL_NOTIFY_PROC, 	reset_proc, 
	  0);

	light_all_buttons();		/* un-gray the unaccessible buttons */
  }
}

/******************************************************************************
 * select_test: enable/disable the passed test.			      	      *
 * Input: internal test number, enable/disable flag.			      *
 * Output: none.							      *
 ******************************************************************************/
select_test(test_id, enable)
int	test_id;			/* internal test number */
int	enable;				/* enable/disable flag */
{
  if (enable)				/* test is to be enabled */
  {
      if (running == GO || running == SUSPEND)	/* tests are running */
      {
	if (tests[test_id]->swap != 0)
	{
	  tests[test_id]->satisfied = FALSE;
	  vmem_sync = TRUE;
	}
        start_log(test_id);		/* log to information file */
      }
  }
  else					/* test is to be killed */
  {
      if (tests[test_id]->pid != 0)	/* test is currently running */
	(void)kill(tests[test_id]->pid, SIGINT);

      if (running == GO || running == SUSPEND)	/* tests are running */
        stop_log(test_id);		/* log to information file */
  }
}

/******************************************************************************
 * multi_tests: enable/disable all instances for a scalable test.	      *
 * Input: internal test number, disable/enable flag.			      *
 * output: none.							      *
 ******************************************************************************/
multi_tests(test_id, enable)
int	test_id;			/* internal test number */
int	enable;				/* enable/disable flag */
{
  int	i;

  if (enable)		/* to enable the tests for this device */
  {
    for (i=max_instances; i != 0; --i, ++test_id)
    {
      tests[test_id]->enable = ENABLE;
      select_test(test_id, ENABLE);
    }
  }
  else			/* to disable the tests for this device */
  {
    for (i=max_instances; i != 0; --i, ++test_id)
    {
      tests[test_id]->enable = DISABLE;
      select_test(test_id, DISABLE);
    }
  }

  print_status();			/* display it */
}
