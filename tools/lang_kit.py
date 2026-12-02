#!/usr/bin/env python3
"""Kit for translating the game into a language the disc does not have (the native port runs it as English plus a
text patch, docs/STATUS.md): the English dialogue files (*B.WFM) repeat most texts, so the work is done on the unique
ones.

  lang_kit.py export OUTDIR [--chunks N]     the unique English texts as OUTDIR/chunk_NN.json: a list of
                                             {"id", "where", "copies", "en", "es"} ("es": the improved Spanish
                                             translation of the same entry, for context), in the disc's order; the event
                                             titles (CFNT999B) go to OUTDIR/titles.json
  lang_kit.py check PATCH TRANSLATED.json    TRANSLATED.json: {"id": "text"}.  Checks every text against the first
                                             place it is used with the rules of check_text_patch.py (control codes,
                                             line widths, lines per page, characters), using PATCH's settings
                                             (freeTitles, glyphShift ...).  Prints the problems; exit status 1 if any
  lang_kit.py merge PATCH TRANSLATED.json... writes the texts into PATCH's "edits" (every copy of each text), the rest
                                             of the patch untouched
  lang_kit.py left PATCH                     how many unique texts PATCH does not translate yet
  lang_kit.py lists PATCH [--extra E.json] [--chars JSON] [--left OUT.json]
                                             fills the sub-screen lists' names of PATCH's "menus" (see cmd_lists)

The id of a text is the sha1 of its English text (12 hex digits), so chunks stay valid when the kit changes.
"""
import argparse, hashlib, json, os, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import text_core as C

DATA = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "data")
ES_PATCH = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "patches", "es_mejorada.tombipatch.json")


def tid(text):
    return hashlib.sha1(text.encode("utf-8")).hexdigest()[:12]


def project():
    return C.Project(C.Source(DATA))


def english(proj):
    """[(id, text, [(path, idx), ...])] of the unique English texts, in the disc's order (titles last)"""
    files = sorted(n for n in proj.src.names() if n.upper().endswith("B.WFM"))
    files.sort(key=lambda n: (os.path.basename(n).upper().startswith("CFNT"), n))
    seen, out = {}, []
    for n in files:
        for i in range(proj.count(n)):
            t = proj.original(n, i)
            if t not in seen:
                seen[t] = len(out)
                out.append((tid(t), t, []))
            out[seen[t]][2].append((n, i))
    return out


def is_title(path):
    return os.path.basename(path).upper().startswith("CFNT")


def cmd_export(a):
    proj = project()
    es = json.load(open(ES_PATCH, encoding="utf-8"))["edits"] if os.path.isfile(ES_PATCH) else {}

    def spanish(path, idx):
        s = path[:-5] + "S.WFM"
        if s not in proj.src.files:
            return ""
        return es.get(s, {}).get(str(idx)) or proj.original(s, idx)

    items = [{"id": k, "where": "%s#%d" % uses[0], "copies": len(uses), "en": t, "es": spanish(*uses[0])}
             for k, t, uses in english(proj)]
    os.makedirs(a.out, exist_ok=True)
    titles = [it for it in items if is_title(it["where"].split("#")[0])]
    talk = [it for it in items if not is_title(it["where"].split("#")[0])]
    json.dump(titles, open(os.path.join(a.out, "titles.json"), "w", encoding="utf-8"), ensure_ascii=False, indent=1)
    total = sum(len(it["en"]) for it in talk)
    per, chunk, n, size = total / a.chunks, [], 0, 0
    for it in talk:
        chunk.append(it)
        size += len(it["en"])
        if size >= per and n < a.chunks - 1:
            json.dump(chunk, open(os.path.join(a.out, "chunk_%02d.json" % n), "w", encoding="utf-8"), ensure_ascii=False, indent=1)
            chunk, size, n = [], 0, n + 1
    json.dump(chunk, open(os.path.join(a.out, "chunk_%02d.json" % n), "w", encoding="utf-8"), ensure_ascii=False, indent=1)
    print("%d unique texts (%d chars) in %d chunks, %d titles" % (len(talk), total, n + 1, len(titles)))


def configured(patch_path):
    import check_text_patch as K
    patch = json.load(open(patch_path, encoding="utf-8"))
    proj = project()
    proj.free_titles = bool(patch.get("freeTitles"))
    if patch.get("glyphShift"):
        proj.glyph_shift = {int(h): d for h, d in patch["glyphShift"].items()}
    K.VERB_FIRST = bool(patch.get("verbFirst"))
    return K, proj, patch


def cmd_check(a):
    K, proj, _ = configured(a.patch)
    tr = json.load(open(a.translated, encoding="utf-8"))
    by = {k: (t, uses) for k, t, uses in english(proj)}
    bad = 0
    for k, text in tr.items():
        if k not in by:
            print("%s: no such text" % k)
            bad += 1
            continue
        path, idx = by[k][1][0]
        errs = K.check_entry(proj, path, idx, text)
        if errs:
            bad += 1
            print("%s (%s#%d):" % (k, path, idx))
            for e in errs:
                print("   " + e)
    print("%d texts checked, %d with problems" % (len(tr), bad))
    return 1 if bad else 0


