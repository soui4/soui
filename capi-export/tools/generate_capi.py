#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Generate the binary C ABI layer for SOUI (target: soui4_c).

The script parses every interface declaration in SOUI/include/interface and
utilities/include/interface, plus the method fragments they include, and emits:

  SOUI/include/interface/capi/*.h  declarations merged into existing capi headers
  <impl-dir>/<name>-capi.cpp        exported wrappers (extern "C", __cdecl) when --impl-dir is given

The generated layer is meant to be compiled only with a C++ compiler; the
public header is plain C (C89 compatible comments, fixed width integers).
"""

import os
import re
import sys
import collections

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(HERE, "..", ".."))
INC_DIRS = [
    os.path.join(REPO, "SOUI", "include"),
    os.path.join(REPO, "utilities", "include"),
]
OLD_CAPI_DIR = os.path.join(REPO, "SOUI", "include", "interface", "capi")
CAPI_DIR = OLD_CAPI_DIR


def strip_comments(s):
    # Match line comments before block comments so //*** does not open /*.
    return re.sub(r"//[^\n]*|/\*.*?\*/", " ", s, flags=re.S)


def find_include(name, curfile):
    cands = [os.path.join(os.path.dirname(curfile), name)]
    for d in INC_DIRS:
        cands.append(os.path.join(d, name))
    for c in cands:
        if os.path.isfile(c):
            return c
    return None


def expand_body_includes(body, curfile, seen):
    def repl(m):
        name = m.group(1).strip()
        f = find_include(name, curfile)
        if not f or f in seen:
            return " "
        try:
            t = open(f, encoding="utf-8-sig").read()
        except Exception:
            return " "
        seen.add(f)
        return "\n" + expand_body_includes(t, f, seen) + "\n"

    return re.sub(r"^\s*#\s*include\s*[<\"]([^>\"]+)[>\"]", repl, body, flags=re.M)


def split_top(s, sep=","):
    parts, depth, cur = [], 0, []
    for ch in s:
        if ch in "([<{":
            depth += 1
        elif ch in ")]>}":
            depth -= 1
        if ch == sep and depth == 0:
            parts.append("".join(cur).strip())
            cur = []
        else:
            cur.append(ch)
    if "".join(cur).strip():
        parts.append("".join(cur).strip())
    return parts


def parse_param(p):
    p = p.strip()
    # inline function pointer parameter: void (CALLBACK *lpfnTimer)(HWND, ...)
    fm = re.match(r"^(.*?)\(\s*(CALLBACK|WINAPI)?\s*\*\s*([A-Za-z_]\w*)\s*\)\s*(\(.*\))\s*$", p, re.S)
    if fm:
        return {
            "type": "FUNPTR",
            "name": fm.group(3),
            "array": "",
            "is_ptr": True,
            "funptr": p,
            "conv": fm.group(2) or "",
        }
    p = re.sub(r"^(THIS_|CTHIS_|THIS|CTHIS)\b\s*", "", p)
    p = re.sub(r"\bDEF_VAL\s*\(.*$", "", p).strip()
    p = re.sub(r"\s*=.*$", "", p).strip()
    if not p or p == "void":
        return None
    am = re.match(r"^(.*?)([A-Za-z_]\w*)\s*((?:\[[^\]]*\])+)\s*$", p)
    if am:
        arr = am.group(3)
        return {
            "type": re.sub(r"\s+", " ", am.group(1).strip()),
            "name": am.group(2),
            "array": arr,
            "is_ptr": True,
        }
    pm = re.match(r"^(.*?)([A-Za-z_]\w*)$", p, re.S)
    if not pm:
        raise ValueError(p)
    ptype, pname = pm.group(1).strip(), pm.group(2)
    if not ptype:
        ptype, pname = pname, ""
    ptype = re.sub(r"\s+", " ", ptype)
    return {
        "type": ptype,
        "name": pname,
        "array": "",
        "is_ptr": "*" in ptype or "&" in ptype or "[" in ptype,
    }


def parse_interfaces():
    ifaces = {}
    files_with_ifaces = []
    allfiles = []
    for d in INC_DIRS:
        root = os.path.join(d, "interface")
        if not os.path.isdir(root):
            continue
        for fn in sorted(os.listdir(root)):
            if fn.endswith(".h"):
                allfiles.append(os.path.join(root, fn))
    for fp in allfiles:
        try:
            raw = open(fp, encoding="utf-8-sig").read()
        except Exception:
            continue
        if "DECLARE_INTERFACE" not in raw:
            continue
        files_with_ifaces.append(os.path.basename(fp))
        text = strip_comments(raw)
        for m in re.finditer(r"DECLARE_INTERFACE_?\s*\(\s*([A-Za-z_]\w*)\s*(?:,\s*([A-Za-z_]\w*)\s*)?\)\s*\{", text):
            name, base = m.group(1), m.group(2)
            i, depth = m.end(), 1
            while i < len(text) and depth:
                if text[i] == "{":
                    depth += 1
                elif text[i] == "}":
                    depth -= 1
                i += 1
            body = text[m.end():i - 1]
            body = expand_body_includes(body, fp, {fp})
            body = strip_comments(body)
            methods = {}
            for mm in re.finditer(r"STDMETHOD(_?)\s*\(([^)]*)\)\s*\((.*?)\)\s*(?:[A-Za-z_]+\s*)*PURE\s*;", body, re.S):
                head = mm.group(2)
                if mm.group(1) == "_":
                    if "," not in head:
                        raise ValueError("bad STDMETHOD_ head in %s::%s: %s" % (fp, name, head))
                    ret, mname = [x.strip() for x in head.rsplit(",", 1)]
                else:
                    ret, mname = "HRESULT", head.strip()
                mname = re.sub(r"\s+", " ", mname).strip()
                ret = re.sub(r"\s+", " ", ret).strip()
                params = []
                for p in split_top(mm.group(3)):
                    pp = parse_param(p)
                    if pp:
                        params.append(pp)
                if mname in methods:
                    raise ValueError("duplicate method %s in %s" % (mname, name))
                ifaces.setdefault(name, {"file": os.path.basename(fp), "base": base, "methods": []})
                ifaces[name]["methods"].append({"name": mname, "ret": ret, "params": params})
    # callbacks
    typedef_re = re.compile(
        r"typedef\s+([^;()]+?)\s*\(\s*(?:CALLBACK|WINAPI|__cdecl)?\s*\*\s*([A-Za-z_]\w*)\s*\)\s*\(([^;]*)\)\s*;"
    )
    callbacks = {}
    for d in INC_DIRS:
        root = os.path.join(d, "interface")
        if not os.path.isdir(root):
            continue
        for fn in sorted(os.listdir(root)):
            if not fn.endswith(".h"):
                continue
            raw = strip_comments(open(os.path.join(root, fn), encoding="utf-8-sig").read())
            for m in typedef_re.finditer(raw):
                callbacks[m.group(2)] = {
                    "ret": re.sub(r"\s+", " ", m.group(1).strip()),
                    "params": re.sub(r"\s+", " ", m.group(3).strip()),
                    "file": fn,
                }
    return ifaces, callbacks, files_with_ifaces


# ---------------------------------------------------------------------------
# Type mapping
# ---------------------------------------------------------------------------

