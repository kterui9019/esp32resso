"""Rebuild the standalone, simulated page from the embedded firmware UI."""
import argparse
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]


def generate():
    source = (ROOT / "src/page.h").read_text(encoding="utf-8")
    html = source.split('R"HTML(', 1)[1].split(')HTML"', 1)[0]
    mock = (ROOT / "scripts/demo.js").read_text(encoding="utf-8")
    substitutions = [
        ('<meta charset="utf-8">', '<meta charset="utf-8"><meta http-equiv="Content-Security-Policy" '
         'content="default-src \'none\'; script-src \'unsafe-inline\'; style-src \'unsafe-inline\'; '
         'connect-src \'none\'; form-action \'none\'; base-uri \'none\'">'),
        ('<title>ECP3220J | 抽出コントロール</title>', '<title>オフラインデモ | ECP3220J</title>'),
        ('<header>', '<div style="font-size:12px;color:#ffca89;text-align:center;padding-top:7px">'
         'オフラインデモ　履歴・計測値はシミュレーションです</div><header>'),
        ("let screen='brew',preview=false", "let screen='brew',preview=true"),
        ("const mode=index??+$('mode').value", "const mode=index??(!cfg?0:+$('mode').value)"),
        ("$('download').href=url;", "$('download').href=URL.createObjectURL(new Blob([JSON.stringify(data)],"
         "{type:'application/json'}));"),
        ("\nconnect()\n", """
$('key').disabled=true;$('form').querySelector('button').disabled=true
$('form').querySelector('p').textContent='デモではWi-Fi設定を変更できません。'
$('zero').onclick=()=>alert('デモではゼロ点校正を行いません。')
connect()
"""),
    ]
    for old, new in substitutions:
        if html.count(old) != 1:
            raise ValueError(f"Unexpected firmware UI structure near {old!r}")
        html = html.replace(old, new)
    return html.replace("<script>", f"<script>\n{mock}</script>\n<script>", 1) + "\n"


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true", help="Fail if docs/demo.html is out of date")
    args = parser.parse_args()
    path = ROOT / "docs/demo.html"
    demo = generate()
    if args.check:
        if not path.exists() or path.read_text(encoding="utf-8") != demo:
            sys.exit("Run python3 scripts/demo.py to update docs/demo.html")
    else:
        path.write_text(demo, encoding="utf-8")
