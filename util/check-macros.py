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

# The compiler's and the C library's own namespace, never ours to declare.
RESERVED = re.compile(r'^_')
KEYWORDS = {'defined', 'sizeof'}

def read(path):
    with open(path, encoding='latin1') as fh:
        return fh.read().splitlines()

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
        dirnames[:] = [d for d in dirnames if d not in ('.git', 'patches', 'doc')]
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

    if defined_out:
        print('config headers defining macros outside the vocabulary:')
        for m in sorted(defined_out):
            print('  %-24s %s' % (m, defined_out[m]))
        print('  -> declare it in h/config.h.in, or stop defining it.')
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
