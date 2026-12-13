#!/usr/bin/env python3
"""
Gera o relatorio do TP2 de IIA (Relatorio_TP2.docx e Relatorio_TP2.pdf)
a partir dos resultados reais dos CSVs em resultados/.
"""

import csv
from pathlib import Path
import shutil

import docx
from docx.enum.table import WD_TABLE_ALIGNMENT, WD_ALIGN_VERTICAL
from docx.enum.text import WD_ALIGN_PARAGRAPH
from docx.oxml import OxmlElement, parse_xml
from docx.oxml.ns import nsdecls
from docx.shared import Cm, Pt, RGBColor
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt


BASE_DIR = Path(__file__).resolve().parent.parent
RESULTADOS_DIR = BASE_DIR / "resultados"
FIG_DIR = BASE_DIR / "figuras_relatorio"
DOCX_PATH = BASE_DIR / "apoio" / "Relatorio_TP2.docx"
PDF_PATH = BASE_DIR / "Relatorio_TP2.pdf"

INSTANCIAS_ORDEM = [
    ("projets_10.txt", "projets_10", 10, 4, 530.0),
    ("projets_30.txt", "projets_30", 30, 218, 429.0),
    ("projets_70.txt", "projets_70", 70, 724, 805.0),
    ("projets_150.txt", "projets_150", 150, 1118, 2442.0),
]


def carregar_todos_csvs() -> dict[str, dict[str, dict]]:
    dados: dict[str, dict[str, dict]] = {}
    for inst_file, stem, _, _, _ in INSTANCIAS_ORDEM:
        csv_path = RESULTADOS_DIR / f"estudo_{stem}.csv"
        dados[inst_file] = {}
        with csv_path.open("r", encoding="utf-8", newline="") as f:
            for row in csv.DictReader(f):
                dados[inst_file][row["Metodo"]] = {
                    "Grupo": row["Grupo"],
                    "Runs": int(row["Runs"]),
                    "Validas": int(row["Validas"]),
                    "Melhor": float(row["MelhorBeneficio"]),
                    "Media": float(row["MediaBeneficio"]),
                    "Desvio": float(row["DesvioPadrao"]),
                    "Inval": float(row["PctInvalidas"]),
                    "Tempo": float(row["TempoMedioMs"]),
                }
    return dados


