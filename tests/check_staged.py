"""Inspect the Git index, never a user's ignored network.local.h or Git history."""
import hashlib
from html.parser import HTMLParser
from pathlib import Path, PurePosixPath
import re
import subprocess
import sys


ROOT = Path(__file__).resolve().parents[1]
# Existing reviewed binary and example. Re-review before updating either digest.
REVIEWED = {
    "docs/host.png": "7bb95d70ba04f646392beffb18a0147373f224a0aa259bf647e63618545a2ed7",
    "network.example.h": "04b7c248f7b8faf2688cec50bcf47321ae63f79e5fdfe93272b6f2d6a1cbb5bc",
}
SOURCE = {".c", ".h", ".gn", ".md", ".py", ".html", ".js", ".yml", ".yaml"}
FIELD = (r"(?:wifi_?|mqtt_?|sta_?)?(?:ssid|pass(?:word|wd)?|pwd|psk|preSharedKey|"
         r"user(?:_?name)?|broker(?:_?(?:ip|url|host))?|access_?token|api_?key)")
LITERAL = re.compile(
    rf"""\b{FIELD}\b["']?\s*(?:\[\s*\d*\s*\])?\s*(?:=|:|\s)\s*(?:\(\s*)?["'\x60][^"'\x60\r\n]"""
    rf"""|\b{FIELD}\b\s*,\s*["'][^"'\r\n]""", re.I)
PAHO = re.compile(
    r"""\b(?:client_?id|username|password)\s*\.\s*cstring\s*=\s*["'][^"']"""
    r"""|\b(?:NetworkConnect|MQTTSubscribe|MQTTPublish)\s*\([^,]*,\s*["'][^"']""", re.I)
REPORT = re.compile(r"学号|姓名|报告|成绩单|(?:^|[._/-])report(?:[._/-]|$)|\d{8,18}", re.I)
STUDENT = re.compile(
    r"(?:学号|学生编号|student[ _-]?(?:id|no))\W*[a-z]?\d{6,18}\b"
    r"|[\u4e00-\u9fff]{2,}\W*[_-]?\d{7,18}|\d{7,18}[_-]?\W*[\u4e00-\u9fff]{2,}", re.I)
NUMBER = re.compile(r"(?<![\w])\d{8,18}(?![\w])")
PRIVATE = re.compile(r"-----BEGIN [A-Z ]*PRIVATE KEY-----|://[^\s/@:]+:[^\s/@]+@|"
                     r"(?:github_pat_|gh[pousr]_)[A-Za-z0-9_]{20,}")
NETWORK_DEFINE = re.compile(r"^\s*#\s*define\s+(?:WIFI_(?:SSID|PASSWORD)|MQTT_(?:BROKER_\w+|"
                            r"USERNAME|PASSWORD|CLIENT_ID|TOPIC_\w+))\b", re.I)


class Inputs(HTMLParser):
    bad_line = None

    def handle_starttag(self, tag, attrs):
        if tag == "input":
            values = dict(attrs)
            if values.get("value") and any(
                re.fullmatch(FIELD, values.get(attr) or "", re.I)
                for attr in ("name", "id", "type")
            ):
                self.bad_line = self.getpos()[0]


def inspect(path, data):
    """Return only a category and optional line number, never a name or value."""
    name = PurePosixPath(path.casefold())
    if path in REVIEWED:
        if path.endswith(".h"):
            data = data.replace(b"\r\n", b"\n")
        if hashlib.sha256(data).hexdigest() != REVIEWED[path]:
            return "reviewed asset changed", None
        return None
    if ".local." in name.name or name.name.startswith(".env"):
        return "local configuration", None
    if REPORT.search(path):
        return "possible identity or report filename", None
    if name.suffix not in SOURCE and path not in {".gitignore", ".githooks/pre-commit", ".gitattributes"}:
        return "unreviewed file type", None
    try:
        text = data.decode("utf-8-sig")
    except UnicodeError:
        return "non-UTF8 attachment", None
    if "\0" in text:
        return "binary content", None
    if name.suffix == ".html":
        tags = Inputs()
        tags.feed(text)
        tags.close()
        if tags.bad_line:
            return "preset connection input", tags.bad_line
    for number, line in enumerate(text.splitlines(), 1):
        # Unquoted constants in firmware may be clock rates, not identifiers.
        personal = name.suffix == ".md" or any(t in line for t in ('"', "'", "//", "/*", "# "))
        if STUDENT.search(line) or (personal and NUMBER.search(line)):
            return "possible student identifier", number
        if any(rule.search(line) for rule in (PRIVATE, LITERAL, NETWORK_DEFINE, PAHO)):
            return "possible embedded credential or network setting", number
    return None


def git(*args):
    return subprocess.check_output(["git", *args], cwd=ROOT, stderr=subprocess.DEVNULL)


def main():
    entries = git("ls-files", "--stage", "-z").split(b"\0")
    seen_example = False
    for entry in filter(None, entries):
        meta, path = entry.decode().split("\t", 1)
        mode, oid, stage = meta.split()
        if stage != "0" or mode not in {"100644", "100755"}:
            sys.exit("Blocked: unresolved or non-regular entry")
        seen_example |= path == "network.example.h"
        issue = inspect(path, git("cat-file", "blob", oid))
        if issue:
            category, line = issue
            sys.exit("Blocked: " + category + (f" at line {line}" if line else ""))
    if not seen_example:
        sys.exit("Blocked: missing network example")
    print("Staged configuration checks passed")


if __name__ == "__main__":
    try:
        main()
    except Exception:
        sys.exit("Blocked: could not inspect the Git index safely")
