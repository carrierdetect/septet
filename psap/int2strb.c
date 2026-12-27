/* int2strb.c - integer to string of bits */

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
#include <strings.h>
#include "psap.h"

char *int2strb (int n, int len) {
	int    i;
	static char buffer[sizeof (int) + 1];

	bzero (buffer, sizeof (buffer));
	for (i = 0; i < len; i++)
		if (n & (1 << i)) {
			if (char_bis (&buffer[i / 8],
					  (unsigned) (1 << (7 - (i % 8)))) != 0)
				return NULLCP;
		}

	return buffer;
}
