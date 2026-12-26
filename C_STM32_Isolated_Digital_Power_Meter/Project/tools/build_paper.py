#!/usr/bin/env python3
"""ESP: Herramienta local para auditar y compilar documentos LaTeX del proyecto.

Permite verificar el manuscrito IEEE del paper (`docs/paper/power_meter_paper.tex`)
sin requerir LaTeX instalado (`--check`) y compilar a PDF el paper y/o los
manuales (`docs/manuals/`) manteniendo los archivos auxiliares fuera de `docs/`.

Uso habitual desde la raíz del repositorio:
    python tools/build_paper.py --info
    python tools/build_paper.py --check
    python tools/build_paper.py
    python tools/build_paper.py --figures --target all
ENG: Local tool to check and compile the LaTeX documents of the project.
It checks the IEEE manuscript (`docs/paper/power_meter_paper.tex`) without LaTeX installed
(`--check`) and compiles the paper and/or the manuals (`docs/manuals/`), keeping the auxiliary files
out of `docs/`.
Usage from the repository root: python tools/build_paper.py [--info | --check | --figures --target
all]
"""

import argparse
import glob
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parent.parent
PAPER_TEX = REPO_ROOT / "docs" / "paper" / "power_meter_paper.tex"
MANUALS_DIR = REPO_ROOT / "docs" / "manuals"
BUILD_ROOT = REPO_ROOT / "build" / "latex"
FIGURES_SCRIPT = REPO_ROOT / "tools" / "generate_paper_figures.py"
ABSTRACT_MAX_WORDS = 250


def _windows_candidate_paths():
    """ESP: Devuelve posibles rutas de `pdflatex.exe` en instalaciones Windows.
    ENG: Returns possible paths of `pdflatex.exe` in Windows installations.
    """
    local_app = os.environ.get("LOCALAPPDATA", "")
    app_data = os.environ.get("APPDATA", "")
    candidates = [
        Path(local_app) / "Programs" / "MiKTeX" / "miktex" / "bin" / "x64" / "pdflatex.exe"
        if local_app else None,
        Path(r"C:\Program Files\MiKTeX\miktex\bin\x64\pdflatex.exe"),
        Path(r"D:\Program Files\MiKTeX\miktex\bin\x64\pdflatex.exe"),
        Path(app_data) / "TinyTeX" / "bin" / "windows" / "pdflatex.exe"
        if app_data else None,
    ]
    for pattern in (
        r"C:\texlive\*\bin\windows\pdflatex.exe",
        r"D:\texlive\*\bin\windows\pdflatex.exe",
        r"C:\texlive\*\bin\win32\pdflatex.exe",
    ):
        for match in sorted(glob.glob(pattern), reverse=True):
            candidates.append(Path(match))
    return [p for p in candidates if p is not None]


def find_pdflatex(explicit_path=None):
    """ESP: Localiza el ejecutable `pdflatex` en el sistema o en la ruta indicada.
    ENG: Finds the `pdflatex` executable in the system or in the given path.
    """
    if explicit_path:
        candidate = Path(explicit_path)
        return candidate if candidate.is_file() else None

    in_path = shutil.which("pdflatex")
    if in_path:
        return Path(in_path)

    if sys.platform.startswith("win"):
        for candidate in _windows_candidate_paths():
            if candidate.is_file():
                return candidate
    return None


def _strip_comments_and_escapes(tex_text):
    """ESP: Elimina comentarios LaTeX, `\\\\` literales y llaves escapadas.
    ENG: Removes LaTeX comments, literal `\\\\` and escaped braces.
    """
    cleaned = tex_text.replace("\\\\", " ")
    cleaned = re.sub(r"(?m)(?<!\\)%.*$", "", cleaned)
    cleaned = re.sub(r"\\[{}]", " ", cleaned)
    return cleaned


def _count_abstract_words(tex_text):
    """ESP: Extrae y cuenta palabras del entorno `abstract`.
    ENG: Extracts and counts the words of the `abstract` environment.
    """
    match = re.search(r"\\begin\{abstract\}(.*?)\\end\{abstract\}", tex_text, re.S)
    if not match:
        return None
    body = re.sub(r"\\[a-zA-Z]+\*?(?:\[[^\]]*\])?", " ", match.group(1))
    body = re.sub(r"[{}$~\\]", " ", body)
    words = [token for token in body.split() if any(ch.isalnum() for ch in token)]
    return len(words)


