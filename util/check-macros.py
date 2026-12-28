#!/usr/bin/env python3
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Andrew Back <andrew@carrierdetect.com>
"""Check that the macro vocabulary stays closed.

h/config.h.in declares every macro answering a platform question.
util/macros.allow lists what may be tested without being declared there.
Anything in neither is a new violation.

Tier 1 tooling: this runs in CI, not on Plan 9 or Solaris. See plan.md.

Usage: python3 util/check-macros.py [tree-root]
Exit 0 if clean, 1 if any violation, 2 if the inputs cannot be read.
"""
import os, re, sys

DEFINE  = re.compile(r'^\s*#\s*define\s+([A-Za-z_][A-Za-z0-9_]*)')
IFDEF   = re.compile(r'^\s*#\s*if(?:n)?def\s+([A-Za-z_][A-Za-z0-9_]*)')
IFLINE  = re.compile(r'^\s*#\s*(?:el)?if\s+(.*)$')
DEFINED = re.compile(r'\bdefined\s*\(?\s*([A-Za-z_][A-Za-z0-9_]*)')
IDENT   = re.compile(r'\b([A-Za-z_][A-Za-z0-9_]*)\b')
CMAKEDEF= re.compile(r'^#cmakedefine\s+([A-Za-z_][A-Za-z0-9_]*)', re.M)
DFLAG   = re.compile(r'-D([A-Za-z_][A-Za-z0-9_]*)')
CMSET   = re.compile(r'^\s*set\s*\(\s*([A-Za-z_][A-Za-z0-9_]*)', re.M | re.I)
CMCALL  = re.compile(r'\b(?:target_compile_definitions|add_compile_definitions'
                     r'|add_definitions)\s*\(', re.I)
CMPROP  = re.compile(r'\bCOMPILE_DEFINITIONS\b\s*"((?:[^"\\]|\\.)*)"')

# cmake's own words inside those calls: scopes, generator-expression heads and
# the like. Not macros, and all upper case, so they have to be named.
CM_WORDS = {'INTERFACE', 'PUBLIC', 'PRIVATE', 'PROPERTIES', 'BEFORE',
            'AFTER', 'CONFIG', 'BUILD_INTERFACE', 'INSTALL_INTERFACE'}

# Variables cmake sets for its own bookkeeping rather than to answer a
# platform question. Everything else SeptetConfigure.cmake sets in upper case
# is meant to reach h/config.h through cmakedefine, and a name the vocabulary
# does not declare is silently dropped there -- the build loses the feature
# and says nothing, which is the failure this check exists to catch.
CM_HOUSEKEEPING = re.compile(r'^(HAVE_|SEPTET_|CMAKE_|CM_|_)|^[a-z]')

# The compiler's and the C library's own namespace, never ours to declare.
RESERVED = re.compile(r'^_')
KEYWORDS = {'defined', 'sizeof'}

def read(path):
    with open(path, encoding='latin1') as fh:
        return fh.read().splitlines()


def prune(dirpath, dirnames, extra=()):
    """Drop directories that are not ISODE source, in place, for os.walk.

    A cmake build tree must go, and by name is the wrong test: it may be
    build/, build-plan9/ or anything else a person picks. CMakeCache.txt
    identifies one wherever it sits. Leaving it in means scanning generated
    code -- bison's yacc.c tests INT_MAX and YYSTYPE, flex's lex.c tests
    YY_NO_INPUT, and cmake's own compiler probe tests XENIX, SDCC and WIN32,
    none of which are questions this tree asks about a platform. The report
    then names twenty macros nobody wrote and buries any real finding.
    """
    keep = []
    for d in dirnames:
        if d in ('.git', 'patches') or d in extra:
            continue
        if os.path.exists(os.path.join(dirpath, d, 'CMakeCache.txt')):
            continue
        keep.append(d)
    dirnames[:] = keep

def cmake_files(root):
    """Every cmake input: the module lists and the modules they include."""
    out = []
    for dirpath, dirnames, filenames in os.walk(root):
        prune(dirpath, dirnames)
        for fn in filenames:
            if fn == 'CMakeLists.txt' or fn.endswith('.cmake'):
                rel = os.path.relpath(os.path.join(dirpath, fn), root)
                out.append(rel.replace(os.sep, '/'))
    return sorted(out)

def cmake_definitions(text):
    """Macro names cmake puts on the compiler's command line.

    The tier 1 equivalent of a -D in config/<platform>.make, and the same
    hole if left unscanned. Two spellings reach the command line and both are
    read here: the target_compile_definitions family, whose arguments are
    macros, and a COMPILE_DEFINITIONS source property, whose value is one
    semicolon-separated string.
    """
    found = set()

    for m in CMCALL.finditer(text):
        i = m.end() - 1                 # the opening paren
        depth, j = 0, i
        while j < len(text):
            if text[j] == '(':
                depth += 1
            elif text[j] == ')':
                depth -= 1
                if depth == 0:
                    break
            j += 1
        items = [x for x in re.split(r'[\s;]+', text[i + 1:j]) if x]
        # target_compile_definitions names its target first. Dropping that
        # argument by position beats filtering it by spelling: a target and
        # a macro can look alike, and guessing which is which is how a real
        # definition gets quietly skipped.
        if m.group(0).lower().startswith('target_') and items:
            items = items[1:]
        for item in items:
            tok = re.match(r'[A-Za-z_][A-Za-z0-9_]*', item.strip('"'))
            if tok:
                found.add(tok.group(0))

    for m in CMPROP.finditer(text):
        for item in m.group(1).strip('"').split(';'):
            tok = re.match(r'[A-Za-z_][A-Za-z0-9_]*', item)
            if tok:
                found.add(tok.group(0))

    return found - CM_WORDS

