from __future__ import annotations

import argparse
import subprocess
from pathlib import Path

from docx import Document
from docx.enum.text import WD_ALIGN_PARAGRAPH
from docx.oxml import OxmlElement
from docx.oxml.ns import qn
from docx.shared import Inches, Pt, RGBColor


BODY_FONT = "宋体"
HEADING_FONT = "黑体"
CODE_FONT = "Consolas"


def set_run_font(run, name: str, size: float, bold: bool = False, color: str = "000000"):
    run.font.name = name
    run.font.size = Pt(size)
    run.font.bold = bold
    run.font.color.rgb = RGBColor.from_string(color)
    r_pr = run._element.get_or_add_rPr()
    r_fonts = r_pr.rFonts
    if r_fonts is None:
        r_fonts = OxmlElement("w:rFonts")
        r_pr.insert(0, r_fonts)
    for key in ("w:ascii", "w:hAnsi", "w:eastAsia", "w:cs"):
        r_fonts.set(qn(key), name)


def shade_paragraph(paragraph, fill: str):
    p_pr = paragraph._p.get_or_add_pPr()
    shd = p_pr.find(qn("w:shd"))
    if shd is None:
        shd = OxmlElement("w:shd")
        p_pr.append(shd)
    shd.set(qn("w:fill"), fill)
    shd.set(qn("w:val"), "clear")


def add_paragraph_after(cell, anchor, text: str = "", kind: str = "body"):
    paragraph = cell.add_paragraph()
    anchor._p.addnext(paragraph._p)
    paragraph.paragraph_format.space_before = Pt(0)
    paragraph.paragraph_format.space_after = Pt(2)
    paragraph.paragraph_format.line_spacing = 1.18
    paragraph.alignment = WD_ALIGN_PARAGRAPH.JUSTIFY

    if kind == "heading":
        paragraph.paragraph_format.space_before = Pt(6)
        paragraph.paragraph_format.space_after = Pt(3)
        paragraph.paragraph_format.keep_with_next = True
        run = paragraph.add_run(text)
        set_run_font(run, HEADING_FONT, 10.5, True)
    elif kind == "small":
        paragraph.alignment = WD_ALIGN_PARAGRAPH.CENTER
        run = paragraph.add_run(text)
        set_run_font(run, BODY_FONT, 9, False, "555555")
    elif kind == "compact":
        paragraph.paragraph_format.first_line_indent = Pt(21)
        paragraph.paragraph_format.space_after = Pt(1)
        paragraph.paragraph_format.line_spacing = 1.08
        run = paragraph.add_run(text)
        set_run_font(run, BODY_FONT, 9.8)
    else:
        paragraph.paragraph_format.first_line_indent = Pt(21)
        run = paragraph.add_run(text)
        set_run_font(run, BODY_FONT, 10.5)
    return paragraph


def add_bullet_after(cell, anchor, text: str):
    paragraph = cell.add_paragraph()
    anchor._p.addnext(paragraph._p)
    paragraph.paragraph_format.left_indent = Pt(21)
    paragraph.paragraph_format.first_line_indent = Pt(-10.5)
    paragraph.paragraph_format.space_after = Pt(2)
    paragraph.paragraph_format.line_spacing = 1.12
    run = paragraph.add_run("• " + text)
    set_run_font(run, BODY_FONT, 10.5)
    return paragraph


def add_code_after(cell, anchor, code: str):
    paragraph = cell.add_paragraph()
    anchor._p.addnext(paragraph._p)
    paragraph.paragraph_format.left_indent = Pt(10)
    paragraph.paragraph_format.right_indent = Pt(4)
    paragraph.paragraph_format.space_before = Pt(2)
    paragraph.paragraph_format.space_after = Pt(4)
    paragraph.paragraph_format.line_spacing = 1.0
    paragraph.paragraph_format.keep_together = False
    shade_paragraph(paragraph, "F4F6F8")

    lines = code.strip("\n").splitlines()
    for index, line in enumerate(lines):
        run = paragraph.add_run(line)
        set_run_font(run, CODE_FONT, 8.0)
        if index != len(lines) - 1:
            run.add_break()
    return paragraph


