#include "mainwindow.h"
#include "styles.h"
#include "layout_config.h"

#include <windowsx.h>
#include <cmath>
#include <QResizeEvent>
#include <QPainterPath>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QScrollArea>
#include <QMessageBox>
#include <QFileDialog>
#include <QDesktopServices>
#include <QUrl>
#include <QApplication>
#include <QStatusBar>
#include <QFrame>
#include <QRegularExpression>
#include <QIntValidator>
#include <QDir>
#include <QFile>

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowFlags(Qt::FramelessWindowHint | Qt::WindowSystemMenuHint | Qt::WindowMinMaxButtonsHint);

    m_cheats = buildCheatDefs();
    m_itemDatabase = buildItemDatabase();

    setupUI();
    setWindowTitle("Zelvex v2 BETA");
    resize(820, 560);
    setMinimumSize(700, 440);

    m_refreshTimer = new QTimer(this);
    m_refreshTimer->setInterval(500);
    connect(m_refreshTimer, &QTimer::timeout, this, &MainWindow::refreshTimer);

    m_healthTimer = new QTimer(this);
    m_healthTimer->setInterval(3000);
    connect(m_healthTimer, &QTimer::timeout, this, &MainWindow::checkProcessHealth);

    // Show the window so it paints, then do init in deferred batches
    // via a singleShot timer — the event loop stays responsive throughout
    show();
    m_loadingScreen = new LoadingScreen(nullptr);
    QRect screenGeom = QApplication::primaryScreen()->availableGeometry();
    m_loadingScreen->move((screenGeom.width() - m_loadingScreen->width()) / 2,
                          (screenGeom.height() - m_loadingScreen->height()) / 2);
    m_loadingScreen->show();

    QTimer::singleShot(100, this, [this]() {
        initLoadingStages();
    });
}

MainWindow::~MainWindow() {
    m_refreshTimer->stop();
    m_healthTimer->stop();
    stopRandomTeleport();
    for (auto it = m_injections.begin(); it != m_injections.end(); ++it) {
        if (it->remoteThread) {
            WaitForSingleObject(it->remoteThread, 500);
            CloseHandle(it->remoteThread);
        }
    }
    m_mm.restoreAllPatches();
    m_mm.detach();
}

// ── Window Shape ──

void MainWindow::resizeEvent(QResizeEvent* event) {
    QMainWindow::resizeEvent(event);
    QPainterPath path;
    path.addRoundedRect(QRectF(rect()), 12, 12);
    setMask(QRegion(path.toFillPolygon().toPolygon()));
}

// ── Window Dragging ──

void MainWindow::mousePressEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton) {
        m_dragPosition = event->globalPosition().toPoint() - frameGeometry().topLeft();
        m_dragging = true;
        event->accept();
    }
}
void MainWindow::mouseMoveEvent(QMouseEvent* event) {
    if (event->buttons() & Qt::LeftButton && m_dragging) {
        move(event->globalPosition().toPoint() - m_dragPosition);
        event->accept();
    }
}
void MainWindow::mouseReleaseEvent(QMouseEvent* event) {
    m_dragging = false;
    event->accept();
}

bool MainWindow::nativeEvent(const QByteArray& eventType, void* message, qintptr* result) {
    return false;
}

// ── Language Support ──

void MainWindow::setLanguage(Language newLang) {
    m_currentLanguage = newLang;
    const auto& L = lang(newLang);

    // Update language button states
    for (int i = 0; i < 6; i++) {
        if (m_langButtons[i]) {
            m_langButtons[i]->setChecked(
                m_langButtons[i]->property("lang").toInt() == static_cast<int>(newLang));
        }
    }

    // Update sidebar tab icon labels and text labels
    auto tabDefs = UILayout::getTabDefs();
    for (int i = 0; i < m_tabIcons.size() && i < tabDefs.size() && i < 9; i++) {
        m_tabIcons[i]->setText(QString::fromUtf8(L.tabIcons[i]));
        if (i < m_tabLabels.size()) {
            m_tabLabels[i]->setText(QString::fromUtf8(L.tabLabels[i]));
        }
    }

    // Update sidebar status text
    if (m_statusLabel) {
        m_statusLabel->setText(QString::fromUtf8(m_mm.isAttached() ? L.sidebarStatus : L.sidebarOffline));
    }
    if (m_attachBtn) {
        m_attachBtn->setText(QString::fromUtf8(L.sidebarAttach));
    }

    // Reload current tab to apply new language
    if (m_activeTab >= 0) {
        m_tabLoaded[m_activeTab] = false;
        if (m_activeTab == 8) m_itemsTabLoaded = false;
        loadEntries(m_activeTab);
    }
}

QString MainWindow::trTab(const QString& english) const {
    const auto& en = lang(Language::English);
    const auto& cur = lang(m_currentLanguage);
    for (int i = 0; i < 9; i++) {
        if (english == QString::fromUtf8(en.tabLabels[i]))
            return QString::fromUtf8(cur.tabLabels[i]);
    }
    return english;
}

QString MainWindow::trSection(const QString& english) const {
    const auto& en = lang(Language::English);
    const auto& cur = lang(m_currentLanguage);
    for (int i = 0; i < 12; i++) {
        if (english == QString::fromUtf8(en.sectionHeaders[i]))
            return QString::fromUtf8(cur.sectionHeaders[i]);
    }
    return english;
}

QString MainWindow::trCheatName(int cheatId) const {
    const auto& L = lang(m_currentLanguage);
    for (int i = 0; i < L.cheatCount; i++) {
        if (L.cheats[i].id == cheatId) return QString::fromUtf8(L.cheats[i].name);
    }
    for (const auto& c : m_cheats)
        if (c.id == cheatId) return c.name;
    return "";
}

QString MainWindow::trCheatDesc(int cheatId) const {
    const auto& L = lang(m_currentLanguage);
    for (int i = 0; i < L.cheatCount; i++) {
        if (L.cheats[i].id == cheatId) return QString::fromUtf8(L.cheats[i].desc);
    }
    for (const auto& c : m_cheats)
        if (c.id == cheatId) return c.subtitle;
    return "";
}

const char* MainWindow::trUI(const char* key) const {
    const auto& L = lang(m_currentLanguage);
    if (key == QByteArray("status")) return L.sidebarStatus;
    if (key == QByteArray("attach")) return L.sidebarAttach;
    if (key == QByteArray("offline")) return L.sidebarOffline;
    if (key == QByteArray("beta")) return L.betaWarning;
    if (key == QByteArray("terrain_warn")) return L.terrainWarning;
    if (key == QByteArray("items_warn")) return L.itemsWarning;
    if (key == QByteArray("lang_label")) return L.langLabel;
    return key;
}

bool MainWindow::eventFilter(QObject* obj, QEvent* event) {
    auto* w = qobject_cast<QWidget*>(obj);
    if (w && w->objectName() == "tabContainer") {
        int idx = w->property("tabIndex").toInt();
        if (idx >= 0 && idx < m_tabIcons.size()) {
            auto* iconLabel = m_tabIcons[idx];
            bool isActive = (idx == m_activeTab);

            if (event->type() == QEvent::Enter && !isActive) {
                iconLabel->setStyleSheet(
                    "font-size: 13px; font-weight: 700; color: #8a8a9a;"
                    "border-radius: 8px; background-color: rgba(91,140,255,0.08);");
            } else if (event->type() == QEvent::Leave && !isActive) {
                iconLabel->setStyleSheet(
                    "font-size: 13px; font-weight: 700; color: #3a3a4a;"
                    "border-radius: 8px; background-color: transparent;");
            } else if (event->type() == QEvent::MouseButtonPress) {
                switchTab(idx);
                return true;
            }
        }
    }
    return QMainWindow::eventFilter(obj, event);
}

// ── UI Setup ──

