/* plan9yydebug.c - int yydebug, for Plan 9's yacc skeleton. */

/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026 Andrew Back <andrew@carrierdetect.com> */

/*
 *
 * Plan 9's generated parser refers to yydebug without defining it, so the
 * link fails with `yydebug: not defined'.  Kept in its own file, not
 * alongside snprint, so that a module which defines its own yydebug pulls
 * in neither: an archive member is only loaded to resolve a symbol that is
 * actually missing, and one holding both would collide.
 */

#ifdef	PLAN9

int	yydebug = 0;

#else

/* C89 forbids an empty translation unit. */
typedef int isode_unused_plan9yydebug;

#endif
