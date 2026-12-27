/* rtsappturn.c - RTPM: turn please */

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

/* RT-TURN-PLEASE.REQUEST */

int RtPTurnRequest (int sd, int priority, struct RtSAPindication *rti) {
	SBV	    smask;
	int     result;
	struct assocblk   *acb;

	missingP (rti);

	smask = sigioblock ();

	rtsapPsig (acb, sd);

	result = (*acb -> acb_pturnrequest) (acb, priority, rti);

	sigiomask (smask);

	return result;
}