void MainWindow::setupUI() {
    auto* central = new QWidget();
    central->setObjectName("centralWidget");
    central->setStyleSheet("background-color: #0b0b12;");
    setCentralWidget(central);

    auto* mainLayout = new QVBoxLayout(central);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    // ── Header ──
    auto* header = new QWidget();
    header->setObjectName("headerWidget");
    header->setFixedHeight(52);
    header->setStyleSheet(
        "background: qlineargradient(x1:0,y1:0,x2:0,y2:1, stop:0 #15151e, stop:1 #12121a);"
        "border-bottom: 1px solid #1e1e2a;");
    auto* headerLayout = new QHBoxLayout(header);
    headerLayout->setContentsMargins(16, 0, 16, 0);
    headerLayout->setSpacing(10);

    m_sidebarToggleBtn = new QPushButton("\xe2\x96\xb1");
    m_sidebarToggleBtn->setObjectName("sidebarToggleBtn");
    m_sidebarToggleBtn->setFixedSize(34, 34);
    m_sidebarToggleBtn->setToolTip("Toggle sidebar");
    connect(m_sidebarToggleBtn, &QPushButton::clicked, this, &MainWindow::toggleSidebar);
    headerLayout->addWidget(m_sidebarToggleBtn);

    auto* titleWidget = new QWidget();
    auto* titleLayout = new QHBoxLayout(titleWidget);
    titleLayout->setContentsMargins(0, 0, 0, 0);
    titleLayout->setSpacing(6);
    auto* logoLabel = new QLabel();
    QPixmap logoPixmap(":/src/images/logo.png");
    QPixmap scaled = logoPixmap.scaled(30, 30, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    logoLabel->setPixmap(scaled);
    logoLabel->setFixedSize(30, 30);
    logoLabel->setStyleSheet("border-radius: 6px; background-color: transparent; padding: 0px;");
    titleLayout->addWidget(logoLabel);
    auto* titleLabel = new QLabel("Zelvex");
    titleLabel->setStyleSheet("font-size: 15px; font-weight: 700; color: #e8e8f0; letter-spacing: -0.3px;");
    titleLayout->addWidget(titleLabel);
    titleLayout->addStretch();
    headerLayout->addWidget(titleWidget, 1);

    auto* minBtn = new QPushButton("-");
    minBtn->setObjectName("windowBtn");
    minBtn->setFixedSize(30, 30);
    connect(minBtn, &QPushButton::clicked, this, &MainWindow::showMinimized);
    headerLayout->addWidget(minBtn);

    auto* closeBtn = new QPushButton("X");
    closeBtn->setObjectName("windowBtnClose");
    closeBtn->setFixedSize(30, 30);
    connect(closeBtn, &QPushButton::clicked, this, &MainWindow::close);
    headerLayout->addWidget(closeBtn);

    mainLayout->addWidget(header);

    // ── Body ──
    auto* bodyWidget = new QWidget();
    auto* bodyLayout = new QHBoxLayout(bodyWidget);
    bodyLayout->setContentsMargins(0, 0, 0, 0);
    bodyLayout->setSpacing(0);

    // ── Sidebar ──
    m_sidebar = new QWidget();
    m_sidebar->setObjectName("sidebar");
    m_sidebar->setFixedWidth(SIDEBAR_COLLAPSED);
    m_sidebar->setMinimumWidth(SIDEBAR_COLLAPSED);
    m_sidebar->setMaximumWidth(SIDEBAR_COLLAPSED);
    m_sidebar->setStyleSheet(
        "background: qlineargradient(x1:0,y1:0,x2:1,y2:1, stop:0 #12121a, stop:1 #101018);"
        "border-right: 1px solid #1e1e2a;");
    auto* sidebarLayout = new QVBoxLayout(m_sidebar);
    sidebarLayout->setContentsMargins(0, 12, 0, 12);
    sidebarLayout->setSpacing(2);

    m_sidebarHeader = new QLabel("ZELVEX");
    m_sidebarHeader->setObjectName("sidebarTitle");
    m_sidebarHeader->setStyleSheet(
        "font-size: 11px; font-weight: 800; color: #5B8CFF; padding: 8px 16px 4px 16px;"
        "letter-spacing: 2px;");
    sidebarLayout->addWidget(m_sidebarHeader);

    m_sidebarSub = new QLabel("by nyxdev_");
    m_sidebarSub->setObjectName("sidebarSubtitle");
    m_sidebarSub->setStyleSheet(
        "font-size: 9px; color: #3a3a4a; padding: 0px 16px 12px 16px; font-weight: 500;");
    sidebarLayout->addWidget(m_sidebarSub);

    auto* sepLine = new QFrame();
    sepLine->setFrameShape(QFrame::HLine);
    sepLine->setStyleSheet("background-color: #1e1e2a; max-height: 1px; margin: 0px 12px;");
    sidebarLayout->addWidget(sepLine);

    auto tabDefs = UILayout::getTabDefs();
    for (int i = 0; i < tabDefs.size(); i++) {
        auto* btnContainer = new QWidget();
        btnContainer->setObjectName("tabContainer");
        btnContainer->setMinimumHeight(38);
        btnContainer->setMaximumHeight(38);
        auto* btnLayout = new QHBoxLayout(btnContainer);
        btnLayout->setContentsMargins(0, 0, 8, 0);
        btnLayout->setSpacing(0);

        auto* indicator = new QWidget();
        indicator->setObjectName("tabIndicator");
        indicator->setFixedWidth(3);
        indicator->setMinimumHeight(20);
        indicator->setStyleSheet("background-color: transparent; border-radius: 1px;");
        btnLayout->addWidget(indicator, 0, Qt::AlignVCenter);

        auto* iconLabel = new QLabel(tabDefs[i].icon);
        iconLabel->setObjectName("tabIcon");
        iconLabel->setFixedSize(36, 36);
        iconLabel->setAlignment(Qt::AlignCenter);
        iconLabel->setStyleSheet(
            "font-size: 13px; font-weight: 700; color: #3a3a4a;"
            "border-radius: 8px; background-color: transparent;");
        btnLayout->addWidget(iconLabel, 0, Qt::AlignVCenter);

        auto* textLabel = new QLabel(QString::fromUtf8(lang(m_currentLanguage).tabLabels[i]));
        textLabel->setObjectName("tabText");
        textLabel->setStyleSheet(
            "font-size: 13px; font-weight: 500; color: #6a6a7a;"
            "background-color: transparent; border: none;");
        btnLayout->addWidget(textLabel, 1, Qt::AlignVCenter);

        btnContainer->setProperty("tabIndex", i);
        btnContainer->installEventFilter(this);
        btnContainer->setCursor(Qt::PointingHandCursor);
        btnContainer->setToolTip(tabDefs[i].label);

        m_tabs.append(nullptr);
        m_tabIcons.append(iconLabel);
        m_tabLabels.append(textLabel);

        sidebarLayout->addWidget(btnContainer);
    }

    sidebarLayout->addStretch();

    // Status area
    auto* statusContainer = new QWidget();
    statusContainer->setObjectName("statusContainer");
    auto* statusLayout = new QVBoxLayout(statusContainer);
    statusLayout->setContentsMargins(12, 0, 12, 0);
    statusLayout->setSpacing(6);

    auto* statusRow = new QWidget();
    auto* statusRowLayout = new QHBoxLayout(statusRow);
    statusRowLayout->setContentsMargins(0, 0, 0, 0);
    statusRowLayout->setSpacing(6);

    m_statusDot = new QLabel();
    m_statusDot->setFixedSize(8, 8);
    m_statusDot->setStyleSheet(
        "background-color: #ff4d4d; border-radius: 4px; border: none;");
    statusRowLayout->addWidget(m_statusDot, 0, Qt::AlignVCenter);

    m_statusLabel = new QLabel("Offline");
    m_statusLabel->setObjectName("statusLabel");
    m_statusLabel->setStyleSheet(
        "font-size: 11px; font-weight: 600; color: #6a6a7a;"
        "font-family: 'Consolas', monospace; background-color: transparent; border: none;");
    statusRowLayout->addWidget(m_statusLabel, 0, Qt::AlignVCenter);
    statusRowLayout->addStretch();
    statusLayout->addWidget(statusRow);

    m_attachBtn = new QPushButton("ATTACH");
    m_attachBtn->setObjectName("attachButton");
    m_attachBtn->setFixedHeight(38);
    connect(m_attachBtn, &QPushButton::clicked, this, &MainWindow::onAttachClicked);
    statusLayout->addWidget(m_attachBtn);

    sidebarLayout->addWidget(statusContainer);
    m_statusLabel->setVisible(false);
    m_statusDot->setVisible(false);
    statusContainer->setVisible(false);

    bodyLayout->addWidget(m_sidebar);

    // ── Content ──
    auto* rightWidget = new QWidget();
    rightWidget->setObjectName("contentStack");
    auto* rightLayout = new QVBoxLayout(rightWidget);
    rightLayout->setContentsMargins(0, 0, 0, 0);
    rightLayout->setSpacing(0);

    m_stack = new QStackedWidget();
    m_stack->setObjectName("contentStack");

    for (int i = 0; i < tabDefs.size(); i++) {
        auto* scroll = new QScrollArea();
        scroll->setWidgetResizable(true);
        scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        scroll->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
        auto* page = new QWidget();
        page->setObjectName("pageContent");
        auto* layout = new QVBoxLayout(page);
        layout->setContentsMargins(24, 20, 24, 20);
        layout->setSpacing(10);
        layout->addStretch();
        scroll->setWidget(page);
        m_stack->addWidget(scroll);
    }

    rightLayout->addWidget(m_stack);
    bodyLayout->addWidget(rightWidget, 1);
    mainLayout->addWidget(bodyWidget, 1);

    switchTab(0);
}

// ── Widget Builders ──

QWidget* MainWindow::createPageHeader(const QString& title) {
    auto* container = new QWidget();
    auto* layout = new QHBoxLayout(container);
    layout->setContentsMargins(0, 12, 0, 4);
    layout->setSpacing(8);

    auto* label = new QLabel(title.toUpper());
    label->setObjectName("sectionHeader");
    label->setStyleSheet(
        "font-size: 11px; font-weight: 700; color: #5a5a6e;"
        "letter-spacing: 1px; padding: 0px; background-color: transparent; border: none;");
    layout->addWidget(label, 0, Qt::AlignVCenter);
    layout->addStretch();
    return container;
}

QWidget* MainWindow::createToggleRow(const CheatDef* cheat, const QString& subtitle) {
    auto* widget = new QWidget();
    widget->setObjectName("cheatCard");
    widget->setMinimumHeight(52);
    auto* layout = new QHBoxLayout(widget);
    layout->setContentsMargins(16, 10, 16, 10);
    layout->setSpacing(0);

    auto* textWidget = new QWidget();
    auto* textLayout = new QVBoxLayout(textWidget);
    textLayout->setContentsMargins(0, 0, 0, 0);
    textLayout->setSpacing(2);

    auto* nameLabel = new QLabel(cheat ? trCheatName(cheat->id) : "Unknown");
    nameLabel->setObjectName("toggleName");
    textLayout->addWidget(nameLabel);

    if (!subtitle.isEmpty()) {
        auto* subLabel = new QLabel(cheat ? trCheatDesc(cheat->id) : subtitle);
        subLabel->setObjectName("toggleSubtitle");
        textLayout->addWidget(subLabel);
    }

    layout->addWidget(textWidget, 1);

    auto* pill = new SwitchButton();
    pill->setObjectName("togglePill");
    layout->addWidget(pill, 0, Qt::AlignRight | Qt::AlignVCenter);

    if (cheat) {
        ToggleItem item;
        item.cheat = cheat;
        item.pill = pill;
        m_toggles.append(item);
    }

    connect(pill, &QAbstractButton::clicked, this, &MainWindow::onTogglePillClicked);
    return widget;
}

QWidget* MainWindow::createActionRow(const CheatDef* cheat) {
    auto* widget = new QWidget();
    widget->setObjectName("cheatCard");
    widget->setMinimumHeight(52);
    auto* layout = new QHBoxLayout(widget);
    layout->setContentsMargins(16, 10, 16, 10);
    layout->setSpacing(0);

    auto* textWidget = new QWidget();
    auto* textLayout = new QVBoxLayout(textWidget);
    textLayout->setContentsMargins(0, 0, 0, 0);
    textLayout->setSpacing(2);

    auto* nameLabel = new QLabel(cheat ? trCheatName(cheat->id) : "Unknown");
    nameLabel->setObjectName("toggleName");
    textLayout->addWidget(nameLabel);

    if (cheat && cheat->subtitle) {
        auto* subLabel = new QLabel(trCheatDesc(cheat->id));
        subLabel->setObjectName("toggleSubtitle");
        textLayout->addWidget(subLabel);
    }

    layout->addWidget(textWidget, 1);

    auto* btn = new QPushButton("OPEN");
    btn->setObjectName("actionButton");
    btn->setFixedSize(72, 30);
    layout->addWidget(btn, 0, Qt::AlignRight | Qt::AlignVCenter);

    if (cheat) {
        ActionItem item;
        item.cheat = cheat;
        item.button = btn;
        m_actions.append(item);
    }

    connect(btn, &QPushButton::clicked, this, [this, cheat]() {
        if (cheat) applyCheat(*cheat);
    });
    return widget;
}

static bool isDisabledCheat(int id) {
    return id == 999001 || id == 1807617779;
}

QWidget* MainWindow::createDisabledRow(const CheatDef* cheat) {
    auto* widget = new QWidget();
    widget->setObjectName("cheatCard");
    widget->setMinimumHeight(52);
    widget->setEnabled(false);
    widget->setStyleSheet(widget->styleSheet() + " opacity: 0.5;");
    auto* layout = new QHBoxLayout(widget);
    layout->setContentsMargins(16, 10, 16, 10);
    layout->setSpacing(0);

    auto* textWidget = new QWidget();
    auto* textLayout = new QVBoxLayout(textWidget);
    textLayout->setContentsMargins(0, 0, 0, 0);
    textLayout->setSpacing(2);

    auto* nameLabel = new QLabel(cheat ? trCheatName(cheat->id) : "Unknown");
    nameLabel->setObjectName("toggleName");
    nameLabel->setEnabled(false);
    textLayout->addWidget(nameLabel);

    auto* subLabel = new QLabel("Unstable — coming in a future update");
    subLabel->setObjectName("toggleSubtitle");
    subLabel->setEnabled(false);
    textLayout->addWidget(subLabel);

    layout->addWidget(textWidget, 1);

    auto* lockLabel = new QLabel("🔒");
    lockLabel->setStyleSheet("font-size: 16px; background: transparent; border: none; opacity: 0.5;");
    lockLabel->setEnabled(false);
    layout->addWidget(lockLabel, 0, Qt::AlignRight | Qt::AlignVCenter);

    return widget;
}

QWidget* MainWindow::createInputRow(const CheatDef* cheat) {
    auto* widget = new QWidget();
    widget->setObjectName("cheatCard");
    widget->setMinimumHeight(52);
    auto* layout = new QHBoxLayout(widget);
    layout->setContentsMargins(16, 10, 16, 10);
    layout->setSpacing(0);

    auto* label = new QLabel(cheat ? trCheatName(cheat->id) : "Unknown");
    label->setObjectName("toggleName");
    layout->addWidget(label, 1);

    auto* input = new QLineEdit();
    input->setObjectName("valueInput");
    input->setAlignment(Qt::AlignRight);
    input->setReadOnly(false);
    input->setFixedWidth(140);
    input->setPlaceholderText("...");

    layout->addWidget(input, 0, Qt::AlignRight | Qt::AlignVCenter);

    if (cheat) {
        InputItem item;
        item.cheat = cheat;
        item.input = input;
        m_inputs.append(item);

        connect(input, &QLineEdit::returnPressed, this, [this, cheat]() {
            for (const InputItem& ii : m_inputs) {
                if (ii.cheat == cheat && ii.input) {
                    writePointerValue(*cheat, ii.input->text());
                    break;
                }
            }
        });
        connect(input, &QLineEdit::editingFinished, this, [this, cheat]() {
            for (const InputItem& ii : m_inputs) {
                if (ii.cheat == cheat && ii.input) {
                    writePointerValue(*cheat, ii.input->text());
                    break;
                }
            }
        });
    }

    return widget;
}

QWidget* MainWindow::createComboRow(const QString& label, QComboBox* combo) {
    auto* widget = new QWidget();
    widget->setObjectName("cheatCard");
    auto* layout = new QHBoxLayout(widget);
    layout->setContentsMargins(14, 10, 14, 10);
    layout->setSpacing(0);

    auto* lbl = new QLabel(label);
    lbl->setObjectName("toggleName");

    layout->addWidget(lbl, 1);
    layout->addWidget(combo, 0, Qt::AlignRight | Qt::AlignVCenter);

    return widget;
}

// ── Toggle Pill Handler ──

void MainWindow::onTogglePillClicked() {
    auto* pill = qobject_cast<SwitchButton*>(sender());
    if (!pill) return;

    const CheatDef* cheat = nullptr;
    for (const ToggleItem& ti : m_toggles) {
        if (ti.pill == pill) { cheat = ti.cheat; break; }
    }
    if (!cheat) return;

    if (!m_mm.isAttached()) {
        pill->setChecked(false);
        m_statusLabel->setText(QString::fromUtf8(lang(m_currentLanguage).attachToGameFirst));
        return;
    }

    if (pill->isChecked())
        applyCheat(*cheat);
    else
        restoreCheat(*cheat);
}

// ── Process Health Check ──

void MainWindow::checkProcessHealth() {
    if (m_mm.isAttached()) {
        if (!MemoryManager::isProcessRunning("MiniGameApp.exe")) {
            m_refreshTimer->stop();
            for (auto it = m_injections.begin(); it != m_injections.end(); ++it) {
                if (it->remoteThread) { WaitForSingleObject(it->remoteThread, 500); CloseHandle(it->remoteThread); }
            }
            m_mm.restoreAllPatches();
            m_injections.clear();
            m_mm.detach();
            m_gameWindow = nullptr;
            m_resolvedAddrCache.clear();
            m_resolveFailCount.clear();
            m_attachBtn->setText("ATTACH");
            m_statusLabel->setText("Disconnected");
            m_statusLabel->setProperty("attached", false);
            m_statusLabel->style()->unpolish(m_statusLabel);
            m_statusLabel->style()->polish(m_statusLabel);
            m_statusDot->setStyleSheet("background-color: #ff4d4d; border-radius: 4px; border: none;");
            m_statusDot->setVisible(true);
            m_statusLabel->setVisible(true);
            updateGeneralAttachBtn();
            for (const ToggleItem& ti : m_toggles) {
                if (ti.pill) ti.pill->setChecked(false);
            }
        }
    } else {
        if (MemoryManager::isProcessRunning("MiniGameApp.exe"))
            onAttachClicked();
    }
}

// ── General Tab Attach Button ──

void MainWindow::updateGeneralAttachBtn() {
    if (!m_generalAttachBtn) return;

    const auto& L = lang(m_currentLanguage);
    QString gameName = "Mini World";
    QString processName = "MiniGameApp.exe";

    if (m_mm.isAttached()) {
        DWORD pid = m_mm.processId();
        QString name = m_mm.processName();
        m_generalAttachBtn->setText(QString("%1 %2 [%3]").arg(QString::fromUtf8(L.attachedTo)).arg(name.isEmpty() ? processName : name).arg(pid));
        m_generalAttachBtn->setEnabled(false);
        m_generalAttachBtn->setStyleSheet(
            "QPushButton { background-color: #2a2a3a; color: #555566; border: 1px solid #3a3a4a;"
            "border-radius: 8px; font-size: 12px; font-weight: 600; }");
    } else {
        DWORD pid = MemoryManager::getProcessIdByName(processName);
        if (pid != 0) {
            m_generalAttachBtn->setText(QString("%1 %2 [%3]").arg(QString::fromUtf8(L.attachTo)).arg(gameName).arg(pid));
            m_generalAttachBtn->setEnabled(true);
            m_generalAttachBtn->setStyleSheet(
                "QPushButton { background-color: #5865F2; color: white; border: none;"
                "border-radius: 8px; font-size: 12px; font-weight: 600;"
                "padding: 10px; }"
                "QPushButton:hover { background-color: #6B73FF; }"
                "QPushButton:disabled { background-color: #2a2a3a; color: #555566; }");
        } else {
            m_generalAttachBtn->setText(QString("%1 %2").arg(QString::fromUtf8(L.noProcessFound)).arg(gameName));
            m_generalAttachBtn->setEnabled(false);
            m_generalAttachBtn->setStyleSheet(
                "QPushButton { background-color: #3a1515; color: #ff4d4d; border: 1px solid #5a2020;"
                "border-radius: 8px; font-size: 12px; font-weight: 600; }");
        }
    }
}

// ── Detect Stale Patches (from CE sessions) ──

void MainWindow::detectStalePatches() {
    if (!m_mm.isAttached()) return;

    int staleCount = 0;
    int scanCount = 0;
    for (const CheatDef& cheat : m_cheats) {
        if (cheat.type != CheatType::TOGGLE_AOB_JMP && cheat.type != CheatType::TOGGLE_AOB_DB)
            continue;

        if (cheat.symbolName && cheat.module) {
            quint64 symAddr = m_mm.resolvePdbSymbol(cheat.module, cheat.symbolName);
            if (symAddr != 0) {
                quint64 addr = symAddr + cheat.symbolOffset;
                QByteArray currentBytes = m_mm.readBytes(addr, 2);
                QByteArray expectedBytes;
                QStringList parts = QString(cheat.enableBytes).split(' ', Qt::SkipEmptyParts);
                for (const QString& p : parts)
                    expectedBytes.append(static_cast<char>(p.toUInt(nullptr, 16)));
                if (!expectedBytes.isEmpty() && currentBytes.left(expectedBytes.size()) == expectedBytes)
                    staleCount++;
            }
            continue;
        }

        if (!cheat.aob || !cheat.module) continue;

        QByteArray pattern, mask;
        pattern = parseAobPattern(cheat.aob, mask);
        quint64 addr = m_mm.aobScanSingle(cheat.module, pattern, mask);

        if (addr == 0) {
            staleCount++;
        }

        scanCount++;
        if (scanCount % 3 == 0) {
            QCoreApplication::processEvents();
        }
    }
    if (staleCount > 0) {
        m_statusLabel->setText(QString("Warning: %1 stale patch(es) detected. Restart the game.").arg(staleCount));
    }
}

// ── Pre-scan all AOB patterns on attach for instant toggle lookups ──

void MainWindow::preScanAobs() {
    if (!m_mm.isAttached()) return;

    QList<QPair<QString, QPair<QByteArray, QByteArray>>> scans;
    for (const CheatDef& cheat : m_cheats) {
        if (cheat.aob && cheat.module) {
            QByteArray pattern, mask;
            pattern = parseAobPattern(cheat.aob, mask);
            scans.append({QString(cheat.module), {pattern, mask}});
        }
    }
    m_mm.preScanAllAobs(scans);

    for (const CheatDef& cheat : m_cheats) {
        if (cheat.symbolName && cheat.module) {
            m_mm.resolvePdbSymbol(cheat.module, cheat.symbolName);
        }
    }
}

// ── Cheat Entry Finder ──

const CheatDef* MainWindow::findCheatById(int id) {
    for (const CheatDef& c : m_cheats) {
        if (c.id == id) return &c;
    }
    return nullptr;
}

// ── Load Entries ──

void MainWindow::loadEntries(int onlyTab) {
    m_toggles.clear();
    m_actions.clear();
    m_inputs.clear();
    m_conditionCombo = nullptr;

    auto findLayout = [&](int index) -> QVBoxLayout* {
        auto* scroll = qobject_cast<QScrollArea*>(m_stack->widget(index));
        if (!scroll) return nullptr;
        auto* page = scroll->widget();
        if (!page) return nullptr;
        return qobject_cast<QVBoxLayout*>(page->layout());
    };

    auto clearLayout = [](QVBoxLayout* layout) {
        if (!layout) return;
        while (layout->count() > 1) {
            QLayoutItem* item = layout->takeAt(0);
            if (item) { if (item->widget()) delete item->widget(); delete item; }
        }
    };

    auto tabDefs = UILayout::getTabDefs();
    const int TAB_DISCORD = 0;

    // ── DISCORD ──
    {
        auto* layout = findLayout(TAB_DISCORD);
        if (layout) {
            clearLayout(layout);
            auto* card = new QWidget();
            card->setObjectName("cheatCard");
            auto* cl = new QVBoxLayout(card);
            cl->setContentsMargins(16, 16, 16, 16);
            cl->setSpacing(8);
            auto* title = new QLabel("Zelvex Official Discord");
            title->setStyleSheet("font-size: 15px; font-weight: bold; color: #FFFFFF;");
            auto* sub = new QLabel("Join the community for updates, support, and discussions.");
            sub->setStyleSheet("font-size: 11px; color: #888888;");
            auto* joinBtn = new QPushButton("JOIN DISCORD");
            joinBtn->setStyleSheet(
                "QPushButton { background-color: #5865F2; color: white; border: none;"
                "border-radius: 6px; padding: 10px; font-weight: bold; font-size: 12px; }"
                "QPushButton:hover { background-color: #6B73FF; }");
            connect(joinBtn, &QPushButton::clicked, this, []() {
                QDesktopServices::openUrl(QUrl("https://discord.gg/gp2agsHMpz"));
            });
            cl->addWidget(title);
            cl->addWidget(sub);
            cl->addSpacing(6);
            cl->addWidget(joinBtn);
            layout->insertWidget(0, card);
        }
    }

    // On initial load (onlyTab < 0), init flags and build only tab 1
    bool firstInit = (onlyTab < 0);
    if (firstInit) {
        m_tabLoaded.clear();
        m_tabLoaded.resize(tabDefs.size(), false);
        m_tabLoaded[0] = true;
        onlyTab = 1;
    }

    if (onlyTab > 0) {
        int tab = onlyTab;
        auto* layout = findLayout(tab);
        if (!layout) return;
        clearLayout(layout);

        int headerIdx = 0;
        QList<int> inputIds, toggleIds, comboIds, actionIds;

        for (int id : tabDefs[tab].cheatIds) {
            const CheatDef* c = findCheatById(id);
            if (!c) continue;
            switch (c->type) {
                case CheatType::INPUT_FLOAT:
                case CheatType::INPUT_INT:
                    inputIds.append(id); break;
                case CheatType::COMBO_INT:
                    comboIds.append(id); break;
                case CheatType::ACTION_WIN32:
                case CheatType::ACTION_AOB_DB:
                case CheatType::ACTION_AOB_JMP:
                    actionIds.append(id); break;
                default:
                    toggleIds.append(id); break;
            }
        }

        // Render combat tabs with interleaved sections
        if (tab == 6) { // Combat tab
            QList<int> autoClickToggles, spectatorToggles, offensiveToggles;
            QList<int> spectatorActions;
            for (int id : toggleIds) {
                const CheatDef* c = findCheatById(id);
                if (c && (c->id == 1337197721 || c->id == 1337197722))
                    autoClickToggles.append(id);
                else if (c && (c->id == 1337212286))
                    spectatorToggles.append(id);
                else
                    offensiveToggles.append(id);
            }
            for (int id : actionIds) {
                const CheatDef* c = findCheatById(id);
                if (c && (c->id == 1807635788))
                    spectatorActions.append(id);
                else
                    offensiveToggles.append(id);
            }
            // Auto Click section
            if (!autoClickToggles.isEmpty() && headerIdx < tabDefs[tab].sectionHeaders.size()) {
                layout->insertWidget(layout->count() - 1, createPageHeader(trSection(tabDefs[tab].sectionHeaders[headerIdx++])));
            }
            for (int id : autoClickToggles) {
                const CheatDef* c = findCheatById(id);
                if (c) layout->insertWidget(layout->count() - 1, createToggleRow(c, c->subtitle));
            }
            // Spectator section (toggle + action)
            bool hasSpecSection = !spectatorToggles.isEmpty() || !spectatorActions.isEmpty();
            if (hasSpecSection && headerIdx < tabDefs[tab].sectionHeaders.size()) {
                layout->insertWidget(layout->count() - 1, createPageHeader(trSection(tabDefs[tab].sectionHeaders[headerIdx++])));
            }
            for (int id : spectatorToggles) {
                const CheatDef* c = findCheatById(id);
                if (c) layout->insertWidget(layout->count() - 1, createToggleRow(c, c->subtitle));
            }
            for (int id : spectatorActions) {
                const CheatDef* c = findCheatById(id);
                if (c) layout->insertWidget(layout->count() - 1, createActionRow(c));
            }
            // Offensive section
            if (!offensiveToggles.isEmpty() && headerIdx < tabDefs[tab].sectionHeaders.size()) {
                layout->insertWidget(layout->count() - 1, createPageHeader(trSection(tabDefs[tab].sectionHeaders[headerIdx++])));
            }
            for (int id : offensiveToggles) {
                const CheatDef* c = findCheatById(id);
                if (!c) continue;
                if (isDisabledCheat(c->id))
                    layout->insertWidget(layout->count() - 1, createDisabledRow(c));
                else
                    layout->insertWidget(layout->count() - 1, createToggleRow(c, c->subtitle));
            }
        } else if (tab == 3) { // Teleports tab
            // Position inputs
            if (!inputIds.isEmpty() && headerIdx < tabDefs[tab].sectionHeaders.size()) {
                layout->insertWidget(layout->count() - 1, createPageHeader(trSection(tabDefs[tab].sectionHeaders[headerIdx++])));
            }
            for (int id : inputIds) {
                const CheatDef* c = findCheatById(id);
                if (c) layout->insertWidget(layout->count() - 1, createInputRow(c));
            }

            // Random Teleport toggle
            for (int id : toggleIds) {
                const CheatDef* c = findCheatById(id);
                if (c) layout->insertWidget(layout->count() - 1, createToggleRow(c, c->subtitle));
            }

            // Teleport section: saved positions manager
            if (headerIdx < tabDefs[tab].sectionHeaders.size()) {
                layout->insertWidget(layout->count() - 1, createPageHeader(trSection(tabDefs[tab].sectionHeaders[headerIdx++])));
            }

            // Save position UI
            auto* saveCard = new QWidget();
            saveCard->setObjectName("cheatCard");
            saveCard->setMinimumHeight(52);
            auto* saveLayout = new QHBoxLayout(saveCard);
            saveLayout->setContentsMargins(16, 10, 16, 10);
            saveLayout->setSpacing(8);

            m_tpNameInput = new QLineEdit();
            m_tpNameInput->setObjectName("valueInput");
            m_tpNameInput->setPlaceholderText(QString::fromUtf8(lang(m_currentLanguage).posPlaceholder));
            m_tpNameInput->setFixedWidth(160);
            saveLayout->addWidget(m_tpNameInput, 1);

            auto* saveBtn = new QPushButton(QString::fromUtf8(lang(m_currentLanguage).save));
            saveBtn->setObjectName("actionButton");
            saveBtn->setFixedWidth(60);
            connect(saveBtn, &QPushButton::clicked, this, &MainWindow::onSaveTeleportClicked);
            saveLayout->addWidget(saveBtn);

            layout->insertWidget(layout->count() - 1, saveCard);

            // Saved positions list
            m_tpListWidget = new QWidget();
            m_tpListLayout = new QVBoxLayout(m_tpListWidget);
            m_tpListLayout->setContentsMargins(0, 0, 0, 0);
            m_tpListLayout->setSpacing(4);
            layout->insertWidget(layout->count() - 1, m_tpListWidget);

            loadSavedTeleports();
        } else if (tab == 7) { // Vision tab
            if (!toggleIds.isEmpty() && headerIdx < tabDefs[tab].sectionHeaders.size()) {
                layout->insertWidget(layout->count() - 1, createPageHeader(trSection(tabDefs[tab].sectionHeaders[headerIdx++])));
            }
            for (int id : toggleIds) {
                const CheatDef* c = findCheatById(id);
                if (c) layout->insertWidget(layout->count() - 1, createToggleRow(c, c->subtitle));
            }
            m_itemsTabLoaded = false;
        } else if (tab == 8) { // Items tab
            loadItemsTab();
            m_tabLoaded[tab] = true;
            return;
        } else {
            // General tab attach button (top of General tab)
            if (tab == 1) {
                // Language selector
                auto* langCard = new QWidget();
                langCard->setObjectName("cheatCard");
                langCard->setMinimumHeight(52);
                auto* langLayout = new QHBoxLayout(langCard);
                langLayout->setContentsMargins(16, 10, 16, 10);
                langLayout->setSpacing(6);

                auto* langLabel = new QLabel(QString::fromUtf8(trUI("lang_label")));
                langLabel->setStyleSheet("font-size: 12px; font-weight: 700; color: #e8e8f0; background: transparent; border: none;");
                langLayout->addWidget(langLabel);
                langLayout->addStretch();

                Language allLangs[] = {Language::English, Language::Italiano, Language::Chinese, Language::Espanol, Language::Russian, Language::Turkish, Language::Vietnamese};
                for (int i = 0; i < 7; i++) {
                    auto* btn = new QPushButton(languageName(allLangs[i]));
                    btn->setObjectName("langBtn");
                    btn->setCheckable(true);
                    btn->setChecked(allLangs[i] == m_currentLanguage);
                    btn->setFixedHeight(30);
                    btn->setProperty("lang", static_cast<int>(allLangs[i]));
                    connect(btn, &QPushButton::clicked, this, [this, btn]() {
                        setLanguage(static_cast<Language>(btn->property("lang").toInt()));
                    });
                    m_langButtons[i] = btn;
                    langLayout->addWidget(btn);
                }
                layout->insertWidget(layout->count() - 1, langCard);

                m_generalAttachBtn = new QPushButton();
                m_generalAttachBtn->setFixedHeight(42);
                m_generalAttachBtn->setCursor(Qt::PointingHandCursor);
                connect(m_generalAttachBtn, &QPushButton::clicked, this, &MainWindow::onAttachClicked);
                layout->insertWidget(layout->count() - 1, m_generalAttachBtn);
                layout->insertSpacing(layout->count() - 1, 8);
                updateGeneralAttachBtn();
            }

            // Default rendering for other tabs
            if (!toggleIds.isEmpty() && headerIdx < tabDefs[tab].sectionHeaders.size()) {
                layout->insertWidget(layout->count() - 1, createPageHeader(trSection(tabDefs[tab].sectionHeaders[headerIdx++])));
            }
            for (int id : toggleIds) {
                const CheatDef* c = findCheatById(id);
                if (!c) continue;
                if (isDisabledCheat(c->id)) {
                    layout->insertWidget(layout->count() - 1, createDisabledRow(c));
                } else {
                    layout->insertWidget(layout->count() - 1, createToggleRow(c, c->subtitle));
                    if (c->id == 999001) {
                        auto* warn = new QLabel(QString("⚠ %1").arg(QString::fromUtf8(trUI("terrain_warn"))));
                        warn->setStyleSheet("font-size: 11px; color: #5B8CFF; font-weight: 600; padding: 4px 16px 8px 16px; background: transparent; border: none;");
                        layout->insertWidget(layout->count() - 1, warn);
                    }
                }
            }

            if (!actionIds.isEmpty() && headerIdx < tabDefs[tab].sectionHeaders.size()) {
                layout->insertWidget(layout->count() - 1, createPageHeader(trSection(tabDefs[tab].sectionHeaders[headerIdx++])));
            }
            for (int id : actionIds) {
                const CheatDef* c = findCheatById(id);
                if (c) layout->insertWidget(layout->count() - 1, createActionRow(c));
            }

            if (!inputIds.isEmpty() && headerIdx < tabDefs[tab].sectionHeaders.size()) {
                layout->insertWidget(layout->count() - 1, createPageHeader(trSection(tabDefs[tab].sectionHeaders[headerIdx++])));
            }
            for (int id : inputIds) {
                const CheatDef* c = findCheatById(id);
                if (c) layout->insertWidget(layout->count() - 1, createInputRow(c));
            }

            for (int id : comboIds) {
                const CheatDef* c = findCheatById(id);
                if (!c) continue;
                if (c->type == CheatType::COMBO_INT && c->comboItems) {
                    if (headerIdx < tabDefs[tab].sectionHeaders.size()) {
                layout->insertWidget(layout->count() - 1, createPageHeader(trSection(tabDefs[tab].sectionHeaders[headerIdx++])));
                    }
                    m_conditionCombo = new QComboBox();
                    m_conditionCombo->setObjectName("toolCombo");
                    QStringList items = QString(c->comboItems).split(',', Qt::SkipEmptyParts);
                    for (const QString& item : items) {
                        int colonIdx = item.indexOf(':');
                        if (colonIdx >= 0)
                            m_conditionCombo->addItem(item.mid(colonIdx + 1).trimmed(), item.left(colonIdx).trimmed());
                        else
                            m_conditionCombo->addItem(item.trimmed());
                    }
                    const CheatDef* comboCheat = c;
                    connect(m_conditionCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this, comboCheat](int) {
                        if (!m_mm.isAttached()) return;
                        quint64 base = m_mm.parseAddress(comboCheat->address);
                        if (base == 0) return;
                        QList<qint64> offsets = parseCheatOffsets(comboCheat->offsetStr);
                        quint64 addr = m_mm.resolvePointer(base, offsets);
                        if (addr == 0) return;
                        QString valStr = m_conditionCombo->currentData().toString();
                        m_mm.writeUInt(addr, valStr.toUInt());
                    });
                    layout->insertWidget(layout->count() - 1, createComboRow("Player Condition Mode", m_conditionCombo));
                }
            }
        }
        m_tabLoaded[tab] = true;
    }

    if (firstInit)
        switchTab(0);
}

