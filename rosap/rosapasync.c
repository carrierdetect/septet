/* rosapasync.c - ROPM: set asynchronous events */

/*
 *				  NOTICE
 *
 *    Acquisition, use, and distribution of this module and related
 *    materials are subject to the restrictions of a license agreement.
 *    Consult the Preface in the User's Manual for the full terms of
 *    this agreement.
 *
 */

/*
 * Based on an TCP-based implementation by George Michaelson of University
 * College London.
 */

#include <stdio.h>
#include <signal.h>
#include "ropkt.h"

/*    define vectors for INDICATION events */

int RoSetIndications (int sd, int (*indication)(int sd, struct RoSAPindication *roi), struct RoSAPindication *roi) {
	SBV	    smask;
	int     result;
	struct assocblk   *acb;

	_iosignals_set = 1;

	smask = sigioblock ();

	rosapPsig (acb, sd);

	if (acb -> acb_apdu || (acb -> acb_flags & ACB_CLOSING)) {
		sigiomask (smask);
		return rosaplose (roi, ROS_WAITING, NULLCP, NULLCP);
	}

	result = (*acb -> acb_rosetindications) (acb, indication, roi);

	sigiomask (smask);

	return result;
}
