"""Name-only demangling of MSVC symbols (enough for labels; no signatures)."""
import re

SPECIAL = {"0": None, "1": None, "2": "operator new", "3": "operator delete", "4": "operator=",
           "_U": "operator new[]", "_V": "operator delete[]", "_G": "`scalar deleting destructor'",
           "_E": "`vector deleting destructor'", "_7": "`vftable'"}


def short_name(sym):
    """'?Method@Class@@QAEXXZ' -> 'Class::Method'; non-MSVC names are returned unchanged."""
    if not sym.startswith("?"):
        return sym.lstrip("_").split("@")[0] if re.match(r"^_\w+@\d+$", sym) else sym
    s = sym[1:]
    special = None
    if s.startswith("?"):
        code = s[1:3] if s[1] == "_" else s[1]
        special, s = code, s[1 + len(code):]
    parts = []
    while s and not s.startswith("@"):
        if s.startswith("?$"):
            end = s.find("@@")
            if end < 0:
                break
            parts.append(s[2:s.index("@", 2)] + "<...>")
            s = s[end + 2:]
            continue
        end = s.find("@")
        if end < 0:
            break
        parts.append(s[:end])
        s = s[end + 1:]
    scope = "::".join(reversed(parts))
    if special is None:
        return scope
    if special == "0":
        return f"{scope}::{parts[0]}" if parts else sym
    if special == "1":
        return f"{scope}::~{parts[0]}" if parts else sym
    name = SPECIAL.get(special, f"operator?{special}")
    return f"{scope}::{name}" if scope else name