def cmd_merge(a):
    proj = project()
    by = {k: uses for k, t, uses in english(proj)}
    s = open(a.patch, encoding="utf-8").read()
    patch = json.loads(s)
    edits = patch.get("edits") or {}
    n = 0
    for f in a.translated:
        for k, text in json.load(open(f, encoding="utf-8")).items():
            if k not in by:
                print("%s: %s: no such text" % (f, k))
                continue
            n += 1
            for path, idx in by[k]:
                edits.setdefault(path, {})[str(idx)] = text
    # the "edits" object is rewritten as text, the rest of the file stays byte for byte
    a0 = s.index('"edits"')
    b0 = s.index("{", a0)
    depth, i, instr = 0, b0, False
    while True:
        c = s[i]
        if instr:
            if c == "\\":
                i += 1
            elif c == '"':
                instr = False
        elif c == '"':
            instr = True
        elif c == "{":
            depth += 1
        elif c == "}":
            depth -= 1
            if depth == 0:
                break
        i += 1
    body = "{\n" + ",\n".join(
        '  %s: {\n%s\n  }' % (json.dumps(p), ",\n".join('   %s: %s' % (json.dumps(k), json.dumps(v, ensure_ascii=False))
                                                        for k, v in sorted(edits[p].items(), key=lambda kv: int(kv[0]))))
        for p in sorted(edits)) + "\n }"
    open(a.patch, "w", encoding="utf-8").write(s[:b0] + body + s[i + 1:])
    print("%d texts merged, %d entries in %d files" % (n, sum(len(v) for v in edits.values()), len(edits)))


def _menus_span(s):
    """(start, end) of the value of "menus" in the patch text s"""
    a0 = s.index('"menus"')
    b0 = s.index("{", a0)
    depth, i, instr = 0, b0, False
    while True:
        c = s[i]
        if instr:
            if c == "\\":
                i += 1
            elif c == '"':
                instr = False
        elif c == '"':
            instr = True
        elif c == "{":
            depth += 1
        elif c == "}":
            depth -= 1
            if depth == 0:
                return b0, i + 1
        i += 1


def cmd_lists(a):
    """The sub-screen lists' names (SYSTEM/D0SPSUB*.BIN) from what the patch already translates: an event name is its
    title (CFNT999B), an item name the item's own dialogue entry; EXTRA.json gives the others ({"English": "text"})."""
    import subscreen_text as SS
    proj = project()
    s = open(a.patch, encoding="utf-8").read()
    patch = json.loads(s)
    edits = patch["edits"]
    flat = lambda t: re.sub(r"\{NL\}\n?", " ", t).strip()
    titles, items = {}, {}
    for k, t, uses in english(proj):
        p, i = uses[0]
        tr = edits.get(p, {}).get(str(i))
        if tr is None:
            continue
        if is_title(p):
            titles[flat(t)] = flat(tr)
        else:
            m, n = re.fullmatch(r"\{BOX \d+ \d+\}\n(.*)\{NL\}\n", t, re.S), re.fullmatch(r"\{BOX \d+ \d+\}\n(.*)\{NL\}\n", tr, re.S)
            if m and n and "{" not in m.group(1):
                items[m.group(1).strip()] = n.group(1).strip()
    extra = json.load(open(a.extra, encoding="utf-8")) if a.extra else {}
    chars = json.loads(a.chars) if a.chars else {}
    menus = patch.get("menus") or {}
    left = set()
    for f in ("SYSTEM/D0SPSUB.BIN", "SYSTEM/D0SPSUB3.BIN"):       # D0SPSUB2 (memory card screen) keeps its few names in place
        data = proj.src.read_any(f)
        strs = sorted({t for o, t in SS.dump(data)})
        ev = {x: titles[x] for x in strs if x in titles and titles[x] != x}
        it = {x: (extra.get(x) or items.get(x)) for x in strs if (x in extra or x in items) and (extra.get(x) or items.get(x)) != x}
        left |= {x for x in strs if x.strip() and x not in titles and x not in items and x not in extra}
        spec = dict(menus.get(f) or {})
        if chars:
            spec["listChars"] = chars
        if ev and not f.endswith("SUB2.BIN"):
            spec["eventNames"] = ev
        if it:
            spec["itemNames"] = it
        menus[f] = spec
    b0, b1 = _menus_span(s)
    body = "{\n" + ",\n".join("  %s: {\n%s\n  }" % (json.dumps(f), ",\n".join("   %s: %s" % (json.dumps(k), json.dumps(v, ensure_ascii=False)) for k, v in spec.items())) for f, spec in menus.items()) + "\n }"
    open(a.patch, "w", encoding="utf-8").write(s[:b0] + body + s[b1:])
    print("%d list texts without a translation yet" % len(left))
    if a.left:
        json.dump({x: "" for x in sorted(left)}, open(a.left, "w", encoding="utf-8"), ensure_ascii=False, indent=1)


def cmd_left(a):
    proj = project()
    edits = json.load(open(a.patch, encoding="utf-8")).get("edits") or {}
    todo = [(k, uses) for k, t, uses in english(proj) if not all(str(i) in edits.get(p, {}) for p, i in uses)]
    print("%d unique texts left" % len(todo))
    for k, uses in todo[:20]:
        print("  %s %s#%d" % (k, uses[0][0], uses[0][1]))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    e = sub.add_parser("export"); e.add_argument("out"); e.add_argument("--chunks", type=int, default=12)
    c = sub.add_parser("check"); c.add_argument("patch"); c.add_argument("translated")
    m = sub.add_parser("merge"); m.add_argument("patch"); m.add_argument("translated", nargs="+")
    l = sub.add_parser("left"); l.add_argument("patch")
    ls = sub.add_parser("lists"); ls.add_argument("patch"); ls.add_argument("--extra"); ls.add_argument("--chars"); ls.add_argument("--left")
    a = ap.parse_args()
    return {"export": cmd_export, "check": cmd_check, "merge": cmd_merge, "left": cmd_left, "lists": cmd_lists}[a.cmd](a)


if __name__ == "__main__":
    sys.exit(main())
