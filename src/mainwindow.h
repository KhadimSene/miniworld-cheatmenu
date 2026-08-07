#pragma once

#include <QMainWindow>
#include <QStackedWidget>
#include <QLabel>
#include <QPushButton>
#include <QComboBox>
#include <QLineEdit>
#include <QTimer>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QScrollArea>
#include <QMessageBox>
#include <QFileDialog>
#include <QApplication>
#include <QStatusBar>
#include <QFrame>
#include <QPainter>
#include <QPixmap>
#include <QPropertyAnimation>
#include <QMouseEvent>
#include <QEvent>
#include <QEnterEvent>
#include <QParallelAnimationGroup>
#include <QSettings>

#include "memory_manager.h"
#include "assembler.h"
#include "cheat_defs.h"
#include "item_database.h"
#include "loading_screen.h"
#include "translations.h"

class SwitchButton : public QAbstractButton {
    Q_OBJECT
    Q_PROPERTY(float hoverProgress READ hoverProgress WRITE setHoverProgress)
public:
    explicit SwitchButton(QWidget* parent = nullptr) : QAbstractButton(parent) {
        setFixedSize(42, 22);
        setCursor(Qt::PointingHandCursor);
        setCheckable(true);
    }
    float hoverProgress() const { return m_hover; }
    void setHoverProgress(float v) { m_hover = v; update(); }
protected:
    void paintEvent(QPaintEvent* event) override {
        Q_UNUSED(event);
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        QColor trackColor = isChecked() ? QColor("#5B8CFF") : QColor("#1e1e2a");
        QColor borderColor = isChecked() ? QColor("#7BA4FF") : QColor("#2a2a3a");
        if (m_hover > 0.01f) {
            trackColor = QColor::fromRgbF(
                trackColor.redF() + (m_hover * 0.1),
                trackColor.greenF() + (m_hover * 0.1),
                trackColor.blueF() + (m_hover * 0.05));
        }
        p.setPen(QPen(borderColor, 1));
        p.setBrush(trackColor);
        p.drawRoundedRect(rect(), height() / 2, height() / 2);
        int knobSize = height() - 6;
        int knobX = isChecked() ? (width() - knobSize - 3) : 3;
        p.setBrush(QColor("#FFFFFF"));
        p.setPen(Qt::NoPen);
        p.drawEllipse(knobX, 3, knobSize, knobSize);
    }
    void enterEvent(QEnterEvent*) override { m_hover = 1.0; update(); }
    void leaveEvent(QEvent*) override { m_hover = 0.0; update(); }
private:
    float m_hover = 0.0f;
};

struct ToggleItem {
    const CheatDef* cheat = nullptr;
    SwitchButton* pill = nullptr;
};

struct ActionItem {
    const CheatDef* cheat = nullptr;
    QPushButton* button = nullptr;
};

struct InputItem {
    const CheatDef* cheat = nullptr;
    QLineEdit* input = nullptr;
};

struct InjectionRecord {
    quint64 patchAddress = 0;
    quint64 remoteCodeAddress = 0;
    int remoteCodeSize = 0;
    QByteArray originalBytes;
    int patchSize = 0;
    QByteArray expectedBytes;
    HANDLE remoteThread = nullptr;
    quint64 remoteDataAddress = 0;
    quint64 remoteCmdAddress = 0;
};

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow();