def gerar_figuras(dados: dict[str, dict[str, dict]]) -> tuple[Path, Path]:
    FIG_DIR.mkdir(parents=True, exist_ok=True)

    # Figura 1: Penalizacao vs Reparacao
    insts_f1 = ["projets_30.txt", "projets_70.txt", "projets_150.txt"]
    labels_f1 = ["projets_30 (N=30)", "projets_70 (N=70)", "projets_150 (N=150)"]
    pares = [
        ("TC", "TC_Penalizacao", "TC_Reparacao"),
        ("RS", "RS_V1_Penalizacao", "RS_V1_Reparacao"),
        ("AG", "AG_Penalizacao", "AG_Reparacao"),
    ]

    fig, axes = plt.subplots(1, 3, figsize=(10.8, 3.6), dpi=220)
    x = [0, 1, 2]
    w = 0.35
    for ax, inst_key, lbl in zip(axes, insts_f1, labels_f1):
        vals_pen = [dados[inst_key][m_pen]["Media"] for _, m_pen, _ in pares]
        vals_rep = [dados[inst_key][m_rep]["Media"] for _, _, m_rep in pares]
        b1 = ax.bar([i - w / 2 for i in x], vals_pen, width=w, label="Penalização", color="#C0504D")
        b2 = ax.bar([i + w / 2 for i in x], vals_rep, width=w, label="Reparação", color="#2B5B84")
        ax.set_title(lbl, fontsize=9.5, fontweight="bold")
        ax.set_xticks(x)
        ax.set_xticklabels(["TC", "RS", "AG"], fontsize=9)
        ax.set_ylabel("Benefício médio válido" if ax is axes[0] else "")
        ax.grid(axis="y", linestyle="--", alpha=0.35)
        ax.set_ylim(0, max(vals_rep) * 1.18)
        for bar in list(b1) + list(b2):
            h = bar.get_height()
            ax.text(bar.get_x() + bar.get_width() / 2, h + max(vals_rep) * 0.02,
                    f"{h:.0f}", ha="center", va="bottom", fontsize=7.5)

    handles, labels = axes[0].get_legend_handles_labels()
    fig.legend(handles, labels, loc="upper center", bbox_to_anchor=(0.5, 0.99), ncol=2, fontsize=9, frameon=True)
    fig.tight_layout(rect=[0, 0, 1, 0.89])
    fig1 = FIG_DIR / "fig1_penalizacao_reparacao.png"
    fig.savefig(fig1, dpi=220, bbox_inches="tight")
    plt.close(fig)

    # Figura 2: Comparacao final em projets_70 e projets_150
    metodos_fin = [
        ("Final_TrepaColinas", "Trepa-\nColinas"),
        ("Final_RecristSimulada", "Recrist.\nSimulada"),
        ("Final_AG", "Alg.\nGenético"),
        ("Final_Hibrido1_PosTC", "Híbrido 1\n(Pós-TC)"),
        ("Final_Hibrido2_Memetico", "Híbrido 2\n(Memético)"),
    ]
    fig, axes = plt.subplots(1, 2, figsize=(10.8, 3.9), dpi=220)
    cores = ["#808080", "#A6A6A6", "#4F81BD", "#2E75B6", "#1F4E78"]
    specs = [
        ("projets_70.txt", "projets_70 (Ótimo = 805)", 805.0, 620, 845),
        ("projets_150.txt", "projets_150 (Ótimo = 2442)", 2442.0, 1900, 2500),
    ]
    for ax, (inst_key, titulo, otimo, ymin, ymax) in zip(axes, specs):
        medias = [dados[inst_key][m]["Media"] for m, _ in metodos_fin]
        desvios = [dados[inst_key][m]["Desvio"] for m, _ in metodos_fin]
        melhores = [dados[inst_key][m]["Melhor"] for m, _ in metodos_fin]
        xs = list(range(len(metodos_fin)))
        ax.bar(xs, medias, yerr=desvios, capsize=4, color=cores, edgecolor="#222222", linewidth=0.7, label="Média ± Desvio")
        ax.scatter(xs, melhores, color="#D9534F", zorder=5, s=40, marker="D", label="Melhor válido")
        ax.axhline(otimo, color="#2E8B57", linestyle="--", linewidth=1.3, label="Ótimo de referência")
        ax.set_title(titulo, fontsize=9.8, fontweight="bold")
        ax.set_xticks(xs)
        ax.set_xticklabels([lbl for _, lbl in metodos_fin], fontsize=8.5)
        ax.set_ylabel("Benefício")
        ax.set_ylim(ymin, ymax)
        ax.grid(axis="y", linestyle="--", alpha=0.35)
        for i, (m_val, b_val) in enumerate(zip(medias, melhores)):
            ax.text(i, ymin + (ymax - ymin) * 0.03, f"Méd: {m_val:.1f}\nMáx: {b_val:.0f}",
                    ha="center", va="bottom", fontsize=7.2,
                    color="white" if i >= 2 else "#111111", fontweight="bold")

    handles2, labels2 = axes[0].get_legend_handles_labels()
    fig.legend(handles2, labels2, loc="upper center", bbox_to_anchor=(0.5, 0.99), ncol=3, fontsize=8.8, frameon=True)
    fig.tight_layout(rect=[0, 0, 1, 0.89])
    fig2 = FIG_DIR / "fig2_comparacao_final.png"
    fig.savefig(fig2, dpi=220, bbox_inches="tight")
    plt.close(fig)

    return fig1, fig2


def set_cell_shading(cell, fill_hex: str) -> None:
    shading = parse_xml(f'<w:shd {nsdecls("w")} w:fill="{fill_hex}"/>')
    cell._tc.get_or_add_tcPr().append(shading)


def set_table_borders(table) -> None:
    tblPr = table._tbl.tblPr
    borders = parse_xml(
        f'<w:tblBorders {nsdecls("w")}>'
        '<w:top w:val="single" w:sz="6" w:space="0" w:color="444444"/>'
        '<w:bottom w:val="single" w:sz="6" w:space="0" w:color="444444"/>'
        '<w:left w:val="single" w:sz="4" w:space="0" w:color="BBBBBB"/>'
        '<w:right w:val="single" w:sz="4" w:space="0" w:color="BBBBBB"/>'
        '<w:insideH w:val="single" w:sz="4" w:space="0" w:color="CCCCCC"/>'
        '<w:insideV w:val="single" w:sz="4" w:space="0" w:color="CCCCCC"/>'
        "</w:tblBorders>"
    )
    tblPr.append(borders)


