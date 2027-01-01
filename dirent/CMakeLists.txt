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

# No manual pages from here, although three are in the directory. They
# document Doug Gwyn's replacements -- directory(3c), dirent(4) and
# getdents(2) -- and on a tier 1 platform GETDENTS is set, so none of that
# code is compiled and the system's own pages of those names are the true
# ones. Installing ISODE's would put a 1986 page for readdir(3) and for the
# getdents(2) system call where a reader looking up either would find it.
