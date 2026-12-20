#!/usr/bin/env python3
"""Source checks of the Android app's Java layer, which need no Android SDK.

The app's Java is built by Gradle in CI only, and the game's native host calls
into it by name (JNI), which no compiler checks. These checks read the sources:

- every method is defined once per class (a duplicate is a compile error);
- every member the app's own classes use on each other exists, with a matching
  number of arguments, and every `new` of an own class has a matching constructor;
- every BuildConfig field read is defined in app/build.gradle (or is Gradle's own);
- every R.<type>.<name> and every @type/name of the manifest exists in res/
  (or is the file app/build.gradle writes);
- every class the manifest names exists, and every placeholder is defined;
- every `native` method of the Java has its Java_com_halo_decomp_* function in the
  host, and every method the host looks up on the activity exists in HaloActivity
  (static or not, with the number of arguments its signature gives).
"""
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
ANDROID = ROOT / "port" / "android"
APP = ANDROID / "app"
JAVA = APP / "src" / "main" / "java"
RES = APP / "src" / "main" / "res"
MANIFEST = APP / "src" / "main" / "AndroidManifest.xml"
GRADLE = APP / "build.gradle"
HOST = ANDROID / "host"
HOST_FILES = ["host_main.c", "host_sdl.c", "steam_seal.c", "host_steam_seal.c", "steam_downloads.c"]

# Methods the host looks up that no Java in the tree defines (the Android GAME FILES move of
# the upstream app, whose Java is not in this tree): the host logs "could not be called".
KNOWN_HOST_GAPS = {"moveGameFiles"}

BUILDCONFIG_BUILTIN = {"DEBUG", "APPLICATION_ID", "BUILD_TYPE", "FLAVOR", "VERSION_CODE", "VERSION_NAME",
                       "LIBRARY_PACKAGE_NAME"}
KEYWORDS = {"if", "for", "while", "switch", "catch", "synchronized", "return", "new", "else", "try", "do",
            "throw", "super", "this", "assert"}


def strip(text):
    """the source without comments, and with string and char literals emptied"""
    out = []
    i = 0
    n = len(text)
    while i < n:
        c = text[i]
        if text.startswith("//", i):
            while i < n and text[i] != "\n":
                i += 1
        elif text.startswith("/*", i):
            j = text.find("*/", i + 2)
            i = n if j < 0 else j + 2
            out.append(" ")
        elif c == '"':
            if text.startswith('"""', i):
                j = text.find('"""', i + 3)
                i = n if j < 0 else j + 3
                out.append('""')
                continue
            j = i + 1
            while j < n and text[j] != '"':
                j += 2 if text[j] == "\\" else 1
            out.append('""')
            i = j + 1
        elif c == "'":
            j = i + 1
            while j < n and text[j] != "'":
                j += 2 if text[j] == "\\" else 1
            out.append("' '")
            i = j + 1
        else:
            out.append(c)
            i += 1
    return "".join(out)


def split_arguments(text):
    """the number of top-level arguments of an argument list's text"""
    text = text.strip()
    if not text:
        return 0
    depth = 0
    count = 1
    for c in text:
        if c in "([{<":
            depth += 1
        elif c in ")]}>":
            depth -= 1
        elif c == "," and depth == 0:
            count += 1
    return count


def balanced(text, open_at):
    """the text between the parenthesis at open_at and its match"""
    depth = 0
    for i in range(open_at, len(text)):
        if text[i] == "(":
            depth += 1
        elif text[i] == ")":
            depth -= 1
            if depth == 0:
                return text[open_at + 1:i]
    return text[open_at + 1:]


class JavaClass:
    def __init__(self, name):
        self.name = name
        self.members = set()
        self.methods = {}      # name -> list of (parameter count, static, parameter text)
        self.constructors = []  # parameter counts
        self.nested = {}
        self.framework_parent = False