def add_p(doc, texto: str = "", space_after: int = 8, bold: bool = False,
          italic: bool = False, size: float = 11.5, align=WD_ALIGN_PARAGRAPH.LEFT):
    p = doc.add_paragraph()
    p.alignment = align
    p.paragraph_format.space_before = Pt(0)
    p.paragraph_format.space_after = Pt(space_after)
    p.paragraph_format.line_spacing = 1.2
    if texto:
        r = p.add_run(texto)
        r.bold = bold
        r.italic = italic
        r.font.name = "Calibri"
        r.font.size = Pt(size)
    return p


def add_formula(doc, texto: str):
    p = doc.add_paragraph()
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    p.paragraph_format.space_before = Pt(3)
    p.paragraph_format.space_after = Pt(8)
    r = p.add_run(texto)
    r.italic = True
    r.font.name = "Cambria Math"
    r.font.size = Pt(11)
    return p


def add_heading(doc, texto: str, level: int = 1):
    p = doc.add_paragraph()
    p.paragraph_format.space_before = Pt(16 if level == 1 else 12)
    p.paragraph_format.space_after = Pt(7 if level == 1 else 5)
    p.paragraph_format.keep_with_next = True
    r = p.add_run(texto)
    r.font.name = "Calibri"
    r.font.size = Pt(14 if level == 1 else 12)
    r.bold = (level == 1)
    r.font.color.rgb = RGBColor(0x11, 0x11, 0x11)
    return p


def add_bullet(doc, texto: str):
    p = doc.add_paragraph(style="List Bullet")
    p.alignment = WD_ALIGN_PARAGRAPH.LEFT
    p.paragraph_format.space_before = Pt(0)
    p.paragraph_format.space_after = Pt(4)
    p.paragraph_format.line_spacing = 1.15
    r = p.add_run(texto)
    r.font.name = "Calibri"
    r.font.size = Pt(11)
    return p


def add_styled_table(doc, headers: list[str], rows: list[list[str]],
                     col_widths_cm: list[float] | None = None,
                     font_size: float = 8.5, bold_rows: set[int] | None = None):
    table = doc.add_table(rows=1 + len(rows), cols=len(headers))
    table.alignment = WD_TABLE_ALIGNMENT.CENTER
    set_table_borders(table)

    hdr_row = table.rows[0]
    hdr_row._tr.get_or_add_trPr().append(OxmlElement("w:tblHeader"))
    for j, h in enumerate(headers):
        cell = hdr_row.cells[j]
        set_cell_shading(cell, "1F1F1F")
        cell.vertical_alignment = WD_ALIGN_VERTICAL.CENTER
        p = cell.paragraphs[0]
        p.alignment = WD_ALIGN_PARAGRAPH.CENTER
        p.paragraph_format.space_before = Pt(2)
        p.paragraph_format.space_after = Pt(2)
        r = p.add_run(h)
        r.bold = True
        r.font.name = "Calibri"
        r.font.size = Pt(font_size)
        r.font.color.rgb = RGBColor(0xFF, 0xFF, 0xFF)
        if col_widths_cm:
            cell.width = Cm(col_widths_cm[j])

    for i, row_vals in enumerate(rows):
        row = table.rows[i + 1]
        bg = "F5F7FA" if i % 2 == 1 else "FFFFFF"
        for j, val in enumerate(row_vals):
            cell = row.cells[j]
            set_cell_shading(cell, bg)
            cell.vertical_alignment = WD_ALIGN_VERTICAL.CENTER
            p = cell.paragraphs[0]
            p.alignment = WD_ALIGN_PARAGRAPH.LEFT if j <= 1 else WD_ALIGN_PARAGRAPH.RIGHT
            p.paragraph_format.space_before = Pt(1.5)
            p.paragraph_format.space_after = Pt(1.5)
            r = p.add_run(str(val))
            r.font.name = "Calibri"
            r.font.size = Pt(font_size)
            if bold_rows and i in bold_rows and j == 0:
                r.bold = True
            if col_widths_cm:
                cell.width = Cm(col_widths_cm[j])

    sp = doc.add_paragraph()
    sp.paragraph_format.space_before = Pt(0)
    sp.paragraph_format.space_after = Pt(6)


