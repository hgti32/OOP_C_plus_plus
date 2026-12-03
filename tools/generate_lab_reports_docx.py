#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Generate Lab 3 / Lab 4 reports as .docx (KPI-style layout)."""

from pathlib import Path

from docx import Document
from docx.enum.text import WD_ALIGN_PARAGRAPH
from docx.shared import Cm, Pt


ROOT = Path(__file__).resolve().parents[1]
STUDENT = "Соколович Марко"
GROUP = "________"  # за потреби відредагуй у Word
TEACHER = "________"


def set_doc_defaults(doc: Document) -> None:
    style = doc.styles["Normal"]
    font = style.font
    font.name = "Times New Roman"
    font.size = Pt(14)
    section = doc.sections[0]
    section.top_margin = Cm(2)
    section.bottom_margin = Cm(2)
    section.left_margin = Cm(3)
    section.right_margin = Cm(1.5)


def add_title_page(doc: Document, lab_num: int, theme: str) -> None:
    for line in (
        "МІНІСТЕРСТВО ОСВІТИ І НАУКИ УКРАЇНИ",
        "НАЦІОНАЛЬНИЙ ТЕХНІЧНИЙ УНІВЕРСИТЕТ УКРАЇНИ",
        "«КИЇВСЬКИЙ ПОЛІТЕХНІЧНИЙ ІНСТИТУТ імені ІГОРЯ СІКОРСЬКОГО»",
        "Факультет інформатики та обчислювальної техніки",
        "Кафедра _________________________________",
    ):
        p = doc.add_paragraph(line)
        p.alignment = WD_ALIGN_PARAGRAPH.CENTER

    doc.add_paragraph()
    p = doc.add_paragraph("ЗВІТ")
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    p.runs[0].bold = True
    p.runs[0].font.size = Pt(16)

    p = doc.add_paragraph(f"з лабораторної роботи №{lab_num}")
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER

    p = doc.add_paragraph(f"з дисципліни «Об’єктно-орієнтоване програмування»")
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER

    p = doc.add_paragraph(f"на тему: «{theme}»")
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER

    doc.add_paragraph()
    doc.add_paragraph(f"Виконав: студент групи {GROUP}")
    p = doc.add_paragraph(STUDENT)
    p.alignment = WD_ALIGN_PARAGRAPH.RIGHT

    doc.add_paragraph()
    doc.add_paragraph(f"Перевірив: {TEACHER}")
    p = doc.add_paragraph("_________________________")
    p.alignment = WD_ALIGN_PARAGRAPH.RIGHT

    doc.add_paragraph()
    p = doc.add_paragraph("Київ – 2025/2026 навч. р.")
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER

    doc.add_page_break()


def heading(doc: Document, text: str, level: int = 1) -> None:
    doc.add_heading(text, level=level)


def para(doc: Document, text: str, bold: bool = False) -> None:
    p = doc.add_paragraph()
    run = p.add_run(text)
    run.bold = bold


def bullets(doc: Document, items: list[str]) -> None:
    for item in items:
        doc.add_paragraph(item, style="List Bullet")


def code(doc: Document, text: str) -> None:
    p = doc.add_paragraph()
    run = p.add_run(text)
    run.font.name = "Courier New"
    run.font.size = Pt(10)


