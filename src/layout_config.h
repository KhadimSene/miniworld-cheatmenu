#pragma once

#include <QList>
#include <QString>

namespace UILayout {

struct TabDef {
    QString label;
    QString icon;
    QList<int> cheatIds;
    QList<QString> sectionHeaders;
};

inline QList<TabDef> getTabDefs() {
    return {
        {"Discord", "D", {}, {}},
        {"Misc", "M", {999001}, {"GENERAL"}},
        {"Player", "P", {19, 6, 1337198110, 1337197986}, {"{Player Cheats}"}},
        {"Teleport", "T", {17, 15, 16, 999010}, {"Position", "Teleport Config"}},
        {"Stats", "S", {22, 28, 27, 29, 30, 33}, {"Health/Hunger/Stamina Stats"}},
        {"Movement", "M", {1337198106, 1807641586, 23, 24, 25, 26}, {"Movement Cheats", "Speed Stats"}},
        {"Combat", "C", {1337197721, 1337197722, 1337212286, 1807635788, 1807617779}, {"Auto Click", "Spectator", "Offensive"}},
        {"Vision", "V", {1807652946, 1807641585}, {"Vision Cheats"}},
        {"Items", "I", {999100}, {"Item Management"}},
    };
}

} // namespace UILayout
