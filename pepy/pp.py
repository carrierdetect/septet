--
--				  NOTICE
--
--    Acquisition, use, and distribution of this module and related
--    materials are subject to the restrictions of a license agreement.
--    Consult the Preface in the User's Manual for the full terms of
--    this agreement.
--
--

-- pp.py - generic pretty-printer
PRETTY DEFINITIONS ::=

%{
#include <stdlib.h>
%}

BEGIN

PRINTER print

Printer ::=
    ANY

END

%{

int main (int argc, char **argv, char **envp) {
    exit (PY_pp (argc, argv, envp, print_PRETTY_Printer));
    return 0;
}

%}
