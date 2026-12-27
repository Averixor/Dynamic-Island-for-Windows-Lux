# Security Policy

## Supported versions

Only the **latest GitHub Release** of Dynamic Island for Windows Lux is supported for security fixes. Older tags are not patched separately.

## Report a vulnerability

**Do not** open a public issue for an unfixed vulnerability.

1. Preferred: [GitHub Private vulnerability reporting](https://github.com/Averixor/Dynamic-Island-for-Windows-Lux/security/advisories/new) (Security → Advisories → New draft security advisory).
2. If that form is unavailable, email the maintainer through a GitHub Security advisory request on the same repository, or a private channel the maintainer already uses. Do not attach exploit PoCs to a public ticket.

Include: affected version (`project(VERSION)` / the installer File version), OS build, what you did, what happened, and whether you have a fix.

## What to expect

- Acknowledgement when the report is seen.
- A fix or a clear “won’t fix / not a vulnerability” once it has been checked.
- Credit in `RELEASE_NOTES.md` if you want it, after a release that contains the fix.

Please give a reasonable window before public disclosure (90 days is plenty unless the issue is already being exploited).

## Out of scope

- SmartScreen / “Windows protected your PC” on **unsigned** GitHub downloads (see [README.md](README.md) → Code signing). That is missing Authenticode, not an app RCE.
- Third-party sites the app calls (wttr.in, lrclib.net, Wikipedia, …) — report those to the site owner.
- Issues that need a local attacker who already owns the Windows session.