def add_figure(doc, img_path: Path, width_cm: float, caption: str):
    p = doc.add_paragraph()
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    p.paragraph_format.space_before = Pt(8)
    p.paragraph_format.space_after = Pt(3)
    p.paragraph_format.keep_with_next = True
    p.add_run().add_picture(str(img_path), width=Cm(width_cm))

    cap = doc.add_paragraph()
    cap.alignment = WD_ALIGN_PARAGRAPH.CENTER
    cap.paragraph_format.space_before = Pt(0)
    cap.paragraph_format.space_after = Pt(10)
    r = cap.add_run(caption)
    r.font.name = "Calibri"
    r.font.size = Pt(10)
    r.font.color.rgb = RGBColor(0x33, 0x33, 0x33)


def construir_docx(dados: dict[str, dict[str, dict]], fig1: Path, fig2: Path) -> None:
    doc = docx.Document()
    sec = doc.sections[0]
    sec.page_width = Cm(21.0)
    sec.page_height = Cm(29.7)
    sec.top_margin = Cm(2.5)
    sec.bottom_margin = Cm(2.5)
    sec.left_margin = Cm(2.5)
    sec.right_margin = Cm(2.5)

    normal = doc.styles["Normal"]
    normal.font.name = "Calibri"
    normal.font.size = Pt(11.5)

    # Identificacao (estilo igual ao relatorio do utilizador)
    add_p(doc, "SELEÇÃO DE PROJETOS INCOMPATÍVEIS COM PESQUISA LOCAL,\nALGORITMO GENÉTICO E ABORDAGENS HÍBRIDAS",
          space_after=16, size=13.5, align=WD_ALIGN_PARAGRAPH.CENTER)
    add_p(doc, "Relatório do Trabalho Prático 2",
          space_after=12, size=12, align=WD_ALIGN_PARAGRAPH.CENTER)
    add_p(doc, "Introdução à Inteligência Artificial 26/27",
          space_after=16, size=11.5, align=WD_ALIGN_PARAGRAPH.CENTER)
    add_p(doc, "Mauricio Mineiro – 2024145083\nJosé Silva – 2023139975",
          space_after=24, size=11.5, align=WD_ALIGN_PARAGRAPH.CENTER)

    # 1. Introducao
    add_heading(doc, "1. Introdução", level=1)
    add_p(doc,
          "Neste trabalho queremos escolher um conjunto de projetos para uma empresa, "
          "onde cada projeto dá um certo benefício, mas existem pares de projetos que são "
          "incompatíveis e não podem ser feitos ao mesmo tempo. A ideia é ganhar o máximo "
          "possível sem escolher nenhum par incompatível.")
    add_p(doc,
          "Como existem 2^N combinações possíveis, testar tudo à força bruta só funciona "
          "para casos muito pequenos. Por isso implementámos em C métodos de Pesquisa Local "
          "(Trepa-Colinas First-choice e Recristalização Simulada), um Algoritmo Genético e "
          "duas versões híbridas, e testámos tudo nas quatro instâncias dadas na disciplina.")

    inst_rows = []
    for inst_file, _, n, m, ot in INSTANCIAS_ORDEM:
        dens = (2.0 * m) / (n * (n - 1)) * 100.0
        inst_rows.append([inst_file, str(n), str(m), f"{dens:.1f}%", f"{ot:.0f}"])
    add_styled_table(
        doc,
        ["Instância", "Projetos (N)", "Pares Incompatíveis (M)", "Densidade", "Ótimo"],
        inst_rows,
        col_widths_cm=[3.8, 2.8, 3.8, 2.8, 2.8],
        font_size=9.0
    )

    # 2. Formulacao do Problema
    add_heading(doc, "2. Formulação do Problema", level=1)
    add_p(doc,
          "Cada solução é guardada num vetor binário com N posições: 1 quer dizer que o "
          "projeto entra e 0 quer dizer que não entra.")
    add_p(doc,
          "Para avaliar uma solução, somamos os benefícios dos projetos com 1 e contamos "
          "quantos pares incompatíveis têm ambos os projetos a 1 (conflitos). Uma solução "
          "só é válida quando tem 0 conflitos.")
    add_p(doc,
          "Como uma solução aleatória ou um cruzamento podem gerar conflitos, implementámos "
          "e comparámos duas formas de lidar com soluções inválidas:")
    add_p(doc,
          "Na penalização, a solução continua igual e baixamos o valor de fitness consoante "
          "o número de conflitos:")
    add_formula(doc, "fitness(x) = benefício(x) - (max_benefício + 1) × conflitos(x)")
    add_p(doc,
          "Multiplicar por (max_benefício + 1) faz com que nunca compense manter um conflito, "
          "mesmo que seja para ficar com o projeto que vale mais dinheiro.")
    add_p(doc,
          "Na reparação, enquanto houver conflitos vamos desligando projetos (mudando de 1 "
          "para 0). Em cada passo calculamos o rácio benefício / conflitos_ativos de cada "
          "projeto em conflito e tiramos o que tiver o menor rácio. Assim tiramos primeiro os "
          "projetos que dão pouco benefício e causam muitos conflitos. A percentagem de soluções "
          "inválidas geradas é contada sempre antes de reparar.")

    # 3. Algoritmos
    add_heading(doc, "3. Descrição dos Algoritmos", level=1)

    add_heading(doc, "Trepa-Colinas e Vizinhanças", level=2)
    add_p(doc,
          "O Trepa-Colinas First-choice começa numa solução aleatória e vai testando vizinhos "
          "ao acaso. Logo que encontra um vizinho melhor aceita-o (ou igual, quando ativamos "
          "a opção de aceitar igualdade para não encravar logo em planaltos).")
    add_p(doc,
          "Testámos duas vizinhanças. A Vizinhança 1 (1-flip) escolhe um projeto aleatório e "
          "troca o seu bit (0 para 1 ou 1 para 0). A Vizinhança 2 (raio 2) metade das vezes "
          "faz um 1-flip normal e na outra metade troca dois bits ao mesmo tempo, o que ajuda "
          "a trocar um projeto por outro incompatível num só passo.")

    add_heading(doc, "Recristalização Simulada", level=2)
    add_p(doc,
          "O problema do Trepa-Colinas é que pára no primeiro máximo local. A Recristalização "
          "Simulada tenta resolver isso aceitando também soluções piores no início, com uma "
          "probabilidade que vai baixando com a temperatura T:")
    add_formula(doc, "P(aceitar) = exp(Δ / T),   com Δ = fitness(vizinho) - fitness(atual) < 0")
    add_p(doc,
          "A temperatura começa em T_inicial e desce multiplicando por α (T ← T × α) até "
          "chegar a T_final ou ao limite de iterações. Como pode andar para trás, guardamos "
          "sempre à parte a melhor solução válida vista durante a execução.")

    add_heading(doc, "Algoritmo Genético", level=2)
    add_p(doc,
          "O Algoritmo Genético trabalha com uma população inteira de soluções ao longo de "
          "várias gerações, usando elitismo para copiar o melhor indivíduo diretamente para "
          "a geração seguinte. Implementámos duas opções para cada operador:")
    add_bullet(doc, "Seleção por Torneio (melhor entre 3 escolhidos ao acaso) e por Roleta, "
               "onde ajustamos os pesos para ficarem positivos mesmo quando há penalizações negativas:")
    add_formula(doc, "peso(i) = (fitness(i) - min_fitness) + 1")
    add_bullet(doc, "Recombinação de 1 ponto de corte e recombinação uniforme (50% de hipótese "
               "de trocar cada gene entre os pais).")
    add_bullet(doc, "Mutação binária (inverte cada bit com probabilidade pm) e mutação por "
               "troca (troca o valor de duas posições aleatórias).")

    add_heading(doc, "Abordagens Híbridas", level=2)
    add_p(doc,
          "Como o AG explora bem o espaço todo mas às vezes falha o último ajuste fino, "
          "juntámos o melhor AG (Torneio, Uniforme, Mutação Binária e Reparação) com o "
          "Trepa-Colinas V2 de duas maneiras diferentes:")
    add_bullet(doc, "Híbrido 1 (Pós-otimização): corre o AG todo primeiro e no fim aplica "
               "Trepa-Colinas (1500 iterações) aos 5 melhores indivíduos da última população.")
    add_bullet(doc, "Híbrido 2 (Memético): a cada 10 gerações aplica uma busca mais curta "
               "de Trepa-Colinas (400 iterações) aos 3 melhores indivíduos e guarda a solução "
               "melhorada de volta na população.")

    # 4. Opcoes de Implementacao
    add_heading(doc, "4. Opções de Implementação", level=1)
    add_p(doc,
          "O código foi feito em C11 e dividido em ficheiros simples por tema: problema.c, "
          "pesquisa_local.c, algoritmo_genetico.c, hibridos.c, experiencias.c, utils.c e "
          "main.c. Em vez de criar estruturas pesadas como matrizes de adjacência, guardámos "
          "apenas a lista dos M pares incompatíveis, o que chega bem para N até 500 e mantém "
          "o programa rápido e fácil de seguir.")
    add_p(doc,
          "Para comparar tudo de forma justa, cada configuração foi corrida 10 vezes com as "
          "mesmas sementes (42 a 51), começando sempre de soluções iniciais aleatórias novas. "
          "O programa grava logo tudo em ficheiros CSV e depois um script gera o livro Excel "
          "Estudo_Experimental_TP2.xlsx.")

    # 5. Estudo Experimental
    add_heading(doc, "5. Estudo Experimental e Análise", level=1)
    add_p(doc,
          "Na instância mais pequena (projets_10.txt), praticamente todos os métodos "
          "chegaram ao ótimo de 530 em todas as execuções (só o TC com penalização ficou "
          "abaixo, com média 461.20). Por isso, abaixo mostramos sobretudo as instâncias "
          "maiores onde dá para ver bem o efeito de cada parâmetro.")

    add_heading(doc, "Pesquisa Local", level=2)
    add_p(doc,
          "Testámos um parâmetro de cada vez a partir da base (2000 iterações, V1, "
          "aceita_igual = Sim, Reparação; na RS T_ini = 100, T_fim = 0.01, α = 0.95).")

    pl_configs = [
        ("TC_Iter500", "TC: 500 iterações"),
        ("TC_Iter2000", "TC: 2000 iterações (base)"),
        ("TC_Iter5000", "TC: 5000 iterações"),
        ("TC_AceitaIgual_Nao", "TC: aceita_igual = Não"),
        ("TC_V2_Raio2", "TC: Vizinhança V2"),
        ("TC_Penalizacao", "TC: Penalização"),
        ("RS_Tini10", "RS: T_ini = 10"),
        ("RS_Tini500", "RS: T_ini = 500"),
        ("RS_Alpha0.90", "RS: α = 0.90"),
        ("RS_Alpha0.99", "RS: α = 0.99"),
        ("RS_V2_Reparacao", "RS: Vizinhança V2"),
        ("RS_V1_Penalizacao", "RS: Penalização"),
    ]
    pl_rows = []
    for key, label in pl_configs:
        r30 = dados["projets_30.txt"][key]
        r70 = dados["projets_70.txt"][key]
        r150 = dados["projets_150.txt"][key]
        pl_rows.append([
            label,
            f"{r30['Melhor']:.0f} / {r30['Media']:.1f} ({r30['Desvio']:.1f})",
            f"{r70['Melhor']:.0f} / {r70['Media']:.1f} ({r70['Desvio']:.1f})",
            f"{r150['Melhor']:.0f} / {r150['Media']:.1f} ({r150['Desvio']:.1f})",
            f"{r150['Inval']:.1f}%",
        ])
    add_styled_table(
        doc,
        ["Configuração", "projets_30\nMáx / Méd (DP)", "projets_70\nMáx / Méd (DP)", "projets_150\nMáx / Méd (DP)", "% Invál.\n(N=150)"],
        pl_rows,
        col_widths_cm=[4.2, 3.1, 3.1, 3.4, 2.0],
        font_size=8.2
    )
    add_p(doc,
          "Em projets_150 passar de 500 para 2000 iterações ajudou bastante (a média subiu "
          "de 2055.3 para 2136.3), mas ir até 5000 já não mudou nada porque o algoritmo "
          "encravava antes num máximo local. Aceitar soluções iguais quase não mexeu na média, "
          "mas a Vizinhança V2 subiu as médias tanto do TC (2156.0) como da RS (2227.5).")
    add_p(doc,
          "Na Recristalização Simulada, variar T_final (0.1, 0.01 e 0.001) deu exatamente os "
          "mesmos números porque o ciclo chegava ao teto das 2000 iterações antes de a "
          "temperatura descer até esses valores. Já subir T_inicial para 500 deu a melhor "
          "média de toda a Pesquisa Local em N = 150 (2231.8).")

    add_heading(doc, "Algoritmo Genético", level=2)
    add_p(doc,
          "A base do AG usou população 60, 100 gerações, probabilidade de recombinação 0.70, "
          "mutação 0.02, Torneio, 1 ponto, mutação binária, reparação e elitismo.")

    ag_configs = [
        ("AG_Pop30", "População = 30"),
        ("AG_Pop60", "População = 60 (base)"),
        ("AG_Pop100", "População = 100"),
        ("AG_Pr0.50", "Prob. Recomb. = 0.50"),
        ("AG_Pr0.90", "Prob. Recomb. = 0.90"),
        ("AG_Pm0.005", "Prob. Mutação = 0.005"),
        ("AG_Pm0.05", "Prob. Mutação = 0.05"),
        ("AG_Sel_Roleta", "Seleção: Roleta"),
        ("AG_Rec_Uniforme", "Recombinação: Uniforme"),
        ("AG_Mut_Troca", "Mutação: Troca (pm=0.15)"),
        ("AG_Penalizacao", "Restrições: Penalização"),
    ]
    ag_rows = []
    for key, label in ag_configs:
        r30 = dados["projets_30.txt"][key]
        r70 = dados["projets_70.txt"][key]
        r150 = dados["projets_150.txt"][key]
        ag_rows.append([
            label,
            f"{r30['Melhor']:.0f} / {r30['Media']:.1f} ({r30['Desvio']:.1f})",
            f"{r70['Melhor']:.0f} / {r70['Media']:.1f} ({r70['Desvio']:.1f})",
            f"{r150['Melhor']:.0f} / {r150['Media']:.1f} ({r150['Desvio']:.1f})",
            f"{r150['Validas']}/10",
            f"{r150['Inval']:.1f}%",
        ])
    add_styled_table(
        doc,
        ["Configuração", "projets_30\nMáx / Méd (DP)", "projets_70\nMáx / Méd (DP)", "projets_150\nMáx / Méd (DP)", "Válidas\n(N=150)", "% Invál.\n(N=150)"],
        ag_rows,
        col_widths_cm=[4.0, 2.9, 2.9, 3.2, 1.4, 1.5],
        font_size=8.1
    )
    add_p(doc,
          "Aqui vê-se logo que a Reparação faz toda a diferença. Com Penalização em N = 150, "
          "o AG só conseguiu encontrar uma solução válida em 1 das 10 execuções (e mesmo essa "
          "com benefício 1566.0), porque quase todos os filhos nasciam com conflitos. Também "
          "reparámos que a mutação por troca funciona mal aqui (média 2053.0): como só troca "
          "dois bits de sítio, não consegue aumentar nem baixar o número de projetos escolhidos.")
    add_p(doc,
          "Quanto à seleção, o Torneio (2372.5) ganhou bem à Roleta (2294.4). População 60 com "
          "mutação 0.02 foi o ponto certo entre qualidade (2422.0) e tempo (cerca de 58 ms).")

    add_figure(doc, fig1, 15.6, "Figura 1: Comparação entre penalização e reparação nas instâncias maiores.")

    add_heading(doc, "Comparação Final e Abordagens Híbridas", level=2)
    add_p(doc,
          "Por fim comparámos o melhor Trepa-Colinas, a melhor Recristalização Simulada, "
          "o melhor AG e os dois métodos híbridos nas quatro instâncias.")

    fin_metodos = [
        ("Final_TrepaColinas", "Trepa-Colinas (V2)"),
        ("Final_RecristSimulada", "Recrist. Simulada (V2)"),
        ("Final_AG", "Algoritmo Genético"),
        ("Final_Hibrido1_PosTC", "Híbrido 1 (AG + Pós-TC)"),
        ("Final_Hibrido2_Memetico", "Híbrido 2 (Memético)"),
    ]
    fin_rows = []
    for inst_file, _, _, _, otimo in INSTANCIAS_ORDEM:
        for idx_m, (key, label) in enumerate(fin_metodos):
            r = dados[inst_file][key]
            fin_rows.append([
                inst_file if idx_m == 0 else "",
                f"{label} (Ót={otimo:.0f})" if idx_m == 0 else label,
                f"{r['Validas']}/{r['Runs']}",
                f"{r['Melhor']:.0f}",
                f"{r['Media']:.2f}",
                f"{r['Desvio']:.2f}",
                f"{r['Inval']:.2f}%",
                f"{r['Tempo']:.2f}",
            ])
    add_styled_table(
        doc,
        ["Instância", "Método", "Válidas", "Melhor", "Média", "Desv.Pad.", "% Invál.", "Tempo (ms)"],
        fin_rows,
        col_widths_cm=[2.3, 4.0, 1.3, 1.4, 1.6, 1.6, 1.7, 1.7],
        font_size=8.0,
        bold_rows={0, 5, 10, 15}
    )

    add_figure(doc, fig2, 15.6, "Figura 2: Resultados finais em projets_70 e projets_150 face ao lucro ótimo.")

    add_p(doc,
          "Em projets_10 todos chegam aos 530. Em projets_30 o Trepa-Colinas falha uma ou outra "
          "run (média 418.70) enquanto os outros acertam sempre os 429. Em projets_70 o AG e "
          "os dois híbridos chegam ao ótimo exato de 805, mas a Pesquisa Local fica por 790 "
          "e 773. Na instância maior (projets_150), o Híbrido 2 (Memético) conseguiu o melhor "
          "valor global (2422 contra 2442 do ótimo) e o Híbrido 1 teve a melhor média (2363.50), "
          "demorando cerca do dobro do tempo do AG simples (103.8 ms e 138.3 ms contra 67.1 ms).")

    # 6. Conclusao
    add_heading(doc, "6. Conclusão", level=1)
    add_p(doc,
          "Olhando para os números finais, os algoritmos baseados em população (AG e híbridos) "
          "foram claramente melhores do que a Pesquisa Local isolada a partir dos 30 projetos. "
          "O Trepa-Colinas e a Recristalização Simulada são muito rápidos (menos de 10 ms), "
          "mas como só mexem numa solução de cada vez ficam facilmente presos em máximos locais "
          "quando há muitas incompatibilidades.")
    add_p(doc,
          "Também ficou muito claro que a reparação gulosa é muito melhor do que a penalização "
          "neste problema. Com penalização, o algoritmo gasta demasiado tempo em soluções "
          "inválidas e, em N = 150, o AG quase nem conseguiu terminar com soluções válidas. "
          "Já com reparação todas as execuções deram soluções válidas e próximas do ótimo.")
    add_p(doc,
          "Como limitações principais, o limite de 2000 iterações na Recristalização Simulada "
          "fez com que baixar a T_final abaixo de 0.1 não tivesse efeito, e fizemos apenas "
          "10 execuções por configuração. Como trabalho futuro, seria interessante correr 30 "
          "execuções por teste, aumentar o número de passos da RS sem cortar aos 2000 e testar "
          "Recristalização Simulada dentro do algoritmo memético.")

    # 7. Referencias
    add_heading(doc, "7. Referências", level=1)
    add_bullet(doc, "Enunciado do Trabalho Prático n.º 2 — Seleção de Projetos Incompatíveis, IIA, ISEC, 2026/2027.")
    add_bullet(doc, "Pereira, C. (2026). 06. Pesquisa Local – Melhoramento Iterativo e Ficha 05: Algoritmos Genéticos, ISEC.")
    add_bullet(doc, "Russell, S., & Norvig, P. (2020). Artificial Intelligence: A Modern Approach (4th ed.). Pearson.")

    doc.save(DOCX_PATH)
    print(f"[DOCX] Criado: {DOCX_PATH}")


def exportar_pdf_via_word() -> None:
    import win32com.client  # type: ignore

    word = None
    doc = None
    try:
        word = win32com.client.DispatchEx("Word.Application")
        word.Visible = False
        word.DisplayAlerts = 0
        doc = word.Documents.Open(str(DOCX_PATH.resolve()))
        doc.SaveAs(str(PDF_PATH.resolve()), FileFormat=17)
        print(f"[PDF]  Criado: {PDF_PATH}")
    finally:
        if doc is not None:
            doc.Close(SaveChanges=False)
        if word is not None:
            word.Quit()


def main() -> int:
    dados = carregar_todos_csvs()
    fig1, fig2 = gerar_figuras(dados)
    construir_docx(dados, fig1, fig2)
    exportar_pdf_via_word()
    shutil.rmtree(FIG_DIR, ignore_errors=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