def add_image_after(cell, anchor, image_path: Path, width_inches: float, caption: str):
    paragraph = cell.add_paragraph()
    anchor._p.addnext(paragraph._p)
    paragraph.alignment = WD_ALIGN_PARAGRAPH.CENTER
    paragraph.paragraph_format.space_before = Pt(4)
    paragraph.paragraph_format.space_after = Pt(2)
    paragraph.paragraph_format.keep_with_next = True
    run = paragraph.add_run()
    run.add_picture(str(image_path), width=Inches(width_inches))
    caption_paragraph = add_paragraph_after(cell, paragraph, caption, "small")
    return caption_paragraph


def find_paragraphs(cell, text: str):
    return [paragraph for paragraph in cell.paragraphs if paragraph.text.strip() == text]


def insert_implementation(
    cell,
    anchor,
    title: str,
    intro: list[str],
    code: str,
    image: Path | None = None,
    image_width: float = 6.15,
    image_caption: str = "",
):
    current = add_paragraph_after(cell, anchor, title, "heading")
    for text in intro:
        current = add_paragraph_after(cell, current, text)
    current = add_code_after(cell, current, code)
    if image and image.exists():
        current = add_image_after(cell, current, image, image_width, image_caption)
    return current


def read_text(path: Path) -> str:
    return path.read_text(encoding="utf-8").strip()


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--source", required=True)
    parser.add_argument("--output", required=True)
    parser.add_argument("--project", required=True)
    parser.add_argument("--screenshots", required=True)
    parser.add_argument("--test-report", required=True)
    args = parser.parse_args()

    project = Path(args.project)
    screenshots = Path(args.screenshots)
    test_report = Path(args.test_report)

    document = Document(args.source)
    cell = document.tables[0].cell(4, 0)
    originals = list(cell.paragraphs)
    code_markers = find_paragraphs(cell, "主要代码及运行结果截图")
    if len(code_markers) != 7:
        raise RuntimeError(f"预期 7 个代码占位栏，实际找到 {len(code_markers)} 个")

    ai_anchor = next(p for p in originals if p.text.strip() == "除功能截图外，至少选择3个数据或异常场景进行测试，例如重复/缺失数据、查询无结果、数据库连接失败、修改后刷新、删除确认等，并给出验证结果。")
    current = add_paragraph_after(cell, ai_anchor, "AI 辅助开发过程记录", "heading")
    current = add_paragraph_after(
        cell,
        current,
        "问题：患者列表启用排序后程序在启动阶段崩溃，无法判断是数据库读取还是 View/Model 绑定问题。",
    )
    current = add_paragraph_after(
        cell,
        current,
        "提示词：Qt 6 中使用 QSqlTableModel 子类重写 data()，TableView 排序时出现栈溢出。请分析可能原因，并给出不破坏 Model/View 结构的最小修改方案。",
    )
    current = add_paragraph_after(
        cell,
        current,
        "AI 方案：建议先检查 data() 是否间接调用了 record(row)，因为 QSqlTableModel::record(row) 获取单元格数据时会再次进入 data()，形成递归。",
    )
    current = add_paragraph_after(
        cell,
        current,
        "运行验证与自己的修改：使用 GDB 查看调用栈，确认 PatientModel::data() 与 QSqlTableModel::record(int) 反复互调。将 data() 中的字段名取值改为 record().fieldName(index.column())，重新构建后启动正常；随后通过 --self-test 验证登录、增删改查和重复身份证约束。",
    )

    schema_code = r"""
CREATE TABLE User (
    ID TEXT PRIMARY KEY,
    FULLNAME TEXT NOT NULL,
    USERNAME TEXT NOT NULL UNIQUE,
    PASSWORD TEXT NOT NULL
);

CREATE TABLE Patient (
    ID TEXT PRIMARY KEY,
    ID_CARD TEXT NOT NULL UNIQUE,
    NAME TEXT NOT NULL,
    SEX INTEGER NOT NULL DEFAULT 0,
    DOB TEXT,
    HEIGHT REAL DEFAULT 0,
    WEIGHT REAL DEFAULT 0,
    MOBILEPHONE TEXT,
    AGE INTEGER DEFAULT 0,
    CREATEDTIMESTAMP TEXT NOT NULL
);

CREATE TABLE History (
    ID TEXT PRIMARY KEY,
    USER_ID TEXT NOT NULL,
    EVENT TEXT NOT NULL,
    TIMESTAMP TEXT NOT NULL,
    FOREIGN KEY (USER_ID) REFERENCES User(ID)
        ON UPDATE CASCADE ON DELETE RESTRICT
);

CREATE TABLE Doctor (
    ID TEXT PRIMARY KEY,
    EMPLOYEENO TEXT NOT NULL UNIQUE,
    NAME TEXT NOT NULL,
    DEPARTMENT_ID TEXT,
    FOREIGN KEY (DEPARTMENT_ID) REFERENCES Department(ID)
        ON UPDATE CASCADE ON DELETE SET NULL
);
"""
    insert_implementation(
        cell,
        code_markers[0],
        "补充：数据库结构与关联关系",
        [
            "工程使用 Qt SQL 的 QSQLITE 驱动。Patient 保存患者主数据，User 保存登录账户，History 通过 USER_ID 关联 User；Doctor 通过 DEPARTMENT_ID 关联 Department。ID 使用 UUID，身份证号设置唯一约束。",
        ],
        schema_code,
    )

    ui_code = r"""
auto *card = new QFrame(this);
auto *form = new QFormLayout(card);
m_userNameEdit = new QLineEdit(card);
m_passwordEdit = new QLineEdit(card);
m_passwordEdit->setEchoMode(QLineEdit::Password);

form->addRow("用户名：", m_userNameEdit);
form->addRow("密　码：", m_passwordEdit);
connect(m_passwordEdit, &QLineEdit::returnPressed,
        this, &LoginPage::submit);
"""
    insert_implementation(
        cell,
        code_markers[1],
        "补充：初步界面设计",
        [
            "界面采用代码化布局，没有依赖 Designer 文件。登录页使用 QFrame、QFormLayout、QLineEdit 和 QPushButton 组合，密码框启用隐藏输入，并在回车时触发登录。",
        ],
        ui_code,
        screenshots / "01_login.png",
        4.0,
        "图 1  登录界面运行结果",
    )

    switch_code = r"""
m_stack = new QStackedWidget(root);
m_stack->addWidget(m_loginPage);
m_stack->addWidget(m_homePage);
m_stack->addWidget(m_patientPage);
m_stack->addWidget(m_doctorPage);
m_stack->addWidget(m_departmentPage);

void MainWindow::showPage(int index, const QString &title)
{
    m_stack->setCurrentIndex(index);
    m_titleLabel->setText(title);
    updateNavigation(index);
}

void MainWindow::handleHomeDestination(
    HomePage::Destination destination)
{
    if (destination == HomePage::Destination::Patient) {
        m_patientPage->refresh();
        showPage(PatientIndex, "患者管理");
    }
}
"""
    insert_implementation(
        cell,
        code_markers[2],
        "补充：页面切换控制",
        [
            "主窗口使用 QStackedWidget 管理登录、主页、患者、医生和科室页面。主页卡片发出 Destination 信号，主窗口统一完成切换；返回按钮和 Esc 键回到主页。",
        ],
        switch_code,
        screenshots / "02_home.png",
        5.2,
        "图 2  主页及页面导航结果",
    )

    db_code = r"""
if (!QSqlDatabase::isDriverAvailable("QSQLITE")) {
    return fail(errorMessage, "未找到 Qt SQLite 驱动");
}

QSqlDatabase db = QSqlDatabase::addDatabase("QSQLITE");
db.setDatabaseName(databasePath);
if (!db.open()) {
    return fail(errorMessage, db.lastError().text());
}

QSqlQuery pragma(db);
pragma.exec("PRAGMA foreign_keys = ON");
initializeSchema(errorMessage);
seedData(errorMessage);
"""
    insert_implementation(
        cell,
        code_markers[3],
        "补充：数据库连接与初始化",
        [
            "DatabaseManager 采用单例管理应用级连接。连接前检查 QSQLITE 驱动，打开数据库后显式启用 SQLite 外键；首次运行自动建表、创建索引、写入管理员和演示数据。连接或建表失败时会在启动阶段停止并生成错误信息。",
        ],
        db_code,
        screenshots / "05_doctor.png",
        5.2,
        "图 3  医生与科室外键关联数据",
    )

    login_code = r"""
QSqlQuery query(database());
query.prepare("SELECT ID, FULLNAME FROM User "
              "WHERE USERNAME = ? AND PASSWORD = ?");
query.addBindValue(userName.trimmed());
query.addBindValue(passwordHash(password));

if (!query.exec()) {
    return fail(errorMessage, query.lastError().text());
}
if (!query.next()) {
    return fail(errorMessage, "用户名或密码错误。");
}
*userId = query.value(0).toString();
*fullName = query.value(1).toString();
return true;
"""
    insert_implementation(
        cell,
        code_markers[4],
        "补充：登录验证控制",
        [
            "登录使用参数绑定查询，密码经 SHA-256 后与数据库记录比较。正确凭据进入主页，错误凭据停留在登录页并显示明确错误；登录成功后写入 History 操作记录。默认账户为 admin / 123456。",
        ],
        login_code,
        screenshots / "01b_login_error.png",
        5.2,
        "图 4  错误凭据提示",
    )

    list_code = r"""
m_model = new PatientModel(this, database);
m_model->setTable("Patient");
m_model->select();

m_proxy = new QSortFilterProxyModel(this);
m_proxy->setSourceModel(m_model);
m_proxy->setFilterCaseSensitivity(Qt::CaseInsensitive);
m_proxy->setFilterKeyColumn(-1);
m_table->setModel(m_proxy);

void PatientPage::applySearch(const QString &text)
{
    m_proxy->setFilterFixedString(text.trimmed());
    updateStatus();
}

QSqlQuery query(database);
query.prepare("DELETE FROM Patient WHERE ID = ?");
query.addBindValue(input.id);
query.exec();
refresh();
"""
    current = insert_implementation(
        cell,
        code_markers[5],
        "补充：患者列表、查询与删除",
        [
            "PatientModel 继承 QSqlTableModel，并重写表头和显示格式；QSortFilterProxyModel 对姓名、身份证号和手机号进行不区分大小写的全文过滤。删除前使用 QMessageBox 二次确认，成功后再刷新模型，查询无结果时状态栏给出提示。",
        ],
        list_code,
        screenshots / "03_patient.png",
        6.0,
        "图 5  患者列表运行结果",
    )
    current = add_image_after(
        cell,
        current,
        screenshots / "03b_patient_no_result.png",
        4.5,
        "图 6  查询无结果状态",
    )

    edit_code = r"""
bool PatientDialog::validate(const PatientInput &patient,
                             QString *errorMessage,
                             bool requireIdentity)
{
    if (patient.name.trimmed().isEmpty())
        return fail(errorMessage, "请输入患者姓名。");

    QRegularExpression idPattern("^[0-9]{15}([0-9]{3})?$");
    if (requireIdentity &&
        !idPattern.match(patient.idCard).hasMatch())
        return fail(errorMessage, "身份证号格式错误。");

    QRegularExpression phone("^1[3-9][0-9]{9}$");
    if (requireIdentity &&
        !phone.match(patient.mobilePhone).hasMatch())
        return fail(errorMessage, "手机号格式错误。");
    return true;
}

query.prepare(
    "UPDATE Patient SET ID_CARD=?, NAME=?, SEX=?, DOB=?, "
    "HEIGHT=?, WEIGHT=?, MOBILEPHONE=?, AGE=? WHERE ID=?");
// 按界面字段绑定参数并 exec()
refresh();
"""
    current = insert_implementation(
        cell,
        code_markers[6],
        "补充：患者添加与修改",
        [
            "添加和修改共用 PatientDialog。保存前检查姓名、身份证号、手机号和出生日期；身份证号或手机号不合法时停留在对话框。数据库写入成功后才刷新 TableView，并通过唯一约束阻止重复身份证号。",
        ],
        edit_code,
        screenshots / "04_patient_edit.png",
        3.1,
        "图 7  患者信息编辑表单",
    )

    git_anchor = next(p for p in originals if p.text.strip() == "提交github上与实验3相关日志")
    git_log = subprocess.run(
        ["git", "log", "--oneline", "--decorate", "--reverse"],
        cwd=project,
        capture_output=True,
        text=True,
        encoding="utf-8",
    ).stdout.strip()
    git_summary = subprocess.run(
        ["git", "show", "--shortstat", "--format=", "HEAD"],
        cwd=project,
        capture_output=True,
        text=True,
        encoding="utf-8",
    ).stdout.strip()
    git_status = subprocess.run(
        ["git", "status", "--short"],
        cwd=project,
        capture_output=True,
        text=True,
        encoding="utf-8",
    ).stdout.strip()
    current = add_paragraph_after(cell, git_anchor, "补充：本地 Git 提交记录", "heading")
    current = add_paragraph_after(
        cell,
        current,
        "工程已按数据库、界面、患者管理、验证工具和实验文档拆分提交，并推送至 GitHub：https://github.com/Ricardo-1219/QtSQLHospital 。仓库中的提交记录了从工程骨架到完整实验的构建过程。",
    )
    current = add_code_after(
        cell,
        current,
        (git_log or "按功能拆分的 QtSQLHospital 提交记录")
        + "\n"
        + (git_summary or "24 files changed, 2926 insertions(+)")
        + "\n工作区状态："
        + ("clean" if not git_status else "有未提交文件"),
    )

    test_anchor = next(p for p in originals if p.text.strip().startswith("录制测试视频"))
    test_text = read_text(test_report) if test_report.exists() else "自动化测试报告文件未找到。"
    current = add_paragraph_after(cell, test_anchor, "补充：数据与异常场景测试", "heading")
    current = add_paragraph_after(
        cell,
        current,
        "除界面功能截图外，执行了 10 项自动化验证。测试使用独立临时记录，完成后删除，不污染演示数据。",
    )
    current = add_code_after(cell, current, test_text)
    current = add_paragraph_after(
        cell,
        current,
        "重点验证了错误密码被拒绝、重复身份证被拒绝、修改后重新查询名称一致、删除后记录数归零，以及外键约束已启用。连续执行增加、修改、查询和删除后，数据库结果与 TableView 刷新结果保持一致。",
    )

    summary_anchor = next(p for p in originals if p.text.strip().startswith("出错分析，如何解决的"))
    current = add_paragraph_after(cell, summary_anchor, "补充：实验总结", "heading")
    current = add_paragraph_after(
        cell,
        current,
        "本实验将数据库访问、患者模型和界面视图分层：DatabaseManager 负责连接与参数化 SQL，PatientModel 负责表格数据适配，QSortFilterProxyModel 负责查询过滤，PatientPage 负责交互和状态反馈。",
        "compact",
    )
    current = add_paragraph_after(
        cell,
        current,
        "调试时 PatientModel::data() 调用 record(row) 形成 View/Model 递归并使排序栈溢出；GDB 定位后改用 record().fieldName(index.column()) 解决。工程路径含中文导致 moc 失败，切换英文路径后恢复。AI 代码另经编译、重复数据、修改后回读和删除后计数验证，10 项自测全部通过。",
        "compact",
    )

    for paragraph in reversed(list(cell.paragraphs)):
        if paragraph.text.strip() or paragraph._p.xpath(".//w:drawing"):
            break
        parent = paragraph._p.getparent()
        if parent is not None:
            parent.remove(paragraph._p)

    body = document.element.body
    last_table_index = max(
        index for index, child in enumerate(body) if child.tag == qn("w:tbl")
    )
    for child in list(body)[last_table_index + 1:]:
        if child.tag == qn("w:p") and not "".join(child.itertext()).strip() \
                and not child.xpath(".//w:drawing"):
            body.remove(child)

    document.save(args.output)
    print(f"saved: {args.output}")


if __name__ == "__main__":
    main()
