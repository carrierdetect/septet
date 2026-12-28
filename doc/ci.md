# CI topology `[proposed]`

Nothing here is built yet. This is the shape phase 6 should aim at, and the
reasoning for it, so that the reasoning can be argued with before any of it is
wired up.

## The constraint that fixes the shape

There is no GitHub Actions runner for any tier 2 or tier 3 target. GitHub
ships runner binaries for Linux (x64, ARM64, ARM32), macOS and Windows only.
Plan 9, Solaris and NetBSD cannot host one at all.

So a vintage target can never *be* a runner. It can only be something a runner
drives from outside. That is not a workaround -- it is the better arrangement
anyway, because it means a vintage guest needs no CI agent, no toolchain for
one, and no network identity. `tests/cotp_probe.py` was written for exactly
this: an RFC 1006 client that needs no compiler on the machine under test and
no ISODE on the machine running it.

## The split that matters most

The single most important decision is not a network one.

| Tier | What runs it | Triggered by |
| --- | --- | --- |
| 1 — Linux, BSD, cmake | **GitHub-hosted runners** | every push, every PR, forks included |
| 2–3 — vintage guests | self-hosted runner | `schedule`, `workflow_dispatch`, push to `main` |

GitHub's own guidance is "we recommend that you do not use self-hosted runners
with public repositories", and the mechanism is simple: anyone may fork a
public repository and open a pull request that changes its workflow files, and
`pull_request` checks out the merged result and runs it. On a self-hosted
runner that is arbitrary code execution by strangers, on hardware at home.

Putting all fork-reachable work on GitHub-hosted runners removes that path
rather than mitigating it. Approval gates help -- "require approval for all
outside collaborators" should be set regardless -- but an approval only
governs who starts a run. It does nothing once one is approved, and reviewing
a diff for malice is a job nobody should take on weekly.

This split costs nothing. Tier 1 is where per-commit feedback is wanted, and
tier 1 builds on a hosted runner.

## Is a DMZ right?

Segmenting it: yes. Calling it a DMZ: not quite, and the difference changes
the rules you would write.

A DMZ exists to expose inbound services safely. A runner needs **no inbound
access at all** -- it makes an outbound HTTPS connection to GitHub on 443 and
long-polls for work, so no port need ever be forwarded to it. Build a DMZ in
the classical sense and the port-forwarding apparatus is the one part you do
not need.

The exposure runs the other way. The runner is where untrusted or very old
code executes, so the question is not what may reach it but **what it may
reach**. That makes the control an egress-filtered, laterally-isolated
segment: a build VLAN whose rules are mostly about outbound traffic and about
denying it any path to the rest of the house.

    Internet
        │   443 out, allowlisted; nothing in
    ┌───┴──────────────────────────────────────────┐
    │ router / firewall                            │
    └───┬───────────────────────────────┬──────────┘
        │                               │
        │  default deny, both ways      │
        │  (no lateral path at all)     │
    ┌───┴──────────┐            ┌───────┴──────────────────────────┐
    │ house LAN    │            │ build segment (its own VLAN)     │
    │ workstations │            │                                  │
    │ NAS, printer │            │  ┌────────────────────────────┐  │
    │ ...          │            │  │ runner host (Linux x64)    │  │
    └──────────────┘            │  │                            │  │
                                │  │  actions runner            │  │
                                │  │   unprivileged user        │  │
                                │  │   --ephemeral, one job     │  │
                                │  │                            │  │
                                │  │  qemu guests, each on      │  │
                                │  │  user-mode net with        │  │
                                │  │  restrict=on and hostfwd   │  │
                                │  │  bound to 127.0.0.1 only   │  │
                                │  │                            │  │
                                │  │   ┌──────┐ ┌──────┐        │  │
                                │  │   │plan9 │ │netbsd│  ...   │  │
                                │  │   └──────┘ └──────┘        │  │
                                │  └────────────────────────────┘  │
                                └──────────────────────────────────┘

Egress allowlist for the runner host: `github.com`, `api.github.com`,
`*.actions.githubusercontent.com` for the runner's own operation, plus
`*.githubusercontent.com` and whatever distribution mirror the host needs.
GitHub publishes the authoritative set machine-readably at `GET /meta`, under
`actions_inbound`, which is worth tracking rather than copying. Some firewalls
need CNAMEs followed recursively.

