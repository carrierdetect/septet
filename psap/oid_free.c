/* oid_free.c - free an object identifier */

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
#include <stdlib.h>
#include "psap.h"

void oid_free (OID oid) {
	if (oid == NULLOID)
		return;

	if (oid -> oid_elements)
		free ((char *) oid -> oid_elements);

	free ((char *) oid);
}
