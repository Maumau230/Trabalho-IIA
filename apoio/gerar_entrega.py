#!/usr/bin/env python3
"""
Script de automacao para o TP2 de IIA:
1. Executa tp2_iia.exe nas instancias em instancias/ e gera os CSVs em resultados/.
2. Constroi o livro Excel Estudo_Experimental_TP2.xlsx com tabelas e graficos.
3. Empacota o ZIP de entrega (excluindo PDFs das aulas, enunciado e guias internos).
"""

import argparse
import csv
import datetime
from pathlib import Path
import subprocess
import sys
import zipfile

import openpyxl
from openpyxl.chart import BarChart, Reference
from openpyxl.styles import Alignment, Border, Font, PatternFill, Side
from openpyxl.utils import get_column_letter


BASE_DIR = Path(__file__).resolve().parent.parent
INSTANCIAS_DIR = BASE_DIR / "instancias"
RESULTADOS_DIR = BASE_DIR / "resultados"
SRC_DIR = BASE_DIR / "src"
EXE_PATH = BASE_DIR / "tp2_iia.exe"
EXCEL_PATH = BASE_DIR / "Estudo_Experimental_TP2.xlsx"

HEADER_FILL = PatternFill(start_color="1F4E78", end_color="1F4E78", fill_type="solid")
SUBHEADER_FILL = PatternFill(start_color="D9E1F2", end_color="D9E1F2", fill_type="solid")
ALT_FILL = PatternFill(start_color="F2F6FC", end_color="F2F6FC", fill_type="solid")
HEADER_FONT = Font(color="FFFFFF", bold=True, size=11)
TITLE_FONT = Font(color="1F4E78", bold=True, size=14)
SECTION_FONT = Font(color="1F4E78", bold=True, size=11)
BOLD_FONT = Font(bold=True)
THIN_SIDE = Side(style="thin", color="D0D7DE")
CELL_BORDER = Border(left=THIN_SIDE, right=THIN_SIDE, top=THIN_SIDE, bottom=THIN_SIDE)

SUMMARY_COLS = [
    "Instancia", "Grupo", "Metodo", "Runs", "Validas",
    "MelhorBeneficio", "MediaBeneficio", "DesvioPadrao",
    "PctInvalidas", "TempoMedioMs",
]
DETAIL_COLS = [
    "Instancia", "Grupo", "Metodo", "Run", "Seed", "Valida",
    "Beneficio", "Conflitos", "Avaliadas", "InvalidasGeradas", "TempoMs",
]
OTIMOS_REF = {
    "projets_10.txt": 530.0,
    "projets_30.txt": 429.0,
    "projets_70.txt": 805.0,
    "projets_150.txt": 2442.0,
    "exemplo_enunciado.txt": 85.0,
}


def ler_metadados_instancia(path: Path) -> tuple[int, int]:
    try:
        with path.open("r", encoding="utf-8", errors="ignore") as f:
            tokens = []
            for line in f:
                parts = line.strip().split()
                tokens.extend(parts)
                if len(tokens) >= 2:
                    return int(tokens[0]), int(tokens[1])
    except (OSError, ValueError):
        pass
    return 0, 0


def selecionar_instancias(incluir_exemplo: bool) -> tuple[list[Path], bool]:
    todas = list(INSTANCIAS_DIR.glob("*.txt"))
    moodle = [p for p in todas if p.name.lower() != "exemplo_enunciado.txt"]
    if moodle:
        escolhidas = todas if incluir_exemplo else moodle
        so_exemplo = False
    else:
        escolhidas = todas
        so_exemplo = True
    escolhidas.sort(key=lambda p: (ler_metadados_instancia(p)[0], p.name.lower()))
    return escolhidas, so_exemplo


