#pragma once
#include "services.h"
ServiceResult snapshot(QString page, QVariantMap prefs, bool fresh,
                       std::shared_ptr<std::atomic_bool> cancelled);
bool launchNative(QString action);