// ── Tab Management ──

void MainWindow::switchTab(int index) {
    if (index < 0 || index >= m_tabIcons.size()) return;

    auto tabDefs = UILayout::getTabDefs();

    for (int i = 0; i < m_tabIcons.size(); i++) {
        bool active = (i == index);
        auto* iconLabel = m_tabIcons[i];
        if (active) {
            iconLabel->setStyleSheet(
                "font-size: 13px; font-weight: 700; color: #ffffff;"
                "border-radius: 8px; background-color: rgba(91,140,255,0.2);");
        } else {
            iconLabel->setStyleSheet(
                "font-size: 13px; font-weight: 700; color: #3a3a4a;"
                "border-radius: 8px; background-color: transparent;");
        }
    }

    m_stack->setCurrentIndex(index);
    m_activeTab = index;

    // Lazy-load tab on first visit — always reload to keep m_toggles in sync
    if (index > 0)
        loadEntries(index);
}

void MainWindow::onTabClicked() {
    auto* btn = qobject_cast<QPushButton*>(sender());
    if (!btn) return;
    switchTab(btn->property("tabIndex").toInt());
}

// ── Sidebar Toggle ──

void MainWindow::toggleSidebar() {
    if (m_sidebarAnim) {
        m_sidebarAnim->stop();
        delete m_sidebarAnim;
        m_sidebarAnim = nullptr;
    }

    m_sidebarCollapsed = !m_sidebarCollapsed;
    int newWidth = m_sidebarCollapsed ? SIDEBAR_COLLAPSED : SIDEBAR_EXPANDED;

    m_sidebarAnim = new QParallelAnimationGroup(this);
    connect(m_sidebarAnim, &QParallelAnimationGroup::finished, this, [this]() {
        if (m_sidebarAnim) {
            m_sidebarAnim->deleteLater();
            m_sidebarAnim = nullptr;
        }
    });

    auto* animMax = new QPropertyAnimation(m_sidebar, "maximumWidth");
    animMax->setDuration(200);
    animMax->setEasingCurve(QEasingCurve::InOutCubic);
    animMax->setStartValue(m_sidebar->maximumWidth());
    animMax->setEndValue(newWidth);

    auto* animMin = new QPropertyAnimation(m_sidebar, "minimumWidth");
    animMin->setDuration(200);
    animMin->setEasingCurve(QEasingCurve::InOutCubic);
    animMin->setStartValue(m_sidebar->minimumWidth());
    animMin->setEndValue(newWidth);

    m_sidebarAnim->addAnimation(animMax);
    m_sidebarAnim->addAnimation(animMin);
    m_sidebarAnim->start();

    m_sidebarToggleBtn->setText("\xe2\x96\xb1");

    bool showText = !m_sidebarCollapsed;
    for (auto* iconLabel : m_tabIcons) {
        if (auto* textLabel = iconLabel->parentWidget()->findChild<QLabel*>("tabText")) {
            textLabel->setVisible(showText);
        }
    }
    m_sidebarHeader->setVisible(showText);
    m_sidebarSub->setVisible(showText);
    m_statusDot->setVisible(showText);
    m_statusLabel->setVisible(showText);
    m_attachBtn->setVisible(showText);
}

