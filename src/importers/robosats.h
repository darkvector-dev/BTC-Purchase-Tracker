#pragma once
#include "jsonimporter.h"

namespace RoboSats {
JsonImporter::Proposal read(const QJsonObject &summary, const QString &currency);
}