SCALARS = {
    "BOOL": ("soui_bool", "BOOL"),
    "bool": ("soui_bool", "bool"),
    "int": ("soui_int32", "int"),
    "int32_t": ("soui_int32", "int32_t"),
    "long": ("soui_int32", "long"),
    "LONG": ("soui_int32", "LONG"),
    "unsigned int": ("soui_uint32", "unsigned int"),
    "unsigned long": ("soui_uint32", "unsigned long"),
    "uint32_t": ("soui_uint32", "uint32_t"),
    "UINT": ("soui_uint32", "UINT"),
    "DWORD": ("soui_uint32", "DWORD"),
    "ULONG": ("soui_uint32", "ULONG"),
    "COLORREF": ("soui_uint32", "COLORREF"),
    "HRESULT": ("soui_result", "HRESULT"),
    "WORD": ("soui_uint16", "WORD"),
    "uint16_t": ("soui_uint16", "uint16_t"),
    "USHORT": ("soui_uint16", "USHORT"),
    "short": ("soui_int16", "short"),
    "SHORT": ("soui_int16", "SHORT"),
    "BYTE": ("soui_uint8", "BYTE"),
    "uint8_t": ("soui_uint8", "uint8_t"),
    "unsigned char": ("soui_uint8", "unsigned char"),
    "char": ("char", "char"),
    "signed char": ("soui_int8", "signed char"),
    "float": ("float", "float"),
    "double": ("double", "double"),
    "int64_t": ("soui_int64", "int64_t"),
    "uint64_t": ("soui_uint64", "uint64_t"),
    "size_t": ("soui_size_t", "size_t"),
    "tid_t": ("soui_uint32", "tid_t"),
    "WPARAM": ("soui_uintptr", "WPARAM"),
    "LPARAM": ("soui_intptr", "LPARAM"),
    "LRESULT": ("soui_intptr", "LRESULT"),
    "ULONG_PTR": ("soui_uintptr", "ULONG_PTR"),
    "UINT_PTR": ("soui_uintptr", "UINT_PTR"),
    "LONG_PTR": ("soui_intptr", "LONG_PTR"),
    "INT_PTR": ("soui_intptr", "INT_PTR"),
    "SWND": ("soui_swnd", "SWND"),
    "HSTREEITEM": ("soui_hstreeitem", "HSTREEITEM"),
    "wchar_t": ("soui_wchar", "wchar_t"),
    "TCHAR": ("soui_wchar", "TCHAR"),
    "ATOM": ("soui_uint16", "ATOM"),
    "VOID": ("void", "VOID"),
}

HANDLE_TYPES = {
    "HWND": ("soui_hwnd", "HWND"),
    "HDC": ("soui_hdc", "HDC"),
    "HBITMAP": ("soui_hbitmap", "HBITMAP"),
    "HICON": ("soui_hicon", "HICON"),
    "HCURSOR": ("soui_hcursor", "HCURSOR"),
    "HMENU": ("soui_hmenu", "HMENU"),
    "HRGN": ("soui_hrgn", "HRGN"),
    "HMODULE": ("soui_hmodule", "HMODULE"),
    "HINSTANCE": ("soui_hinstance", "HINSTANCE"),
}

# pointer typedefs to scalar types (base name, public scalar, original typedef)
PTR_SCALAR_ALIASES = {
    "LPINT": ("soui_int32", "LPINT"),
    "LPBYTE": ("soui_uint8", "LPBYTE"),
    "LPWORD": ("soui_uint16", "LPWORD"),
    "LPDWORD": ("soui_uint32", "LPDWORD"),
    "LPLONG": ("soui_int32", "LPLONG"),
    "LPBOOL": ("soui_bool", "LPBOOL"),
    "LPSIZE": ("soui_size", "LPSIZE"),
}

VALUE_STRUCTS = {
    "POINT": ("soui_point", "to_point", "from_point"),
    "RECT": ("soui_rect", "to_rect", "from_rect"),
    "SIZE": ("soui_size", "to_size", "from_size"),
    "fPoint": ("soui_fpoint", "to_fpoint", "from_fpoint"),
    "MSG": ("soui_msg", "to_msg", "from_msg"),
    "GUID": ("soui_guid", "to_guid_val", "from_guid"),
    "SCROLLINFO": ("soui_scrollinfo", "to_scrollinfo", "from_scrollinfo"),
    "SvrOption": ("soui_svr_option", "to_svr_option", "from_svr_option"),
    "SvrPingCfg": ("soui_svr_ping_cfg", "to_svr_ping_cfg", "from_svr_ping_cfg"),
    "ClientOption": ("soui_client_option", "to_client_option", "from_client_option"),
}

# pointer typedef aliases to known structs: base -> (public base type, const?)
PTR_STRUCT_ALIASES = {
    "LPCRECT": ("soui_rect", True),
    "LPRECT": ("soui_rect", False),
    "LPPOINT": ("soui_point", False),
    "LPMSG": ("soui_msg", False),
}

DIRECT_CALLBACKS = {
    "FunAttrHandler": "soui_fun_attr_handler",
    "FunCallback": "soui_fun_callback",
    "FunCrateTaskLoop": "soui_fun_crate_task_loop",
    "FunMsgHandler": "soui_fun_msg_handler",
    "FunRunOnUI": "soui_fun_run_on_ui",
    "FunSwndProc": "soui_fun_swnd_proc",
    "FunTreeSortCallback": "soui_fun_tree_sort_callback",
    "PFN_ScriptNativeCall": "soui_pfn_script_native_call",
    "WsLogCallback": "soui_ws_log_callback",
}

OPAQUE_CALLBACKS = {
    "FunCreateObject",
    "EnumResCallback",
    "EnumFileCallback",
    "FunEnumConnection",
}

RESERVED_PARAM_NAMES = {
    "auto", "break", "case", "char", "const", "continue", "default", "do",
    "double", "else", "enum", "extern", "float", "for", "goto", "if",
    "inline", "int", "long", "register", "restrict", "return", "short",
    "signed", "sizeof", "static", "struct", "switch", "typedef", "union",
    "unsigned", "void", "volatile", "while", "bool", "true", "false", "class",
    "delete", "new", "private", "protected", "public", "template", "this",
    "throw", "try", "catch", "namespace", "using", "virtual", "friend",
    "operator", "explicit", "mutable", "export", "asm", "self", "This",
}


def canon_type(t):
    t = re.sub(r"\s+", " ", t.strip())
    t = re.sub(r"\s*\*\s*", "*", t)
    t = re.sub(r"\s+", " ", t)
    return t


def split_type(t):
    """Return (const, base, stars, ref)."""
    s = canon_type(t)
    ref = False
    if s.endswith("&"):
        ref = True
        s = s[:-1].strip()
    stars = 0
    while s.endswith("*"):
        stars += 1
        s = s[:-1].strip()
    const = False
    if s.startswith("const "):
        const = True
        s = s[len("const "):].strip()
    return const, s, stars, ref


def pub_ptr(base, stars, const=False):
    if stars <= 0:
        return ("const " + base) if const else base
    s = base + " " + ("*" * stars)
    if const:
        s = "const " + s
    return s


