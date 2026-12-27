/* rtsaputrans.c - RTPM: set uptrans upcall */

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
#include <signal.h>
#include "rtpkt.h"

/*    set uptrans upcall */

int RtSetUpTrans (
	int sd,
	int (*fnx)(int sd, int type, caddr_t addr, struct RtSAPindication *rti),
	struct RtSAPindication *rti
) {
	SBV	    smask;
	struct assocblk   *acb;

	missingP (rti);

	smask = sigioblock ();

	rtsapPsig (acb, sd);

	acb -> acb_uptrans = fnx;

	sigiomask (smask);

	return OK;
}
