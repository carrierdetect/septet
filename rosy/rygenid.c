/* rygenid.c - ROSY: generate unique invoke ID */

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

/* generate unique invoke ID */

int	RyGenID (int sd) {
	static int id = 0;
	return (++id);
}