def scan(lines):
    """Return (defined here, tested here)."""
    defined, tested = set(), set()
    for ln in lines:
        m = DEFINE.match(ln)
        if m:
            defined.add(m.group(1))
        m = IFDEF.match(ln)
        if m:
            tested.add(m.group(1))
        m = IFLINE.match(ln)
        if m:
            expr = m.group(1)
            for hit in DEFINED.finditer(expr):
                tested.add(hit.group(1))
            for hit in IDENT.finditer(DEFINED.sub(' ', expr)):
                tested.add(hit.group(1))
    return defined, tested - KEYWORDS

def main():
    root = sys.argv[1] if len(sys.argv) > 1 else '.'
    try:
        vocab = set(CMAKEDEF.findall('\n'.join(read(os.path.join(root, 'h/config.h.in')))))
        allow = set()
        for ln in read(os.path.join(root, 'util/macros.allow')):
            ln = ln.strip()
            if ln and not ln.startswith('#'):
                allow.add(ln.split()[0])
    except OSError as exc:
        print('cannot read the vocabulary or the allowlist: %s' % exc, file=sys.stderr)
        return 2

    known = vocab | allow | {'_CONFIG_'}
    undeclared = {}   # macro -> first file testing it
    defined_out = {}  # macro -> config header defining it outside the vocabulary

    for dirpath, dirnames, filenames in os.walk(root):
        prune(dirpath, dirnames, extra=('doc',))
        for fn in filenames:
            if not fn.endswith(('.c', '.h')) and not fn.endswith('.h.ucb'):
                continue
            path = os.path.join(dirpath, fn)
            rel = os.path.relpath(path, root)
            if rel.replace(os.sep, '/') == 'h/config.h.in':
                continue
            try:
                lines = read(path)
            except OSError:
                continue
            here, tested = scan(lines)
            for m in tested:
                if m in known or m in here or RESERVED.match(m):
                    continue
                undeclared.setdefault(m, rel)
            # A config header may define only what the vocabulary declares --
            # until a %FIXUPS% marker, after which it may carry the
            # compatibility definitions its platform needs. See h/config.h.in.
            if rel.replace(os.sep, '/').startswith('config/'):
                vocab_part = lines
                for i, ln in enumerate(lines):
                    if '%FIXUPS%' in ln:
                        vocab_part = lines[:i]
                        break
                for m in scan(vocab_part)[0]:
                    if m not in known and not RESERVED.match(m):
                        defined_out.setdefault(m, rel)

    # A make fragment answers the platform too, through -D. Scanning only
    # headers left a hole: a fragment could introduce an undeclared macro and
    # the vocabulary would still report itself closed.
    for fn in sorted(os.listdir(os.path.join(root, 'config'))):
        if not fn.endswith('.make'):
            continue
        rel = 'config/' + fn
        try:
            text = '\n'.join(read(os.path.join(root, 'config', fn)))
        except OSError:
            continue
        for m in DFLAG.findall(text):
            if m not in known and not RESERVED.match(m):
                defined_out.setdefault(m, rel + ' (-D)')

    # Tier 1 reaches the same answers through cmake, so it has the same two
    # holes. A macro put on the command line there is a -D by another name.
    # A variable set for cmakedefine that the vocabulary does not declare is
    # worse than a violation: configure_file drops it silently, so the build
    # loses the feature and still reports success.
    for rel in cmake_files(root):
        try:
            text = '\n'.join(read(os.path.join(root, rel)))
        except OSError:
            continue
        for m in cmake_definitions(text):
            if m not in known and not RESERVED.match(m):
                defined_out.setdefault(m, rel + ' (cmake)')
        if rel == 'cmake/SeptetConfigure.cmake':
            for m in CMSET.findall(text):
                if CM_HOUSEKEEPING.match(m) or m in known:
                    continue
                if not RESERVED.match(m):
                    defined_out.setdefault(m, rel + ' (set)')

    if defined_out:
        print('macros defined outside the vocabulary:')
        for m in sorted(defined_out):
            print('  %-24s %s' % (m, defined_out[m]))
        print('  -> declare it in h/config.h.in if it is a platform')
        print('     question, allowlist it if it is not, or stop defining it.')
    if undeclared:
        if defined_out:
            print()
        print('macros tested but neither declared nor allowlisted:')
        for m in sorted(undeclared):
            print('  %-24s first seen in %s' % (m, undeclared[m]))
        print('  -> add it to h/config.h.in if it is a platform question,')
        print('     or to util/macros.allow with a category if it is not.')

    if undeclared or defined_out:
        return 1
    print('vocabulary closed: %d declared, %d allowlisted.' % (len(vocab), len(allow)))
    return 0

if __name__ == '__main__':
    sys.exit(main())
