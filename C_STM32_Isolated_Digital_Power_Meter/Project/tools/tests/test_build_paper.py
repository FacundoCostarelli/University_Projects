"""ESP: Pruebas unitarias para tools/build_paper.py y auditoría del manuscrito IEEE.
ENG: Unit tests of tools/build_paper.py and check of the IEEE manuscript.
"""

import pathlib
import tempfile
import unittest
from unittest import mock

from tools import build_paper


class PaperAuditTests(unittest.TestCase):
    """ESP: Verifica las reglas de auditoría LaTeX y consistencia del paper real.
    ENG: Checks the LaTeX rules and the consistency of the real paper.
    """

    def test_real_paper_passes_audit(self) -> None:
        ok, msgs = build_paper.audit_latex_source(
            build_paper.PAPER_TEX, check_ieee_paper=True
        )
        self.assertTrue(ok, msg=f"Auditoría del paper falló: {msgs}")

    def test_shortstack_double_backslash_brace_does_not_false_positive(self) -> None:
        tex = r"""
\documentclass[journal]{IEEEtran}
\begin{document}
\begin{abstract}
Resumen breve de prueba para verificar llaves y citas \cite{uno}.
\end{abstract}
\section{Prueba}
Tabla con \shortstack{Offset\\{}[V o A]} y cita \cite{uno}.
\label{sec:uno} Ver Sección~\ref{sec:uno}.
\begin{thebibliography}{1}
\bibitem{uno} Referencia uno.
\end{thebibliography}
\end{document}
"""
        with tempfile.TemporaryDirectory() as tmp:
            p = pathlib.Path(tmp) / "test.tex"
            p.write_text(tex, encoding="utf-8")
            ok, msgs = build_paper.audit_latex_source(p, check_ieee_paper=True)
            self.assertTrue(ok, msg=msgs)

    def test_citation_out_of_order_fails(self) -> None:
        tex = r"""
\documentclass[journal]{IEEEtran}
\begin{document}
\begin{abstract}
Resumen de prueba.
\end{abstract}
Primero \cite{dos} y luego \cite{uno}.
\begin{thebibliography}{2}
\bibitem{uno} Ref uno.
\bibitem{dos} Ref dos.
\end{thebibliography}
\end{document}
"""
        with tempfile.TemporaryDirectory() as tmp:
            p = pathlib.Path(tmp) / "order.tex"
            p.write_text(tex, encoding="utf-8")
            ok, msgs = build_paper.audit_latex_source(p, check_ieee_paper=True)
            self.assertFalse(ok)
            self.assertTrue(any("orden secuencial" in m for m in msgs), msg=msgs)

    def test_abstract_over_250_words_fails(self) -> None:
        words = " ".join(["palabra"] * 255)
        tex = (
            "\\begin{document}\n"
            "\\begin{abstract}\n"
            f"{words}\n"
            "\\end{abstract}\n"
            "\\begin{thebibliography}{0}\n"
            "\\end{thebibliography}\n"
            "\\end{document}\n"
        )
        with tempfile.TemporaryDirectory() as tmp:
            p = pathlib.Path(tmp) / "long_abs.tex"
            p.write_text(tex, encoding="utf-8")
            ok, msgs = build_paper.audit_latex_source(p, check_ieee_paper=True)
            self.assertFalse(ok)
            self.assertTrue(any("250 palabras" in m for m in msgs), msg=msgs)

    def test_undefined_ref_fails(self) -> None:
        tex = r"""
\begin{document}
\begin{abstract}
Texto corto.
\end{abstract}
Ver \ref{fig:inexistente}.
\begin{thebibliography}{0}
\end{thebibliography}
\end{document}
"""
        with tempfile.TemporaryDirectory() as tmp:
            p = pathlib.Path(tmp) / "bad_ref.tex"
            p.write_text(tex, encoding="utf-8")
            ok, msgs = build_paper.audit_latex_source(p, check_ieee_paper=True)
            self.assertFalse(ok)
            self.assertTrue(any("fig:inexistente" in m for m in msgs), msg=msgs)


class CompileTexTests(unittest.TestCase):
    """ESP: Verifica la invocación a pdflatex y el aislamiento de auxiliares.
    ENG: Checks the call to pdflatex and the isolation of the auxiliary files.
    """

    def test_compile_tex_runs_two_passes_and_copies_pdf(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = pathlib.Path(tmp)
            paper_dir = root / "paper"
            paper_dir.mkdir()
            tex_path = paper_dir / "doc.tex"
            tex_path.write_text("\\begin{document}Hola\\end{document}", encoding="utf-8")
            build_dir = root / "build" / "doc"
            out_pdf = paper_dir / "doc.pdf"
            calls = []

            def fake_run(cmd, cwd, capture_output, text, encoding, errors):
                calls.append((cmd, pathlib.Path(cwd)))
                build_dir.mkdir(parents=True, exist_ok=True)
                (build_dir / "doc.pdf").write_bytes(b"%PDF-1.4 mock")
                (build_dir / "doc.aux").write_text("aux", encoding="utf-8")
                (build_dir / "doc.log").write_text(
                    "Output written on doc.pdf (1 page).", encoding="utf-8"
                )
                return mock.Mock(returncode=0, stdout="", stderr="")

            with mock.patch("tools.build_paper.subprocess.run", side_effect=fake_run):
                ok, msgs = build_paper.compile_tex(
                    tex_path=tex_path,
                    pdflatex=pathlib.Path("pdflatex"),
                    build_dir=build_dir,
                    output_pdf=out_pdf,
                    keep_build=False,
                )

            self.assertTrue(ok, msg=msgs)
            self.assertEqual(len(calls), 2)
            for cmd, cwd in calls:
                self.assertEqual(cwd, paper_dir.resolve())
                self.assertIn(f"-output-directory={build_dir.resolve()}", cmd)
                self.assertEqual(cmd[-1], "doc.tex")
            self.assertTrue(out_pdf.is_file())
            self.assertFalse((paper_dir / "doc.aux").exists())
            self.assertFalse(build_dir.exists())


if __name__ == "__main__":
    unittest.main()