// ── Loading Screen Stages ──

void MainWindow::initLoadingStages() {
    if (!m_loadingScreen) return;

    m_loadingScreen->setStatus("Building interface...");
    m_loadingScreen->setProgress(10);

    QTimer::singleShot(100, this, [this]() {
        loadEntries();
        m_loadingScreen->setProgress(40);
        m_loadingScreen->setStatus("Scanning...");

        QTimer::singleShot(100, this, [this]() {
            bool gameRunning = MemoryManager::isProcessRunning("MiniGameApp.exe");
            if (gameRunning) {
                detectStalePatches();
                preScanAobs();
                m_loadingScreen->setProgress(70);
                m_loadingScreen->setStatus("Attaching...");

                QTimer::singleShot(100, this, [this]() {
                    onAttachClicked(true);
                    m_healthTimer->start();
                    m_loadingScreen->setProgress(100);
                    m_loadingScreen->setStatus("Ready!");

                    QTimer::singleShot(200, this, [this]() {
                        m_loadingScreen->close();
                        delete m_loadingScreen;
                        m_loadingScreen = nullptr;
                    });
                });
            } else {
                m_healthTimer->start();
                m_loadingScreen->setProgress(100);
                m_loadingScreen->setStatus("Ready!");

                QTimer::singleShot(200, this, [this]() {
                    m_loadingScreen->close();
                    delete m_loadingScreen;
                    m_loadingScreen = nullptr;
                });
            }
        });
    });
}

// ── Attach/Detach ──

void MainWindow::onAttachClicked(bool isStartup) {
    if (m_mm.isAttached()) {
        m_refreshTimer->stop();
        stopRandomTeleport();
        for (auto it = m_injections.begin(); it != m_injections.end(); ++it) {
            if (it->remoteThread) { TerminateThread(it->remoteThread, 0); CloseHandle(it->remoteThread); it->remoteThread = nullptr; }
        }
        Sleep(100);
        m_mm.restoreAllPatches();
        m_injections.clear();
        m_mm.detach();
        m_gameWindow = nullptr;
        m_resolvedAddrCache.clear();
        m_resolveFailCount.clear();
        const auto& L = lang(m_currentLanguage);
        m_attachBtn->setText(QString::fromUtf8(L.attachBtn));
        m_statusLabel->setText(QString::fromUtf8(L.sidebarOffline));
        m_statusLabel->setProperty("attached", false);
        m_statusLabel->style()->unpolish(m_statusLabel);
        m_statusLabel->style()->polish(m_statusLabel);
        m_statusDot->setStyleSheet("background-color: #ff4d4d; border-radius: 4px; border: none;");
        m_statusLabel->setVisible(true);
        m_statusDot->setVisible(true);
        updateGeneralAttachBtn();
        for (const ToggleItem& ti : m_toggles) {
            if (ti.pill) ti.pill->setChecked(false);
        }
        return;
    }

    if (!m_mm.attach("MiniGameApp.exe")) {
        const auto& L = lang(m_currentLanguage);
        m_statusLabel->setText(QString::fromUtf8(L.gameNotFound));
        m_statusLabel->setVisible(true);
        m_statusDot->setVisible(true);
        m_statusDot->setStyleSheet("background-color: #ff4d4d; border-radius: 4px; border: none;");
        return;
    }

    DWORD exitCode = 0;
    if (!GetExitCodeProcess(m_mm.handle(), &exitCode) || exitCode != STILL_ACTIVE) {
        m_mm.detach();
        const auto& L = lang(m_currentLanguage);
        m_statusLabel->setText(QString::fromUtf8(L.invalidHandle));
        m_statusLabel->setVisible(true);
        m_statusDot->setVisible(true);
        m_statusDot->setStyleSheet("background-color: #ff4d4d; border-radius: 4px; border: none;");
        return;
    }

    m_gameWindow = m_mm.findMainWindow(m_mm.processId());
    const auto& L = lang(m_currentLanguage);
    m_attachBtn->setText(QString("%1 [%2]").arg(QString::fromUtf8(L.detachBtn)).arg(m_mm.processId()));
    m_statusLabel->setText(QString("PID: %1").arg(m_mm.processId()));
    m_statusLabel->setProperty("attached", true);
    m_statusLabel->style()->unpolish(m_statusLabel);
    m_statusLabel->style()->polish(m_statusLabel);
    m_statusDot->setStyleSheet("background-color: #4ade80; border-radius: 4px; border: none;");
    m_statusLabel->setVisible(true);
    m_statusDot->setVisible(true);
    updateGeneralAttachBtn();
    m_refreshTimer->start();

    if (!isStartup) {
        // Defer heavy scanning when user clicks Attach manually
        QTimer::singleShot(0, this, [this]() {
            detectStalePatches();
            preScanAobs();
        });
    }
}

// ── Value Refresh Timer ──

void MainWindow::refreshTimer() {
    if (!m_mm.isAttached()) return;

    for (const InputItem& item : m_inputs) {
        if (!item.cheat || !item.input) continue;
        if (item.input->hasFocus()) continue;
        if (!item.cheat->address) continue;

        int cheatId = item.cheat->id;

        // Skip entries that failed to resolve 5+ times in a row
        if (m_resolveFailCount.value(cheatId, 0) >= 5) continue;

        quint64 addr = 0;
        if (m_resolvedAddrCache.contains(cheatId)) {
            addr = m_resolvedAddrCache[cheatId];
        } else {
            quint64 base = m_mm.parseAddress(item.cheat->address);
            if (base == 0) { m_resolveFailCount[cheatId]++; continue; }
            QList<qint64> offsets = parseCheatOffsets(item.cheat->offsetStr);
            addr = m_mm.resolvePointer(base, offsets);
            if (addr == 0) { m_resolveFailCount[cheatId]++; continue; }
            m_resolvedAddrCache[cheatId] = addr;
        }

        m_resolveFailCount[cheatId] = 0;

        QString vt = item.cheat->valueType;
        QString newText;
        if (vt == "Float") {
            float val = m_mm.readFloat(addr);
            newText = QString::number(val, 'f', 2);
        } else if (vt == "Double") {
            double val = m_mm.readDouble(addr);
            newText = QString::number(val, 'f', 4);
        } else if (vt == "4 Bytes") {
            newText = QString::number(m_mm.readUInt(addr));
        } else if (vt == "2 Bytes") {
            newText = QString::number(static_cast<quint16>(m_mm.readShort(addr)));
        } else if (vt == "1 Byte") {
            newText = QString::number(m_mm.readByte(addr));
        }
        if (!newText.isEmpty() && item.input->text() != newText) {
            item.input->setText(newText);
        }
    }

    // Re-apply game-overwritten patches every tick
    for (auto it = m_injections.begin(); it != m_injections.end(); ++it) {
        if (it->patchAddress == 0 || it->expectedBytes.isEmpty()) continue;
        QByteArray current = m_mm.readBytes(it->patchAddress, it->expectedBytes.size());
        if (current.size() == it->expectedBytes.size() && current != it->expectedBytes) {
            m_mm.writeBytes(it->patchAddress, it->expectedBytes);
        }
    }
}

// ── Write Pointer Value ──

bool MainWindow::writePointerValue(const CheatDef& cheat, const QString& valueStr) {
    if (!m_mm.isAttached() || !cheat.address) return false;
    quint64 base = m_mm.parseAddress(cheat.address);
    if (base == 0) return false;
    QList<qint64> offsets = parseCheatOffsets(cheat.offsetStr);
    quint64 addr = m_mm.resolvePointer(base, offsets);
    if (addr == 0) return false;

    bool ok;
    QString vt = cheat.valueType;
    if (vt == "Float") {
        float val = valueStr.toFloat(&ok);
        if (ok) return m_mm.writeFloat(addr, val);
    } else if (vt == "Double") {
        double val = valueStr.toDouble(&ok);
        if (ok) return m_mm.writeDouble(addr, val);
    } else if (vt == "4 Bytes") {
        quint32 val = valueStr.toUInt(&ok);
        if (ok) return m_mm.writeUInt(addr, val);
    } else if (vt == "2 Bytes") {
        quint16 val = valueStr.toUShort(&ok);
        if (ok) return m_mm.writeShort(addr, val);
    } else if (vt == "1 Byte") {
        quint8 val = static_cast<quint8>(valueStr.toUShort(&ok));
        if (ok) return m_mm.writeByte(addr, val);
    }
    return false;
}