def build_lab3(doc: Document) -> None:
    add_title_page(doc, 3, "Розробка інтерфейсу користувача")

    heading(doc, "1. Мета роботи")
    para(
        doc,
        "Отримати вміння та навички використовувати інкапсуляцію, абстракцію типів, "
        "успадкування та поліморфізм, запрограмувавши графічний інтерфейс користувача "
        "(Qt 6, проєкт Lab3).",
    )

    heading(doc, "2. Варіант завдання")
    bullets(
        doc,
        [
            "Номер у журналі (лаб. 2): 24",
            "Ж = Жлаб2 + 1 = 25",
            "Максимальна кількість об’єктів N = 225 (Editor::N)",
            "Гумовий слід: червона суцільна лінія",
            "Прямокутник: від центру до кута, біла заливка",
            "Еліпс: за двома кутами описуючого прямокутника, без заливки",
            "У заголовку вікна відображається поточний тип об’єкта",
            "Середовище: CLion, CMake, Qt 6, macOS",
        ],
    )

    heading(doc, "3. Структура проєкту")
    bullets(
        doc,
        [
            "main.cpp — точка входу",
            "mainwindow.h/cpp — меню, Toolbar, tooltips, OnNotify",
            "editor.h/cpp — полотно, масив фігур, rubber band",
            "shape.h/cpp — ієрархія Shape, 4 геометричні типи",
            "CMakeLists.txt — збірка Lab3",
        ],
    )

    heading(doc, "4. Діаграма класів")
    para(doc, "Схема успадкування (спрощено):")
    code(
        doc,
        "QMainWindow ── MainWindow ── centralWidget ── Editor\n"
        "Editor містить Shape* pcshape[N]\n"
        "Shape (абстрактний, Show=0)\n"
        "  ├── PointShape\n"
        "  ├── LineShape\n"
        "  ├── RectShape\n"
        "  └── EllipseShape",
    )
    para(doc, "Поліморфізм: pcshape[i]->Show(painter) для кожного елемента масиву.")

    heading(doc, "5. Виконання вимог методички")
    bullets(
        doc,
        [
            "Toolbar з іконками (makeShapeIcon), підказками; дублює меню «Об’єкти»",
            "Порядок меню: Файл → Об’єкти → Довідка",
            "OnNotify — член MainWindow; eventFilter для QEvent::ToolTip",
            "Обробники onPoint, onLine, onRect, onEllipse — методи MainWindow",
        ],
    )

    heading(doc, "6. Фрагменти вихідного коду")
    heading(doc, "6.1. shape.h — абстрактний клас", 2)
    code(
        doc,
        "class Shape {\n"
        "public:\n"
        "    virtual void Show(QPainter& painter) = 0;\n"
        "    void Set(int x1, int y1, int x2, int y2);\n"
        "};\n",
    )
    heading(doc, "6.2. shape.cpp — прямокутник варіанту", 2)
    code(
        doc,
        "void RectShape::Show(QPainter& painter) {\n"
        "    painter.setBrush(Qt::white);\n"
        "    painter.drawRect(rectFromCenter(xs1, ys1, xs2, ys2));\n"
        "}\n",
    )
    heading(doc, "6.3. editor.cpp — масив і rubber", 2)
    code(
        doc,
        "bool Editor::addShape(Shape* shape) {\n"
        "    if (shapeCount >= N) { delete shape; return false; }\n"
        "    pcshape[shapeCount++] = shape;\n"
        "    return true;\n"
        "}\n"
        "void Editor::drawRubber(QPainter& painter) const {\n"
        "    painter.setPen(QPen(Qt::red, 1, Qt::SolidLine));\n"
        "    …\n"
        "}\n",
    )
    heading(doc, "6.4. mainwindow.cpp — Toolbar і OnNotify", 2)
    code(
        doc,
        "action->setToolTip(name);\n"
        "QToolTip::showText(helpEvent->globalPos(), text, widget); // onNotify\n",
    )

    heading(doc, "7. Ілюстрації (скріншоти)")
    bullets(
        doc,
        [
            "[Рис. 1] Головне вікно з Toolbar — вставити скріншот",
            "[Рис. 2] Червоний гумовий слід",
            "[Рис. 3] Готові фігури на полотні",
            "[Рис. 4] Рядок стану (об’єктів N/225)",
        ],
    )

    heading(doc, "8. Збірка та перевірка")
    code(doc, "cmake --build cmake-build-debug --target Lab3")
    para(doc, "Програма компілюється; перевірено малювання 4 типів об’єктів.")

    heading(doc, "9. Висновки")
    bullets(
        doc,
        [
            "Реалізовано GUI-редактор з меню, Toolbar і статусним рядком.",
            "Застосовано ООП: абстрактний Shape, успадкування, поліморфізм у масиві.",
            "Параметри варіанту Ж=25 відображені у геометрії та rubber band.",
        ],
    )

    heading(doc, "10. Відповіді на контрольні запитання")
    qa = [
        (
            "1. У чому полягає об’єктна орієнтованість ОС Windows?",
            "Інтерфейс складається з об’єктів-вікон; ОС доставляє їм повідомлення. "
            "У Lab3 аналог — об’єкти Qt і події QEvent.",
        ),
        (
            "2. Які повідомлення обробляє Lab3?",
            "Події миші, paintEvent, QAction::triggered, QMenu::aboutToShow, QEvent::ToolTip.",
        ),
        (
            "3. Абстрактний клас?",
            "Один — Shape (чистий віртуальний Show).",
        ),
        (
            "4. Відповідність меню і Toolbar?",
            "Ті самі QAction в меню та на панелі; QActionGroup; onInitMenuPopup.",
        ),
        (
            "5–7. Іконки та tooltips?",
            "QPixmap + QPainter у makeShapeIcon; setToolTip; eventFilter + onNotify.",
        ),
    ]
    for q, a in qa:
        para(doc, q, bold=True)
        para(doc, a)


