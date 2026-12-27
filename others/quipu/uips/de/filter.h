/* template.c - your comments here */

/*
 *				  NOTICE
 *
 *    Acquisition, use, and distribution of this module and related
 *    materials are subject to the restrictions of a license agreement.
 *    Consult the Preface in the User's Manual for the full terms of
 *    this agreement.
 *
 */


struct s_filter * andfilter(void);
struct s_filter * orfilter(void);
struct s_filter * eqfilter(int matchtype, char *type, char *value);
struct s_filter * subsfilter(int substrtype, char *type, char *value);
struct s_filter * presfilter(char *type);