// ── AOB Parsing ──

QByteArray MainWindow::parseAobPattern(const QString& patternStr, QByteArray& mask) const {
    QByteArray pattern;
    mask.clear();
    QStringList parts = patternStr.trimmed().split(' ', Qt::SkipEmptyParts);
    for (const QString& p : parts) {
        if (p == "?" || p == "??") {
            pattern.append('\x00');
            mask.append('\x00');
        } else {
            pattern.append(static_cast<char>(p.toUInt(nullptr, 16)));
            mask.append('\xff');
        }
    }
    return pattern;
}

// ── Script Routing ──

void MainWindow::applyCheat(const CheatDef& cheat) {
    if (!m_mm.isAttached()) return;
    if (isDisabledCheat(cheat.id)) return;

    switch (cheat.type) {
        case CheatType::TOGGLE_AOB_DB:
            applyAobDbPatch(cheat);
            break;
        case CheatType::TOGGLE_AOB_JMP:
            applyAobJmpInject(cheat);
            break;
        case CheatType::TOGGLE_THREAD:
            applyTerrainEditor(cheat);
            break;
        case CheatType::TOGGLE_RANDOM_TP:
            startRandomTeleport();
            break;
        case CheatType::ACTION_WIN32:
            applyReadme();
            break;
        case CheatType::ACTION_AOB_DB:
            applyAobDbAction(cheat);
            break;
        case CheatType::ACTION_AOB_JMP:
            applyAobJmpAction(cheat);
            break;
        case CheatType::ACTION_GIVE_ITEM:
            applyGiveItem();
            break;
        default:
            break;
    }
}

void MainWindow::restoreCheat(const CheatDef& cheat) {
    if (!m_mm.isAttached()) return;

    if (cheat.type == CheatType::TOGGLE_RANDOM_TP) {
        stopRandomTeleport();
        return;
    }

    auto it = m_injections.find(cheat.id);
    if (it == m_injections.end()) return;

    InjectionRecord rec = it.value();

    if (rec.remoteThread) {
        if (cheat.type == CheatType::TOGGLE_THREAD) {
            TerminateThread(rec.remoteThread, 0);
            Sleep(100);
        } else {
            WaitForSingleObject(rec.remoteThread, 2000);
        }
        CloseHandle(rec.remoteThread);
    }

    if (rec.remoteCodeAddress)
        m_mm.freeRemote(rec.remoteCodeAddress);
    if (rec.remoteDataAddress)
        m_mm.freeRemote(rec.remoteDataAddress);
    if (rec.remoteCmdAddress)
        m_mm.freeRemote(rec.remoteCmdAddress);

    if (rec.patchAddress && rec.patchSize > 0)
        m_mm.restorePatch(rec.patchAddress);

    m_injections.erase(it);
    m_statusLabel->setText(QString("%1 disabled").arg(cheat.name));
    m_statusLabel->setVisible(true);
    m_statusDot->setVisible(true);
}

// ── AOB + DB Patch ──

void MainWindow::applyAobDbPatch(const CheatDef& cheat) {
    quint64 patchAddr = 0;

    if (cheat.symbolName && cheat.module) {
        quint64 symAddr = m_mm.resolvePdbSymbol(cheat.module, cheat.symbolName);
        if (symAddr == 0) {
            m_statusLabel->setText(QString("Symbol not found: %1").arg(cheat.symbolName));
            return;
        }
        patchAddr = symAddr + cheat.symbolOffset;
    } else if (cheat.aob && cheat.module) {
        QByteArray pattern, mask;
        pattern = parseAobPattern(cheat.aob, mask);
        quint64 foundAddr = m_mm.aobScanSingle(cheat.module, pattern, mask);
        if (foundAddr == 0) {
            m_statusLabel->setText(QString("AOB scan failed: %1").arg(cheat.name));
            return;
        }
        patchAddr = foundAddr + cheat.patchOffset;
    } else {
        m_statusLabel->setText(QString("No AOB or symbol for: %1").arg(cheat.name));
        return;
    }

    QByteArray patchBytes;
    QStringList bytes = QString(cheat.enableBytes).split(' ', Qt::SkipEmptyParts);
    for (const QString& b : bytes)
        patchBytes.append(static_cast<char>(b.toUInt(nullptr, 16)));

    if (m_mm.backupAndPatch(patchAddr, patchBytes)) {
        InjectionRecord rec;
        rec.patchAddress = patchAddr;
        rec.patchSize = patchBytes.size();
        rec.originalBytes = m_mm.readBytes(patchAddr, patchBytes.size());
        rec.expectedBytes = patchBytes;
        m_injections[cheat.id] = rec;
        m_statusLabel->setText(QString("%1 enabled").arg(cheat.name));
    } else {
        m_statusLabel->setText(QString("Patch failed: %1").arg(cheat.name));
    }
}

// ── AOB + DB Action (one-shot) ──

void MainWindow::applyAobDbAction(const CheatDef& cheat) {
    QByteArray pattern, mask;
    pattern = parseAobPattern(cheat.aob, mask);

    quint64 foundAddr = m_mm.aobScanSingle(cheat.module, pattern, mask);
    if (foundAddr == 0) {
        m_statusLabel->setText(QString("AOB scan failed: %1").arg(cheat.name));
        m_statusLabel->setVisible(true);
        m_statusDot->setVisible(true);
        return;
    }

    QByteArray patchBytes;
    QStringList bytes = QString(cheat.enableBytes).split(' ', Qt::SkipEmptyParts);
    for (const QString& b : bytes)
        patchBytes.append(static_cast<char>(b.toUInt(nullptr, 16)));

    quint64 patchAddr = foundAddr + cheat.patchOffset;

    if (m_mm.writeBytes(patchAddr, patchBytes)) {
        m_statusLabel->setText(QString("%1 applied").arg(cheat.name));
    } else {
        m_statusLabel->setText(QString("Patch failed: %1").arg(cheat.name));
    }
    m_statusLabel->setVisible(true);
    m_statusDot->setVisible(true);
}

// ── AOB + JMP Action (one-shot) ──

void MainWindow::applyAobJmpAction(const CheatDef& cheat) {
    QByteArray pattern, mask;
    pattern = parseAobPattern(cheat.aob, mask);

    quint64 injectAddr = m_mm.aobScanSingle(cheat.module, pattern, mask);
    if (injectAddr == 0) {
        m_statusLabel->setText(QString("AOB scan failed: %1").arg(cheat.name));
        m_statusLabel->setVisible(true);
        m_statusDot->setVisible(true);
        return;
    }

    quint64 patchAddr = injectAddr + cheat.patchOffset;
    int nopCount = cheat.nopCount;
    int patchSize = 5 + nopCount;
    quint64 returnAddr = patchAddr + patchSize;

    quint64 globalAllocAddr = 0;
    QMap<QString, quint64> globalSymbols;
    if (cheat.globalAllocName && cheat.globalAllocSize > 0) {
        globalAllocAddr = m_mm.allocateRemote(cheat.globalAllocSize);
        if (globalAllocAddr == 0) { m_statusLabel->setText("Remote alloc failed"); return; }
        m_mm.writeBytes(globalAllocAddr, QByteArray(cheat.globalAllocSize, 0));
        globalSymbols[cheat.globalAllocName] = globalAllocAddr;
    }

    quint64 remoteAddr = m_mm.allocateRemote(0x1000);
    if (remoteAddr == 0) {
        m_statusLabel->setText("Could not allocate remote memory");
        if (globalAllocAddr) m_mm.freeRemote(globalAllocAddr);
        m_statusLabel->setVisible(true);
        m_statusDot->setVisible(true);
        return;
    }

    QByteArray shellcode = buildShellcode(cheat.newmemAsm, remoteAddr, returnAddr, globalAllocAddr, globalSymbols);
    if (shellcode.isEmpty()) {
        m_statusLabel->setText("Shellcode assembly failed");
        m_mm.freeRemote(remoteAddr);
        if (globalAllocAddr) m_mm.freeRemote(globalAllocAddr);
        m_statusLabel->setVisible(true);
        m_statusDot->setVisible(true);
        return;
    }

    m_mm.writeBytes(remoteAddr, shellcode);

    qint32 jmpOffset = static_cast<qint32>(remoteAddr) - static_cast<qint32>(patchAddr + 5);
    QByteArray jmpPatch;
    jmpPatch.append('\xE9');
    jmpPatch.append(reinterpret_cast<const char*>(&jmpOffset), 4);
    for (int i = 0; i < nopCount; i++) jmpPatch.append('\x90');

    if (m_mm.backupAndPatch(patchAddr, jmpPatch)) {
        m_statusLabel->setText(QString("%1 applied").arg(cheat.name));
    } else {
        m_statusLabel->setText("Patch injection failed");
    }
    m_statusLabel->setVisible(true);
    m_statusDot->setVisible(true);
}

// ── AOB + JMP Injection ──

void MainWindow::applyAobJmpInject(const CheatDef& cheat) {
    QByteArray pattern, mask;
    pattern = parseAobPattern(cheat.aob, mask);

    quint64 injectAddr = m_mm.aobScanSingle(cheat.module, pattern, mask);
    if (injectAddr == 0) {
        m_statusLabel->setText(QString("AOB scan failed: %1").arg(cheat.name));
        return;
    }

    quint64 patchAddr = injectAddr + cheat.patchOffset;
    int nopCount = cheat.nopCount;
    int patchSize = 5 + nopCount;
    quint64 returnAddr = patchAddr + patchSize;

    quint64 globalAllocAddr = 0;
    QMap<QString, quint64> globalSymbols;
    if (cheat.globalAllocName && cheat.globalAllocSize > 0) {
        globalAllocAddr = m_mm.allocateRemote(cheat.globalAllocSize);
        if (globalAllocAddr == 0) { m_statusLabel->setText("Remote alloc failed"); return; }
        m_mm.writeBytes(globalAllocAddr, QByteArray(cheat.globalAllocSize, 0));
        globalSymbols[cheat.globalAllocName] = globalAllocAddr;
    }

    quint64 remoteAddr = m_mm.allocateRemote(0x1000);
    if (remoteAddr == 0) {
        m_statusLabel->setText("Could not allocate remote memory");
        if (globalAllocAddr) m_mm.freeRemote(globalAllocAddr);
        return;
    }

    QByteArray shellcode = buildShellcode(cheat.newmemAsm, remoteAddr, returnAddr, globalAllocAddr, globalSymbols);
    if (shellcode.isEmpty()) {
        m_statusLabel->setText("Shellcode assembly failed");
        m_mm.freeRemote(remoteAddr);
        if (globalAllocAddr) m_mm.freeRemote(globalAllocAddr);
        return;
    }

    m_mm.writeBytes(remoteAddr, shellcode);

    qint32 jmpOffset = static_cast<qint32>(remoteAddr) - static_cast<qint32>(patchAddr + 5);
    QByteArray jmpPatch;
    jmpPatch.append('\xE9');
    jmpPatch.append(reinterpret_cast<const char*>(&jmpOffset), 4);
    for (int i = 0; i < nopCount; i++) jmpPatch.append('\x90');

    if (m_mm.backupAndPatch(patchAddr, jmpPatch)) {
        InjectionRecord rec;
        rec.patchAddress = patchAddr;
        rec.remoteCodeAddress = remoteAddr;
        rec.remoteCodeSize = 0x1000;
        rec.patchSize = patchSize;
        rec.originalBytes = m_mm.readBytes(patchAddr, patchSize);
        rec.expectedBytes = jmpPatch;
        m_injections[cheat.id] = rec;
        m_statusLabel->setText(QString("%1 enabled").arg(cheat.name));
    } else {
        m_statusLabel->setText("Patch injection failed");
        m_mm.freeRemote(remoteAddr);
        if (globalAllocAddr) m_mm.freeRemote(globalAllocAddr);
    }
}

// ── Terrain Editor (Thread Inject) ──