def audit_latex_source(tex_path, check_ieee_paper=True):
    """ESP: Audita sintaxis básica, referencias y reglas editoriales IEEE del `.tex`.
    ENG: Checks basic syntax, references and IEEE editorial rules of the `.tex`.
    """
    errors = []
    notes = []
    path = Path(tex_path)
    if not path.is_file():
        return False, [f"No se encontró el archivo fuente: {path}"]

    tex_text = path.read_text(encoding="utf-8")

    if re.search(r"(?m)^(?:<<<<<<<|=======|>>>>>>>)(?:\s|$)", tex_text):
        errors.append("Se detectaron marcadores de conflicto Git en el archivo.")

    cleaned = _strip_comments_and_escapes(tex_text)

    balance = 0
    for lineno, line in enumerate(cleaned.splitlines(), 1):
        for ch in line:
            if ch == "{":
                balance += 1
            elif ch == "}":
                balance -= 1
            if balance < 0:
                errors.append(f"Llave de cierre '}}' sin apertura en línea {lineno}.")
                balance = 0
                break
    if balance != 0:
        errors.append(f"Llaves desbalanceadas al final del archivo (saldo: {balance:+d}).")

    env_stack = []
    env_pairs = 0
    for token in re.finditer(r"\\(begin|end)\{([^}]+)\}", cleaned):
        kind, env_name = token.group(1), token.group(2)
        if kind == "begin":
            env_stack.append(env_name)
        else:
            if not env_stack:
                errors.append(f"Entorno \\end{{{env_name}}} sin apertura previa.")
            elif env_stack[-1] != env_name:
                errors.append(
                    f"Entorno mal anidado: se esperaba \\end{{{env_stack[-1]}}} "
                    f"y apareció \\end{{{env_name}}}."
                )
            else:
                env_stack.pop()
                env_pairs += 1
    if env_stack:
        errors.append(f"Entornos sin cerrar: {', '.join(env_stack)}.")
    else:
        notes.append(f"Entornos balanceados: {env_pairs} pares.")

    labels = set(re.findall(r"\\label\{([^}]+)\}", cleaned))
    refs = set(re.findall(r"\\ref\{([^}]+)\}", cleaned))
    missing_refs = sorted(refs - labels)
    if missing_refs:
        errors.append(f"Referencias sin etiqueta \\label: {', '.join(missing_refs)}.")
    else:
        notes.append(f"Referencias cruzadas OK: {len(refs)} \\ref sobre {len(labels)} \\label.")

    if check_ieee_paper:
        word_count = _count_abstract_words(cleaned)
        if word_count is None:
            errors.append("No se encontró el entorno \\begin{abstract}...\\end{abstract}.")
        elif word_count > ABSTRACT_MAX_WORDS:
            errors.append(
                f"El resumen supera el límite IEEE ({word_count} > {ABSTRACT_MAX_WORDS} palabras)."
            )
        else:
            notes.append(f"Resumen: {word_count}/{ABSTRACT_MAX_WORDS} palabras.")

        body = cleaned.split(r"\begin{thebibliography}")[0]
        cite_order = []
        for match in re.finditer(r"\\cite(?:\[[^\]]*\])?\{([^}]+)\}", body):
            for key in (item.strip() for item in match.group(1).split(",")):
                if key and key not in cite_order:
                    cite_order.append(key)

        bib_order = re.findall(r"\\bibitem(?:\[[^\]]*\])?\{([^}]+)\}", cleaned)
        missing_bib = sorted(set(cite_order) - set(bib_order))
        unused_bib = sorted(set(bib_order) - set(cite_order))
        if missing_bib:
            errors.append(f"Citas sin entrada \\bibitem: {', '.join(missing_bib)}.")
        if unused_bib:
            errors.append(f"Entradas \\bibitem sin citar: {', '.join(unused_bib)}.")
        if not missing_bib and not unused_bib and cite_order != bib_order:
            for idx, (cited, bib) in enumerate(zip(cite_order, bib_order), 1):
                if cited != bib:
                    errors.append(
                        f"Citas fuera de orden secuencial IEEE en posición {idx}: "
                        f"primera aparición '{cited}', bibliografía '{bib}'."
                    )
                    break
        elif not missing_bib and not unused_bib:
            notes.append(f"Citas IEEE en orden secuencial exacto: {len(bib_order)}/{len(bib_order)}.")

    return len(errors) == 0, errors if errors else notes