class Mapper:
    def __init__(self, ifaces, callbacks):
        self.ifaces = ifaces
        self.callbacks = callbacks
        self.extra_handles = set()
        self.enum_aliases = set()
        self.unmapped = []
        # names that look like interfaces but are not parsed
        self.known_non_iface = set(SCALARS) | set(HANDLE_TYPES) | set(VALUE_STRUCTS) | set(PTR_STRUCT_ALIASES)
        self.enum_aliases.add("SObjectType")

    def is_iface(self, base):
        if base in self.ifaces:
            return True
        if base in ("IUnknown",):
            self.extra_handles.add(base)
            return True
        if re.match(r"^I[A-Z][A-Za-z0-9_]*$", base) and base not in self.known_non_iface:
            self.extra_handles.add(base)
            return True
        return False

    def classify_main(self, base, const, stars, ref, is_return):
        """Classify a non-string, non-special type."""
        # interface pointer
        if self.is_iface(base):
            if stars == 0 and not ref:
                # an interface by value does not appear in SOUI; treat as opaque pointer
                stars = 1
            return {
                "kind": "iface",
                "pub_type": pub_ptr("soui_" + base, stars, const),
                "cast_type": pub_ptr(base, stars, const),
            }
        # callbacks
        if base in DIRECT_CALLBACKS:
            return {"kind": "callback_direct", "pub_type": DIRECT_CALLBACKS[base], "orig": base}
        if base in OPAQUE_CALLBACKS:
            return {"kind": "callback_opaque", "pub_type": "void *", "orig": base}
        # known handles
        if base in HANDLE_TYPES:
            pub, orig = HANDLE_TYPES[base]
            return {"kind": "handle", "pub_type": pub, "orig": base}
        # pointer-to-scalar typedef aliases
        if base in PTR_SCALAR_ALIASES:
            pub, orig = PTR_SCALAR_ALIASES[base]
            if base == "LPBYTE" and const:
                return {"kind": "ptr_scalar", "pub_type": "const " + pub + " *", "cast_type": orig}
            return {"kind": "ptr_scalar", "pub_type": pub + " *", "cast_type": orig}
        if base in PTR_STRUCT_ALIASES:
            pub, alc = PTR_STRUCT_ALIASES[base]
            c = const or alc
            return {"kind": "struct_ptr", "pub_type": pub_ptr(pub, 1, c), "cast_type": base}
        # known value structs
        if base in VALUE_STRUCTS:
            pub, to_fn, from_fn = VALUE_STRUCTS[base]
            if stars == 0:
                return {"kind": "struct_value", "pub_type": pub, "orig": base, "to": to_fn, "from": from_fn}
            return {"kind": "struct_ptr", "pub_type": pub_ptr(pub, stars, const), "cast_type": pub_ptr(base, stars, const)}
        # LPVOID / LPCVOID / void
        if base in ("LPVOID", "void", "VOID"):
            if base == "LPVOID":
                if stars == 0:
                    return {"kind": "void_ptr", "pub_type": ("const " if const else "") + "void *", "cast_type": "LPVOID"}
                return {"kind": "void_ptr", "pub_type": pub_ptr("void", stars, const), "cast_type": pub_ptr("void", stars, const)}
            if stars == 0:
                return {"kind": "void", "pub_type": "void", "cast_type": "void"}
            return {"kind": "void_ptr", "pub_type": pub_ptr("void", stars, const), "cast_type": pub_ptr("void", stars, const)}
        if base == "LPBYTE":
            # handled above; here const LPBYTE goes through PTR_SCALAR_ALIASES already
            pass
        # scalars
        if base in SCALARS:
            pub, orig = SCALARS[base]
            if stars == 0:
                return {"kind": "scalar", "pub_type": pub, "cast_type": orig}
            return {"kind": "ptr_scalar", "pub_type": pub_ptr(pub, stars, const), "cast_type": pub_ptr(orig, stars, const)}
        # FILE *
        if base == "FILE":
            if stars >= 1:
                return {"kind": "handle", "pub_type": "soui_file", "orig": "FILE *"}
        # unknown pointer -> void* / void**
        if stars >= 1:
            return {"kind": "unknown_ptr", "pub_type": pub_ptr("void", stars, const), "cast_type": pub_ptr(base, stars, const)}
        # unknown scalar: enum alias
        self.enum_aliases.add(base)
        return {"kind": "enum", "pub_type": "soui_" + base, "cast_type": base}

    def classify_param(self, p, next_params, idx):
        t = p["type"]
        name = p["name"]
        arr = p.get("array", "")
        if t == "FUNPTR":
            return {
                "kind": "funptr_timer",
                "pub_type": "soui_timer_proc",
                "cast_type": "TIMERPROC",
                "name": name,
            }
        if t == "REFGUID":
            return {"kind": "ref_guid", "pub_type": "const soui_guid *", "cast_type": "GUID", "name": name}
        if t == "REFIID":
            return {"kind": "ref_guid", "pub_type": "const soui_guid *", "cast_type": "IID", "name": name}
        if t == "unsigned int &":
            return {"kind": "ref_scalar", "pub_type": "soui_uint32 *", "cast_type": "unsigned int", "name": name}
        if t == "uint16_t &":
            return {"kind": "ref_scalar", "pub_type": "soui_uint16 *", "cast_type": "uint16_t", "name": name}
        if t == "BSTR *":
            return {"kind": "bstr_out", "pub_type": "void **", "cast_type": "BSTR *", "name": name}
        if t == "BSTR":
            return {"kind": "bstr_param", "pub_type": "const char *", "name": name}
        if t == "const LPCWSTR *":
            return {"kind": "wstr_array", "pub_type": "const char *const *", "name": name}
        if t in ("LPCWSTR", "const wchar_t *", "const wchar_t*"):
            return {"kind": "wstr_param", "pub_type": "const char *", "orig": "LPCWSTR", "name": name}
        if t == "LPCTSTR":
            return {"kind": "tstr_param", "pub_type": "const char *", "orig": "LPCTSTR", "name": name}
        if t in ("LPCSTR", "const char *", "const char*"):
            return {"kind": "conststr", "pub_type": "const char *", "name": name}
        if t in ("char *", "char*"):
            return {"kind": "charptr", "pub_type": "char *", "name": name}
        if t in ("wchar_t *", "wchar_t*", "TCHAR *", "LPTSTR", "LPWSTR"):
            # wide output buffer with a following capacity int parameter
            if arr:
                if "][" in arr:
                    return {"kind": "wstr_array2d", "pub_type": "void *", "name": name, "cast_type": "%s (*)%s" % (t, arr[2:] if arr.startswith("[]") else arr)}
                # fixed array handled as wide output buffer with an extra cap param
                return {"kind": "wstr_buf_array", "pub_type": "char *", "name": name, "wide": ("TCHAR" in t) or ("LPTSTR" in t)}
            nxt = next_params[idx + 1] if idx + 1 < len(next_params) else None
            ok_next = nxt is not None and split_type(nxt["type"])[1] in ("int", "UINT", "uint32_t", "size_t")
            if ok_next:
                return {"kind": "wstr_buf_count", "pub_type": "char *", "name": name,
                        "wide": ("TCHAR" in t) or ("LPTSTR" in t), "count_name": nxt["name"]}
            return {"kind": "wstr_buf_array", "pub_type": "char *", "name": name, "wide": ("TCHAR" in t) or ("LPTSTR" in t)}
        if arr and t in ("wchar_t", "TCHAR"):
            if "][" in arr:
                return {"kind": "wstr_array2d", "pub_type": "void *", "name": name, "cast_type": "%s (*)%s" % (t, arr[2:] if arr.startswith("[]") else arr)}
            return {"kind": "wstr_buf_array", "pub_type": "char *", "name": name, "wide": (t == "TCHAR")}
        # generic arrays
        if arr:
            const, base, stars, ref = split_type(t)
            stars += 1  # decay array to pointer
            # classify as pointer to element
            sub = self.classify_main(base, const, stars, False, False)
            cast_t = canon_type(t)
            if not cast_t.endswith("*"):
                cast_t = cast_t + "*"
            else:
                cast_t = cast_t + "*"
            if sub["kind"] in ("wstr_param", "tstr_param"):
                return {"kind": "wstr_param", "pub_type": "const char *", "orig": "LPCWSTR", "name": name}
            if sub["kind"] in ("void",):
                sub = {"kind": "void_ptr", "pub_type": "", "cast_type": ""}
            return dict(sub, name=name, cast_type=cast_t)
        const, base, stars, ref = split_type(t)
        sub = self.classify_main(base, const, stars, ref, False)
        sub["name"] = name
        return sub

    def classify_return(self, t):
        if t == "void":
            return {"kind": "void", "pub_type": "void"}
        if t in ("BSTR",):
            return {"kind": "wstr_ret", "pub_type": "const char *"}
        if t in ("LPCWSTR", "const wchar_t *", "const wchar_t*", "wchar_t *", "wchar_t*", "LPWSTR"):
            return {"kind": "wstr_ret", "pub_type": "const char *"}
        if t == "LPCTSTR":
            return {"kind": "tstr_ret", "pub_type": "const char *"}
        if t in ("LPCSTR", "const char *", "const char*"):
            return {"kind": "conststr", "pub_type": "const char *"}
        if t in ("char *", "char*"):
            return {"kind": "charptr", "pub_type": "char *"}
        const, base, stars, ref = split_type(t)
        if base == "GUID" and stars == 0:
            return {"kind": "struct_value", "pub_type": "soui_guid", "orig": "GUID", "from": "from_guid"}
        if base in VALUE_STRUCTS and stars == 0:
            pub, to_fn, from_fn = VALUE_STRUCTS[base]
            return {"kind": "struct_value", "pub_type": pub, "orig": base, "from": from_fn}
        if base in ("LPVOID", "void", "VOID"):
            if base == "LPVOID":
                return {"kind": "void_ptr", "pub_type": ("const " if const else "") + "void *", "cast_type": "LPVOID"}
            if stars == 0:
                return {"kind": "void", "pub_type": "void"}
            return {"kind": "void_ptr", "pub_type": pub_ptr("void", stars, const), "cast_type": pub_ptr("void", stars, const)}
        if base in ("FILE",) and stars >= 1:
            return {"kind": "handle", "pub_type": "soui_file", "orig": "FILE *"}
        sub = self.classify_main(base, const, stars, ref, True)
        return sub


