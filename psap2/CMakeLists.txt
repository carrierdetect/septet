# psap2/CMakeLists.txt - libpsap2.a, the presentation service
#
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Andrew Back <andrew@carrierdetect.com>
#
# The first module whose sources are not all in the source tree: PS_tables.c
# and PS-types.h come out of ps.py, which is X.216's presentation protocol in
# ASN.1, compiled by the xpepsy built in pepsy/.

# PEPYPATH, for every target in this directory, as config/<platform>.make
# puts it in OPTIONS. It selects the in-tree spelling of the includes that
# pepsy writes into each generated header: without it they read
# <isode/psap.h>, the installed form, which only resolves after make install.
add_compile_definitions(PEPYPATH)

septet_pepsy(PS INPUT ps.py)

# pepsy is in LINK not because libpsap2.a needs it to be built -- an archive
# needs nothing -- but because everything pepsy generates includes its
# UNIV-types.h, and linking pepsy is what carries the directory holding it.
# ISODE arranges the same thing by copying that header into h/, where every
# module's -I finds it; here it travels along the dependency that is real
# anyway, since the generated tables call pepsy's runtime.

septet_library(psap2
	LINK pepsy psap ssap compat
	SOURCES
		psaprovider.c psap2error.c
		psapexec.c psaprespond.c psapinitiate.c psaptoken.c
		psapactivity.c psapmajor1.c psapmajor2.c psapminor1.c
		psapminor2.c psapresync1.c psapresync2.c psapabort.c
		psapreport.c psaprelease1.c psaprelease2.c psapselect.c
		psaplose.c
		"${CMAKE_CURRENT_BINARY_DIR}/PS_tables.c"
		"${CMAKE_CURRENT_BINARY_DIR}/PS-types.h")

septet_man(libpsap2.3n)