def analyze_pdflatex_log(log_text):
    """ESP: Resume advertencias de referencias y necesidad de reejecución en un log.
    ENG: Summarizes the reference warnings and the need to run again from a log.
    """
    needs_rerun = bool(
        re.search(
            r"Rerun to get cross-references right|Label\(s\) may have changed",
            log_text,
        )
    )
    undefined_refs = len(re.findall(r"Reference `[^']+' on page \d+ undefined", log_text))
    undefined_cites = len(re.findall(r"Citation `[^']+' on page \d+ undefined", log_text))
    overfull_hbox = len(re.findall(r"Overfull \\hbox", log_text))
    return {
        "needs_rerun": needs_rerun,
        "undefined_refs": undefined_refs,
        "undefined_cites": undefined_cites,
        "overfull_hbox": overfull_hbox,
    }


def compile_tex(
    tex_path,
    pdflatex,
    build_dir,
    output_pdf=None,
    max_passes=3,
    keep_build=False,
):
    """ESP: Compila un `.tex` con `pdflatex` en un directorio auxiliar y copia el PDF.
    ENG: Compiles a `.tex` with `pdflatex` in an auxiliary folder and copies the PDF.
    """
    tex_path = Path(tex_path).resolve()
    build_dir = Path(build_dir).resolve()
    target_pdf = Path(output_pdf).resolve() if output_pdf else tex_path.with_suffix(".pdf")
    messages = []

    build_dir.mkdir(parents=True, exist_ok=True)
    command = [
        str(pdflatex),
        "-interaction=nonstopmode",
        "-halt-on-error",
        f"-output-directory={build_dir}",
        tex_path.name,
    ]

    log_summary = {"needs_rerun": False, "undefined_refs": 0, "undefined_cites": 0, "overfull_hbox": 0}
    passes_run = 0
    try:
        for pass_idx in range(1, max_passes + 1):
            passes_run = pass_idx
            result = subprocess.run(
                command,
                cwd=tex_path.parent,
                capture_output=True,
                text=True,
                encoding="utf-8",
                errors="replace",
            )
            if result.returncode != 0:
                tail = "\n".join((result.stdout + "\n" + result.stderr).splitlines()[-30:])
                messages.append(
                    f"pdflatex falló en la pasada {pass_idx} de {tex_path.name} "
                    f"(código {result.returncode}):\n{tail}"
                )
                return False, messages

            log_path = build_dir / f"{tex_path.stem}.log"
            if log_path.is_file():
                log_summary = analyze_pdflatex_log(
                    log_path.read_text(encoding="utf-8", errors="replace")
                )
            if pass_idx >= 2 and not log_summary["needs_rerun"]:
                break

        built_pdf = build_dir / f"{tex_path.stem}.pdf"
        if not built_pdf.is_file():
            messages.append(f"pdflatex finalizó sin generar {built_pdf}.")
            return False, messages

        target_pdf.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(built_pdf, target_pdf)
        messages.append(
            f"PDF generado ({passes_run} pasadas): {target_pdf} "
            f"(refs sin resolver: {log_summary['undefined_refs']}, "
            f"citas sin resolver: {log_summary['undefined_cites']}, "
            f"overfull hbox: {log_summary['overfull_hbox']})"
        )
        return True, messages
    finally:
        if not keep_build:
            shutil.rmtree(build_dir, ignore_errors=True)


def target_files(target):
    """ESP: Devuelve lista de tuplas `(Path, check_ieee_paper)` según `--target`.
    ENG: Returns a list of `(Path, check_ieee_paper)` tuples according to `--target`.
    """
    targets = []
    if target in ("paper", "all"):
        targets.append((PAPER_TEX, True))
    if target in ("manuals", "all"):
        for manual in sorted(MANUALS_DIR.glob("*.tex")):
            targets.append((manual, False))
    return targets