def make_wrapper(iface, method, params, mapper):
    """Return (public_decl, body_lines) for one method."""
    mname = method["name"]
    orig_ret = method["ret"]
    ret_info = mapper.classify_return(orig_ret)
    pub_ret = ret_info["pub_type"]

    # sanitize parameter names
    used_names = {"self"}
    renamed = []
    for idx, p in enumerate(params):
        p = dict(p)
        nm = p.get("name", "")
        if not nm or not re.match(r"^[A-Za-z_][A-Za-z0-9_]*$", nm):
            nm = "arg%d" % idx
        if nm in RESERVED_PARAM_NAMES:
            nm = nm + "_"
        base_nm = nm
        k = 1
        while nm in used_names:
            nm = base_nm + "_%d" % k
            k += 1
        used_names.add(nm)
        p["name"] = nm
        renamed.append(p)

    param_decls = ["soui_%s *self" % iface]
    extra_decls = []
    pre_lines = []
    post_lines = []
    call_args = []

    special_infoxml = (iface == "IApplication" and mname == "InitXmlNamedID")
    call_args_pre = []
    # map each original param
    infos = []
    for i, p in enumerate(renamed):
        # Special-case InitXmlNamedID pNames array
        if special_infoxml and p["type"] == "const LPCWSTR *":
            infos.append({"kind": "wstr_array", "pub_type": "const char *const *", "name": p["name"], "sp": True, "_p": p})
            continue
        if special_infoxml and p["type"] == "const int *":
            infos.append({"kind": "ptr_scalar", "pub_type": "const soui_int32 *", "cast_type": "const int *", "name": p["name"], "_p": p})
            continue
        info = mapper.classify_param(p, renamed, i)
        info["_p"] = p
        infos.append(info)
        kind = info["kind"]
        pub_t = info["pub_type"]
        nm = p["name"]
        if kind == "wstr_buf_array":
            param_decls.append("%s %s" % (pub_t, nm))
            cap_name = nm + "_cap"
            extra_decls.append("soui_uint32 %s" % cap_name)
            info["cap_name"] = cap_name
        elif kind == "wstr_buf_count":
            param_decls.append("%s %s" % (pub_t, nm))
        else:
            param_decls.append("%s %s" % (pub_t, nm) if not pub_t.endswith("*") else "%s%s" % (pub_t, nm) if False else "%s %s" % (pub_t, nm))

    # Build parameter declarations with clean formatting
    decls = []
    for i, info in enumerate(infos):
        p = info["_p"] if "_p" in info else None
        if p is None:
            # special
            if special_infoxml and info.get("sp"):
                decls.append("const char *const *%s" % info["name"])
            else:
                decls.append("%s %s" % (info["pub_type"], info["name"]))
            continue
        nm = p["name"]
        if info.get("sp"):
            decls.append("const char *const *%s" % nm)
        else:
            decls.append("%s %s" % (info["pub_type"], nm))
    # append cap params right after their buffer param
    final_param_decls = ["soui_%s *self" % iface]
    for i, info in enumerate(infos):
        p = info.get("_p")
        nm = info["name"]
        if info.get("sp") or p is None:
            if special_infoxml and info.get("sp"):
                final_param_decls.append("const char *const *%s" % nm)
            else:
                final_param_decls.append("%s %s" % (info["pub_type"], nm))
            continue
        if info["kind"] == "wstr_buf_array":
            final_param_decls.append("%s %s" % (info["pub_type"], nm))
            final_param_decls.append("soui_uint32 %s" % info["cap_name"])
        else:
            final_param_decls.append("%s %s" % (info["pub_type"], nm))

    # Build conversions
    arg_exprs = []
    if special_infoxml:
        # build preamble for pNames conversion
        pnames_nm = None
        ncount_nm = None
        for info in infos:
            if info.get("sp"):
                pnames_nm = info["name"]
        for p in renamed:
            if p["type"] == "int":
                ncount_nm = p["name"]
        pre_lines.append("std::vector<SStringW> _soui_names_w;")
        pre_lines.append("std::vector<const wchar_t *> _soui_names_ptr;")
        if pnames_nm and ncount_nm:
            pre_lines.append("if (%s && %s > 0) {" % (pnames_nm, ncount_nm))
            pre_lines.append("    _soui_names_w.reserve((size_t)%s);" % ncount_nm)
            pre_lines.append("    for (int _i = 0; _i < (int)(%s); ++_i) _soui_names_w.push_back(soui_capi::to_w(%s[_i]));" % (ncount_nm, pnames_nm))
            pre_lines.append("    _soui_names_ptr.reserve((size_t)%s);" % ncount_nm)
            pre_lines.append("    for (int _i = 0; _i < (int)(%s); ++_i) _soui_names_ptr.push_back(_soui_names_w[(size_t)_i].c_str());" % ncount_nm)
            pre_lines.append("}")

    for idx, info in enumerate(infos):
        p = info.get("_p")
        if p is None:
            continue
        nm = info["name"]
        kind = info["kind"]
        if special_infoxml and kind == "wstr_array":
            arg_exprs.append("(_soui_names_ptr.empty() ? NULL : (const LPCWSTR *)&_soui_names_ptr[0])")
            continue
        if kind in ("scalar", "enum", "ptr_scalar", "ptr_scalar", "handle", "iface", "struct_ptr", "void_ptr", "conststr", "charptr"):
            if kind == "conststr" or kind == "charptr":
                arg_exprs.append(nm)
            elif kind == "enum":
                arg_exprs.append("(%s)%s" % (info["cast_type"], nm))
            elif kind == "scalar":
                if info["cast_type"] == info["pub_type"]:
                    arg_exprs.append(nm)
                else:
                    arg_exprs.append("(%s)%s" % (info["cast_type"], nm))
            elif kind == "struct_ptr":
                arg_exprs.append("(%s)%s" % (info["cast_type"], nm))
            elif kind == "iface":
                arg_exprs.append("(%s)%s" % (info["cast_type"], nm))
            elif kind == "handle":
                ct = info.get("cast_type") or info.get("orig")
                if p["type"].strip().startswith("const "):
                    ct = "const " + ct if not ct.startswith("const ") else ct
                arg_exprs.append("(%s)%s" % (ct, nm))
            elif kind == "ptr_scalar":
                arg_exprs.append("(%s)%s" % (info["cast_type"], nm))
            elif kind == "void_ptr":
                if info["cast_type"] == info["pub_type"]:
                    arg_exprs.append(nm)
                else:
                    arg_exprs.append("(%s)%s" % (info["cast_type"], nm))
        elif kind == "struct_value":
            lname = "_soui_v%d" % idx
            pre_lines.append("%s %s = soui_capi::%s(%s);" % (info["orig"], lname, info["to"], nm))
            arg_exprs.append(lname)
        elif kind == "ref_guid":
            lname = "_soui_guid%d" % idx
            pre_lines.append("GUID %s = soui_capi::to_guid(%s);" % (lname, nm))
            arg_exprs.append(lname)
        elif kind == "ref_scalar":
            arg_exprs.append("(*((%s *)%s))" % (info["cast_type"], nm))
        elif kind == "funptr_timer":
            arg_exprs.append("(%s)%s" % (info.get("cast_type", "TIMERPROC"), nm))
        elif kind == "callback_direct":
            arg_exprs.append("(%s)%s" % (info["orig"], nm))
        elif kind == "callback_opaque":
            arg_exprs.append("(%s)%s" % (info["orig"], nm))
        elif kind == "wstr_param":
            lname = "_soui_w%d" % idx
            pre_lines.append("SStringW %s = soui_capi::to_w(%s);" % (lname, nm))
            arg_exprs.append("%s.c_str()" % lname)
        elif kind == "tstr_param":
            lname = "_soui_t%d" % idx
            pre_lines.append("SStringT %s = soui_capi::to_t(%s);" % (lname, nm))
            arg_exprs.append("%s.c_str()" % lname)
        elif kind == "bstr_param":
            lname = "_soui_bstr%d" % idx
            pre_lines.append("BSTR %s = soui_capi::make_bstr(%s);" % (lname, nm))
            arg_exprs.append(lname)
            post_lines.append("soui_capi::free_bstr(%s);" % lname)
        elif kind == "bstr_out":
            arg_exprs.append("(%s)%s" % (info["cast_type"], nm))
        elif kind == "wstr_array":
            # handled by special_infoxml
            arg_exprs.append(nm)
        elif kind == "wstr_buf_array":
            lname = "_soui_buf%d" % idx
            cap = info["cap_name"]
            if info.get("wide"):
                pre_lines.append("std::vector<TCHAR> %s((size_t)(%s > 0 ? %s : 0) + 1, 0);" % (lname, cap, cap))
                arg_exprs.append("&%s[0]" % lname)
                post_lines.append("soui_capi::copy_out_t(&%s[0], %s, %s);" % (lname, nm, cap))
            else:
                pre_lines.append("std::vector<wchar_t> %s((size_t)(%s > 0 ? %s : 0) + 1, 0);" % (lname, cap, cap))
                arg_exprs.append("&%s[0]" % lname)
                post_lines.append("soui_capi::copy_out_w(&%s[0], %s, %s);" % (lname, nm, cap))
        elif kind == "wstr_buf_count":
            lname = "_soui_buf%d" % idx
            cnt = info["count_name"]
            if info.get("wide"):
                pre_lines.append("std::vector<TCHAR> %s((size_t)(%s > 0 ? %s : 0) + 1, 0);" % (lname, cnt, cnt))
                arg_exprs.append("&%s[0]" % lname)
                post_lines.append("soui_capi::copy_out_t(&%s[0], %s, (uint32_t)(%s > 0 ? %s : 0));" % (lname, nm, cnt, cnt))
            else:
                pre_lines.append("std::vector<wchar_t> %s((size_t)(%s > 0 ? %s : 0) + 1, 0);" % (lname, cnt, cnt))
                arg_exprs.append("&%s[0]" % lname)
                post_lines.append("soui_capi::copy_out_w(&%s[0], %s, (uint32_t)(%s > 0 ? %s : 0));" % (lname, nm, cnt, cnt))
        elif kind == "wstr_array2d":
            arg_exprs.append("(%s)%s" % (info.get("cast_type", "void *"), nm))
        elif kind == "unknown_ptr":
            arg_exprs.append("(%s)%s" % (info["cast_type"], nm))
        else:
            mapper.unmapped.append((iface, mname, p["type"], kind))
            arg_exprs.append(nm)

    call = "((%s *)self)->%s(%s)" % (iface, mname, ", ".join(arg_exprs))
    body = []
    body.extend(pre_lines)

    # Determine return conversion
    def ret_conversion(expr):
        kind = ret_info["kind"]
        pub = pub_ret
        if kind == "void":
            return None
        if kind == "scalar":
            ct = ret_info.get("cast_type")
            if ct and ct != pub:
                return "(%s)(%s)" % (pub, expr)
            return "(%s)%s" % (pub, expr) if pub != "void" else expr
        if kind == "enum":
            return "(%s)%s" % (pub, expr)
        if kind in ("iface", "ptr_scalar", "struct_ptr", "handle", "void_ptr", "callback_direct", "callback_opaque"):
            return "(%s)(%s)" % (pub, expr)
        if kind == "conststr":
            return "(%s)(%s)" % (pub, expr)
        if kind == "charptr":
            return "(%s)(%s)" % (pub, expr)
        if kind == "wstr_ret":
            return "soui_capi::ret_w((const wchar_t *)(%s))" % expr
        if kind == "tstr_ret":
            return "soui_capi::ret_tstr((const TCHAR *)(%s))" % expr
        if kind == "struct_value":
            return "soui_capi::%s(%s)" % (ret_info["from"], expr)
        if kind == "unknown_ptr":
            return "(%s)(%s)" % (pub, expr)
        mapper.unmapped.append((iface, mname, "RET:" + orig_ret, kind))
        return expr

    if ret_info["kind"] == "void":
        body.append("%s;" % call)
        body.extend(post_lines)
    else:
        if post_lines:
            body.append("%s _soui_ret = %s;" % (orig_ret, call))
            body.extend(post_lines)
            body.append("return %s;" % ret_conversion("_soui_ret"))
        else:
            body.append("return %s;" % ret_conversion(call))

    pub_sig = "SOUI_CAPI %s SOUI_CAPI_CALL soui_%s_%s(%s)" % (
        pub_ret,
        iface,
        mname,
        ", ".join(final_param_decls),
    )
    return pub_sig, body, ret_info, final_param_decls


