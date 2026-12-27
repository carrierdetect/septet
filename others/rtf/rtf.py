--
--				  NOTICE
--
--    Acquisition, use, and distribution of this module and related
--    materials are subject to the restrictions of a license agreement.
--    Consult the Preface in the User's Manual for the full terms of
--    this agreement.
--
--

-- rtf.py - RTF definitions
RTF DEFINITIONS ::=

BEGIN

Request ::=
    SEQUENCE {
	user[0]
	    IMPLICIT IA5String,

	password[1]
	    IMPLICIT IA5String,

	file[2]
	    IMPLICIT IA5String
    }

END
