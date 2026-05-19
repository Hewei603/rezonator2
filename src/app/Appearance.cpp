#include "Appearance.h"

#include "../app/AppSettings.h"
#include "../app/HelpSystem.h"

#include "helpers/OriDialogs.h"
#include "helpers/OriLayouts.h"
#include "helpers/OriTheme.h"
#include "helpers/OriTools.h"
#include "helpers/OriWidgets.h"
#include "tools/OriHighlighter.h"
#include "widgets/OriFlatToolBar.h"

#include "qcpl_colors.h"

#include <QApplication>
#include <QDebug>
#include <QFile>
#include <QFileInfo>
#include <QLabel>
#include <QStyle>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTabWidget>
#include <QTextBrowser>
#include <QToolButton>
#include <QUrl>
#include <QXmlStreamReader>

namespace Z {
namespace Gui {

namespace {

bool isDarkTheme()
{
    return AppSettings::instance().darkTheme;
}

QColor themeColor(const QColor& light, const QColor& dark)
{
    return isDarkTheme() ? dark : light;
}

void applyLightPalette(QApplication* app)
{
    app->setPalette(app->style()->standardPalette());
}

void applyDarkPalette(QApplication* app)
{
    QPalette p;
    const QColor window(0x1f232a);
    const QColor panel(0x252a32);
    const QColor panel2(0x2d333d);
    const QColor text(0xe6eaf0);
    const QColor muted(0x9aa4b2);
    const QColor accent(0x4f8fcf);
    p.setColor(QPalette::Window, window);
    p.setColor(QPalette::WindowText, text);
    p.setColor(QPalette::Base, panel);
    p.setColor(QPalette::AlternateBase, panel2);
    p.setColor(QPalette::ToolTipBase, panel2);
    p.setColor(QPalette::ToolTipText, text);
    p.setColor(QPalette::Text, text);
    p.setColor(QPalette::Button, panel2);
    p.setColor(QPalette::ButtonText, text);
    p.setColor(QPalette::BrightText, Qt::white);
    p.setColor(QPalette::Highlight, accent);
    p.setColor(QPalette::HighlightedText, Qt::white);
    p.setColor(QPalette::Disabled, QPalette::Text, muted);
    p.setColor(QPalette::Disabled, QPalette::ButtonText, muted);
    app->setPalette(p);
}

QString darkStyleSheet()
{
    return QStringLiteral(R"(
QWidget {
  background-color: #1f232a;
  color: #e6eaf0;
  selection-background-color: #4f8fcf;
  selection-color: #ffffff;
}
QWidget:disabled {
  color: #687180;
}
QMainWindow, QDialog, QMdiArea, QSplitter, QScrollArea, QTabWidget::pane {
  background: #1f232a;
}
QFrame, QGroupBox, QTabWidget::pane {
  border-color: #3b4350;
}
QMenuBar, QMenu, QToolBar, QStatusBar {
  background: #171b21;
  color: #e6eaf0;
}
QMenu::item:selected, QMenuBar::item:selected {
  background: #4f8fcf;
  color: white;
}
QLineEdit, QTextEdit, QPlainTextEdit, QSpinBox, QDoubleSpinBox, QComboBox,
QTreeView, QTableView, QListView, QTableWidget, QTreeWidget {
  background: #252a32;
  color: #e6eaf0;
  border: 1px solid #3b4350;
  selection-background-color: #4f8fcf;
}
QHeaderView::section {
  background: #2d333d;
  color: #e6eaf0;
  border: 1px solid #3b4350;
  padding: 3px;
}
QPushButton, QToolButton {
  background: #2d333d;
  color: #e6eaf0;
  border: 1px solid #3b4350;
  border-radius: 4px;
  padding: 3px 6px;
}
QPushButton:hover, QToolButton:hover {
  background: #364150;
  border-color: #4f8fcf;
}
QPushButton:pressed, QToolButton:pressed {
  background: #4f8fcf;
  color: white;
}
QTabBar::tab {
  background: #171b21;
  color: #9aa4b2;
  border: 1px solid #3b4350;
  padding: 5px 9px;
}
QTabBar::tab:selected {
  background: #252a32;
  color: #e6eaf0;
  border-bottom-color: #252a32;
}
QSlider::groove:horizontal {
  height: 5px;
  background: #171b21;
  border: 1px solid #3b4350;
  border-radius: 3px;
}
QSlider::handle:horizontal {
  background: #4f8fcf;
  border: 1px solid #7fb4e4;
  width: 14px;
  margin: -5px 0;
  border-radius: 7px;
}
QScrollBar {
  background: #171b21;
}
QScrollBar::handle {
  background: #485160;
  border-radius: 4px;
}
)");
}

} // namespace

QString globalParamColorHtml()
{
    return isDarkTheme() ? QStringLiteral("#8ab4f8") : QStringLiteral("#4169e1");
}

QColor baseColor() { return themeColor(QColor(0xdadbde), QColor(0x1f232a)); }
QColor selectionColor() { return themeColor(QColor("steelBlue"), QColor(0x4f8fcf)); }
QColor lightSelectionColor() { return themeColor(QColor(0x9db4c5), QColor(0x2f4f6f)); }
QColor textColor() { return themeColor(QColor(0x222222), QColor(0xe6eaf0)); }
QColor mutedTextColor() { return themeColor(QColor(0x777788), QColor(0x9aa4b2)); }
QColor paperColor() { return themeColor(Qt::white, QColor(0x252a32)); }
QColor midPaperColor() { return themeColor(QColor(0xf6f6f8), QColor(0x2d333d)); }
QColor darkPaperColor() { return themeColor(QColor(0xeaebee), QColor(0x171b21)); }
QColor yellowPaperColor() { return themeColor(QColor(0xfff8dc), QColor(0x4b4524)); }

void applyAppTheme(QApplication* app)
{
    if (isDarkTheme())
        applyDarkPalette(app);
    else
        applyLightPalette(app);

    QString styleSheet = Ori::Theme::makeStyleSheet(Ori::Theme::loadRawStyleSheet());
    if (isDarkTheme())
        styleSheet += darkStyleSheet();
    app->setStyleSheet(styleSheet);

    Ori::Theme::setColors({
        { Ori::Theme::SelectionColor, selectionColor() },
        { Ori::Theme::PaperColor, paperColor() },
    });
    QCPL::setGuiColors({
        { QCPL::HintLabelColor, mutedTextColor() },
    });
}

QString reportStyleSheet()
{
    static auto styleSheet = QString::fromLatin1(
        ".value {%1} "
        ".param {%2}"
        ".elem_label {%3}"
        ".elem_link {text-decoration:none}"
    ).arg(
        html(ValueFont()),
        html(ParamLabelFont()),
        html(ElemLabelFont())
    );
    return styleSheet;
}

QString fontToHtmlStyles(const QFont& font)
{
    QStringList styles;
    styles << QStringLiteral("font:");
    if (font.bold())
        styles << QStringLiteral("bold");
    else if (font.italic())
        styles << QStringLiteral("italic");
    else
        styles << QStringLiteral("normal");
    styles << QChar(' ');
    styles << QString::number(font.pointSize()) % QStringLiteral("pt");
    styles << QChar(' ');
    styles << QChar('"') << font.family() << QChar('"');
    return styles.join(QString());
}

QFont ValueFont::get() const
{
    QFont f = QApplication::font();
    if (_bold)
        f.setBold(true);
    if (_readOnly)
        f.setItalic(true);
#if defined(Q_OS_MAC)
    f.setPointSize(14);
#else
    if (f.pointSize() < 10)
        f.setPointSize(10);
#endif
    return f;
}

QFont CodeEditorFont::get() const
{
    QFont f = QApplication::font();
#if defined(Q_OS_WIN)
    f.setFamilies({"Cascadia Code", "Source Code Pro", "Consolas", "Lucida Console", "Courier New"});
    f.setPointSize(10);
#elif defined(Q_OS_MAC)
    f.setFamily("Monaco");
    f.setPointSize(13);
#else
    f.setFamily("monospace");
    f.setPointSize(11);
#endif
    return f;
}

QFont ElemLabelFont::get() const
{
    QFont f = QApplication::font();
    f.setBold(true);
#if defined(Q_OS_WIN)
    f.setFamily(QStringLiteral("Times New Roman"));
#elif defined(Q_OS_MAC)
    f.setFamily(QStringLiteral("Times New Roman"));
#else
    f.setFamily(QStringLiteral("serif"));
#endif
    int sizePt =
#if defined(Q_OS_WIN)
        11
#elif defined(Q_OS_MAC)
        16
#else
        10
#endif
    ;
    f.setPointSize(sizePt);
    return f;
}

QFont FormulaFont::get() const
{
    auto f = QApplication::font();
    f.setItalic(true);
#if defined(Q_OS_WIN)
    f.setFamily(QStringLiteral("Times New Roman"));
#elif defined(Q_OS_MAC)
    f.setFamily(QStringLiteral("Times New Roman"));
#else
    f.setFamily(QStringLiteral("serif"));
#endif
    int sizePt =
#if defined(Q_OS_WIN)
        11
#elif defined(Q_OS_MAC)
        16
#else
        10
#endif
    ;
    f.setPointSize(sizePt);
    return f;
}

QLabel* makeHeaderLabel(const QString& text)
{
    auto label = new QLabel(text);
    auto f = label->font();
    f.setPointSize(f.pointSize() + 2);
    f.setBold(true);
    label->setFont(f);
    label->setStyleSheet(QString("color:%1").arg(selectionColor().name()));
    return label;
}

QTabWidget* makeBorderlessTabs()
{
    auto tabs = new QTabWidget;
    tabs->setProperty("look", "borderless");
    return tabs;
}

QToolBar* makeToolbar(std::initializer_list<QObject *> items, const QString &helpTopic)
{
    auto toolbar = new Ori::Widgets::FlatToolBar;
    toolbar->setIconSize(AppSettings::instance().toolbarIconSize());
    Ori::Gui::populate(toolbar, items);
    if (!helpTopic.isEmpty())
    {
        toolbar->addSeparator();
        toolbar->addAction(HelpSystem::makeHelpAction(toolbar, helpTopic));
    }
    return toolbar;
}

void setFocusedBackground(QWidget *w, bool focused)
{
    QPalette p;
    if (focused)
        p.setColor(QPalette::Window, Z::Gui::lightSelectionColor());
    w->setAutoFillBackground(focused);
    w->setPalette(p);
}

void applyTextBrowserStyleSheet(QTextBrowser* browser, const QString& cssResourcePath)
{
    QFile f(cssResourcePath);
    if (!f.open(QIODevice::ReadOnly))
    {
        qWarning() << "Unable to open resource file" << f.fileName() << f.errorString();
        return;
    }
    browser->document()->setDefaultStyleSheet(QString::fromUtf8(f.readAll()));
    if (!AppSettings::instance().isDevMode) return;

    browser->connect(browser, &QTextBrowser::anchorClicked, browser, [cssResourcePath, browser](const QUrl& url){
        if (url.scheme() != "do" || url.host() != "edit-css") return;

        auto parts = cssResourcePath.split('/');
        if (parts.size() != 3)
        {
            qWarning() << "Unsupported resource path format" << cssResourcePath
                       << "it should be of pattern ':/prefix/alias'";
            return;
        }
        QString prefix = '/' + parts[1];
        QString alias = parts[2];
        QString styleFile;
        // TODO: adjust for macOS
        QFile f(qApp->applicationDirPath() + "/../src/app.qrc");
        if (!f.open(QIODevice::ReadOnly | QIODevice::Text))
        {
            qWarning() << "Unable to open resource file" << f.fileName() << f.errorString();
            return;
        }
        bool prefixFound = false;
        QXmlStreamReader xml(&f);
        while (!xml.atEnd()) {
            if (xml.readNext() == QXmlStreamReader::StartElement)
            {
                if (prefixFound && xml.name() == QLatin1String("file") && xml.attributes().value("alias") == alias)
                {
                    QFileInfo fi(qApp->applicationDirPath() + "/../src/" + xml.readElementText());
                    styleFile = fi.absoluteFilePath();
                    break;
                }
                else if (xml.name() == QLatin1String("qresource") && xml.attributes().value("prefix") == prefix)
                    prefixFound = true;
            }
            if (xml.hasError()) {
                qWarning() << "Failed to read resource file" << f.fileName() << xml.errorString();
                return;
            }
        }
        if (styleFile.isEmpty())
        {
            qWarning() << "Source file not found for resource" << cssResourcePath;
            return;
        }

        auto editor = new QPlainTextEdit;
        editor->setFont(CodeEditorFont().get());
        editor->setPlainText(browser->document()->defaultStyleSheet());
        Ori::Highlighter::setHighlighter(editor, ":/syntax/css");

        auto applyButton = new QPushButton("Apply");
        applyButton->connect(applyButton, &QPushButton::clicked, editor, [browser, editor]{
            browser->document()->setDefaultStyleSheet(editor->toPlainText());
        });

        auto saveButton = new QPushButton("Save");
        saveButton->connect(saveButton, &QPushButton::clicked, editor, [styleFile, editor]{
            QFile f(styleFile);
            if (!f.open(QIODevice::WriteOnly | QIODevice::Text))
            {
                qWarning() << "Unable to open file for writing" << styleFile << f.errorString();
                return;
            }
            f.write(editor->toPlainText().toUtf8());
            qDebug() << "Saved" << styleFile;
        });

        auto wnd = Ori::Layouts::LayoutV({
            new QLabel(styleFile),
            editor,
            Ori::Layouts::LayoutH({
                Ori::Layouts::Stretch(),
                applyButton,
                saveButton,
            }).setMargin(6)
        }).setMargin(3).setSpacing(6).makeWidget();
        wnd->setAttribute(Qt::WA_DeleteOnClose);
        wnd->setWindowTitle("Stylesheet Editor");
        wnd->setWindowIcon(QIcon(":/toolbar/protocol"));
        wnd->resize(300, 600);
        wnd->show();
    });
}

void editAppStyleSheet()
{
    auto editor = new QPlainTextEdit;
    editor->setFont(Z::Gui::CodeEditorFont().get());
    editor->setPlainText(Ori::Theme::loadRawStyleSheet());
    Ori::Highlighter::setHighlighter(editor, ":/syntax/qss");

    auto applyButton = new QPushButton("Apply");
    applyButton->connect(applyButton, &QPushButton::clicked, editor, [editor]{
        qApp->setStyleSheet(Ori::Theme::makeStyleSheet(editor->toPlainText()));
    });

    auto saveButton = new QPushButton("Save");
    saveButton->connect(saveButton, &QPushButton::clicked, editor, [editor]{
        auto res = Ori::Theme::saveRawStyleSheet(editor->toPlainText());
        if (!res.isEmpty()) Ori::Dlg::error(res);
    });

    auto wnd = Ori::Layouts::LayoutV({
        editor,
        Ori::Layouts::LayoutH({
            Ori::Layouts::Stretch(),
            applyButton,
            saveButton,
        }).setMargin(6).setSpacing(6)
    }).setMargin(3).setSpacing(0).makeWidget();
    wnd->setAttribute(Qt::WA_DeleteOnClose);
    wnd->setWindowTitle("Style Sheet Editor");
    wnd->setWindowIcon(QIcon(":/toolbar/protocol"));
    wnd->resize(600, 600);
    wnd->show();
}

QSize toolbarIconSize()
{
    return AppSettings::instance().smallToolbarImages? QSize(16,16): QSize(24,24);
}

void adjustIconSize(QToolBar* toolbar)
{
    adjustIconSize(toolbar, toolbarIconSize());
}

void adjustIconSize(QToolBar* toolbar, const QSize& iconSize)
{
    toolbar->setIconSize(iconSize);

    for (auto a: toolbar->actions())
    {
        auto w = toolbar->widgetForAction(a);
        auto b = qobject_cast<QToolButton*>(w);
        if (b) b->setIconSize(iconSize);
    }

    toolbar->adjustSize();
}

void applyStylesheet(QWidget *w)
{
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    // Qt6 (checked 6.9, 6.10) has a bug (or a feature?)
    // It does not apply styles by role (e.g.: #about_dlg QLabel[role=about_dlg])
    // if the role was set after the stylesheet has been applied.
    // Which is always true for any newly opened window or dialog
    // when globally applied stylesheet is used (via app.setStyleSheet).
    // So we have to explicitly re-apply stylesheet for such widgets.
    w->setStyleSheet(qApp->styleSheet());
#endif
}

} // namespace Gui
} // namespace Z
