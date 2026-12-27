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


struct mapnamelist {
	char *tablename;
	char *nicename;
	struct mapnamelist *next;
};

#define NULLMNLIST (struct mapnamelist *)NULL
#define mapname_alloc()   (struct mapnamelist *)smalloc(sizeof (struct mapnamelist))

void addToAttList(char *str);
void addAttNode(char *tablename, char *nicename);
char * mapAttName(char *tablename);
