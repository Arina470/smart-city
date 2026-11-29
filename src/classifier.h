#pragma once
#include <QString>
#include <QStringList>
struct Classification { QString category; QString department; int days; };
Classification classify(const QString &text);
Classification route(const QString &category);
QStringList categories();
