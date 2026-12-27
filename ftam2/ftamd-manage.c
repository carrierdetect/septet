/* ftamd-manage.c - FTAM responder -- management */

/*
 *				  NOTICE
 *
 *    Acquisition, use, and distribution of this module and related
 *    materials are subject to the restrictions of a license agreement.
 *    Consult the Preface in the User's Manual for the full terms of
 *    this agreement.
 *
 */


#include <stdio.h>
#include <unistd.h>
#include "ftamsystem.h"

/* MANAGEMENT */

void ftam_managementindication (struct FTAMgroup *ftg) {
	struct FTAMgroup    ftms;
	struct FTAMgroup   *ftm = &ftms;
	struct FTAMindication   ftis;
	struct FTAMindication *fti = &ftis;

	ftam_selection (ftg, ftm);

	if (myfd != NOTOK) {
#ifndef	BRIDGE
		unlock ();
		close (myfd);
#else
		close (myfd);
		ftp_reply ();
#endif
		myfd = NOTOK;
	}

	if (FManageResponse (ftamfd, ftm, fti) == NOTOK)
		ftam_adios (&fti -> fti_abort, "F-MANAGE.RESPONSE");

	FTGFREE (ftg);
}