# ---------------------------------------------------------------------------
# Header generation
# ---------------------------------------------------------------------------

HEADER_PREAMBLE = r"""
/* SOUI C ABI export definitions (generated by capi-export/tools/generate_capi.py; do not edit). */
/*
 * SOUI C ABI library (soui4_c).
 *
 * Conventions:
 *  - Interface pointers are mapped to opaque handles (soui_IWindow * etc.).
 *    Handles are reference counted exactly like the underlying SOUI interfaces.
 *  - All exported functions use C linkage (extern "C") and the cdecl calling
 *    convention on Windows.
 *  - Text parameters that come from wide (UTF-16/wchar_t) SOUI APIs are
 *    accepted as UTF-8 here and converted inside the wrapper.  Returned text
 *    is a thread-local UTF-8 buffer valid until the next call on the same
 *    thread that returns text.
 *  - Fixed width integers are used across the ABI.
 *  - Wide output buffer parameters become UTF-8 buffers (char *) paired with a
 *    byte capacity parameter (soui_uint32 xxx_cap or the original size
 *    parameter is interpreted as a byte capacity).  Output is truncated and
 *    NUL terminated.
 *  - Build a static archive with -DSOUI_BUILD_C_API_STATIC=ON; consumers then
 *    must compile with SOUI_CAPI_STATIC defined (the soui4_c CMake target
 *    propagates it automatically). Otherwise Windows consumers default to
 *    dllimport against soui4_c.dll.
 *  - Unknown POD struct pointers are passed as void *; see the original SOUI
 *    header for the layout.
 */

#if defined(_WIN32) || defined(__CYGWIN__)
#  if defined(SOUI_CAPI_STATIC)
#    define SOUI_CAPI
#  elif defined(SOUI_CAPI_EXPORTS)
#    define SOUI_CAPI __declspec(dllexport)
#  else
#    define SOUI_CAPI __declspec(dllimport)
#  endif
#  define SOUI_CAPI_CALL __cdecl
#  define SOUI_CAPI_WINAPI __stdcall
#else
#  if defined(SOUI_CAPI_STATIC)
#    define SOUI_CAPI
#  elif defined(__GNUC__) && __GNUC__ >= 4
#    define SOUI_CAPI __attribute__((visibility("default")))
#  else
#    define SOUI_CAPI
#  endif
#  define SOUI_CAPI_CALL
#  define SOUI_CAPI_WINAPI
#endif

#ifdef _MSC_VER
typedef signed char        soui_int8;
typedef unsigned char      soui_uint8;
typedef short              soui_int16;
typedef unsigned short     soui_uint16;
typedef int                soui_int32;
typedef unsigned int       soui_uint32;
typedef __int64            soui_int64;
typedef unsigned __int64   soui_uint64;
#else
#include <stdint.h>
typedef int8_t   soui_int8;
typedef uint8_t  soui_uint8;
typedef int16_t  soui_int16;
typedef uint16_t soui_uint16;
typedef int32_t  soui_int32;
typedef uint32_t soui_uint32;
typedef int64_t  soui_int64;
typedef uint64_t soui_uint64;
#endif

#if defined(_WIN64) || defined(__x86_64__) || defined(__aarch64__) || defined(__LP64__) || defined(_M_AMD64)
typedef soui_int64  soui_intptr;
typedef soui_uint64 soui_uintptr;
#else
typedef soui_int32  soui_intptr;
typedef soui_uint32 soui_uintptr;
#endif

typedef soui_uintptr soui_size_t;
typedef soui_uintptr soui_hstreeitem;
typedef soui_uint32  soui_swnd;
typedef soui_uint32  soui_wchar;
typedef soui_int32   soui_bool;
typedef soui_int32   soui_result;

/* Opaque pointer-sized OS handles. */
typedef void *soui_hwnd;
typedef void *soui_hdc;
typedef void *soui_hbitmap;
typedef void *soui_hicon;
typedef void *soui_hcursor;
typedef void *soui_hmenu;
typedef void *soui_hrgn;
typedef void *soui_hmodule;
typedef void *soui_hinstance;
typedef void *soui_file;

/* POD structures shared with SOUI / Win32 (field layouts must stay identical). */
typedef struct soui_point
{
    soui_int32 x;
    soui_int32 y;
} soui_point;

typedef struct soui_rect
{
    soui_int32 left;
    soui_int32 top;
    soui_int32 right;
    soui_int32 bottom;
} soui_rect;

typedef struct soui_size
{
    soui_int32 cx;
    soui_int32 cy;
} soui_size;

typedef struct soui_fpoint
{
    float x;
    float y;
} soui_fpoint;

typedef struct soui_guid
{
    soui_uint32 Data1;
    soui_uint16 Data2;
    soui_uint16 Data3;
    soui_uint8  Data4[8];
} soui_guid;

typedef struct soui_msg
{
    soui_hwnd    hwnd;
    soui_uint32  message;
    soui_uintptr wParam;
    soui_intptr  lParam;
    soui_uint32  time;
    soui_int32   pt_x;
    soui_int32   pt_y;
} soui_msg;

typedef struct soui_scrollinfo
{
    soui_uint32 cbSize;
    soui_uint32 fMask;
    soui_int32  nMin;
    soui_int32  nMax;
    soui_uint32 nPage;
    soui_int32  nPos;
    soui_int32  nTrackPos;
} soui_scrollinfo;

typedef struct soui_svr_option
{
    soui_bool   bSecure;
    const char *cert_u8;
    const char *priv_key_u8;
} soui_svr_option;

typedef struct soui_svr_ping_cfg
{
    soui_uint32 pingIntervalSeconds;
    soui_uint32 nHeartbeatSeconds;
    soui_uint32 nPingTimeoutCount;
} soui_svr_ping_cfg;

typedef struct soui_client_option
{
    soui_bool   bSecure;
    const char *ca_u8;
    soui_bool   allowSelfSigned;
    soui_bool   skipServerCertHostnameCheck;
    soui_bool   allowExpired;
} soui_client_option;

"""