def executar_experiencias(instancias: list[Path], runs: int, seed: int) -> list[tuple[Path, Path, Path]]:
    if not EXE_PATH.exists():
        raise FileNotFoundError(f"Executavel nao encontrado: {EXE_PATH}")

    RESULTADOS_DIR.mkdir(parents=True, exist_ok=True)
    stems_ativos = {f"estudo_{p.stem}" for p in instancias}
    for antigo in RESULTADOS_DIR.glob("estudo_*.csv"):
        base_name = antigo.stem.replace("_detalhado", "")
        if base_name not in stems_ativos:
            antigo.unlink(missing_ok=True)

    gerados = []
    for inst in instancias:
        csv_resumo = RESULTADOS_DIR / f"estudo_{inst.stem}.csv"
        csv_detalhe = RESULTADOS_DIR / f"estudo_{inst.stem}_detalhado.csv"
        cmd = [
            str(EXE_PATH),
            "--instancia", str(inst),
            "--runs", str(runs),
            "--seed", str(seed),
            "--estudo", "todos",
            "--csv", str(csv_resumo),
        ]
        print(f"[EXEC] A correr {inst.name} (runs={runs}, seed={seed})...")
        proc = subprocess.run(cmd, cwd=str(BASE_DIR), check=False)
        if proc.returncode != 0:
            raise RuntimeError(f"Falha ao executar {EXE_PATH.name} em {inst.name} (codigo {proc.returncode}).")
        if not csv_resumo.exists() or not csv_detalhe.exists():
            raise FileNotFoundError(f"CSVs esperados nao foram gerados para {inst.name}.")
        gerados.append((inst, csv_resumo, csv_detalhe))
    return gerados


def carregar_csv(path: Path, int_cols: set[str], float_cols: set[str]) -> list[dict]:
    rows = []
    with path.open("r", encoding="utf-8", newline="") as f:
        reader = csv.DictReader(f)
        for row in reader:
            parsed = {}
            for k, v in row.items():
                if k in int_cols:
                    parsed[k] = int(v)
                elif k in float_cols:
                    parsed[k] = float(v)
                else:
                    parsed[k] = v
            rows.append(parsed)
    return rows


def estilizar_cabecalho(ws, row_idx: int, num_cols: int) -> None:
    for col in range(1, num_cols + 1):
        cell = ws.cell(row=row_idx, column=col)
        cell.fill = HEADER_FILL
        cell.font = HEADER_FONT
        cell.alignment = Alignment(horizontal="center", vertical="center")
        cell.border = CELL_BORDER
    ws.row_dimensions[row_idx].height = 22


def escrever_tabela(ws, start_row: int, headers: list[str], rows: list[list],
                    int_idxs: set[int], float_idxs: set[int],
                    pct_idxs: set[int] | None = None) -> int:
    pct_idxs = pct_idxs or set()
    for col_idx, h in enumerate(headers, start=1):
        ws.cell(row=start_row, column=col_idx, value=h)
    estilizar_cabecalho(ws, start_row, len(headers))

    cur_row = start_row + 1
    for idx, row_vals in enumerate(rows):
        for col_idx, val in enumerate(row_vals, start=1):
            c = ws.cell(row=cur_row, column=col_idx, value=val)
            c.border = CELL_BORDER
            if idx % 2 == 1:
                c.fill = ALT_FILL
            if col_idx in int_idxs:
                c.number_format = "0"
                c.alignment = Alignment(horizontal="right", vertical="center")
            elif col_idx in pct_idxs:
                c.number_format = "0.00"
                c.alignment = Alignment(horizontal="right", vertical="center")
            elif col_idx in float_idxs:
                c.number_format = "#,##0.00"
                c.alignment = Alignment(horizontal="right", vertical="center")
            else:
                c.alignment = Alignment(horizontal="left", vertical="center")
        cur_row += 1
    return cur_row - 1


def ajustar_larguras(ws, max_col: int | None = None) -> None:
    limit = max_col or ws.max_column
    for col in range(1, limit + 1):
        max_len = 0
        col_letter = get_column_letter(col)
        for row in ws.iter_rows(min_col=col, max_col=col, min_row=1, max_row=ws.max_row):
            val = row[0].value
            if val is None:
                continue
            text = str(val)
            if len(text) > max_len:
                max_len = len(text)
        ws.column_dimensions[col_letter].width = min(max(max_len + 4, 12), 42)


def adicionar_grafico_barras(ws, titulo: str, y_titulo: str,
                             cat_col: int, data_cols: list[int],
                             min_row: int, max_row: int, anchor: str,
                             width: float = 18.0, height: float = 10.5) -> None:
    if max_row <= min_row:
        return
    chart = BarChart()
    chart.type = "col"
    chart.grouping = "clustered"
    chart.style = 10
    chart.title = titulo
    chart.y_axis.title = y_titulo
    chart.x_axis.title = "Metodo"
    chart.width = width
    chart.height = height

    cats = Reference(ws, min_col=cat_col, min_row=min_row + 1, max_row=max_row)
    for col in data_cols:
        data = Reference(ws, min_col=col, min_row=min_row, max_row=max_row)
        chart.add_data(data, titles_from_data=True)
    chart.set_categories(cats)
    ws.add_chart(chart, anchor)