def parse_class(name, body_text):
    """members of a class body (text between its braces), nested classes recursed"""
    cls = JavaClass(name)
    depth = 0
    start = 0
    segments = []  # (header text, body text) of each depth-1 brace block, and statements
    header_start = 0
    i = 0
    n = len(body_text)
    while i < n:
        c = body_text[i]
        if c == "{":
            if depth == 0:
                header = body_text[header_start:i]
                block_start = i + 1
            depth += 1
        elif c == "}":
            depth -= 1
            if depth == 0:
                segments.append((header, body_text[block_start:i]))
                header_start = i + 1
        elif c == ";" and depth == 0:
            segments.append((body_text[header_start:i], None))
            header_start = i + 1
        i += 1
    for header, block in segments:
        header = header.strip()
        header_nocomment = re.sub(r"@\w+(\([^)]*\))?", " ", header)
        cm = re.search(r"\b(?:class|interface|enum)\s+(\w+)", header_nocomment)
        if cm and block is not None and "(" not in header_nocomment.split(cm.group(0))[0]:
            nested = parse_class(cm.group(1), block)
            cls.nested[cm.group(1)] = nested
            cls.members.add(cm.group(1))
            if re.search(r"\benum\b", header_nocomment):
                for constant in re.findall(r"(?:^|,)\s*(\w+)\s*(?:\([^)]*\))?", block.split(";")[0]):
                    cls.members.add(constant)
            continue
        mm = re.search(r"(\w+)\s*\(([^)]*)\)\s*(?:throws\s+[\w., ]+)?$", header_nocomment)
        if mm and block is not None and mm.group(1) not in KEYWORDS and "=" not in header_nocomment.split("(")[0]:
            mname, params = mm.group(1), mm.group(2)
            static = bool(re.search(r"\bstatic\b", header_nocomment.split(mname + "(")[0]))
            if mname == name:
                cls.constructors.append(split_arguments(params))
            else:
                cls.methods.setdefault(mname, []).append((split_arguments(params), static, re.sub(r"\s+", " ", params.strip())))
                cls.members.add(mname)
            continue
        if block is None or "=" in header_nocomment:
            # field(s) or an abstract / native method
            native = re.search(r"(\w+)\s*\(([^)]*)\)\s*(?:throws\s+[\w., ]+)?$", header_nocomment.split("=")[0])
            if native and block is None and "=" not in header_nocomment:
                mname, params = native.group(1), native.group(2)
                static = bool(re.search(r"\bstatic\b", header_nocomment.split(mname + "(")[0]))
                cls.methods.setdefault(mname, []).append((split_arguments(params), static, re.sub(r"\s+", " ", params.strip())))
                cls.members.add(mname)
                continue
            for fm in re.finditer(r"(\w+)\s*(?:=|,|$)", header_nocomment.split("=")[0] if "=" in header_nocomment else header_nocomment):
                cls.members.add(fm.group(1))
            for fm in re.finditer(r",\s*(\w+)\s*(?:=|,|$)", header_nocomment):
                cls.members.add(fm.group(1))
    return cls


def parse_file(path):
    text = strip(path.read_text(encoding="utf-8"))
    m = re.search(r"\b(?:class|interface|enum)\s+(\w+)[^{]*\{", text)
    if not m:
        return None
    # the class body: from its opening brace to the end of the text
    open_at = m.end() - 1
    depth = 0
    for i in range(open_at, len(text)):
        if text[i] == "{":
            depth += 1
        elif text[i] == "}":
            depth -= 1
            if depth == 0:
                return m.group(1), parse_class(m.group(1), text[open_at + 1:i]), text
    return m.group(1), parse_class(m.group(1), text[open_at + 1:]), text


def load():
    classes = {}
    texts = {}
    for path in sorted(JAVA.rglob("*.java")):
        parsed = parse_file(path)
        if parsed:
            name, cls, text = parsed
            if "org/libsdl" in path.as_posix() and name != "HaloTextKeys":
                continue
            parent = re.search(r"\b(?:class|enum)\s+" + name + r"\s+extends\s+([\w.]+)", text)
            cls.framework_parent = bool(parent)
            classes[name] = cls
            texts[path] = (name, text)
    return classes, texts


def duplicate_methods(cls, where, found):
    for name, definitions in cls.methods.items():
        seen = set()
        for count, static, params in definitions:
            types = tuple(re.sub(r"\s+\w+$", "", p.strip()).strip() for p in params.split(",")) if params else ()
            key = (name, tuple(re.sub(r"final\s+", "", t) for t in types))
            if key in seen:
                found.append(f"{where}.{name}({params}) defined twice")
            seen.add(key)
    for nested_name, nested in cls.nested.items():
        duplicate_methods(nested, where + "." + nested_name, found)