HEADER_MID = r"""
/* Public callback types compatible with the original SOUI callback ABI. */
typedef soui_bool (SOUI_CAPI_CALL *soui_fun_attr_handler)(soui_IObject *pObj, const soui_IStringW *attrName, const soui_IStringW *attrValue, soui_bool bLoading);
typedef soui_bool (SOUI_CAPI_CALL *soui_fun_callback)(soui_IEvtArgs *pEvt, void *Ctx);
typedef soui_ITaskLoop *(SOUI_CAPI_CALL *soui_fun_crate_task_loop)(void);
typedef soui_bool (SOUI_CAPI_CALL *soui_fun_msg_handler)(const soui_msg *pMsg, soui_intptr *pRes, void *ctx);
typedef void (SOUI_CAPI_CALL *soui_fun_run_on_ui)(soui_uintptr wp, soui_intptr lp);
typedef soui_bool (SOUI_CAPI_CALL *soui_fun_swnd_proc)(soui_IWindow *pSwnd, soui_uint32 uMsg, soui_uintptr wp, soui_intptr lp, soui_intptr *pbHandled);
typedef soui_int32 (SOUI_CAPI_CALL *soui_fun_tree_sort_callback)(void *pCtx, const void *phItem1, const void *phItem2);
typedef soui_int32 (SOUI_CAPI_CALL *soui_pfn_script_native_call)(void *ctx, const char *name, const void *args, soui_int32 argc);
typedef void (SOUI_CAPI_CALL *soui_ws_log_callback)(soui_int32 level, const char *line);
typedef void (SOUI_CAPI_WINAPI *soui_timer_proc)(soui_hwnd hwnd, soui_uint32 uMsg, soui_uintptr idEvent, soui_uint32 dwTime);

/* Common result codes. */
#define SOUI_OK ((soui_result)0)
#define SOUI_ERROR_INVALID_ARG ((soui_result)-1)
#define SOUI_ERROR_NOT_IMPLEMENTED ((soui_result)-2)
#define SOUI_ERROR_COMPONENT_LOAD ((soui_result)-3)
#define SOUI_ERROR_PLATFORM ((soui_result)-4)

/* Library version / component helpers. */
SOUI_CAPI soui_uint32 SOUI_CAPI_CALL soui_capi_version(void);
SOUI_CAPI const char *SOUI_CAPI_CALL soui_capi_version_string(void);

typedef enum soui_component_id
{
    SOUI_COMPONENT_DECODER_GDIP = 0,
    SOUI_COMPONENT_DECODER_WIC,
    SOUI_COMPONENT_DECODER_STB,
    SOUI_COMPONENT_RENDER_GDI,
    SOUI_COMPONENT_RENDER_SKIA,
    SOUI_COMPONENT_RENDER_D2D,
    SOUI_COMPONENT_LOG4Z,
    SOUI_COMPONENT_RESPROVIDER_7ZIP,
    SOUI_COMPONENT_RESPROVIDER_ZIP,
    SOUI_COMPONENT_SCRIPT_LUA,
    SOUI_COMPONENT_TASKLOOP,
    SOUI_COMPONENT_TRANSLATOR
} soui_component_id;

SOUI_CAPI soui_result SOUI_CAPI_CALL soui_component_load(soui_component_id id, soui_IObjRef **ppObj);
"""



def _eval_enum_expr(expr, env):
    expr = expr.strip()
    if not expr:
        return None
    expr = re.sub(r"(?<=\d)[uUlL]+\b", "", expr)
    tokens = re.findall(r"0[xX][0-9a-fA-F]+|\d+|[A-Za-z_]\w*|<<|>>|[|&()~+\-*]", expr)
    if "".join(tokens).replace(" ", "") != expr.replace(" ", ""):
        return None
    out = []
    for tok in tokens:
        if re.match(r"^[A-Za-z_]\w*$", tok):
            if tok in env and env[tok] is not None:
                out.append(str(env[tok]))
            else:
                return None
        else:
            out.append(tok)
    e = "".join(out)
    if not re.match(r"^[-+~()0-9xXa-fA-F|&<>*]+$", e):
        return None
    try:
        return int(eval(e, {"__builtins__": {}}, {}))
    except Exception:
        return None


def collect_enum_values(enum_names):
    """Parse enum definitions and return {enum_name: [(enumerator, value), ...]}."""
    found = {}
    headers = []
    for d in INC_DIRS:
        root = os.path.join(d, "interface")
        if not os.path.isdir(root):
            continue
        for fn in sorted(os.listdir(root)):
            if fn.endswith(".h"):
                headers.append(os.path.join(root, fn))
    for fp in headers:
        try:
            text = strip_comments(open(fp, encoding="utf-8-sig").read())
        except Exception:
            continue
        for m in re.finditer(r"\benum\b(?:\s+class)?\s*([A-Za-z_]\w*)?\s*\{", text):
            tag = m.group(1)
            i, depth = m.end(), 1
            while i < len(text) and depth:
                if text[i] == "{":
                    depth += 1
                elif text[i] == "}":
                    depth -= 1
                i += 1
            body = text[m.end():i - 1]
            tail = text[i:i + 120]
            am = re.match(r"\s*([A-Za-z_]\w*)\s*;", tail)
            alias = am.group(1) if am else None
            # check if preceded by typedef
            pre = text[max(0, m.start() - 30):m.start()]
            is_typedef = bool(re.search(r"\btypedef\s*$", pre))
            typename = alias if (is_typedef and alias) else (tag or alias)
            if not typename or typename not in enum_names or typename in found:
                continue
            entries = []
            for item in split_top(body, ","):
                item = item.strip()
                if not item:
                    continue
                if "=" in item:
                    k, v = item.split("=", 1)
                    entries.append((k.strip(), v.strip()))
                else:
                    entries.append((item.strip(), None))
            ok = True
            vals = []
            env = {}
            val = -1
            for k, v in entries:
                if not re.match(r"^[A-Za-z_]\w*$", k):
                    ok = False
                    break
                if v is None:
                    val = val + 1 if val is not None else None
                else:
                    val = _eval_enum_expr(v, env)
                env[k] = val
                if val is None:
                    ok = False
                    break
                vals.append((k, val))
            if ok and vals:
                found[typename] = vals
    return found



