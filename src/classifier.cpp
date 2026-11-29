#include "classifier.h"
#include <QStringList>
namespace {
struct Rule { const char *category; const char *department; int days; QStringList words; };
const QList<Rule> &rules() {
    static const QList<Rule> data = {
        {"Дороги", "Отдел дорожного хозяйства", 10, {"ям", "дорог", "асфальт", "тротуар"}},
        {"Мусор", "Отдел благоустройства", 3, {"мусор", "свалк", "контейнер", "отход"}},
        {"Освещение", "Служба городского освещения", 5, {"фонар", "освещ", "темно", "ламп"}},
        {"ЖКХ", "Отдел ЖКХ", 7, {"вод", "труб", "отоплен", "канализац", "подъезд", "крыша"}},
        {"Озеленение", "Отдел озеленения", 10, {"дерев", "газон", "куст", "ветк"}}
    };
    return data;
}
}
QStringList categories() { QStringList result; for (const auto &r : rules()) result << QString::fromUtf8(r.category); return result << "Прочее"; }
Classification route(const QString &category) {
    for (const auto &r : rules()) if (category == QString::fromUtf8(r.category)) return {category, QString::fromUtf8(r.department), r.days};
    return {"Прочее", "Общий отдел", 14};
}
Classification classify(const QString &text) {
    const auto normalized = text.toLower().replace(QChar(0x451), QChar(0x435));
    int best = 0; QString category = "Прочее";
    for (const auto &r : rules()) {
        int score = 0;
        for (const auto &word : r.words) if (normalized.contains(word)) ++score;
        if (score > best) { best = score; category = QString::fromUtf8(r.category); }
    }
    return route(category);
}
