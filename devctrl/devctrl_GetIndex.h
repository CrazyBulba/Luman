#ifndef DEVCTRL_GETINDEX_H
#define DEVCTRL_GETINDEX_H

#include "devctrl_constants.h"

// GUI index (0-based) -> device position (1-based)
inline long guiToDevicePos(int guiIndex)
{
    return static_cast<long>(guiIndex) + 1;
}

// Device position (1-based) -> GUI index (0-based)
inline int devicePosToGui(long devicePos)
{
    return static_cast<int>(devicePos) - 1;
}

// Grating device position 1..4 -> panel constant for SetWaveLength / GetDispersion; 0 if invalid.
inline long gratingPanelFromPos(long devicePos)
{
    switch (devicePos)
    {
    case 1: return PANEL_GRATING1;
    case 2: return PANEL_GRATING2;
    case 3: return PANEL_GRATING3;
    case 4: return PANEL_GRATING4;
    default: return 0;
    }
}


inline int getFiltrIndex(long panel)
{
    int index = 0;
    switch (panel)
    {
    case 0:
        index = PANEL_FILTER1;
        break;
    case 1:
        index = PANEL_FILTER2;
        break;
    case 2:
        index = PANEL_FILTER3;
        break;
    case 3:
        index = PANEL_FILTER4;
        break;
    default:
        break;
    }

    return index;
}


inline int getMirrorIndex(long panel)
{
    int index = 0;
    switch (panel)
    {
    case 0:
        index = PANEL_MIRROR1;
        break;
    case 1:
        index = PANEL_MIRROR2;
        break;
    case 2:
        index = PANEL_MIRROR3;
        break;
    case 3:
        index = PANEL_MIRROR4;
        break;
    default:
        break;
    }

    return index;
}

#endif // DEVCTRL_GETINDEX_H