GLOBAL_DECLS = {
    "SFactory-capi.h": [
        "SOUI_CAPI soui_ISouiFactory *SOUI_CAPI_CALL soui_CreateSouiFactory(void);",
    ],
    "SMessageBox-capi.h": [
        "SOUI_CAPI soui_intptr SOUI_CAPI_CALL soui_SMessageBox(soui_hwnd hWnd, const char *text, const char *caption, soui_uint32 uType);",
    ],
    "SMenuEx-capi.h": [
        "SOUI_CAPI void SOUI_CAPI_CALL soui_EndMenuEx(soui_int32 nCmdId);",
    ],
    "soui-capi.h": [
        "SOUI_CAPI const char *SOUI_CAPI_CALL soui_GetAttrAlias(const char *attr, soui_IObject *pObject);",
    ],
    "SObjFactory-capi.h": [
        "SOUI_CAPI void SOUI_CAPI_CALL soui_ObjInfo_New(void *pInfo, const char *name, soui_int32 type, const char *alias);",
        "SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ObjInfo_IsValid(const void *pInfo);",
    ],
}


EXTRA_SOURCE_OWNER = {
    "SAnimatorSet-i.h": "SValueAnimator-capi.h",
    "SImageFilter-i.h": "SRender-capi.h",
    "SMaskFilter-i.h": "SRender-capi.h",
    "SWndFinder-i.h": "SWndContainer-capi.h",
    "network-i.h": "SHttpClient-capi.h",
    "ws-i.h": "SHttpClient-capi.h",
    "obj-ref-i.h": "soui-capi.h",
    "sobject-i.h": "soui-capi.h",
    "sstring-i.h": "soui-capi.h",
    "sxml-i.h": "soui-capi.h",
    "slayout-i.h": "SWindow-capi.h",
}


def build_export_header_map(ifaces):
    """Map every interface to one capi-export header, mirroring interface/capi."""
    old_files = sorted(
        f for f in os.listdir(OLD_CAPI_DIR) if f.endswith(".h") and f != "soui-capi.h"
    )
    old_text = {}
    for f in old_files:
        old_text[f] = open(os.path.join(OLD_CAPI_DIR, f), encoding="utf-8-sig").read()

    macro_candidates = collections.defaultdict(list)
    known_sorted = sorted(ifaces.keys(), key=len, reverse=True)
    for f, text in old_text.items():
        for m in re.finditer(r"(?m)^\s*#define\s+([A-Za-z_]\w*)\s*\(", text):
            name = m.group(1)
            for inf in known_sorted:
                if name == inf or name.startswith(inf + "_"):
                    macro_candidates[inf].append(f)
                    break

    def choose(cands, expected_stem):
        cands = sorted(set(cands))
        for c in cands:
            if c.replace("-capi.h", "").lower() == expected_stem.lower():
                return c
        return cands[0] if cands else None

    owners = {}
    for inf in sorted(ifaces):
        cands = macro_candidates.get(inf)
        if cands:
            owners[inf] = choose(cands, inf[1:] if inf.startswith("I") else inf)
    for inf in sorted(ifaces):
        src = ifaces[inf]["file"]
        if src in EXTRA_SOURCE_OWNER:
            owners[inf] = EXTRA_SOURCE_OWNER[src]

    src_candidates = collections.defaultdict(list)
    for f, text in old_text.items():
        for m in re.finditer(r'#include\s+"\.\./([^"]+)"', text):
            src_candidates[m.group(1)].append(f)

    for inf in sorted(ifaces):
        if inf in owners:
            continue
        src = ifaces[inf]["file"]
        stem = src[:-4] if src.endswith("-i.h") else os.path.splitext(src)[0]
        cands = src_candidates.get(src)
        if cands:
            owners[inf] = choose(cands, stem)
        else:
            owners[inf] = stem + "-capi.h"

    groups = collections.defaultdict(list)
    for inf in sorted(ifaces):
        groups[owners[inf]].append(inf)
    extra = sorted(set(owners.values()) - set(old_files) - set(("soui-capi.h",)))
    if extra:
        print("unexpected extra headers:", extra)
    header_files = old_files
    return header_files, owners, groups


def bwrite(path, text):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w", encoding="utf-8-sig", newline="\n") as f:
        f.write(text)


