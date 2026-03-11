#include "sendmail.h"
#include <sys/types.h>
#include <sys/stat.h>
#include <stdio.h>
#ifdef SYSV
#include <sys/mnttab.h> /* sysv */
#include <sys/mntent.h> /* suspect sun stuff */
#define	mntent mnttab
#define	mnt_fsname mnt_special
#define	mnt_dir mnt_mountp
#define	mnt_type mnt_fstype
#define	mnt_opts mnt_mntopts
#include <string.h>
/* ignore freq passno and time */
#else
#include <mntent.h>
#endif

SCCSID(@(#)remote.c 1.12 91/01/25 SMI); /* Copyright 1987 Sun Microsystems */

/*
 *  REMOTE -- handle simple sending of outgoing mail via SMTP,
 * without any kind of queuing or scanning at all.
 *
 * av is the argument vector of people to deliver the mail to.
 * the message comes in over stdin.
 */

/*
 * yet to do:
 * handle all the SMTP error return right (test with bad addresses)
 */

#define	REPLYTYPE(r)	((r) / 100)		/* first digit of reply code */
#define	REPLYCLASS(r)	(((r) / 10) % 10)	/* second digit of reply code */
#define	SMTPCLOSING	421			/* "Service Shutting Down" */

#define	RemoteTimeout	300			/* seconds to wait */

extern char SmtpReplyBuffer[];			/* from usersmtp.c */

struct mail_line {
	char line[256];
	struct mail_line *next;
};

/*
 * save mail in memory buffer
 *  mailbufp  - mail buffer pointer
 *  cur_linep - current position in mail buffer
 *  data -	mail messgae string to be stored
 */
static save_mail(mailbufp, cur_linep, data)
struct mail_line **mailbufp, **cur_linep;
char data[];
{
	if (*mailbufp == NULL)  {
		*cur_linep = *mailbufp =
		    (struct mail_line *) xalloc(sizeof (struct mail_line));
	} else {
		*cur_linep = (*cur_linep)->next =
		    (struct mail_line *) xalloc(sizeof (struct mail_line));
	}

	if (*cur_linep) {
		strcpy((*cur_linep)->line, data);
		(*cur_linep)->next = NULL;
	}
}


/*
 * if the -t option was specified, we need to wait until after the
 * message collection to open the remote mode.  Otherwise we can get
 * away without even needing spool files.
 */
RemoteMode(from, argv, queue)
char *from;	/* send address if non-null */
char **argv;	/* recipient vector */
ADDRESS *queue;	/* queue if above was null */
{
    /*
	* Open an SMTP connection to the Remote Server, then send the
	* appropriate SMTP commands to deliver the message.
	*/
	FILE *smtpOut, *smtpIn;
	int err, r, tried;
	char line[256];
	char **av, **copyplist();	/* copy the arguments */
	char **avp;
	ADDRESS *q;
	char *username();
	char *strcpy();
	int nrcpt; /* number of valid recipient */
	char **bavp, **bad_avp;
	char **wbad_avp, **why_bad_avp;

	struct mail_line *bad_mail, *cur_line;

	FILE *pipef;
	char cmd[MAXLINE];

#define	HAVE_BAD_RECIPIENT() (bavp - bad_avp)

	if (argv) {
	av = copyplist(argv, TRUE);
	dropenvelope(CurEnv);
	}

	if (from == NULL) {
		from = newstr(username());
	} else {
		char *realname;
		realname = newstr(username());
		if (!trusteduser(realname) && getuid() != 0) {
			/* not trusted user, do not allow user to specified */
			/* "from" field; override it with realname	    */
			from = newstr(realname);

		} else free(realname);
	}

	bad_mail = NULL;
	tried = 0;
	while (1) {
tryagain:
		if (tried) {
			sleep(2);
		}
		tried = 1;
		err = makeconnection(RemoteServer, 0, &smtpOut, &smtpIn);
		if (err == EX_OK) {
			r = RemoteReply(smtpIn);
			if (REPLYTYPE(r) != 2)
				continue;
			RemoteSend(smtpOut, "HELO %s\r\n", MyHostName);
			r = RemoteReply(smtpIn);
			if (REPLYTYPE(r) != 2)
				continue;
			RemoteSend(smtpOut, "MAIL FROM:<%s>\r\n", from);
			r = RemoteReply(smtpIn);
			if (REPLYTYPE(r) != 2)
				continue;
			if (argv) {
				avp = av;
			} else {
				q = queue;
				avp = &q->q_paddr;
			}

			nrcpt = 0;
			bavp = bad_avp = copyplist(avp, FALSE);
			wbad_avp = why_bad_avp = copyplist(avp, FALSE);

			while (1) {
				register char *p = *avp;
				char *angle;

				/*
				 * Check for already existing angle-brackets
				*/
				angle = strchr(p, '<');
				if (angle) {
					p = angle + 1;
					angle = strrchr(p, '>');
					if (angle) {
						*angle = '\0';
					}
				}
				RemoteSend(smtpOut, "RCPT TO:<%s>\r\n", p);
				r = RemoteReply(smtpIn);
				if (REPLYTYPE(r) == 4)
					goto tryagain;

				if (REPLYTYPE(r) == 2) {
					nrcpt++;
				} else {
					*bavp = newstr(*avp);
					bavp++;
					*wbad_avp = newstr(SmtpReplyBuffer);
					fixcrlf(*wbad_avp, TRUE);
					wbad_avp++;
				}
				if (argv) {
					++avp;
					if (*avp == NULL) break;
				} else {
					q = q->q_next;
					if (q == NULL) break;
					avp = &q->q_paddr;
				}
			}

			*bavp = NULL; /* NULL terminate this list */
			*wbad_avp = NULL; /* NULL terminate this list */
			if (nrcpt) {
				RemoteSend(smtpOut, "DATA\r\n");
				if (REPLYTYPE(r) == 4)
					continue;
				r = RemoteReply(smtpIn);
				if (REPLYTYPE(r) > 4) {
					sprintf(cmd, "/bin/mail -d %s", from);
					pipef = popen(cmd, "w");
					if (pipef == NULL)
						return (EX_OSERR);
					fprintf(pipef,
					    "Subject: returned mail \n\n");
					fprintf(pipef, "Mail error was: %s\n",
					SmtpReplyBuffer);
					fprintf(pipef,
					    "--- returned mail follows ---\n");
					while (fgets(line, sizeof (line), stdin)
					    != NULL) {
						if (!IgnrDot &&
						    line[0] == '.' &&
						    line[1] == '\n')
							break;
						if (line[0] == '.')
							fputc('.', pipef);
						if (HAVE_BAD_RECIPIENT()) {
							save_mail(&bad_mail,
							    &cur_line, line);
						}
						fputs(line, pipef);
					}
					pclose(pipef);
					return (EX_UNAVAILABLE);
				}
			}

			if (argv == NULL) {
				/*
				 * send the header from the qf file,
				 * then open df file
				 */
				MAILER nullmailer;

				memset((char *) &nullmailer, 0,
				    sizeof (nullmailer));

				nullmailer.m_r_rwset = -1;
				nullmailer.m_s_rwset = -1;
				nullmailer.m_eol = "\n";
				nullmailer.m_argvsize = 10000;
				putheader(smtpOut, &nullmailer, CurEnv);
				freopen(CurEnv->e_df, "r", stdin);
			}
			while (fgets(line, sizeof (line), stdin) != NULL) {
				/*
				 * Pass the message through from
				 * standard input to the remote system.
				 */
				if (!IgnrDot && line[0] == '.' &&
				    line[1] == '\n')
					break;
				if ((nrcpt) && (line[0] == '.'))
					fputc('.', smtpOut);

				if (HAVE_BAD_RECIPIENT()) {
					save_mail(&bad_mail, &cur_line, line);
				}
				if (nrcpt)
					fputs(line, smtpOut);
			}

			if (nrcpt) {
				RemoteSend(smtpOut, ".\r\n");
				r = RemoteReply(smtpIn);
			}

			RemoteSend(smtpOut, "QUIT\r\n");
			r = RemoteReply(smtpIn);
			closeconnection(fileno(smtpOut));
			fclose(smtpOut);
			fclose(smtpIn);

			if (!HAVE_BAD_RECIPIENT()) {
				return (EX_OK);
			}
			/* we have bad recipent, 		*/
			/* return the bad mail to sender	*/
			for (bavp = bad_avp, wbad_avp = why_bad_avp;
			*bavp != NULL; bavp++, wbad_avp++) {
				sprintf(cmd, "/bin/mail -d %s", from);
				pipef = popen(cmd, "w");
				if (pipef == NULL)
					return (EX_OSERR);
				fprintf(pipef,
				    "Subject: returned mail for %s\n\n", *bavp);
				fprintf(pipef,
				    "Mail error was: %s\n", *wbad_avp);
				fprintf(pipef,
				    "--- returned mail follows ---\n");
				cur_line = bad_mail;
				while (cur_line) {
					fputs(cur_line->line, pipef);
					cur_line = cur_line->next;
				}
				pclose(pipef);
			}

			return (EX_OK);
		}

		if (err != EX_TEMPFAIL)  {
			printf("Error contacting remote server %s\n",
			    RemoteServer);
			exit(err);
		}
	}  /* continue until we suceede */

}


/*
 * Simple case of handling SMTP replies in remote mode.
 * Just buffer them up for possible error messages.
 */
RemoteReply(f)
{
	int r;

	while (sfgets(SmtpReplyBuffer, MAXLINE, f)) {
		if (Verbose)
			printf(SmtpReplyBuffer);
		if (SmtpReplyBuffer[3] == '-' || !isdigit(SmtpReplyBuffer[0]))
			continue;
		r = atoi(SmtpReplyBuffer);
		if (r < 100) continue;
		return (r);
	}
	/*
	 * If we got a timeout, close and retry
	 */
	return (450);
}


/*
 * Send a string (with optional argument) to the remote system
 * as well as echoing it for verbose mode.
 */
RemoteSend(f, s, arg)
FILE *f;
char *s, *arg;
{
	fprintf(f, s, arg);
	fflush(f);
	if (Verbose) {
		printf(">>");
		printf(s, arg);
	}
}


RemoteDefault()
{
	/*
	 * Search through mtab to see which server /var/mail
	 * is mounted from.  Called when remote mode is set, but no
	 * server is specified.  Deliver locally if mailbox is local.
	 */
	FILE *mfp;
	struct mntent *mnt;
#ifdef SYSV
	struct mnttab sysvmnt;
#endif
#ifndef SYSV
	extern char *strchr();
#endif
	char *endhost;			/* points past the colon in name */
	int bestlen = 0, bestnfs = 0;
	int len;
	char mailboxdir[256];		/* resolved symbolic link */
	static char bestname[256];	/* where the name ends up */
	char linkname[256];		/* for symbolic link chasing */

	(void) strcpy(mailboxdir, "/var/mail");
	while (1) {
		if ((len =
		    readlink(mailboxdir, linkname, sizeof (linkname))) < 0)
			break;
		linkname[len] = '\0';
		(void) strcpy(mailboxdir, linkname);
	}
#ifdef SYSV
	mfp = fopen(MNTTAB, "r");
#else
	mfp = setmntent("/etc/mtab", "r");
#endif

	if (mfp == NULL)  {
		printf("Unable to open mount table\n");
		return (EX_OSERR);
	}
	(void) strcpy(bestname, "");

#ifdef SYSV
	mnt = &sysvmnt;
	while ((getmntent(mfp, mnt)) >= 0) {
#else
	while ((mnt = getmntent(mfp)) != NULL) {
#endif
		len = preflen(mailboxdir, mnt->mnt_dir);
		if (len > bestlen) {
			bestlen = len;
			(void) strcpy(bestname, mnt->mnt_fsname);
		}
	}
#ifdef SYSV
	fclose(mfp);
#else
	endmntent(mfp);
#endif
	endhost = strchr(bestname, ':');
	if (endhost && bestlen > 4) {
		/*
		 * We found a remote mount-point for /var/spool/mail --
		 * save the host name. The test against "4" is because we do not
		 * want to be fooled by mounting "/" or "/var" only.
		 */
		RemoteServer = bestname;
		*endhost = 0;
		return (EX_OK);
	}
	/*
	 * No remote mounts - assume local
	 */
	RemoteServer = NULL;
}

/*
 * Returns: length of second argument if it is a prefix of the
 * first argument, otherwise zero.
 */
preflen(str, pref)
char *str, *pref;
{
	int len;

	len = strlen(pref);
	if (strncmp(str, pref, len) == 0)
		return (len);
	return (0);
}