protected:
    void resizeEvent(QResizeEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    bool eventFilter(QObject* obj, QEvent* event) override;
    bool nativeEvent(const QByteArray& eventType, void* message, qintptr* result) override;

private slots:
    void onAttachClicked(bool isStartup = false);
    void onTabClicked();
    void onTogglePillClicked();
    void toggleSidebar();
    void refreshTimer();
    void checkProcessHealth();
    void onSaveTeleportClicked();
    void onRandomTpTick();

private:
    void setupUI();
    void loadEntries(int onlyTab = -1);
    void switchTab(int index);
    void initLoadingStages();

    void applyCheat(const CheatDef& cheat);
    void restoreCheat(const CheatDef& cheat);
    void applyAobDbPatch(const CheatDef& cheat);
    void applyAobDbAction(const CheatDef& cheat);
    void applyAobJmpInject(const CheatDef& cheat);
    void applyAobJmpAction(const CheatDef& cheat);
    void applyTerrainEditor(const CheatDef& cheat);
    void applyGiveItem();
    void applyReadme();
    bool writePointerValue(const CheatDef& cheat, const QString& valueStr);

    void loadSavedTeleports();
    void saveTeleport(const QString& name);
    void deleteTeleport(int index);
    void teleportToSaved(int index);
    void startRandomTeleport();
    void stopRandomTeleport();
    void refreshTeleportList();
    bool isValidTeleportValue(float val) const;

    void updateItemGrid();
    void giveItem(int itemId, int quantity);

    QByteArray parseAobPattern(const QString& patternStr, QByteArray& mask) const;
    QByteArray buildShellcode(const QString& newmemCode, quint64 remoteBase, quint64 returnAddr,
                              quint64 globalAllocAddr = 0, const QMap<QString, quint64>& globalSymbols = {});
    QByteArray assembleOneLine(Assembler& asm32, const QString& line, quint64 address,
                               const QMap<QString, quint64>& globalSymbols, quint64 globalAllocAddr);

    QWidget* createToggleRow(const CheatDef* cheat, const QString& subtitle = QString());
    QWidget* createActionRow(const CheatDef* cheat);
    QWidget* createDisabledRow(const CheatDef* cheat);
    QWidget* createInputRow(const CheatDef* cheat);
    QWidget* createComboRow(const QString& label, QComboBox* combo);
    QWidget* createPageHeader(const QString& title);

    const CheatDef* findCheatById(int id);
    void detectStalePatches();
    void preScanAobs();

    QWidget* m_sidebar;
    QList<QPushButton*> m_tabs;
    QList<QLabel*> m_tabIcons;
    QList<QLabel*> m_tabLabels;
    int m_activeTab = 0;
    QStackedWidget* m_stack;
    QLabel* m_statusLabel;
    QLabel* m_statusDot;
    QPushButton* m_attachBtn;
    QPushButton* m_generalAttachBtn = nullptr;
    void updateGeneralAttachBtn();
    QPushButton* m_sidebarToggleBtn;
    QLabel* m_sidebarHeader;
    QLabel* m_sidebarSub;
    bool m_sidebarCollapsed = true;
    QParallelAnimationGroup* m_sidebarAnim = nullptr;
    LoadingScreen* m_loadingScreen = nullptr;
    LoadingScreen* m_loader = nullptr;
    int m_loadStep = 0;

    MemoryManager m_mm;
    Assembler m_assembler;
    QTimer* m_refreshTimer;
    QTimer* m_healthTimer;

    QList<CheatDef> m_cheats;
    QComboBox* m_conditionCombo = nullptr;

    QList<ToggleItem> m_toggles;
    QList<ActionItem> m_actions;
    QList<InputItem> m_inputs;

    QMap<int, InjectionRecord> m_injections;
    HWND m_gameWindow = nullptr;

    QPoint m_dragPosition;
    bool m_dragging = false;

    // Teleport manager
    QList<bool> m_tabLoaded;
    QLineEdit* m_tpNameInput = nullptr;
    QWidget* m_tpListWidget = nullptr;
    QVBoxLayout* m_tpListLayout = nullptr;
    QList<QPair<QString, QList<float>>> m_savedTeleports;
    QTimer* m_randomTpTimer = nullptr;
    float m_randomTpSavedPos[3] = {0, 0, 0};
    bool m_randomTpActive = false;

    // Items manager
    QList<ItemCategory> m_itemDatabase;
    QMap<int, quint64> m_resolvedAddrCache;  // cheatId -> resolved address
    QMap<int, int> m_resolveFailCount;       // cheatId -> consecutive failures
    bool m_itemsTabLoaded = false;
    bool m_giveItemBusy = false;
    QComboBox* m_itemCategoryCombo = nullptr;
    QLineEdit* m_itemSearchInput = nullptr;
    QLineEdit* m_itemIdInput = nullptr;
    QLineEdit* m_itemQtyInput = nullptr;
    QWidget* m_itemGridWidget = nullptr;
    QGridLayout* m_itemGridLayout = nullptr;
    QLabel* m_itemsPageLabel = nullptr;
    QString m_currentItemCategory;
    int m_currentItemPage = 1;
    void loadItemsTab();

    static const int SIDEBAR_EXPANDED = 220;
    static const int SIDEBAR_COLLAPSED = 64;

    // Language support
    Language m_currentLanguage = Language::English;
    void setLanguage(Language newLang);
    QString trTab(const QString& english) const;
    QString trSection(const QString& english) const;
    QString trCheatName(int cheatId) const;
    QString trCheatDesc(int cheatId) const;
    const char* trUI(const char* key) const;
    QPushButton* m_langButtons[7] = {};
    QLabel* m_statusLabelRef = nullptr;
};
