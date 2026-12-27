/* rtsapasync.c - RTPM: set asynchronous events */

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

/*    define vectors for INDICATION events */

int RtSetIndications (
	int sd,
	int (*indication)(int sd, struct RtSAPindication *rti),
	struct RtSAPindication *rti
) {
	SBV	    smask;
	int     result;
	struct assocblk   *acb;

	_iosignals_set = 1;
	smask = sigioblock ();
	rtsapPsig (acb, sd);
	if (acb -> acb_flags & ACB_PLEASE) {
		sigiomask (smask);
		return rtsaplose (rti, RTS_WAITING, NULLCP, NULLCP);
	}
	result = (*acb -> acb_rtsetindications) (acb, indication, rti);
	sigiomask (smask);
	return result;
}