def main(impl_dir=None, write_headers=True):
    ifaces, callbacks, iface_headers = parse_interfaces()
    mapper = Mapper(ifaces, callbacks)

    def effective_methods(name, seen=None):
        v = ifaces.get(name)
        if v is None:
            return []
        if seen is None:
            seen = set()
        if name in seen:
            return []
        seen.add(name)
        out = effective_methods(v["base"], seen) if v.get("base") else []
        own_names = {m["name"] for m in v["methods"]}
        merged = [m for m in out if m["name"] not in own_names] + list(v["methods"])
        return merged

    for _iname in ifaces:
        ifaces[_iname]["methods_all"] = effective_methods(_iname)

    print("interfaces:", len(ifaces), "methods:", sum(len(v["methods_all"]) for v in ifaces.values()))

    # Generate wrappers; also collect all used interface handles and enum aliases.
    methods_out = []
    for iname in sorted(ifaces):
        for m in ifaces[iname]["methods_all"]:
            methods_out.append((iname, m))
    # quick pre-pass to register enum aliases and extra handles
    for iname, m in methods_out:
        mapper.classify_return(m["ret"])
        for i, p in enumerate(m["params"]):
            mapper.classify_param(p, m["params"], i)
    if mapper.unmapped:
        print("UNMAPPED:")
        for x in mapper.unmapped[:50]:
            print(" ", x)

    # Build per-interface declarations and inject them into the matching
    # SOUI/include/interface/capi/*-capi.h files (keeping existing macros).
    header_files, owners, groups = build_export_header_map(ifaces)
    per_headers = [f for f in header_files if f != "soui-capi.h"]

    decl_by_iface = collections.defaultdict(list)
    generated_sources = []  # (iface, function_decl, body_lines)
    for iname in sorted(ifaces):
        for m in ifaces[iname]["methods_all"]:
            decl, body, ret_info, param_decls = make_wrapper(iname, m, m["params"], mapper)
            decl_by_iface[iname].append(decl + ";")
            generated_sources.append((iname, decl, body, ret_info, m))

    if write_headers:
        BEGIN_MARK = "/* ===== BEGIN SOUI C ABI EXPORT DECLARATIONS (generated) ===== */"
        END_MARK = "/* ===== END SOUI C ABI EXPORT DECLARATIONS ===== */"
        BASE_BEGIN = "/* ===== BEGIN SOUI C ABI BASE EXPORT DECLARATIONS (generated) ===== */"
        BASE_END = "/* ===== END SOUI C ABI BASE EXPORT DECLARATIONS ===== */"
        ORIG_BEGIN = "/* ===== BEGIN ORIGINAL SOUI CAPI HEADER CONTENT ===== */"
        ORIG_END = "/* ===== END ORIGINAL SOUI CAPI HEADER CONTENT ===== */"

        def strip_generated(text):
            return re.sub(
                r"\n?[ \t]*" + re.escape(BEGIN_MARK) + r".*?" + re.escape(END_MARK) + r"[ \t]*\n?",
                "\n",
                text,
                flags=re.S,
            )

        def read_text(path):
            raw = open(path, "rb").read()
            had_bom = raw.startswith(b"\xef\xbb\xbf")
            text = raw.decode("utf-8-sig")
            nl = "\r\n" if "\r\n" in text else "\n"
            return text.replace("\r\n", "\n"), had_bom, nl

        def write_text(path, text, had_bom, nl):
            text = text.replace("\n", nl)
            data = text.encode("utf-8")
            if had_bom:
                data = b"\xef\xbb\xbf" + data
            open(path, "wb").write(data)

        def inject_base_block(path, block_lines):
            text, had_bom, nl = read_text(path)
            m = re.search(re.escape(ORIG_BEGIN) + r"\n(.*?)\n?" + re.escape(ORIG_END), text, re.S)
            if m:
                original = m.group(1)
            else:
                original = strip_generated(text)
                original = original.replace(
                    '#include "sipcobj-capi.h"\n',
                    '#ifdef __cplusplus\n#include "sipcobj-capi.h"\n#endif\n',
                )
            base = "\n".join(block_lines)
            out = (
                BASE_BEGIN + "\n"
                "#ifndef SOUI_CAPI_EXPORT_BASE_DEFINED\n"
                "#define SOUI_CAPI_EXPORT_BASE_DEFINED\n"
                + base + "\n"
                "#endif\n"
                + BASE_END + "\n"
                "#ifndef SOUI_CAPI_BASE_ONLY\n"
                + ORIG_BEGIN + "\n"
                + original.rstrip("\n") + "\n"
                + ORIG_END + "\n"
                "#endif /* SOUI_CAPI_BASE_ONLY */\n"
            )
            write_text(path, out, had_bom, nl)

        def inject_block(path, block_lines):
            text, had_bom, nl = read_text(path)
            text = strip_generated(text)
            inc_wrapped = (
                '#define SOUI_CAPI_BASE_ONLY\n'
                '#include "soui-capi.h"\n'
                '#undef SOUI_CAPI_BASE_ONLY\n'
            )
            if inc_wrapped not in text:
                if '#include "soui-capi.h"\n' in text:
                    text = text.replace('#include "soui-capi.h"\n', inc_wrapped, 1)
                else:
                    m = re.search(r"(?m)^#define\s+\w+\s*\n", text)
                    if m:
                        text = text[:m.end()] + "\n" + inc_wrapped + text[m.end():]
                    else:
                        text = inc_wrapped + text
            block = "\n".join([BEGIN_MARK] + block_lines + [END_MARK]) + "\n"
            matches = list(re.finditer(r"(?m)^#endif[^\n]*\n?", text))
            pos = matches[-1].start() if matches else len(text)
            text = text[:pos] + block + text[pos:]
            write_text(path, text, had_bom, nl)

        handles = set(ifaces.keys()) | mapper.extra_handles | set(("IStringT",))
        handle_lines = []
        for h in sorted(handles):
            handle_lines.append("typedef struct soui_%s soui_%s;" % (h, h))
        enum_lines = []
        for e in sorted(mapper.enum_aliases):
            if e.startswith("I") and e in handles:
                continue
            enum_lines.append("typedef soui_int32 soui_%s;" % e)
        enum_values = collect_enum_values(mapper.enum_aliases)
        const_lines = []
        missing_const = []
        for e in sorted(mapper.enum_aliases):
            if e in enum_values:
                for k, v in enum_values[e]:
                    const_lines.append("#define SOUI_%s_%s ((soui_int32)%d)" % (e, k, v))
            else:
                missing_const.append(e)
        if missing_const:
            print("enum constants missing:", ", ".join(missing_const))

        base_block = [HEADER_PREAMBLE]
        base_block.append("\n/* Opaque interface handles. */\n" + "\n".join(handle_lines) + "\n")
        base_block.append("\n/* Enum-like integral types (values match the original SOUI enums; see SOUI headers). */\n" + "\n".join(enum_lines) + "\n")
        base_block.append("\n/* Enum constants (prefixed SOUI_<EnumType>_<Enumerator>). */\n" + "\n".join(const_lines) + "\n")
        base_block.append("#ifdef __cplusplus\nextern \"C\" {\n#endif\n")
        base_block.append(HEADER_MID)
        for iname in groups.get("soui-capi.h", []):
            base_block.append("\n/* ===== %s ===== */" % iname)
            base_block.extend(decl_by_iface[iname])
        for line in GLOBAL_DECLS.get("soui-capi.h", []):
            base_block.append(line)
        base_block.append("\n#ifdef __cplusplus\n}\n#endif\n")
        inject_base_block(os.path.join(CAPI_DIR, "soui-capi.h"), base_block)

        for fname in per_headers:
            blines = []
            blines.append("#ifdef __cplusplus")
            blines.append("extern \"C\" {")
            blines.append("#endif")
            ifaces_here = groups.get(fname, [])
            for iname in ifaces_here:
                blines.append("")
                blines.append("/* ===== %s ===== */" % iname)
                blines.extend(decl_by_iface[iname])
            global_lines = GLOBAL_DECLS.get(fname, [])
            if global_lines:
                blines.append("")
                blines.append("/* Global C entry points. */")
                blines.extend(global_lines)
            if not ifaces_here and not global_lines:
                blines.append("")
                blines.append("/* No exported interfaces/entry points for this counterpart header. */")
            blines.append("")
            blines.append("#ifdef __cplusplus")
            blines.append("}")
            blines.append("#endif")
            inject_block(os.path.join(CAPI_DIR, fname), blines)
        print("injected export declarations into", len(per_headers) + 1, "headers under", CAPI_DIR)

    # Generate one .cpp per capi header (usually into the build directory).
    if impl_dir:
        os.makedirs(impl_dir, exist_ok=True)
        by_owner = collections.defaultdict(list)
        for (iname, decl, body, ret_info, m) in generated_sources:
            hdr = owners[iname]
            cpp = hdr[:-2] + ".cpp" if hdr.endswith(".h") else hdr + ".cpp"
            by_owner[cpp].append((iname, decl, body, ret_info, m))
        for f in os.listdir(impl_dir):
            if f.endswith(".cpp") and f not in by_owner:
                try:
                    os.remove(os.path.join(impl_dir, f))
                except OSError as e:
                    print("warning: failed to remove stale", f, e)

        for cpp_name in sorted(by_owner):
            out = []
            out.append("/* generated by capi-export/tools/generate_capi.py; do not edit */")
            out.append('#include "soui_capi_prelude.h"')
            out.append('#include "soui_capi_support.h"')
            out.append("")
            out.append("using namespace SNS;")
            out.append("")
            out.append('extern "C" {')
            seen = None
            for (iname, decl, body, ret_info, m) in by_owner[cpp_name]:
                if iname != seen:
                    out.append("")
                    out.append("/* ===== %s ===== */" % iname)
                    seen = iname
                out.append(decl)
                out.append("{")
                for line in body:
                    out.append("    " + line)
                out.append("}")
                out.append("")
            out.append("} /* extern \"C\" */")
            path = os.path.join(impl_dir, cpp_name)
            bwrite(path, "\n".join(out) + "\n")
        print("wrote", len(by_owner), "generated source files to", impl_dir)
    else:
        print("no --impl-dir given; skipped generated .cpp output")

    # Print summary of enum aliases & extra handles for review
    print("extra handles:", sorted(mapper.extra_handles))
    print("enum aliases (%d): %s" % (len(mapper.enum_aliases), ", ".join(sorted(mapper.enum_aliases))))
    if mapper.unmapped:
        print("UNMAPPED COUNT:", len(mapper.unmapped))
        for x in mapper.unmapped[:100]:
            print(" ", x)

    if write_headers:
        # Internal include prelude lives next to the moved support files.
        prelude = []
        prelude.append("/* generated by capi-export/tools/generate_capi.py; do not edit */")
        prelude.append("#ifndef SOUI_CAPI_PRELUDE_H")
        prelude.append("#define SOUI_CAPI_PRELUDE_H")
        prelude.append("#include <config.h>")
        prelude.append("#include <souistd.h>")
        prelude.append("#include <string/tstring.h>")
        prelude.append("#include <string/strcpcvt.h>")
        for h in sorted(set(iface_headers)):
            prelude.append("#include <interface/%s>" % h)
        prelude.append("#endif /* SOUI_CAPI_PRELUDE_H */")
        bwrite(os.path.join(CAPI_DIR, "soui_capi_prelude.h"), "\n".join(prelude) + "\n")
        print("wrote", os.path.join(CAPI_DIR, "soui_capi_prelude.h"))


if __name__ == "__main__":
    args = sys.argv[1:]
    _impl_dir = None
    _write_headers = True
    if "--impl-dir" in args:
        _impl_dir = args[args.index("--impl-dir") + 1]
    if "--no-headers" in args:
        _write_headers = False
    main(_impl_dir, _write_headers)
