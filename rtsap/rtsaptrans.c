/* rtsaptrans.c - RTPM: transfer */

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

/* RT-TRANSFER.REQUEST */

int RtTransferRequest (int sd, PE data, int secs, struct RtSAPindication *rti) {
	SBV	    smask;
	int     result;
	struct assocblk   *acb;

	missingP (rti);

	smask = sigioblock ();

	rtsapPsig (acb, sd);

	if (data == NULLPE && acb -> acb_downtrans == NULLIFP) {
		sigiomask (smask);
		return rtsaplose (rti, RTS_PARAMETER, NULLCP,
						  "mandatory parameter \"data\" missing");
	}

	result = (*acb -> acb_transferequest)  (acb, data, secs, rti);

	sigiomask (smask);

	return result;
}