void MainWindow::applyTerrainEditor(const CheatDef& cheat) {
    // 1. Apply AOB patch if specified
    quint64 patchAddr = 0;
    QByteArray patchBytes;
    if (cheat.aob) {
        QByteArray aobPattern, aobMask;
        aobPattern = parseAobPattern(cheat.aob, aobMask);
        quint64 aobAddr = m_mm.aobScanSingle(cheat.module, aobPattern, aobMask);
        if (aobAddr == 0) {
            m_statusLabel->setText(QString("AOB scan failed: %1").arg(cheat.name));
            return;
        }

        patchAddr = aobAddr + cheat.patchOffset;
        patchBytes.append('\x89');
        patchBytes.append('\x81');
        patchBytes.append('\x88');
        patchBytes.append('\x00');
        patchBytes.append('\x00');
        patchBytes.append('\x00');

        if (!m_mm.backupAndPatch(patchAddr, patchBytes)) {
            m_statusLabel->setText("AOB patch failed");
            return;
        }
    }

    // 2. Read role_id from memory
    quint32 roleId = 0;
    if (cheat.roleIdAddress) {
        quint64 baseAddr = m_mm.parseAddress(cheat.roleIdAddress);
        if (baseAddr != 0) {
            if (cheat.roleIdOffset2 != 0) {
                quint32 ptr = m_mm.readUInt(baseAddr + cheat.roleIdOffset1);
                if (ptr != 0) {
                    roleId = m_mm.readUInt(ptr + cheat.roleIdOffset2);
                }
            } else {
                roleId = m_mm.readUInt(baseAddr + cheat.roleIdOffset1);
            }
        }
    }

    if (roleId == 0) {
        m_statusLabel->setText("Role ID not found");
        m_statusLabel->setVisible(true);
        m_statusDot->setVisible(true);
        if (patchAddr) m_mm.restorePatch(patchAddr);
        return;
    }

    // 3. Build JSON string (differs per cheat)
    int itemId = (cheat.id == 1807617779) ? 11311 : 10500;
    int itemNum = (cheat.id == 1807617779) ? 999 : 1;
    QString jsonStr = QString("{\"role_id\":%1,\"itemid\":%2,\"itemnum\":%3}")
        .arg(roleId).arg(itemId).arg(itemNum);
    QByteArray jsonBytes = jsonStr.toUtf8();
    jsonBytes.append('\0');
    while (jsonBytes.size() < 256) jsonBytes.append('\0');

    // 4. Command name string
    QByteArray cmdBytes = QByteArray("DEVELOPERSTORE_EXTRASTOREITEM_TOHOST");
    cmdBytes.append('\0');
    while (cmdBytes.size() < 256) cmdBytes.append('\0');

    // 5. Allocate remote buffers
    quint64 codeAddr = m_mm.allocateRemote(0x1000);
    if (codeAddr == 0) {
        m_statusLabel->setText("Remote alloc failed (code)");
        m_mm.restorePatch(patchAddr);
        m_statusLabel->setVisible(true);
        m_statusDot->setVisible(true);
        return;
    }

    quint64 jsonAddr = m_mm.allocateRemote(256);
    if (jsonAddr == 0) {
        m_statusLabel->setText("Remote alloc failed (json)");
        m_mm.freeRemote(codeAddr);
        m_mm.restorePatch(patchAddr);
        m_statusLabel->setVisible(true);
        m_statusDot->setVisible(true);
        return;
    }

    quint64 cmdAddr = m_mm.allocateRemote(256);
    if (cmdAddr == 0) {
        m_statusLabel->setText("Remote alloc failed (cmd)");
        m_mm.freeRemote(codeAddr);
        m_mm.freeRemote(jsonAddr);
        m_mm.restorePatch(patchAddr);
        m_statusLabel->setVisible(true);
        m_statusDot->setVisible(true);
        return;
    }

    // 6. Write strings to remote buffers
    m_mm.writeBytes(jsonAddr, jsonBytes);
    m_mm.writeBytes(cmdAddr, cmdBytes);

    // 7. Pre-resolve critical symbols
    quint64 sendToHostAddr = m_mm.resolvePdbSymbol("libSandboxEngine.dll", "SandBoxManager::sendToHost");
    if (sendToHostAddr == 0) sendToHostAddr = m_mm.resolveExport("libSandboxEngine.dll", "sendToHost");
    if (sendToHostAddr == 0) {
        m_statusLabel->setText("sendToHost not found");
        m_mm.freeRemote(codeAddr); m_mm.freeRemote(jsonAddr); m_mm.freeRemote(cmdAddr);
        m_mm.restorePatch(patchAddr);
        m_statusLabel->setVisible(true); m_statusDot->setVisible(true);
        return;
    }

    quint64 sleepAddr = m_mm.resolveExport("kernel32.dll", "Sleep");

    // 8. Assemble thread shellcode
    QMap<QString, quint64> globalSymbols;
    globalSymbols["XY"] = codeAddr;
    globalSymbols["string"] = jsonAddr;
    globalSymbols["string1"] = cmdAddr;
    globalSymbols["libSandboxEngine.SandBoxManager::sendToHost"] = sendToHostAddr;
    if (sleepAddr != 0) globalSymbols["kernel32.sleep"] = sleepAddr;

    QByteArray threadShellcode = buildShellcode(cheat.threadAsm, codeAddr, 0, 0, globalSymbols);
    if (threadShellcode.isEmpty()) {
        m_statusLabel->setText("Thread shellcode assembly failed");
        m_mm.freeRemote(codeAddr);
        m_mm.freeRemote(jsonAddr);
        m_mm.freeRemote(cmdAddr);
        m_mm.restorePatch(patchAddr);
        m_statusLabel->setVisible(true);
        m_statusDot->setVisible(true);
        return;
    }

    m_mm.writeBytes(codeAddr, threadShellcode);

    // 8. Create remote thread
    HANDLE hThread = CreateRemoteThread(m_mm.handle(), nullptr, 0,
        reinterpret_cast<LPTHREAD_START_ROUTINE>(codeAddr), nullptr, 0, nullptr);

    if (!hThread) {
        m_statusLabel->setText("CreateRemoteThread failed");
        m_mm.freeRemote(codeAddr);
        m_mm.freeRemote(jsonAddr);
        m_mm.freeRemote(cmdAddr);
        m_mm.restorePatch(patchAddr);
        m_statusLabel->setVisible(true);
        m_statusDot->setVisible(true);
        return;
    }

    // 9. Record everything
    InjectionRecord rec;
    rec.patchAddress = patchAddr;
    rec.patchSize = patchBytes.size();
    rec.originalBytes = m_mm.readBytes(patchAddr, patchBytes.size());
    rec.remoteCodeAddress = codeAddr;
    rec.remoteCodeSize = 0x1000;
    rec.remoteThread = hThread;
    rec.remoteDataAddress = jsonAddr;
    rec.remoteCmdAddress = cmdAddr;
    m_injections[cheat.id] = rec;

    m_statusLabel->setText(QString("%1 enabled").arg(cheat.name));
    m_statusLabel->setVisible(true);
    m_statusDot->setVisible(true);
}

// ── Always On Top ──

void MainWindow::applyReadme() {
    QFile file(":/README.md");
    QString content;
    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        content = QString::fromUtf8(file.readAll());
    } else {
        content = "Zelvex v1.0\nDeveloped by nyxdev_\n\nAll cheat functions were tested on MiniGameApp.exe\nUse at your own risk.";
    }
    QMessageBox msgBox(this);
    msgBox.setWindowTitle("Zelvex README");
    msgBox.setTextFormat(Qt::MarkdownText);
    msgBox.setText(content);
    msgBox.exec();
}

// ── Teleport Manager ──

bool MainWindow::isValidTeleportValue(float val) const {
    if (std::isnan(val) || std::isinf(val)) return false;
    if (val < -100000.0f || val > 100000.0f) return false;
    return true;
}

void MainWindow::loadSavedTeleports() {
    QSettings settings("Zelvex", "Zelvex");
    int count = settings.value("teleport/count", 0).toInt();
    m_savedTeleports.clear();
    for (int i = 0; i < count; i++) {
        QString name = settings.value(QString("teleport/%1/name").arg(i)).toString();
        float x = settings.value(QString("teleport/%1/x").arg(i)).toFloat();
        float y = settings.value(QString("teleport/%1/y").arg(i)).toFloat();
        float z = settings.value(QString("teleport/%1/z").arg(i)).toFloat();
        if (!isValidTeleportValue(x) || !isValidTeleportValue(y) || !isValidTeleportValue(z))
            continue;
        m_savedTeleports.append({name, {x, y, z}});
    }
    refreshTeleportList();
}

void MainWindow::saveTeleport(const QString& name) {
    if (!m_mm.isAttached() || name.isEmpty()) return;

    quint64 base = m_mm.parseAddress("libSandboxEngine.dll+27772F8");
    if (base == 0) return;

    quint64 xAddr = m_mm.resolvePointer(base, {0xe8, 0x270});
    quint64 yAddr = m_mm.resolvePointer(base, {0xe0, 0x270});
    quint64 zAddr = m_mm.resolvePointer(base, {0xe4, 0x270});
    if (!xAddr || !yAddr || !zAddr) return;

    float x = m_mm.readFloat(xAddr);
    float y = m_mm.readFloat(yAddr);
    float z = m_mm.readFloat(zAddr);

    if (!isValidTeleportValue(x) || !isValidTeleportValue(y) || !isValidTeleportValue(z)) {
        m_statusLabel->setText("Invalid position values");
        return;
    }

    m_savedTeleports.append({name, {x, y, z}});

    QSettings settings("Zelvex", "Zelvex");
    settings.setValue("teleport/count", m_savedTeleports.size());
    int idx = m_savedTeleports.size() - 1;
    settings.setValue(QString("teleport/%1/name").arg(idx), name);
    settings.setValue(QString("teleport/%1/x").arg(idx), x);
    settings.setValue(QString("teleport/%1/y").arg(idx), y);
    settings.setValue(QString("teleport/%1/z").arg(idx), z);

    refreshTeleportList();
    m_statusLabel->setText(QString("%1: %2").arg(QString::fromUtf8(lang(m_currentLanguage).save)).arg(name));
}

void MainWindow::deleteTeleport(int index) {
    if (index < 0 || index >= m_savedTeleports.size()) return;
    m_savedTeleports.removeAt(index);

    QSettings settings("Zelvex", "Zelvex");
    settings.setValue("teleport/count", m_savedTeleports.size());
    for (int i = 0; i < m_savedTeleports.size(); i++) {
        settings.setValue(QString("teleport/%1/name").arg(i), m_savedTeleports[i].first);
        settings.setValue(QString("teleport/%1/x").arg(i), m_savedTeleports[i].second[0]);
        settings.setValue(QString("teleport/%1/y").arg(i), m_savedTeleports[i].second[1]);
        settings.setValue(QString("teleport/%1/z").arg(i), m_savedTeleports[i].second[2]);
    }
    refreshTeleportList();
}

void MainWindow::teleportToSaved(int index) {
    if (!m_mm.isAttached() || index < 0 || index >= m_savedTeleports.size()) return;
    const auto& tp = m_savedTeleports[index];

    if (!isValidTeleportValue(tp.second[0]) || !isValidTeleportValue(tp.second[1]) || !isValidTeleportValue(tp.second[2]))
        return;

    quint64 base = m_mm.parseAddress("libSandboxEngine.dll+27772F8");
    if (base == 0) return;

    quint64 xAddr = m_mm.resolvePointer(base, {0xe8, 0x270});
    quint64 yAddr = m_mm.resolvePointer(base, {0xe0, 0x270});
    quint64 zAddr = m_mm.resolvePointer(base, {0xe4, 0x270});

    if (xAddr) m_mm.writeFloat(xAddr, tp.second[0]);
    if (yAddr) m_mm.writeFloat(yAddr, tp.second[1]);
    if (zAddr) m_mm.writeFloat(zAddr, tp.second[2]);

    m_statusLabel->setText(QString("Teleported to: %1").arg(tp.first));
}

void MainWindow::startRandomTeleport() {
    if (!m_mm.isAttached()) return;
    if (m_savedTeleports.size() < 2) {
        m_statusLabel->setText("Need 2+ saved positions for random TP");
        return;
    }

    quint64 base = m_mm.parseAddress("libSandboxEngine.dll+27772F8");
    if (base == 0) return;

    quint64 xAddr = m_mm.resolvePointer(base, {0xe8, 0x270});
    quint64 yAddr = m_mm.resolvePointer(base, {0xe0, 0x270});
    quint64 zAddr = m_mm.resolvePointer(base, {0xe4, 0x270});
    if (!xAddr || !yAddr || !zAddr) return;

    m_randomTpSavedPos[0] = m_mm.readFloat(xAddr);
    m_randomTpSavedPos[1] = m_mm.readFloat(yAddr);
    m_randomTpSavedPos[2] = m_mm.readFloat(zAddr);

    if (!isValidTeleportValue(m_randomTpSavedPos[0]) || !isValidTeleportValue(m_randomTpSavedPos[1]) || !isValidTeleportValue(m_randomTpSavedPos[2])) {
        m_statusLabel->setText("Cannot start: current position is invalid");
        return;
    }

    if (!m_randomTpTimer) {
        m_randomTpTimer = new QTimer(this);
        connect(m_randomTpTimer, &QTimer::timeout, this, &MainWindow::onRandomTpTick);
    }
    m_randomTpTimer->setInterval(1000);
    m_randomTpTimer->start();
    m_randomTpActive = true;
    m_statusLabel->setText("Random Teleport enabled");
}

void MainWindow::stopRandomTeleport() {
    if (m_randomTpTimer) m_randomTpTimer->stop();
    m_randomTpActive = false;

    if (m_mm.isAttached()) {
        quint64 base = m_mm.parseAddress("libSandboxEngine.dll+27772F8");
        if (base != 0) {
            quint64 xAddr = m_mm.resolvePointer(base, {0xe8, 0x270});
            quint64 yAddr = m_mm.resolvePointer(base, {0xe0, 0x270});
            quint64 zAddr = m_mm.resolvePointer(base, {0xe4, 0x270});
            if (xAddr) m_mm.writeFloat(xAddr, m_randomTpSavedPos[0]);
            if (yAddr) m_mm.writeFloat(yAddr, m_randomTpSavedPos[1]);
            if (zAddr) m_mm.writeFloat(zAddr, m_randomTpSavedPos[2]);
        }
    }
    m_statusLabel->setText("Random Teleport disabled — position restored");
}

void MainWindow::onRandomTpTick() {
    if (!m_mm.isAttached() || !m_randomTpActive) {
        stopRandomTeleport();
        return;
    }
    if (m_savedTeleports.size() < 2) {
        stopRandomTeleport();
        return;
    }

    QList<int> validIndices;
    for (int i = 0; i < m_savedTeleports.size(); i++) {
        const auto& tp = m_savedTeleports[i];
        if (isValidTeleportValue(tp.second[0]) && isValidTeleportValue(tp.second[1]) && isValidTeleportValue(tp.second[2]))
            validIndices.append(i);
    }
    if (validIndices.size() < 2) {
        stopRandomTeleport();
        m_statusLabel->setText("Random TP stopped: not enough valid positions");
        return;
    }

    int idx = validIndices[rand() % validIndices.size()];
    const auto& tp = m_savedTeleports[idx];

    quint64 base = m_mm.parseAddress("libSandboxEngine.dll+27772F8");
    if (base == 0) return;

    quint64 xAddr = m_mm.resolvePointer(base, {0xe8, 0x270});
    quint64 yAddr = m_mm.resolvePointer(base, {0xe0, 0x270});
    quint64 zAddr = m_mm.resolvePointer(base, {0xe4, 0x270});

    if (xAddr) m_mm.writeFloat(xAddr, tp.second[0]);
    if (yAddr) m_mm.writeFloat(yAddr, tp.second[1]);
    if (zAddr) m_mm.writeFloat(zAddr, tp.second[2]);
}

void MainWindow::onSaveTeleportClicked() {
    if (m_tpNameInput && !m_tpNameInput->text().isEmpty()) {
        saveTeleport(m_tpNameInput->text());
        m_tpNameInput->clear();
    }
}