def escrever_aba_por_instancia(ws, inst_infos: list[tuple[Path, int, int]],
                               rows: list[dict], titulo_grafico: str,
                               y_titulo: str, data_cols: list[int],
                               incluir_inval: bool = False) -> None:
    cur_r = 1
    for path, _, _ in inst_infos:
        sub = [r for r in rows if r["Instancia"] == path.name]
        if not sub:
            continue
        ws.cell(row=cur_r, column=1, value=f"Instancia: {path.name}").font = SECTION_FONT
        hdr_r = cur_r + 1
        end_r = escrever_tabela(
            ws, hdr_r, SUMMARY_COLS, [[r[c] for c in SUMMARY_COLS] for r in sub],
            int_idxs={4, 5}, float_idxs={6, 7, 8, 10}, pct_idxs={9}
        )
        adicionar_grafico_barras(
            ws, f"{titulo_grafico} - {path.name}", y_titulo,
            cat_col=3, data_cols=data_cols, min_row=hdr_r, max_row=end_r,
            anchor=f"L{cur_r}", width=20.0, height=10.5
        )
        if incluir_inval:
            adicionar_grafico_barras(
                ws, f"% Solucoes Invalidas Geradas - {path.name}", "% Invalidas",
                cat_col=3, data_cols=[9], min_row=hdr_r, max_row=end_r,
                anchor=f"X{cur_r}", width=16.0, height=10.5
            )
        cur_r = max(end_r + 3, cur_r + 24)
    ajustar_larguras(ws, len(SUMMARY_COLS))


