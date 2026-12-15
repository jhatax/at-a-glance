#pragma once

#include "watchface.h"
#include "watchface_components.h"

void watchface_dispatch_updates(
    WFElementUpdateFlag updates,
    WFElementCreationFlag created,
    const WatchfaceEventData* data);
void watchface_refresh(
    WFElementUpdateFlag refresh,
    WFElementCreationFlag created,
    const WatchfaceSurface* surface,
    const WatchfaceSettings* settings);
