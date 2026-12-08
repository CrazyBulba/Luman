#ifndef DEVCTRL_GETINDEX_H
#define DEVCTRL_GETINDEX_H

#include "devctrl/devctrl_constants.h"


int getGrattingIndex(long panel)
{
    int index = 0;
    switch (panel)
    {
    case 0:
        index = PANEL_GRATING1;
        break;
    case 1:
        index = PANEL_GRATING2;
        break;
    case 2:
        index = PANEL_GRATING3;
        break;
    case 3:
        index = PANEL_GRATING4;
        break;
    default:
        break;
    }

    return index;
}


int getFiltrIndex(long panel)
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


int getMirrorIndex(long panel)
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