def construir_excel(inst_infos: list[tuple[Path, int, int]],
                    resumo_rows: list[dict],
                    detalhe_rows: list[dict],
                    runs: int, seed: int) -> None:
    wb = openpyxl.Workbook()

    # 1. Resumo_Geral
    ws_resumo = wb.active
    ws_resumo.title = "Resumo_Geral"
    ws_resumo["A1"] = "Trabalho Pratico n. 2 (IIA) - Estudo Experimental"
    ws_resumo["A1"].font = TITLE_FONT
    ws_resumo["A2"] = (
        f"Gerado em: {datetime.datetime.now().strftime('%Y-%m-%d %H:%M')} | "
        f"Runs por configuracao: {runs} | Seed base: {seed} | "
        f"Instancias analisadas: {len(inst_infos)}"
    )

    ws_resumo["A4"] = "1. Resumo por Instancia (comparacao com o otimo de referencia)"
    ws_resumo["A4"].font = SECTION_FONT
    inst_table = []
    for path, n_proj, m_inc in inst_infos:
        sub = [r for r in resumo_rows if r["Instancia"] == path.name and r["Validas"] > 0]
        otimo_ref = OTIMOS_REF.get(path.name, 0.0)
        if sub:
            melhor_row = max(sub, key=lambda x: (x["MelhorBeneficio"], x["MediaBeneficio"]))
            melhor_val = melhor_row["MelhorBeneficio"]
            melhor_met = melhor_row["Metodo"]
            gap_pct = ((otimo_ref - melhor_val) / otimo_ref * 100.0) if otimo_ref > 0 else 0.0
        else:
            melhor_val = 0.0
            melhor_met = "N/A"
            gap_pct = 100.0 if otimo_ref > 0 else 0.0
        inst_table.append([path.name, n_proj, m_inc, otimo_ref, melhor_val, gap_pct, melhor_met])

    last_inst_row = escrever_tabela(
        ws_resumo, 5,
        ["Instancia", "N_Projetos", "M_Incompatibilidades", "Lucro_Otimo_Ref",
         "Melhor_Obtido", "Gap_Otimo_%", "Melhor_Metodo"],
        inst_table, int_idxs={2, 3}, float_idxs={4, 5}, pct_idxs={6}
    )

    if len(inst_table) > 0:
        chart_ov = BarChart()
        chart_ov.type = "col"
        chart_ov.grouping = "clustered"
        chart_ov.style = 10
        chart_ov.title = "Lucro Otimo de Referencia vs Melhor Obtido"
        chart_ov.y_axis.title = "Beneficio"
        chart_ov.x_axis.title = "Instancia"
        chart_ov.width = 16.5
        chart_ov.height = 9.0
        cats_ov = Reference(ws_resumo, min_col=1, min_row=6, max_row=last_inst_row)
        for col in (4, 5):
            data_ov = Reference(ws_resumo, min_col=col, min_row=5, max_row=last_inst_row)
            chart_ov.add_data(data_ov, titles_from_data=True)
        chart_ov.set_categories(cats_ov)
        ws_resumo.add_chart(chart_ov, "I4")

    sec2_row = max(last_inst_row + 2, 23)
    ws_resumo.cell(row=sec2_row, column=1, value="2. Comparacao Final (Pesquisa Local vs AG vs Hibridos)").font = SECTION_FONT
    comp_rows = [r for r in resumo_rows if r["Grupo"] == "Comparacao_Final"]
    comp_values = [[r[c] for c in SUMMARY_COLS] for r in comp_rows]
    comp_header_row = sec2_row + 1
    escrever_tabela(
        ws_resumo, comp_header_row, SUMMARY_COLS, comp_values,
        int_idxs={4, 5}, float_idxs={6, 7, 8, 10}, pct_idxs={9}
    )
    ajustar_larguras(ws_resumo, len(SUMMARY_COLS))

    # 2. 6.1_Pesquisa_Local
    ws_pl = wb.create_sheet("6.1_Pesquisa_Local")
    pl_rows = sorted(
        [r for r in resumo_rows if r["Grupo"].startswith("PL_")],
        key=lambda x: (x["Instancia"], x["Grupo"], x["Metodo"])
    )
    escrever_aba_por_instancia(
        ws_pl, inst_infos, pl_rows,
        "Pesquisa Local (Media)", "Beneficio Medio", data_cols=[7]
    )

    # 3. 6.2_Algoritmo_Genetico
    ws_ag = wb.create_sheet("6.2_Algoritmo_Genetico")
    ag_rows = sorted(
        [r for r in resumo_rows if r["Grupo"].startswith("AG_")],
        key=lambda x: (x["Instancia"], x["Grupo"], x["Metodo"])
    )
    escrever_aba_por_instancia(
        ws_ag, inst_infos, ag_rows,
        "Algoritmo Genetico (Media)", "Beneficio Medio", data_cols=[7]
    )

    # 4. 6.3_Hibridos_Final
    ws_hib = wb.create_sheet("6.3_Hibridos_Final")
    escrever_aba_por_instancia(
        ws_hib, inst_infos, comp_rows,
        "Qualidade (Melhor vs Media)", "Beneficio",
        data_cols=[6, 7], incluir_inval=True
    )

    # 5. Dados_Resumo_CSV
    ws_all_res = wb.create_sheet("Dados_Resumo_CSV")
    last_all_res = escrever_tabela(
        ws_all_res, 1, SUMMARY_COLS, [[r[c] for c in SUMMARY_COLS] for r in resumo_rows],
        int_idxs={4, 5}, float_idxs={6, 7, 8, 10}, pct_idxs={9}
    )
    ws_all_res.freeze_panes = "A2"
    ws_all_res.auto_filter.ref = f"A1:{get_column_letter(len(SUMMARY_COLS))}{max(last_all_res, 1)}"
    ajustar_larguras(ws_all_res, len(SUMMARY_COLS))

    # 6. Dados_Execucoes_Detalhe
    ws_det = wb.create_sheet("Dados_Execucoes_Detalhe")
    last_det = escrever_tabela(
        ws_det, 1, DETAIL_COLS, [[r[c] for c in DETAIL_COLS] for r in detalhe_rows],
        int_idxs={4, 5, 6, 8, 9, 10}, float_idxs={7, 11}
    )
    ws_det.freeze_panes = "A2"
    ws_det.auto_filter.ref = f"A1:{get_column_letter(len(DETAIL_COLS))}{max(last_det, 1)}"
    ajustar_larguras(ws_det, len(DETAIL_COLS))

    wb.save(EXCEL_PATH)
    print(f"[EXCEL] Guardado em: {EXCEL_PATH}")


def encontrar_relatorio() -> Path | None:
    ignorados = {
        "iia_2627_tp2.pdf",
        "06 melhoramento iterativo.pdf",
        "ficha 6_jogos_26_27.pdf",
        "ficha01_pesquisa_não_informada.pdf",
        "ficha02_pesquisa_informada.pdf",
        "ficha03_pesquisa_informada (heurísticas).pdf",
        "ficha5_algoritmos_genéticos.pdf",
    }
    candidatos = []
    for p in BASE_DIR.iterdir():
        if not p.is_file():
            continue
        low = p.name.lower()
        if low in ignorados or p.suffix.lower() not in {".pdf", ".docx"}:
            continue
        if "relatorio" in low or "relatório" in low:
            candidatos.append(p)
    if not candidatos:
        return None
    candidatos.sort(key=lambda p: (0 if p.suffix.lower() == ".pdf" else 1, p.name.lower()))
    return candidatos[0]