def check_java():
    classes, texts = load()
    problems = []
    for path, (name, _) in ((p, v) for p, v in texts.items()):
        duplicate_methods(classes[name], name, problems)
    for path, (owner, text) in texts.items():
        file_name = path.name
        # static references and constructors of the app's own classes
        for m in re.finditer(r"\b([A-Z]\w+)\.(\w+)(\s*\()?", text):
            cname, member, call = m.group(1), m.group(2), m.group(3)
            if cname not in classes or text[max(0, m.start() - 1):m.start()] == ".":
                continue
            cls = classes[cname]
            if member not in cls.members and member not in ("class", "this") \
                    and not (cls.framework_parent and member.isupper()):
                problems.append(f"{file_name}: {cname}.{member} does not exist")
            elif call and member in cls.methods:
                count = split_arguments(balanced(text, m.end() - 1))
                if count not in {c for c, _, _ in cls.methods[member]}:
                    problems.append(f"{file_name}: {cname}.{member} called with {count} arguments")
        for m in re.finditer(r"\bnew\s+([A-Z]\w+)\s*\(", text):
            cname = m.group(1)
            if cname in classes and cname != owner or cname == owner:
                if cname not in classes:
                    continue
                count = split_arguments(balanced(text, m.end() - 1))
                known = classes[cname].constructors or [0]
                if count not in known:
                    problems.append(f"{file_name}: new {cname} with {count} arguments (has {known})")
        # instance calls on variables of an own class type
        variables = {}
        for m in re.finditer(r"\b([A-Z]\w+)\s+(\w+)\s*(?:=|;|,|\))", text):
            if m.group(1) in classes:
                variables[m.group(2)] = m.group(1)
        for variable, cname in variables.items():
            cls = classes[cname]
            for m in re.finditer(r"(?<![\w.])" + re.escape(variable) + r"\.(\w+)(\s*\()?", text):
                member = m.group(1)
                if member not in cls.members and member != "length" and not cls.framework_parent:
                    problems.append(f"{file_name}: {variable}.{member} ({cname}) does not exist")
                elif m.group(2) and member in cls.methods:
                    count = split_arguments(balanced(text, m.end() - 1))
                    if count not in {c for c, _, _ in cls.methods[member]}:
                        problems.append(f"{file_name}: {variable}.{member} called with {count} arguments")
    return problems, classes, texts


def check_buildconfig(texts):
    gradle = GRADLE.read_text(encoding="utf-8")
    defined = set(re.findall(r'buildConfigField\s+"[^"]+"\s*,\s*"(\w+)"', gradle)) | BUILDCONFIG_BUILTIN
    problems = []
    for path, (_, text) in texts.items():
        for field in re.findall(r"\bBuildConfig\.(\w+)", text):
            if field not in defined:
                problems.append(f"{path.name}: BuildConfig.{field} is not defined in app/build.gradle")
    return problems


def resource_names():
    names = {}
    for folder in RES.iterdir():
        kind = folder.name.split("-")[0]
        if kind == "values":
            for xml in folder.glob("*.xml"):
                text = xml.read_text(encoding="utf-8")
                for tag, key in (("string", "string"), ("style", "style"), ("color", "color"), ("dimen", "dimen"),
                                 ("bool", "bool"), ("integer", "integer"), ("array", "array")):
                    for n in re.findall(r"<%s\s+name=\"([\w.]+)\"" % tag, text):
                        names.setdefault(key, set()).add(n.replace(".", "_"))
        else:
            for f in folder.iterdir():
                names.setdefault(kind, set()).add(f.name.split(".")[0])
    # the files app/build.gradle writes
    gradle = GRADLE.read_text(encoding="utf-8")
    for written in re.findall(r'new File\(generatedResources, "(\w+)/(\w+)\.xml"\)\.text', gradle):
        names.setdefault(written[0], set()).add(written[1])
    return names


def check_resources(texts):
    names = resource_names()
    problems = []
    for path, (_, text) in texts.items():
        for m in re.finditer(r"(?<![\w.])R\.(\w+)\.(\w+)", text):
            kind, name = m.groups()
            if kind in ("id", "attr"):
                continue
            if name not in names.get(kind, set()):
                problems.append(f"{path.name}: R.{kind}.{name} is not in res/")
    manifest = MANIFEST.read_text(encoding="utf-8")
    for kind, name in re.findall(r'"@(\w+)/([\w.]+)"', manifest):
        if kind in ("android",):
            continue
        if name.replace(".", "_") not in names.get(kind, set()):
            problems.append(f"AndroidManifest.xml: @{kind}/{name} is not in res/")
    return problems


