# dirent/CMakeLists.txt - libdirent.a, ISODE's replacement directory library
#
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Andrew Back <andrew@carrierdetect.com>
#
# Doug Gwyn's 1986 readdir(3) for systems that had no <dirent.h>. On every
# tier 1 platform GETDENTS is set, which empties all but one of these files:
# h/usr.dirent.h includes the system header instead and each source here is
# wrapped in "ifndef GETDENTS". The library is still built, and still empty,
# for the same reason compat/ compiles its X.25 files everywhere.

septet_library(dirent
	SOURCES
		closedir.c getdents.c opendir.c readdir.c rewinddir.c
		seekdir.c telldir.c getcwd.c scandir.c)
