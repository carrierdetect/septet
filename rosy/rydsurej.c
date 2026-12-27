/* rydsureject.c - ROSY: reject invocation */

/*
 *				  NOTICE
 *
 *    Acquisition, use, and distribution of this module and related
 *    materials are subject to the restrictions of a license agreement.
 *    Consult the Preface in the User's Manual for the full terms of
 *    this agreement.
 *
 */

#include "rosy.h"

#ifdef __STDC__
#define missingP(p) \
{ \
    if (p == NULL) \
        return rosaplose (roi, ROS_PARAMETER, NULLCP, \
                            "mandatory parameter \"%s\" missing", #p); \
}
#else
#define	missingP(p) \
{ \
    if (p == NULL) \
	return rosaplose (roi, ROS_PARAMETER, NULLCP, \
			    "mandatory parameter \"%s\" missing", "p"); \
}
#endif

/* U-REJECT */

int	RyDsUReject (int sd, int id, int reason, int priority, struct RoSAPindication *roi) {
	int     result;
	struct opsblk *opb;

	missingP (roi);
	if ((opb = findopblk (sd, id, OPB_RESPONDER)) == NULLOPB)
		return rosaplose (roi, ROS_PARAMETER, NULLCP,
						  "invocation %d not in progress on association %d",
						  id, sd);
	if ((result = RoURejectRequest (sd, &id, reason, priority, roi)) != NOTOK)
		freeopblk (opb);
	return result;
}
