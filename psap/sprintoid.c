/* sprintoid.c - object identifier to string */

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
#include <string.h>
#include "psap.h"

char *sprintoid (OID oid)
{
	int    i;
	unsigned int  *ip;
	char  *bp, *cp;
	static char buffer[BUFSIZ];

	if (oid == NULLOID || oid -> oid_nelem < 1)
		return "";
	bp = buffer;
	for (ip = oid -> oid_elements, i = oid -> oid_nelem, cp = "";
			i-- > 0;
			ip++, cp = ".") {
		sprintf (bp, "%s%u", cp, *ip);
		bp += strlen (bp);
	}
	return buffer;
}
