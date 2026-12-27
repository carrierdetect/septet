/* py_advise.c - standard "advise" routine for pepsy/pepy */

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
#include <stdarg.h>
#include "general.h"
#include "psap.h"

#ifndef	lint
char   PY_pepy[BUFSIZ] = "";

void	PY_advise (char* what, char* fmt, ...) {
	va_list	ap;

	va_start (ap, fmt);

	_asprintf (PY_pepy, what, fmt, ap);

	va_end (ap);
}
#else
/* VARARGS */

void PY_advise (char *what, char *fmt) {
	PY_advise (what, fmt);
}
#endif
