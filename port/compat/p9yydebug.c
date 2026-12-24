/* p9yydebug.c - int yydebug, for Plan 9's yacc skeleton under APE.
 *
 * Plan 9's generated parser refers to yydebug without defining it, so the
 * link fails with `yydebug: not defined'.  Kept in its own file, not
 * alongside snprint, so that a module which defines its own yydebug pulls
 * in neither: an archive member is only loaded to resolve a symbol that is
 * actually missing, and one holding both would collide.
 *
 * Add p9yydebug.c to compat/Makefile's CFILES and p9yydebug.o to OFILES.
 */

int	yydebug = 0;