The guests need no egress once their images exist, and should be given none.

## Why the guests are not on the VLAN either

Each guest runs under QEMU user-mode networking with `restrict=on`, which
denies it the host network entirely while still honouring `hostfwd`. Its
only reachable face is a port on the runner host's loopback -- the arrangement
the Plan 9 guest already uses, as `hostfwd_add tcp:127.0.0.1:17102-:102`.

The probe then runs on the runner host and connects to `127.0.0.1`. So the
guest has no address on any network, cannot initiate anything, and still gets
fully exercised end to end. This is a second containment layer underneath the
VLAN, and it is free.

## Keeping state from accumulating

A self-hosted runner does not reset between jobs; files, caches and
credentials persist unless something clears them. Two measures:

- **Ephemeral registration.** Register with `--ephemeral` so the runner takes
  one job and deregisters. Pair it with a fresh working copy per job.
- **Golden image plus overlay.** Each guest is a read-only base image with a
  per-run `qcow2` overlay that is discarded afterwards. A vintage guest is
  then never maintained, only reset -- which is the only way a 1992 userland
  stays reproducible for years.

Neither is optional if the repository is ever public and anything
fork-reachable ever lands on this hardware. With the tier split above, nothing
fork-reachable does.

## Secrets

The vintage path should carry none. No deploy keys, no package-registry
tokens, no signing material on the runner host. If something must be
published, a tier 1 job on a hosted runner publishes it. Scheduled workflows
run only from the default branch, which conveniently limits what a scheduled
job can be made to do.

## Nightly, but only after a push

`schedule:` cron plus a guard step that exits early unless a commit landed
since the last run. Two caveats to design around: scheduled workflows run only
from the default branch, and GitHub disables them after 60 days of repository
inactivity, so a quiet patch will silently stop testing itself.

## The guest matrix

| Guest | Emulation | What it would assert | Risk |
| --- | --- | --- | --- |
| Plan 9 4e, i386 | `qemu-system-i386` | tier 3: APE build, `xtsapd` answers a CR | already working by hand, 17102 |
| NetBSD, amd64 | `qemu-system-x86_64`, KVM | tier 2: generic `BSD42` path -- the one phase 4d found broken | low; NetBSD installs cleanly and is fast |
| Solaris x86 2.x | `qemu-system-i386` | tier 2: `SYS5` path, `ar rl`, `lex`/`yacc` | **highest.** 2.x on x86 is particular about disk and CPU settings |
| Solaris SPARC | `qemu-system-sparc` | tier 2 on big-endian | slow; big-endian is the real prize, byte order being untested anywhere else |

NetBSD first. It is the cheapest to stand up, it is fast enough to run per
push if wanted, and it exercises the generic `BSD42` branches that 23 config
headers select and that nothing else here tests -- which is precisely where
phase 4d found a function declared, called, and never defined.

Big-endian SPARC is the most valuable single target after that. Every byte
order assumption in a protocol stack written in 1992 is currently unverified.

## What CI can honestly assert per tier

- **Tier 1**: builds clean, unit tests pass, and -- once the tree installs --
  `xtsapd` answers the probe. Per commit.
- **Tier 2**: builds, and answers the probe. Nightly at most; SPARC weekly.
- **Tier 3**: builds and answers the probe, on a human's say-so. Plan 9 has
  no package manager to keep an image current, so its image is a fixed
  artifact and its results are a fixed point of comparison.

Note what is *not* claimed: no tier runs a conformance suite, and the probe
checks one Connection Request. It is a smoke test with good provenance, not
proof of interoperability.

## Open questions

- Where does the runner host live physically, and does it have KVM? Without
  it, NetBSD and Solaris x86 are slow, and the SPARC guest is slow regardless.
- Is `carrierdetect/septet` public now? The tier split makes it safe either
  way, but it decides how urgent the split is.
- Does a tier 2 guest build the tree itself over SSH, or does the runner
  cross-compile and copy? Building in-guest is the honest test and is what
  these platforms are for.
