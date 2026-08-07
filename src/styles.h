#pragma once

#include <QString>

namespace ZelvexStyles {

inline QString darkTheme() {
    return R"(
        * {
            font-family: "Segoe UI", "Inter", "Roboto", sans-serif;
            border-radius: 8px;
        }

        QMainWindow, QWidget#centralWidget {
            background-color: #0b0b12;
        }

    QWidget#headerWidget {
        background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #15151e, stop:1 #12121a);
        border-bottom: 1px solid #1e1e2a;
    }
    QPushButton#windowBtn, QPushButton#windowBtnClose {
        background-color: transparent;
        color: #4a4a5a;
        border: none;
        border-radius: 6px;
        font-size: 11px;
        font-weight: 600;
        min-width: 28px;
        min-height: 28px;
    }
    QPushButton#windowBtn:hover {
        background-color: #1e1e2a;
        color: #8a8a9a;
    }
    QPushButton#windowBtnClose:hover {
        background-color: #2a1515;
        color: #ff6b6b;
    }
    QPushButton#sidebarToggleBtn {
        background-color: transparent;
        color: #4a4a5a;
        border: none;
        border-radius: 6px;
        font-size: 14px;
        font-weight: 600;
        min-width: 32px;
        min-height: 32px;
    }
    QPushButton#sidebarToggleBtn:hover {
        background-color: rgba(91,140,255,0.1);
        color: #5B8CFF;
    }
    QPushButton#langBtn {
        background-color: transparent;
        color: #6a6a7a;
        border: 1px solid #1e1e2a;
        border-radius: 6px;
        font-size: 11px;
        font-weight: 600;
        padding: 4px 10px;
    }
    QPushButton#langBtn:hover {
        background-color: rgba(91,140,255,0.1);
        color: #8a8a9a;
        border-color: #2a2a3a;
    }
    QPushButton#langBtn:checked {
        background-color: rgba(91,140,255,0.2);
        color: #5B8CFF;
        border-color: #5B8CFF;
    }

        QWidget#sidebar {
            background: qlineargradient(x1:0, y1:0, x2:1, y2:1, stop:0 #12121a, stop:1 #101018);
            border-right: 1px solid #1e1e2a;
            min-width: 64px;
            max-width: 220px;
        }
        QLabel#sidebarTitle {
            font-size: 11px;
            font-weight: 800;
            color: #5B8CFF;
            padding: 8px 16px 4px 16px;
            letter-spacing: 2px;
        }
        QLabel#sidebarSubtitle {
            font-size: 9px;
            color: #3a3a4a;
            padding: 0px 16px 12px 16px;
            font-weight: 500;
        }
        QPushButton#sidebarTab {
            background-color: transparent;
            color: #6a6a7a;
            border: none;
            border-left: 3px solid transparent;
            border-radius: 0px;
            padding: 12px 16px;
            font-size: 13px;
            font-weight: 500;
            text-align: left;
            min-height: 24px;
            margin: 2px 0;
        }
        QPushButton#sidebarTab:hover {
            background-color: rgba(91,140,255,0.06);
            color: #c8c8d8;
            border-left: 3px solid rgba(91,140,255,0.4);
        }
        QPushButton#sidebarTab[active="true"] {
            background-color: rgba(91,140,255,0.12);
            color: #ffffff;
            border-left: 3px solid #5B8CFF;
            font-weight: 600;
        }

        QStackedWidget#contentStack {
            background-color: #0b0b12;
        }

        QLabel#sectionHeader {
            font-size: 11px;
            font-weight: 700;
            color: #5a5a6e;
            letter-spacing: 1px;
        }

        QWidget#cheatCard {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #16161e, stop:1 #131318);
            border: 1px solid #1e1e2a;
            border-radius: 10px;
        }
        QWidget#cheatCard:hover {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #1c1c26, stop:1 #18181f);
            border-color: rgba(91,140,255,0.2);
        }
        QLabel#toggleName {
            color: #e8e8f0;
            font-size: 13px;
            font-weight: 600;
            padding: 0px;
        }
        QLabel#toggleSubtitle {
            color: #5a5a6e;
            font-size: 11px;
            margin-top: 2px;
            font-weight: 500;
            padding: 0px;
        }

        QLineEdit#valueInput {
            background-color: #0d0d14;
            color: #e8e8f0;
            border: 1px solid #1e1e2a;
            border-radius: 6px;
            padding: 6px 12px;
            font-size: 12px;
            font-family: "Consolas", "Monaco", monospace;
            min-height: 28px;
            max-height: 28px;
            selection-background-color: #5B8CFF;
            selection-color: #ffffff;
        }
        QLineEdit#valueInput:focus {
            border-color: #5B8CFF;
        }
        QLineEdit#valueInput:hover {
            border-color: rgba(91,140,255,0.3);
        }

        QComboBox#toolCombo {
            background-color: #0d0d14;
            color: #e8e8f0;
            border: 1px solid #1e1e2a;
            border-radius: 6px;
            padding: 6px 12px;
            font-size: 12px;
            min-height: 28px;
            max-height: 28px;
            min-width: 140px;
            padding-right: 36px;
        }
        QComboBox#toolCombo:hover {
            border-color: rgba(91,140,255,0.3);
        }
        QComboBox#toolCombo::drop-down {
            subcontrol-origin: padding;
            subcontrol-position: top right;
            width: 28px;
            border-left: 1px solid #1e1e2a;
            border-top-right-radius: 6px;
            border-bottom-right-radius: 6px;
            background-color: #16161e;
        }
        QComboBox#toolCombo QAbstractItemView {
            background-color: #12121a;
            color: #e8e8f0;
            selection-background-color: rgba(91,140,255,0.15);
            selection-color: #ffffff;
            border: 1px solid #1e1e2a;
            border-radius: 6px;
            outline: none;
            padding: 4px;
            font-size: 12px;
            min-height: 28px;
        }

        QLabel#statusLabel {
            font-size: 11px;
            font-weight: 600;
            color: #6a6a7a;
            font-family: "Consolas", monospace;
            background-color: transparent;
            border: none;
        }
        QLabel#statusLabel[attached="true"] {
            color: #4ade80;
        }

        QPushButton#attachButton {
            background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #5B8CFF, stop:1 #4a7be0);
            color: #ffffff;
            border: none;
            border-radius: 8px;
            padding: 8px 16px;
            font-size: 12px;
            font-weight: 700;
            letter-spacing: 0.5px;
        }
        QPushButton#attachButton:hover {
            background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #6B9CFF, stop:1 #5a8bf0);
        }
        QPushButton#attachButton:pressed {
            background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #4a7be0, stop:1 #3a6bc7);
        }

        QPushButton#actionButton {
            background-color: #1a1a24;
            color: #c8c8d8;
            border: 1px solid #2a2a3a;
            border-radius: 6px;
            padding: 6px 14px;
            font-size: 11px;
            font-weight: 600;
            letter-spacing: 0.5px;
        }
        QPushButton#actionButton:hover {
            background-color: #22222e;
            border-color: rgba(91,140,255,0.3);
            color: #ffffff;
        }

        QScrollArea {
            border: none;
            background-color: transparent;
        }
        QScrollBar:vertical {
            background-color: transparent;
            width: 6px;
            border: none;
            border-radius: 3px;
            margin: 4px 2px;
        }
        QScrollBar::handle:vertical {
            background-color: rgba(58,58,79,0.5);
            border-radius: 3px;
            min-height: 24px;
        }
        QScrollBar::handle:vertical:hover {
            background-color: rgba(91,140,255,0.3);
        }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {
            height: 0px;
            background-color: transparent;
        }

        QWidget#togglePill {
            background-color: transparent;
        }
    )";
}

}
