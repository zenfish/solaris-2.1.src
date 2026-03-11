/*static char *sccsid="@(#) ftnfuncs.h (1.2)  10:13:36 13 Oct 1992";

   ftnfuncs.h -- function prototypes for network filter layer

  | Who Rel  Date     | Comment
  |-------------------|---------------------------------
  | bf  4.6  89/04/04 | FTPL
  | bf  4.6  89/02/09 | Split from ftnfb.h

  | Fulcrum Ful/Text Copyright (c) Fulcrum Technologies Inc. 1984 - 1990.
  | All rights strictly reserved.
  | This is an unpublished work; reproduction, disclosure, or re-creation
  | of embodied computer programs or algorithms is prohibited.    */


	/* network filter stream functions */
extern FTNFH	ftnopen FTPL((char *,char *));
extern FTNFH	ftnserve FTPL((char *));
extern FTNFB	*ftngnfb FTPL((char *,char *,int (*)(),int (*)(),int (*)(),
		    unsigned,int));
extern int	ftnfnfb FTPL((FTNFB *));
extern FTNFILTT	*ftnfsrch FTPL((char *));