def check_manifest(classes):
    manifest = MANIFEST.read_text(encoding="utf-8")
    problems = []
    for name in re.findall(r'android:name="(\.?[A-Za-z][\w.]*)"', manifest):
        if name.startswith("android.") or name.startswith("com.google") or name.startswith("${"):
            continue
        if name.startswith("."):
            if name[1:] not in classes:
                problems.append(f"AndroidManifest.xml: class {name} has no Java file")
        elif name.startswith("com.halo.decomp."):
            if name.rsplit(".", 1)[1] not in classes:
                problems.append(f"AndroidManifest.xml: class {name} has no Java file")
    gradle = GRADLE.read_text(encoding="utf-8")
    placeholders = set(re.findall(r"manifestPlaceholders\s*=\s*\[([^\]]*)\]", gradle))
    keys = set()
    for block in placeholders:
        keys |= set(re.findall(r"(\w+)\s*:", block))
    keys |= {"applicationId", "packageName"}
    for placeholder in re.findall(r"\$\{(\w+)\}", manifest):
        if placeholder not in keys:
            problems.append(f"AndroidManifest.xml: placeholder ${{{placeholder}}} is not defined in app/build.gradle")
    return problems


def descriptor_arity(signature):
    inside = signature[signature.index("(") + 1:signature.index(")")]
    count = 0
    i = 0
    while i < len(inside):
        while inside[i] == "[":
            i += 1
        if inside[i] == "L":
            i = inside.index(";", i)
        i += 1
        count += 1
    return count


def host_lookups():
    """(name, arity, static) of each method the host looks up on the activity"""
    found = {}
    for file_name in HOST_FILES:
        path = HOST / file_name
        if not path.exists():
            continue
        text = path.read_text(encoding="utf-8", errors="replace")
        for m in re.finditer(r'\b(?:text_bar_call|activity_call)\(\s*"(\w+)"\s*,\s*"([^"]+)"', text):
            found[m.group(1)] = (descriptor_arity(m.group(2)), False)
        for m in re.finditer(r'\bhost_android_folder_call\(\s*"(\w+)"', text):
            found[m.group(1)] = (1, False)
        for m in re.finditer(r'\b(?:steam_)?activity_bytes\(\s*"(\w+)"', text):
            found[m.group(1)] = (1, True)
        for m in re.finditer(r'GetMethodID\(env,\s*activity_class,\s*"(\w+)",\s*"([^"]+)"', text):
            found[m.group(1)] = (descriptor_arity(m.group(2)), False)
    return found


def host_exports():
    names = set()
    for path in HOST.glob("*.c"):
        names |= set(re.findall(r"\bJava_com_halo_decomp_(\w+?)\(", path.read_text(encoding="utf-8", errors="replace")))
    return names


def check_jni(classes):
    problems = []
    exports = host_exports()
    for path in sorted(JAVA.rglob("*.java")):
        text = strip(path.read_text(encoding="utf-8"))
        cname = path.stem
        for m in re.finditer(r"\bnative\s+[\w\[\]<>]+\s+(\w+)\s*\(", text):
            if f"{cname}_{m.group(1)}" not in exports:
                problems.append(f"{path.name}: native {m.group(1)} has no Java_com_halo_decomp_{cname}_{m.group(1)} in the host")
    gaps = set()
    activity = classes["HaloActivity"]
    for name, (arity, static) in host_lookups().items():
        definitions = activity.methods.get(name, [])
        if not any(count == arity and (is_static or not static) for count, is_static, _ in definitions):
            gaps.add(name)
    return problems, gaps


def run():
    problems, classes, texts = check_java()
    problems += check_buildconfig(texts)
    problems += check_resources(texts)
    problems += check_manifest(classes)
    jni, gaps = check_jni(classes)
    problems += jni
    unexpected = gaps - KNOWN_HOST_GAPS
    for name in sorted(unexpected):
        problems.append(f"the host looks up HaloActivity.{name}, which has no matching definition")
    for name in sorted(KNOWN_HOST_GAPS - gaps):
        problems.append(f"KNOWN_HOST_GAPS lists {name}, which now exists: remove it from the list")
    return problems, gaps, len(classes), len(host_lookups())


def test_android_java_layer():
    problems, _, _, _ = run()
    assert not problems, "\n".join(problems)


if __name__ == "__main__":
    found, gaps, class_count, lookups = run()
    for line in found:
        print("FAIL", line)
    print(f"{class_count} classes, {lookups} host lookups, host gaps {sorted(gaps)}, {len(found)} problems")
    sys.exit(1 if found else 0)