def _print_missing_pdflatex_help():
    """ESP: Imprime guía clara para instalar LaTeX opcionalmente o usar Overleaf.
    ENG: Prints a guide to install LaTeX or use Overleaf.
    """
    print(
        "ERROR: No se encontró `pdflatex` en PATH ni en rutas habituales.\n"
        "Opciones para compilar el PDF:\n"
        "  - Windows (MiKTeX usuario): winget install MiKTeX.MiKTeX --scope user\n"
        "  - Linux / WSL (Ubuntu/Debian): sudo apt install texlive-latex-extra "
        "texlive-publishers texlive-lang-spanish\n"
        "  - O bien subir docs/paper/power_meter_paper.tex y docs/paper/figures/ a Overleaf.\n"
        "Para verificar sintaxis, citas y resumen sin LaTeX instalado: "
        "python tools/build_paper.py --check",
        file=sys.stderr,
    )


def main(argv=None):
    """ESP: Punto de entrada CLI para auditar y compilar el paper y manuales.
    ENG: Command line entry point to check and compile the paper and manuals.
    """
    parser = argparse.ArgumentParser(
        description="Audita y compila localmente el paper IEEE y los manuales LaTeX."
    )
    parser.add_argument(
        "--info",
        action="store_true",
        help="Muestra si pdflatex está disponible y la ubicación de los archivos.",
    )
    parser.add_argument(
        "--check",
        action="store_true",
        help="Ejecuta la auditoría LaTeX/IEEE sin invocar pdflatex.",
    )
    parser.add_argument(
        "--figures",
        action="store_true",
        help="Regenera las figuras vectoriales con tools/generate_paper_figures.py antes.",
    )
    parser.add_argument(
        "--target",
        choices=("paper", "manuals", "all"),
        default="paper",
        help="Conjunto de documentos a procesar (por defecto: paper).",
    )
    parser.add_argument(
        "--output",
        type=Path,
        default=None,
        help="Ruta PDF de salida (solo aplicable con --target paper).",
    )
    parser.add_argument(
        "--pdflatex",
        type=Path,
        default=None,
        help="Ruta explícita al binario pdflatex.",
    )
    parser.add_argument(
        "--keep-build",
        action="store_true",
        help="Conserva los archivos auxiliares en build/latex/ tras compilar.",
    )
    args = parser.parse_args(argv)

    if args.output and args.target != "paper":
        parser.error("--output solo puede usarse con --target paper.")

    pdflatex = find_pdflatex(args.pdflatex)

    if args.info:
        print(f"Repositorio: {REPO_ROOT}")
        print(f"Paper TeX:   {PAPER_TEX}")
        print(f"Manuales:    {MANUALS_DIR}")
        print(f"pdflatex:    {pdflatex if pdflatex else 'NO ENCONTRADO'}")
        return 0

    if args.figures:
        fig_res = subprocess.run([sys.executable, str(FIGURES_SCRIPT)], cwd=REPO_ROOT)
        if fig_res.returncode != 0:
            return fig_res.returncode

    docs = target_files(args.target)
    if not docs:
        print("No se encontraron archivos .tex para el target seleccionado.", file=sys.stderr)
        return 1

    all_ok = True
    for tex_path, is_ieee in docs:
        ok, msgs = audit_latex_source(tex_path, check_ieee_paper=is_ieee)
        prefix = "OK" if ok else "ERROR"
        print(f"[AUDIT {prefix}] {tex_path.relative_to(REPO_ROOT)}")
        for msg in msgs:
            print(f"  - {msg}")
        if not ok:
            all_ok = False

    if not all_ok:
        return 1
    if args.check:
        return 0

    if pdflatex is None:
        _print_missing_pdflatex_help()
        return 1

    for tex_path, _is_ieee in docs:
        build_dir = BUILD_ROOT / tex_path.stem
        out_pdf = args.output if args.target == "paper" else None
        ok, msgs = compile_tex(
            tex_path=tex_path,
            pdflatex=pdflatex,
            build_dir=build_dir,
            output_pdf=out_pdf,
            keep_build=args.keep_build,
        )
        for msg in msgs:
            print(msg, file=sys.stdout if ok else sys.stderr)
        if not ok:
            return 1

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
