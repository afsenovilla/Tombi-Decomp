#!/usr/bin/env python3
"""Changelog of a PC release: the player-facing commits between two refs (local git history).

  python3 tools/release_notes.py PREV_TAG SHA      prints "#### Section" headings with "- subject" lines, oldest first

The lines are grouped by what a player would look for (Nintendo 3DS, Second screen, Android, Widescreen, Translation
and text, Launcher, Cut content and mods, Fixes, Other changes; SECTIONS below); "[skip ci]" tails are removed and
form-only commits ("Readability: ..."), merges and workflow-only lines ("x.yml: ...") are left out.

Only what matters to a player is listed line by line: the commits no section claims ("Other changes") and the
housekeeping ones (MINOR below: rebuilt patches, work in progress, drafts, tests) are not printed, only counted in one
closing line ("Plus N smaller changes and internal work.").  A release with hand-written notes
(notes/releases/X.Y.Z.md, which release.yml prints instead of this list) does not use this script at all.

A commit is listed when it touches something that ships in the PC build: the game / port sources (src/, port/,
port2/, the Android app included: the release ships the APK too), the text patches (patches/), or the PC launcher and
its helpers. Commits that only touch docs, notes, CI or research tools are left out. A commit and the change that undoes it both drop
out: git's "This reverts commit X" line, a subject starting with "Revert", or a subject saying "revert ..." /
"drop the ..." that names the earlier commit's subject. A body line "[skip changelog]" hides a commit.
Also left out: work on the other versions' decomps (subjects starting "JP", "JP demo", "PrePre", "beta", "US": they edit
shared src/ files under #if, nothing the PAL port runs; "README" and "docs" ones too), temporary commits ("TEMP" or "trial" in the subject; a "; TEMP ..." tail is
cut off), and a commit that hides / removes something a later commit of the same release brings back ("... back",
"... again", "restore ..." sharing two words of 5+ letters with it).
"""
import re, subprocess, sys

SHIPS = re.compile(r"^(src/|port/|patches/|port2/|tools/(port_launcher|save_import|prompt_custom|i18n|port_mods|game_library)\.py)")


# Commits that only change the code's form (no behaviour): not news for a player.
FORM_ONLY = re.compile(r"^((Readability|Format|Formatting|Comments?|Rename[sd]?|Tidy)\b[^:]*:|Merge \b|[\w.-]+\.yml:)", re.I)
# The notes' sections, in the order they are printed: the first whose pattern is found in the subject takes it.
SECTIONS = [
    ("Nintendo 3DS", re.compile(r"\b(3DS|n3ds|pica|citro|cia|3dsx)\b", re.I)),
    ("Second screen", re.compile(r"\b(panel|second[- ]screen|bottom screen)\b", re.I)),
    ("Android", re.compile(r"\b(android|apk|thor|odin|wasm2c|arm64)\b", re.I)),
    ("Widescreen", re.compile(r"\b(widescreen|wide|strips?|16:9|21:9|32:9|pop-in|backdrop)\b|\bws_", re.I)),
    ("Translation and text", re.compile(r"\b(translation|spanish|text patch|tpatch|event titles?|dialogue|glyphs?)\b", re.I)),
    ("Launcher", re.compile(r"\blauncher\b", re.I)),
    ("Cut content and mods", re.compile(r"\b(cut[- ]content|mods?|funga|civilization|debug menu)\b", re.I)),
    ("Fixes", re.compile(r"\b(fix(es|ed)?|crash(es|ed)?|freez(e|es)|hang|wrong|broken)\b", re.I)),
]
OTHER_SECTION = "Other changes"
# Housekeeping subjects: counted in the closing line, never listed.
MINOR = re.compile(r"\b(rebuilt|recompiled|compiled with|work in progress|wip|drafts?|test patch|_test\b|tests?:|proof)", re.I)


def section(subject):
    """Section of the notes that a commit belongs to."""
    for name, pat in SECTIONS:
        if pat.search(subject):
            return name
    return OTHER_SECTION


def git(*a):
    """Output of a git command."""
    return subprocess.run(["git", *a], capture_output=True, text=True, check=True).stdout


def main():
    """Writes the release notes from the commits."""
    prev, sha = sys.argv[1], sys.argv[2]
    log = git("log", "--reverse", "--format=%H%x1f%s%x1f%b%x1e", f"{prev}..{sha}")
    commits = []
    for rec in log.split("\x1e"):
        rec = rec.strip("\n")
        if not rec:
            continue
        h, subj, body = (rec.split("\x1f") + ["", ""])[:3]
        files = [f for f in git("show", "--name-only", "--format=", h).splitlines() if f]
        commits.append((h, subj.strip(), body))
        commits[-1] += (files,)
    drop = set()
    by_subj = {s: h for h, s, _, _ in commits}
    for h, s, b, _ in commits:
        if "[skip changelog]" in b:
            drop.add(h)
        m = re.search(r"This reverts commit ([0-9a-f]{7,40})", b)
        q = re.match(r'Revert "(.*)"', s)
        if m or q or re.search(r"\brevert(s|ed)?\b", s, re.I):
            drop.add(h)
            if m:
                drop.update(c for c, *_ in commits if c.startswith(m.group(1)))
            if q:
                drop.update(c for c, cs, *_ in commits if cs == q.group(1) or q.group(1).startswith(cs))
            # "port2 widescreen: revert the mirrored room-end fill": drop the earlier commit with the same scope
            # whose subject shares the reverted words
            words = set(re.findall(r"[a-z]{5,}", s.lower())) - {"revert", "reverts", "reverted", "keep", "change"}
            for c, cs, *_ in commits:
                if c != h and len(words & set(re.findall(r"[a-z]{5,}", cs.lower()))) >= 3 and cs.split(":")[0] == s.split(":")[0]:
                    drop.add(c)
    OTHER = re.compile(r"^(JP|JP demo|PrePre ?8?|beta|US|SLPS|SLPM|PCPX|README|docs)\b[^:]*:", re.I)
    for h, s, b, _ in commits:
        if OTHER.match(s) or re.match(r"^TEMP\b", s) or re.search(r"\btrial\b", s, re.I):
            drop.add(h)
    for i, (h, s, b, _) in enumerate(commits):          # hidden now, back later in the same release: neither happened
        if re.search(r"\b(hide|hides|hidden|remove|removes|removed|drop)\b", s, re.I):
            w = set(re.findall(r"[a-z]{5,}", s.lower()))
            for c, cs, *_ in commits[i + 1:]:
                if re.search(r"\b(back|again|restore[sd]?)\b", cs, re.I) and len(w & set(re.findall(r"[a-z]{5,}", cs.lower()))) >= 2:
                    drop.add(h)
    tidy = lambda t: re.split(r";\s*TEMP\b", t)[0].strip()
    out = [tidy(s) for h, s, b, f in commits if h not in drop and any(SHIPS.match(x) for x in f)]
    out = [re.sub(r"\s*\[skip (ci|changelog)\]", "", s).strip() for s in out]
    out = [s for s in out if not FORM_ONLY.match(s)][-150:]
    if not out:
        print("- (no player-facing changes)")
        return
    groups, small = {}, 0
    for s in out:
        name = section(s)
        if name == OTHER_SECTION or MINOR.search(s):
            small += 1
        else:
            groups.setdefault(name, []).append(s)
    for name in [n for n, _ in SECTIONS]:
        if name in groups:
            print("#### " + name)
            print("\n".join("- " + s for s in groups[name]) + "\n")
    if small:
        print(("Plus %d smaller changes and internal work." if groups else "%d smaller changes and internal work.") % small)


if __name__ == "__main__":
    main()