def build_lab4(doc: Document) -> None:
    add_title_page(doc, 4, "Вдосконалення структури коду графічного редактора об’єктів")

    heading(doc, "1. Мета роботи")
    para(
        doc,
        "Модернізувати редактор у ООП-стилі для зручного додавання нових типів об’єктів; "
        "множинне успадкування; динамічний MyEditor (парний номер журналу).",
    )

    heading(doc, "2. Варіант завдання")
    bullets(
        doc,
        [
            "Номер у журналі: 24 (парний) → динамічний об’єкт MyEditor (new/delete)",
            "N = 225; стилі фігур як у лаб. 3 (крім rubber)",
            "Гумовий слід: пунктирна лінія (Qt::DotLine)",
            "Додаткові фігури: лінія з кружечками, каркас куба (МІ)",
            "Show нових фігур через LineShape::Show, EllipseShape::Show, RectShape::Show",
        ],
    )

    heading(doc, "3. Структура проєкту Lab4")
    bullets(
        doc,
        [
            "myeditor.h/cpp замість editor",
            "mainwindow — delete takeCentralWidget() у деструкторі",
            "shape.h/cpp — 6 типів, virtual Shape для МІ",
        ],
    )

    heading(doc, "4. Діаграма класів")
    code(
        doc,
        "Shape (abstract)\n"
        "  ├── PointShape\n"
        "  ├── LineShape ──┬── LineWithCirclesShape\n"
        "  ├── RectShape ──┼── CubeWireframeShape\n"
        "  └── EllipseShape┘\n"
        "LineWithCirclesShape : LineShape + EllipseShape (virtual Shape)\n"
        "MainWindow ── MyEditor* (динамічний)",
    )

    heading(doc, "5. Динамічний MyEditor")
    code(
        doc,
        "myEditor = new MyEditor();\n"
        "setCentralWidget(myEditor);\n"
        "~MainWindow() { delete takeCentralWidget(); }\n",
    )

    heading(doc, "6. Множинне успадкування — LineWithCirclesShape::Show")
    code(
        doc,
        "LineShape::Show(painter);\n"
        "Set(cx-r, cy-r, cx+r, cy+r);\n"
        "EllipseShape::Show(painter); // на тому ж об’єкті\n",
    )

    heading(doc, "7. Пунктирний rubber band")
    code(doc, "painter.setPen(QPen(Qt::darkGray, 1, Qt::DotLine));")

    heading(doc, "8. Toolbar — 6 інструментів")
    para(doc, "onShapeActionTriggered + QAction::data(); іконки makeShapeIcon для 6 типів.")

    heading(doc, "9. Ілюстрації")
    bullets(
        doc,
        [
            "[Рис. 1] Lab4, 6 кнопок Toolbar",
            "[Рис. 2] Пунктирний слід",
            "[Рис. 3] Лінія з кружечками",
            "[Рис. 4] Каркас куба",
        ],
    )

    heading(doc, "10. Висновки")
    bullets(
        doc,
        [
            "MyEditor динамічний; додано 2 фігури через МІ.",
            "Virtual Shape усуває ромбовидне спадкування.",
            "Структура дозволяє легко додавати нові типи.",
        ],
    )

    heading(doc, "11. Контрольні запитання")
    qa = [
        (
            "1. Поліморфізм?",
            "Виклик Show через Shape*; у МІ — делегування базовим Show.",
        ),
        (
            "2. Події вводу?",
            "QMouseEvent, QPaintEvent, QAction::triggered.",
        ),
        (
            "3. Абстрактний клас?",
            "Один — Shape.",
        ),
        (
            "4. Множинне успадкування?",
            "Повторне використання LineShape/EllipseShape у складних фігурах.",
        ),
        (
            "5. Ромбовидне спадкування?",
            "Дві копії Shape без virtual; вирішено через public virtual Shape.",
        ),
        (
            "6. Нова кнопка Toolbar?",
            "ShapeType, клас, createShape, buildToolbar, makeShapeIcon.",
        ),
    ]
    for q, a in qa:
        para(doc, q, bold=True)
        para(doc, a)


def main() -> None:
    out3 = ROOT / "Lab_3" / f"{STUDENT} Лаба_3.docx"
    out4 = ROOT / "Lab_4" / f"{STUDENT} Лаба_4.docx"

    doc3 = Document()
    set_doc_defaults(doc3)
    build_lab3(doc3)
    doc3.save(out3)

    doc4 = Document()
    set_doc_defaults(doc4)
    build_lab4(doc4)
    doc4.save(out4)

    print("Written:", out3)
    print("Written:", out4)


if __name__ == "__main__":
    main()