def criar_zip(zip_name: str, gerados: list[tuple[Path, Path, Path]], relatorio: Path | None) -> Path:
    zip_path = BASE_DIR / zip_name
    itens: list[tuple[Path, str]] = []

    for src_file in sorted(SRC_DIR.iterdir()):
        if src_file.is_file() and src_file.suffix.lower() in {".c", ".h"}:
            itens.append((src_file, f"src/{src_file.name}"))

    for extra in ["CMakeLists.txt", "tp2_iia.exe", "Estudo_Experimental_TP2.xlsx"]:
        p = BASE_DIR / extra
        if p.exists():
            itens.append((p, extra))

    for inst_path, csv_res, csv_det in gerados:
        itens.append((inst_path, f"instancias/{inst_path.name}"))
        itens.append((csv_res, f"resultados/{csv_res.name}"))
        itens.append((csv_det, f"resultados/{csv_det.name}"))

    if relatorio is not None:
        itens.append((relatorio, relatorio.name))

    with zipfile.ZipFile(zip_path, "w", compression=zipfile.ZIP_DEFLATED) as zf:
        for orig, arcname in itens:
            zf.write(orig, arcname)

    print(f"\n[ZIP] Criado: {zip_path} ({len(itens)} ficheiros)")
    for _, arcname in itens:
        print(f"  - {arcname}")
    return zip_path


def main() -> int:
    parser = argparse.ArgumentParser(description="Automatiza CSVs, Excel e ZIP de entrega do TP2 de IIA.")
    parser.add_argument("--runs", type=int, default=10, help="Numero de execucoes por configuracao (padrao: 10)")
    parser.add_argument("--seed", type=int, default=42, help="Semente base (padrao: 42)")
    parser.add_argument("--zip-name", default="MauricioMineiro_2024145083.zip", help="Nome do ZIP de entrega")
    parser.add_argument("--incluir-exemplo", action="store_true", help="Inclui exemplo_enunciado.txt mesmo havendo outras instancias")
    parser.add_argument("--sem-reexecutar", action="store_true", help="Reutiliza os CSVs e Excel existentes e apenas recria o ZIP")
    args = parser.parse_args()

    instancias, so_exemplo = selecionar_instancias(args.incluir_exemplo)
    if not instancias:
        print("Erro: nenhuma instancia .txt encontrada em instancias/.", file=sys.stderr)
        return 1

    if args.sem_reexecutar:
        gerados = [
            (p, RESULTADOS_DIR / f"estudo_{p.stem}.csv", RESULTADOS_DIR / f"estudo_{p.stem}_detalhado.csv")
            for p in instancias
        ]
    else:
        gerados = executar_experiencias(instancias, args.runs, args.seed)

        inst_infos = []
        resumo_rows = []
        detalhe_rows = []
        for inst_path, csv_res, csv_det in gerados:
            n_proj, m_inc = ler_metadados_instancia(inst_path)
            inst_infos.append((inst_path, n_proj, m_inc))
            resumo_rows.extend(carregar_csv(
                csv_res,
                int_cols={"Runs", "Validas"},
                float_cols={"MelhorBeneficio", "MediaBeneficio", "DesvioPadrao", "PctInvalidas", "TempoMedioMs"},
            ))
            detalhe_rows.extend(carregar_csv(
                csv_det,
                int_cols={"Run", "Seed", "Valida", "Conflitos", "Avaliadas", "InvalidasGeradas"},
                float_cols={"Beneficio", "TempoMs"},
            ))

        construir_excel(inst_infos, resumo_rows, detalhe_rows, args.runs, args.seed)
    relatorio = encontrar_relatorio()
    criar_zip(args.zip_name, gerados, relatorio)

    if so_exemplo or relatorio is None:
        print("\n[AVISO] Entrega ainda incompleta segundo o enunciado:")
        if so_exemplo:
            print("  * Faltam as 4 instancias do Moodle na pasta instancias/ (foi usado exemplo_enunciado.txt).")
        if relatorio is None:
            print("  * Falta o ficheiro do relatorio (ex.: Relatorio_TP2.pdf) na raiz de Trabalho Pratico 2/.")
        print("  Depois de adicionar esses ficheiros, volta a correr: python gerar_entrega.py")

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