void MainWindow::refreshTeleportList() {
    if (!m_tpListLayout) return;
    while (m_tpListLayout->count() > 0) {
        QLayoutItem* item = m_tpListLayout->takeAt(0);
        if (item->widget()) delete item->widget();
        delete item;
    }

    for (int i = 0; i < m_savedTeleports.size(); i++) {
        auto* card = new QWidget();
        card->setObjectName("cheatCard");
        card->setMinimumHeight(48);
        auto* h = new QHBoxLayout(card);
        h->setContentsMargins(16, 8, 16, 8);
        h->setSpacing(8);

        auto* nameLabel = new QLabel(m_savedTeleports[i].first);
        nameLabel->setStyleSheet("color: #e8e8f0; font-size: 12px; font-weight: 600;");
        h->addWidget(nameLabel, 1);

        auto* coordLabel = new QLabel(QString("(%1, %2, %3)")
            .arg(m_savedTeleports[i].second[0], 0, 'f', 1)
            .arg(m_savedTeleports[i].second[1], 0, 'f', 1)
            .arg(m_savedTeleports[i].second[2], 0, 'f', 1));
        coordLabel->setStyleSheet("color: #6a6a7a; font-size: 10px;");
        h->addWidget(coordLabel);

        auto* tpBtn = new QPushButton("TP");
        tpBtn->setObjectName("actionButton");
        tpBtn->setFixedSize(40, 26);
        connect(tpBtn, &QPushButton::clicked, this, [this, i]() { teleportToSaved(i); });
        h->addWidget(tpBtn);

        auto* delBtn = new QPushButton("X");
        delBtn->setObjectName("windowBtnClose");
        delBtn->setFixedSize(26, 26);
        connect(delBtn, &QPushButton::clicked, this, [this, i]() { deleteTeleport(i); });
        h->addWidget(delBtn);

        m_tpListLayout->addWidget(card);
    }

    if (m_savedTeleports.isEmpty()) {
        auto* emptyLabel = new QLabel("No saved positions yet");
        emptyLabel->setStyleSheet("color: #4a4a5a; font-size: 11px; padding: 12px;");
        emptyLabel->setAlignment(Qt::AlignCenter);
        m_tpListLayout->addWidget(emptyLabel);
    }
}

// ── Give Item ──

void MainWindow::giveItem(int itemId, int quantity) {
    if (!m_mm.isAttached()) return;
    if (m_giveItemBusy) return;
    m_giveItemBusy = true;

    quint64 roleId = 0;
    quint64 baseAddr = m_mm.parseAddress("libiworld.g_nHomeGardenSaveVersion");
    if (baseAddr != 0) {
        quint32 ptr = m_mm.readUInt(baseAddr + 0x5754);
        if (ptr != 0) {
            roleId = m_mm.readUInt(ptr + 8);
        }
    }

    if (roleId == 0) {
        m_statusLabel->setText("Role ID not found - are you in-game?");
        m_statusLabel->setVisible(true);
        m_statusDot->setVisible(true);
        m_giveItemBusy = false;
        return;
    }

    quint64 sendToHostAddr = m_mm.resolvePdbSymbol("libSandboxEngine.dll", "SandBoxManager::sendToHost");
    if (sendToHostAddr == 0) sendToHostAddr = m_mm.resolveExport("libSandboxEngine.dll", "sendToHost");
    if (sendToHostAddr == 0) {
        m_statusLabel->setText("sendToHost not found");
        m_statusLabel->setVisible(true);
        m_statusDot->setVisible(true);
        m_giveItemBusy = false;
        return;
    }

    quint64 sleepAddr = m_mm.resolveExport("kernel32.dll", "Sleep");

    QString jsonStr = QString("{\"role_id\":%1,\"itemid\":%2,\"itemnum\":%3}")
        .arg(roleId).arg(itemId).arg(quantity);
    QByteArray jsonBytes = jsonStr.toUtf8();
    jsonBytes.append('\0');
    while (jsonBytes.size() < 256) jsonBytes.append('\0');

    QByteArray cmdBytes = QByteArray("DEVELOPERSTORE_EXTRASTOREITEM_TOHOST");
    cmdBytes.append('\0');
    while (cmdBytes.size() < 256) cmdBytes.append('\0');

    quint64 codeAddr = m_mm.allocateRemote(0x1000);
    if (codeAddr == 0) { m_statusLabel->setText("Remote alloc failed (code)"); m_statusLabel->setVisible(true); m_statusDot->setVisible(true); m_giveItemBusy = false; return; }

    quint64 jsonAddr = m_mm.allocateRemote(256);
    if (jsonAddr == 0) { m_mm.freeRemote(codeAddr); m_statusLabel->setText("Remote alloc failed (json)"); m_statusLabel->setVisible(true); m_statusDot->setVisible(true); m_giveItemBusy = false; return; }

    quint64 cmdAddr = m_mm.allocateRemote(256);
    if (cmdAddr == 0) { m_mm.freeRemote(codeAddr); m_mm.freeRemote(jsonAddr); m_statusLabel->setText("Remote alloc failed (cmd)"); m_statusLabel->setVisible(true); m_statusDot->setVisible(true); m_giveItemBusy = false; return; }

    m_mm.writeBytes(jsonAddr, jsonBytes);
    m_mm.writeBytes(cmdAddr, cmdBytes);

    QMap<QString, quint64> globalSymbols;
    globalSymbols["string"] = jsonAddr;
    globalSymbols["string1"] = cmdAddr;
    globalSymbols["libSandboxEngine.SandBoxManager::sendToHost"] = sendToHostAddr;
    if (sleepAddr != 0) globalSymbols["kernel32.sleep"] = sleepAddr;

    QByteArray shellcode = buildShellcode(
        "XY:\npushad\npush string\npush string1\ncall libSandboxEngine.SandBoxManager::sendToHost\npopad\nret",
        codeAddr, 0, 0, globalSymbols);

    if (shellcode.isEmpty()) {
        m_mm.freeRemote(codeAddr);
        m_mm.freeRemote(jsonAddr);
        m_mm.freeRemote(cmdAddr);
        m_statusLabel->setText("Shellcode assembly failed");
        m_statusLabel->setVisible(true);
        m_statusDot->setVisible(true);
        m_giveItemBusy = false;
        return;
    }

    m_mm.writeBytes(codeAddr, shellcode);

    HANDLE hThread = CreateRemoteThread(m_mm.handle(), nullptr, 0,
        reinterpret_cast<LPTHREAD_START_ROUTINE>(codeAddr), nullptr, 0, nullptr);

    if (hThread) {
        DWORD waitResult = WaitForSingleObject(hThread, 10000);
        if (waitResult == WAIT_TIMEOUT) {
            TerminateThread(hThread, 0);
            m_statusLabel->setText(QString("Item %1 timed out").arg(itemId));
        } else {
            m_statusLabel->setText(QString("Gave item %1 x%2").arg(itemId).arg(quantity));
        }
        CloseHandle(hThread);
    } else {
        m_statusLabel->setText("CreateRemoteThread failed");
    }
    m_statusLabel->setVisible(true);
    m_statusDot->setVisible(true);

    Sleep(500);
    m_mm.freeRemote(codeAddr);
    m_mm.freeRemote(jsonAddr);
    m_mm.freeRemote(cmdAddr);
    m_giveItemBusy = false;
}

void MainWindow::applyGiveItem() {
    if (!m_mm.isAttached()) return;

    bool ok = false;
    int itemId = m_itemIdInput ? m_itemIdInput->text().toInt(&ok) : 0;
    if (!ok || itemId <= 0) {
        m_statusLabel->setText("Enter a valid item ID");
        return;
    }

    int quantity = 1;
    if (m_itemQtyInput) {
        quantity = m_itemQtyInput->text().toInt(&ok);
        if (!ok || quantity <= 0) quantity = 1;
        if (quantity > 999) quantity = 999;
    }

    giveItem(itemId, quantity);
}

// ── Items Tab (lazy-loaded) ──

void MainWindow::loadItemsTab() {
    if (m_itemsTabLoaded) return;

    auto* scroll = qobject_cast<QScrollArea*>(m_stack->widget(8));
    if (!scroll) return;
    auto* page = scroll->widget();
    if (!page) return;
    auto* layout = qobject_cast<QVBoxLayout*>(page->layout());
    if (!layout) return;

    while (layout->count() > 1) {
        QLayoutItem* item = layout->takeAt(0);
        if (item) { if (item->widget()) delete item->widget(); delete item; }
    }

    auto* disabledCard = new QWidget();
    disabledCard->setObjectName("cheatCard");
    disabledCard->setMinimumHeight(120);
    auto* disabledLayout = new QVBoxLayout(disabledCard);
    disabledLayout->setContentsMargins(24, 24, 24, 24);
    disabledLayout->setSpacing(8);

    auto* iconLabel = new QLabel("🔒");
    iconLabel->setStyleSheet("font-size: 28px; background: transparent; border: none;");
    iconLabel->setAlignment(Qt::AlignCenter);
    disabledLayout->addWidget(iconLabel);

    auto* titleLabel = new QLabel("Item Giver");
    titleLabel->setStyleSheet("color: #e8e8f0; font-size: 14px; font-weight: 700; background: transparent; border: none;");
    titleLabel->setAlignment(Qt::AlignCenter);
    disabledLayout->addWidget(titleLabel);

    auto* msgLabel = new QLabel("Currently unstable — will be fixed in a future update");
    msgLabel->setStyleSheet("color: #6a6a7a; font-size: 11px; background: transparent; border: none;");
    msgLabel->setAlignment(Qt::AlignCenter);
    disabledLayout->addWidget(msgLabel);

    layout->insertWidget(layout->count() - 1, disabledCard);
    m_itemsTabLoaded = true;
}

// ── Item Grid ──

void MainWindow::updateItemGrid() {
    if (!m_itemGridLayout) return;

    while (m_itemGridLayout->count() > 0) {
        QLayoutItem* item = m_itemGridLayout->takeAt(0);
        if (item->widget()) delete item->widget();
        delete item;
    }

    const auto& db = m_itemDatabase;
    QString category = m_currentItemCategory;
    QString search = m_itemSearchInput ? m_itemSearchInput->text().toLower() : "";

    QList<ItemDef> filtered;
    for (const auto& cat : db) {
        if (category.isEmpty() || cat.name == category) {
            for (const auto& item : cat.items) {
                if (search.isEmpty() || QString(item.name).toLower().contains(search))
                    filtered.append(item);
            }
        }
    }

    const int COLS = 5;
    const int PER_PAGE = 20;
    int totalPages = qMax(1, (filtered.size() + PER_PAGE - 1) / PER_PAGE);
    if (m_currentItemPage > totalPages) m_currentItemPage = totalPages;

    if (m_itemsPageLabel)
        m_itemsPageLabel->setText(QString("Page %1 / %2").arg(m_currentItemPage).arg(totalPages));

    int start = (m_currentItemPage - 1) * PER_PAGE;
    int end = qMin(start + PER_PAGE, filtered.size());

    for (int i = start; i < end; i++) {
        int row = (i - start) / COLS;
        int col = (i - start) % COLS;
        const auto& item = filtered[i];

        auto* btn = new QPushButton(QString("%1\n[%2]").arg(item.name).arg(item.id));
        btn->setObjectName("cheatCard");
        btn->setMinimumHeight(60);
        btn->setStyleSheet(
            "QPushButton { background: qlineargradient(x1:0,y1:0,x2:0,y2:1, stop:0 #16161e, stop:1 #131318);"
            "border: 1px solid #1e1e2a; border-radius: 8px; color: #e8e8f0; font-size: 10px;"
            "font-weight: 600; padding: 6px; text-align: center; }"
            "QPushButton:hover { background: qlineargradient(x1:0,y1:0,x2:0,y2:1, stop:0 #1c1c26, stop:1 #18181f);"
            "border-color: rgba(91,140,255,0.3); }");
        connect(btn, &QPushButton::clicked, this, [this, item]() {
            giveItem(item.id, 1);
        });
        m_itemGridLayout->addWidget(btn, row, col);
    }
}

// ── Build Shellcode (two-pass) ──

QByteArray MainWindow::buildShellcode(const QString& newmemCode, quint64 remoteBase, quint64 returnAddr,
                                       quint64 globalAllocAddr, const QMap<QString, quint64>& globalSymbols) {
    if (!m_assembler.isOpen())
        m_assembler.open(KS_ARCH_X86, KS_MODE_32);

    QStringList lines = newmemCode.split('\n', Qt::SkipEmptyParts);
    QMap<QString, int> labelPos;
    QList<QByteArray> assembledLines;
    QList<int> lineTypes;

    int pos = 0;
    for (int idx = 0; idx < lines.size(); idx++) {
        QString trimmed = lines[idx].trimmed();
        if (trimmed.isEmpty()) continue;

        if (trimmed.endsWith(':') && !trimmed.contains(' ')) {
            labelPos[trimmed.chopped(1)] = pos;
            lineTypes.append(1);
            assembledLines.append(QByteArray());
            continue;
        }

        if (trimmed.startsWith("jmp ") && trimmed.contains("return")) {
            lineTypes.append(2);
            assembledLines.append(QByteArray(5, '\x00'));
            pos += 5;
            continue;
        }

        bool isInternalJump = (trimmed.startsWith("je ") || trimmed.startsWith("jne ") || trimmed.startsWith("jmp "))
                              && !trimmed.contains("return");
        if (isInternalJump) {
            int jumpSize = (trimmed.startsWith("je ") || trimmed.startsWith("jne ")) ? 6 : 5;
            lineTypes.append(3);
            assembledLines.append(QByteArray(jumpSize, '\x00'));
            pos += jumpSize;
            continue;
        }

        if (trimmed.endsWith(':')) {
            lineTypes.append(1);
            assembledLines.append(QByteArray());
            continue;
        }

        QByteArray assembled = assembleOneLine(m_assembler, trimmed, remoteBase + pos, globalSymbols, globalAllocAddr);
        if (assembled.isEmpty() && !trimmed.startsWith("//")) {
            return {};
        }
        lineTypes.append(0);
        assembledLines.append(assembled);
        pos += assembled.size();
    }

    // Pass 2: fill jump offsets
    pos = 0;
    int lineIdx = 0;
    for (int idx = 0; idx < lines.size(); idx++) {
        QString trimmed = lines[idx].trimmed();
        if (trimmed.isEmpty()) continue;

        int lt = lineTypes[lineIdx];
        QByteArray& assembled = assembledLines[lineIdx];
        lineIdx++;

        if (lt == 1) continue;

        if (lt == 2) {
            assembled[0] = '\xE9';
            qint32 rel32 = static_cast<qint32>(returnAddr) - static_cast<qint32>(remoteBase + pos + 5);
            memcpy(assembled.data() + 1, &rel32, 4);
            pos += 5;
            continue;
        }

        if (lt == 3) {
            QString targetLabel = trimmed.section(' ', 1).trimmed();
            if (labelPos.contains(targetLabel)) {
                int target = labelPos[targetLabel];
                if (trimmed.startsWith("je ")) {
                    assembled[0] = '\x0F'; assembled[1] = '\x84';
                    qint32 off = target - (pos + 6);
                    memcpy(assembled.data() + 2, &off, 4);
                } else if (trimmed.startsWith("jne ")) {
                    assembled[0] = '\x0F'; assembled[1] = '\x85';
                    qint32 off = target - (pos + 6);
                    memcpy(assembled.data() + 2, &off, 4);
                } else {
                    assembled[0] = '\xE9';
                    qint32 off = target - (pos + 5);
                    memcpy(assembled.data() + 1, &off, 4);
                }
            }
            pos += assembled.size();
            continue;
        }

        pos += assembled.size();
    }

    QByteArray shellcode;
    for (const QByteArray& a : assembledLines)
        shellcode.append(a);
    return shellcode;
}

