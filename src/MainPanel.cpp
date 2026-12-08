#include "MainPanel.h"

void MainPanel::render(
    const Rect& bounds) const
{
    Panel::renderRectangle(
        bounds,
        0.075f,
        0.075f,
        0.075f
    );
}