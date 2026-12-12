"""Confere o catálogo. Com caminho da pasta src da PLAY 020.1, confere também os dados Rust."""
from collections import Counter
from hashlib import sha256
from pathlib import Path
import re
import subprocess
import sys
from tempfile import TemporaryDirectory

HERE = Path(__file__).resolve().parent
SOURCE = HERE.parent / "src"
PIN = "2a774ec368652a1ba072e8e0baf2471177dad510345cff88a19e062c28719201"

def verify():
    rows = {}
    titles = set()
    special = 0
    for line in (SOURCE / "catalogo.inc").read_text("utf-8").splitlines():
        if not line.strip() or line.startswith("//"):
            continue
        section = line.split(",")[0].strip("{ ")
        group, key, label, values, captions, tip = re.findall(r'L"([^"]*)"', line)
        assert section in ("SETTING", "MENUFILE")
        assert key not in rows and (group, label) not in titles, key
        assert re.fullmatch("[a-z0-9_]+", key), key
        assert group and label and tip and len(label) <= 34 and len(tip) <= 84
        assert max(len(values), len(captions)) < 128, key
        opts, labels = values.split("|"), captions.split("|")
        assert opts[0] == "default" and labels[0] == "Padrão"
        assert len(labels) == len(set(opts)) == len(opts) and 1 < len(opts) <= 32
        assert all(v.strip() == v and v for v in opts + labels)
        assert all(len(c) <= 34 for c in labels)
        if group in ("Qualidade", "Sombras", "Texturas", "Ambiente"):
            assert tip.startswith("Experimental.") and section == "SETTING"
            special += 1
        rows[key] = (section, opts)
        titles.add((group, label))
    assert special == 81
    assert Counter(c for c, _ in rows.values()) == {"SETTING": 114, "MENUFILE": 24}
    canonical = "\n".join(sorted(k + "=" + "|".join(v) for k, (_, v) in rows.items()))
    assert sha256(canonical.encode()).hexdigest() == PIN
    print("Catálogo válido,", len(rows), "chaves e", sum(len(v) for _, v in rows.values()), "escolhas com os padrões.")
    return rows

def pinned(path, digest):
    text = path.read_text(encoding="utf-8-sig")
    if sha256(text.encode()).hexdigest() != digest:
        raise ValueError("A origem é diferente da revisão de referência. " + str(path))
    return text

def compare(rows, root):
    # Usa as tabelas da revisão 68ab8ca4. A compilação temporária contém
    # somente definições de opções e o enumerador de teste abaixo.
    settings = pinned(root/"crates/larp-game/src/settings.rs",
        "8539276291448d0ce4f57f32ef8efd94190d78a24e72d989157bec8cef9b4292")
    extra = pinned(root/"crates/larp-hle/src/settings/extra.rs",
        "09d31c303217ccc4876c7096a8ccfaeb2636e1646612a9d2c0cfea7cb9e25220")
    tables = extra[extra.index("#[derive("):extra.index("pub(super) fn start(")]
    enumerate_rs = r'''
fn main() {
    for s in settings::SETTINGS {
        println!("SETTING\t{}\t{}", s.key, s.choices.iter().map(|c| c.text).collect::<Vec<_>>().join("|"));
    }
    for s in extra::STARTS {
        if s.store == extra::Store::Menu && !matches!(s.key,"graphics_preset"|"panel_shown") {
            println!("MENUFILE\t{}\t{}", s.key, s.values.iter().map(|v| v.0).filter(|v| !v.is_empty()).collect::<Vec<_>>().join("|"));
        }
    }
}
'''
    with TemporaryDirectory() as tmp:
        probe = Path(tmp)/"catalogo.rs"
        binary = Path(tmp)/"catalogo.exe"
        probe.write_text("mod settings {\n" + settings + "\n}\nmod extra {\n" + tables + "\n}\n" + enumerate_rs,
                         encoding="utf-8")
        subprocess.run(["rustc", "--edition=2024", "-A", "dead_code", str(probe), "-o", str(binary)], check=True)
        reference = subprocess.check_output([str(binary)], encoding="utf-8")
    expected = {}
    for line in reference.splitlines():
        section, key, vals = line.split("\t")
        values = vals.split("|")
        if key == "stream_budget":
            # Valores próprios do NEXO, além dos oferecidos pelo motor.
            values = sorted(values + ["2688", "3072"], key=int)
        expected[key] = (section, ["default"] + values)
    for key, text in (("style", "classic|new"), ("see", "0|10|20|30|40|50|60|70|80"),
                      ("text", "small|medium|large|xlarge"), ("console", "series-s|series-x")):
        expected[key] = ("MENUFILE", ["default"] + text.split("|"))
    assert rows.keys() == expected.keys(), rows.keys() ^ expected.keys()
    for k,v in rows.items():
        assert v == expected[k], (k, v, expected[k])
    print("Conferência com as tabelas originais da PLAY 020.1 aprovada.")

if __name__ == "__main__":
    if not __debug__:
        raise RuntimeError("Execute o teste sem a opção -O.")
    actual = verify()
    if len(sys.argv) == 2:
        compare(actual, Path(sys.argv[1]))