// ── Assemble One Line ──

QByteArray MainWindow::assembleOneLine(Assembler& asm32, const QString& line, quint64 address,
                                        const QMap<QString, quint64>& globalSymbols, quint64 globalAllocAddr) {
    QString trimmed = line.trimmed();

    if (trimmed.startsWith("retn")) trimmed = "ret";

    // Handle (float) instructions
    if (trimmed.contains("(float)")) {
        static const QRegularExpression floatRe(R"(mov\s+(?:dword\s+ptr\s+)?\[(\w+)(?:\+([\da-fA-F]+h?))?\]\s*,\s*\(float\)([-\w.]+))");
        QRegularExpressionMatch fm = floatRe.match(trimmed);
        QByteArray result;
        if (fm.hasMatch()) {
            float fval = fm.captured(3).toFloat();
            quint32 bits = Assembler::floatToUint32(fval);
            QString reg = fm.captured(1);
            QString offsetStr = fm.captured(2);
            if (reg == "eax" && offsetStr.isEmpty()) {
                result.append('\xC7'); result.append('\x00');
            } else if (reg == "eax") {
                quint8 off = static_cast<quint8>(offsetStr.toUInt(nullptr, 16));
                result.append('\xC7'); result.append('\x40'); result.append(static_cast<char>(off));
            } else {
                result.append('\xC7'); result.append('\x05');
                quint32 absAddr = static_cast<quint32>(globalAllocAddr);
                if (offsetStr.isEmpty()) absAddr += (reg == "eax") ? 0 : 4;
                result.append(reinterpret_cast<const char*>(&absAddr), 4);
            }
            result.append(reinterpret_cast<const char*>(&bits), 4);
            return result;
        }
        static const QRegularExpression floatRe2(R"(mov\s+(dword\s+ptr\s+)?\[([a-z]+)(?:\+0x([0-9a-fA-F]+))?\]\s*,\s*\(float\)([-\w.]+))");
        QRegularExpressionMatch fm2 = floatRe2.match(trimmed);
        if (fm2.hasMatch()) {
            float fval = fm2.captured(4).toFloat();
            quint32 bits = Assembler::floatToUint32(fval);
            QString reg = fm2.captured(2);
            quint32 off = fm2.captured(3).toUInt(nullptr, 16);
            if (reg == "eax" && off == 0) { result.append('\xC7'); result.append('\x00'); }
            else if (reg == "eax") { result.append('\xC7'); result.append('\x40'); result.append(static_cast<char>(off)); }
            else if (reg == "ecx") { result.append('\xC7'); result.append('\x41'); result.append(static_cast<char>(off)); }
            result.append(reinterpret_cast<const char*>(&bits), 4);
            return result;
        }
    }

    // Symbol replacement — sort by length descending to prevent "string" from corrupting "string1"
    QList<QString> symKeys = globalSymbols.keys();
    std::sort(symKeys.begin(), symKeys.end(), [](const QString& a, const QString& b) {
        return a.length() > b.length();
    });
    for (const QString& key : symKeys) {
        trimmed.replace(key, "0x" + QString::number(globalSymbols[key], 16));
    }

    // Resolve libSandboxEngine symbols
    static const QRegularExpression sandboxRe(R"(libSandboxEngine\.([\w:]+))");
    QRegularExpressionMatchIterator sbIt = sandboxRe.globalMatch(trimmed);
    while (sbIt.hasNext()) {
        QRegularExpressionMatch sm = sbIt.next();
        QString fullName = sm.captured(0);
        QString funcName = sm.captured(1);
        int lastColon = funcName.lastIndexOf("::");
        QString shortName = (lastColon >= 0) ? funcName.mid(lastColon + 2) : funcName;
        quint64 addr = m_mm.resolveExport("libSandboxEngine.dll", shortName);
        if (addr == 0) addr = m_mm.resolveExport("libSandboxEngine.dll", funcName);
        if (addr == 0) addr = m_mm.resolvePdbSymbol("libSandboxEngine.dll", funcName);
        if (addr != 0) trimmed.replace(fullName, "0x" + QString::number(addr, 16));
    }

    // Resolve libSandboxEngine.dll+offset
    static const QRegularExpression sandboxDllRe(R"(libSandboxEngine\.dll\+([0-9a-fA-F]+))");
    QRegularExpressionMatch sdlIt = sandboxDllRe.match(trimmed);
    if (sdlIt.hasMatch()) {
        quint64 addr = m_mm.parseAddress(sdlIt.captured(0));
        if (addr != 0) trimmed.replace(sdlIt.captured(0), "0x" + QString::number(addr, 16));
    }

    // Resolve libiworld symbols (handles +offset suffix)
    static const QRegularExpression iworldRe(R"(libiworld\.([\w:]+)(?:\+([0-9a-fA-F]+))?)");
    QRegularExpressionMatchIterator iwIt = iworldRe.globalMatch(trimmed);
    while (iwIt.hasNext()) {
        QRegularExpressionMatch iwm = iwIt.next();
        QString fullName = iwm.captured(0);
        QString funcName = iwm.captured(1);
        QString offsetSuffix = iwm.captured(2);
        int lastColon = funcName.lastIndexOf("::");
        QString shortName = (lastColon >= 0) ? funcName.mid(lastColon + 2) : funcName;
        quint64 addr = m_mm.resolveExport("libiworld.dll", shortName);
        if (addr == 0) addr = m_mm.resolveExport("libiworld.dll", funcName);
        if (addr == 0) addr = m_mm.resolvePdbSymbol("libiworld.dll", funcName);
        if (addr != 0) {
            if (!offsetSuffix.isEmpty())
                addr += offsetSuffix.toULongLong(nullptr, 16);
            trimmed.replace(fullName, "0x" + QString::number(addr, 16));
        }
    }

    // Resolve libSandboxEngineDriver symbols (handles +offset suffix)
    static const QRegularExpression driverRe(R"(libSandboxEngineDriver\.([\w:]+)(?:\+([0-9a-fA-F]+))?)");
    QRegularExpressionMatchIterator drIt = driverRe.globalMatch(trimmed);
    while (drIt.hasNext()) {
        QRegularExpressionMatch drm = drIt.next();
        QString fullName = drm.captured(0);
        QString funcName = drm.captured(1);
        QString offsetSuffix = drm.captured(2);
        int lastColon = funcName.lastIndexOf("::");
        QString shortName = (lastColon >= 0) ? funcName.mid(lastColon + 2) : funcName;
        quint64 addr = m_mm.resolveExport("libSandboxEngineDriver.dll", shortName);
        if (addr == 0) addr = m_mm.resolveExport("libSandboxEngineDriver.dll", funcName);
        if (addr == 0) addr = m_mm.resolvePdbSymbol("libSandboxEngineDriver.dll", funcName);
        if (addr != 0) {
            if (!offsetSuffix.isEmpty())
                addr += offsetSuffix.toULongLong(nullptr, 16);
            trimmed.replace(fullName, "0x" + QString::number(addr, 16));
        }
    }

    // Resolve kernel32.sleep
    if (trimmed.contains("kernel32.sleep", Qt::CaseInsensitive)) {
        quint64 addr = m_mm.resolveExport("kernel32.dll", "Sleep");
        if (addr != 0) {
            QString hexAddr = "0x" + QString::number(addr, 16);
            trimmed.replace("call kernel32.sleep", "call " + hexAddr);
            trimmed.replace("call Kernel32.sleep", "call " + hexAddr);
        }
    }

    // Replace # with nothing
    trimmed.replace("#", "");

    // Try Keystone
    QString err;
    QByteArray assembled = asm32.assemble(trimmed, address, &err);
    if (!assembled.isEmpty()) return assembled;

    // ── Fallback patterns ──

    // push dword ptr [reg]
    static const QRegularExpression pushRegRe(R"(push\s+(?:dword\s+ptr\s+)?\[(\w+)\])");
    QRegularExpressionMatch prm = pushRegRe.match(trimmed);
    if (prm.hasMatch()) {
        QString reg = prm.captured(1);
        static const QMap<QString, quint8> regMap = {
            {"eax", 0x00}, {"ecx", 0x01}, {"edx", 0x02}, {"ebx", 0x03},
            {"esp", 0x04}, {"ebp", 0x05}, {"esi", 0x06}, {"edi", 0x07}
        };
        if (regMap.contains(reg)) {
            QByteArray r;
            r.append('\xFF');
            r.append(static_cast<char>(0x30 | regMap[reg]));
            return r;
        }
    }

    // push dword ptr [addr32]
    static const QRegularExpression pushAddrRe(R"(push\s+(?:dword\s+ptr\s+)?\[([\da-fA-Fx]+)\])");
    QRegularExpressionMatch pam = pushAddrRe.match(trimmed);
    if (pam.hasMatch()) {
        quint32 addr = pam.captured(1).toUInt(nullptr, 16);
        QByteArray r;
        r.append('\xFF'); r.append('\x35');
        r.append(reinterpret_cast<const char*>(&addr), 4);
        return r;
    }

    // mov reg,[addr32]
    static const QRegularExpression movRegAddrRe(R"(mov\s+(\w+),\s*(?:dword\s+ptr\s+)?\[([\da-fA-Fx]+)\])");
    QRegularExpressionMatch mra = movRegAddrRe.match(trimmed);
    if (mra.hasMatch()) {
        QString reg = mra.captured(1);
        quint32 addr = mra.captured(2).toUInt(nullptr, 16);
        static const QMap<QString, quint8> regOpMap = {
            {"eax", 0x00}, {"ecx", 0x01}, {"edx", 0x02}, {"ebx", 0x03},
            {"esp", 0x04}, {"ebp", 0x05}, {"esi", 0x06}, {"edi", 0x07}
        };
        if (regOpMap.contains(reg)) {
            QByteArray r;
            r.append('\x8B');
            r.append(static_cast<char>(0x08 | regOpMap[reg]));
            r.append(reinterpret_cast<const char*>(&addr), 4);
            return r;
        }
    }

    // cmp reg,[addr32]
    static const QRegularExpression cmpRegAddrRe(R"(cmp\s+(\w+),\s*(?:dword\s+ptr\s+)?\[([\da-fA-Fx]+)\])");
    QRegularExpressionMatch cra = cmpRegAddrRe.match(trimmed);
    if (cra.hasMatch()) {
        QString reg = cra.captured(1);
        quint32 addr = cra.captured(2).toUInt(nullptr, 16);
        static const QMap<QString, quint8> regCmpMap = {
            {"eax", 0x00}, {"ecx", 0x01}, {"edx", 0x02}, {"ebx", 0x03},
            {"esp", 0x04}, {"ebp", 0x05}, {"esi", 0x06}, {"edi", 0x07}
        };
        if (regCmpMap.contains(reg)) {
            QByteArray r;
            r.append('\x3B');
            r.append(static_cast<char>(0x08 | regCmpMap[reg]));
            r.append(reinterpret_cast<const char*>(&addr), 4);
            return r;
        }
    }

    // call rel32 — handle `call 0xADDR` where Keystone fails on 64-bit addresses
    static const QRegularExpression callAddrRe(R"(call\s+([\da-fA-Fx]+))");
    QRegularExpressionMatch ca = callAddrRe.match(trimmed);
    if (ca.hasMatch()) {
        quint32 target = ca.captured(1).toUInt(nullptr, 16);
        quint32 rel32 = target - static_cast<quint32>(address + 5);
        QByteArray r;
        r.append('\xE8');
        r.append(reinterpret_cast<const char*>(&rel32), 4);
        return r;
    }

    // Fallback: cmp dword ptr [addr], imm
    static const QRegularExpression cmpRe(R"(cmp\s+(?:dword\s+ptr\s+)?\[([\da-fA-Fx]+)\]\s*,\s*(\d+))");
    QRegularExpressionMatch cm = cmpRe.match(trimmed);
    if (cm.hasMatch()) {
        QByteArray r;
        quint32 addr = cm.captured(1).toUInt(nullptr, 16);
        quint32 imm = cm.captured(2).toUInt();
        r.append('\x83'); r.append('\x3D');
        r.append(reinterpret_cast<const char*>(&addr), 4);
        r.append(static_cast<char>(imm));
        return r;
    }

    // Fallback: mov dword ptr [addr], imm
    static const QRegularExpression movRe(R"(mov\s+(?:dword\s+ptr\s+)?\[([\da-fA-Fx]+)\]\s*,\s*(\d+))");
    QRegularExpressionMatch mm = movRe.match(trimmed);
    if (mm.hasMatch()) {
        QByteArray r;
        quint32 addr = mm.captured(1).toUInt(nullptr, 16);
        quint32 imm = mm.captured(2).toUInt();
        r.append('\xC7'); r.append('\x05');
        r.append(reinterpret_cast<const char*>(&addr), 4);
        quint32 imm32 = imm;
        r.append(reinterpret_cast<const char*>(&imm32), 4);
        return r;
    }

    return {};
}
