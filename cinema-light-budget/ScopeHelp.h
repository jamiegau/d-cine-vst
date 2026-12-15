// SPDX-License-Identifier: MIT | https://github.com/jamiegau/d-cine-vst
#pragma once
#include "../shared/Canvas.h"

namespace cinema {
// The smallest panel has 1190 x 660 usable points. Keep both columns visible
// without scrolling or letting a click reach the graphs below the dialog.
inline void paintHelp(dcine::Canvas &g, int width, int height) {
    const int row = height >= 720 ? 66 : 60;
    const int panel = 164 + 7 * row;
    const int left = (width - 1120) / 2, top = (height - 60 - panel) / 2 + 60;
    constexpr int ink = 0xeff1f5, dim = 0xc2c7d0;
    g.roundBox(left - 2, top - 2, 1124, panel + 4, 10, 0x131416);
    g.roundBox(left, top, 1120, panel, 9, 0x303237);
    g.text(left + 26, top + 14, 20, ink, "Light Budget   /   Quick guide", true);
    g.text(left + 625, top + 19, 13, dim,
           "D-CINE.NET opens the manual. Close or Esc returns to the plots.");
    g.roundBox(left + 18, top + 48, 1084, 92, 5, 0x24262a);
    g.text(left + 30, top + 56, 14, 0xffbc74,
           "Light Budget gives an independent estimate. It does not replace the Barco HDR Lightbox LSB-430.", true);
    g.text(left + 30, top + 78, 13, ink,
           "Use it to find bright shots and make initial trims. Check the final grade in a suite with a light-steering projector.");
    g.text(left + 30, top + 98, 13, ink,
           "Prepare trailers, adverts and other HDR pre-show content for DCI HDR projection or direct-view LED screens.");
    g.text(left + 30, top + 118, 13, dim,
           "Making HDR finishing easier for producers gives cinemas more content and a reason to adopt a common HDR standard across brands.");
    g.box(left + 556, top + 154, 1, panel - 174, 0x4c5056);
    int x = left + 26, y = top + 152;
    auto entry = [&](const char *title, const char *a, const char *b) {
        g.text(x, y, 14, 0xffbc74, title, true);
        g.text(x, y + 20, 13, ink, a);
        g.text(x, y + 38, 13, dim, b);
        y += row;
    };
    entry("Measure a pass", "Cover the picture with one V2 adjustment clip and play it through.",
          "Open Scope selects Pass through. Extend V2 when you add footage.");
    entry("Live and Review", "Live follows the host clock (TC) or completed frames (Render).",
          "With Link off, drag to review stored readings. Live resumes following.");
    entry("Link, arrows and Max",
          "Link moves Resolve when you click or drag a graph. It needs local scripting.",
          "Arrows step through readings. Max jumps to that plot's highest value.");
    entry("All, 30 sec, 5 sec and Clear",
          "All fits the range. The other views zoom around the selected frame.",
          "Clear removes measurements. Replay after grading or changing limits.");
    entry("Peak and frame average",
          "Peak is the brightest pixel. Average is the mean over the entire frame.",
          "Nits measure luminance. The dashed line marks the selected limit.");
    entry("Budget used and Trim", "The largest active percentage sets the budget. Red marks excursions.",
          "Trim estimates a uniform exposure cut in stops. No grade is applied.");
    entry("Coverage and time", "Missing counts unmeasured frames. Over limit counts frames above 100%.",
          "Cached frames can skip analysis. OFX frame labels can differ from Edit.");
    x = left + 580;
    y = top + 152;
    entry("Inspector  /  Load starting values",
          "Select a projector or LED preset, then adjust limits for your venue.",
          "Confirm the final grade on the target display.");
    entry("Input and Linear 1.0",
          "Choose the full-range encoding reaching the effect. For linear input,",
          "set the nits at unity. Use the 48-nit LUT once on verified 100-nit SDR PQ.");
    entry("Display", "Budget panel adds readings. Limits marks hot and dark pixels.",
          "False colour shows zones. Use Pass through for a clean picture.");
    entry("Peak, frame mean and active black",
          "Set peak for the brightest pixel and mean for sustained frame light.",
          "Active black sets the lowest visible nonzero level.");
    entry("Diffuse white and highlight budget",
          "Diffuse white is the reference for ordinary whites. Highlight budget",
          "limits mean light above that reference. Zero disables this limit.");
    entry("Light budget map", "Amber shows where light demand is concentrated. Grey shows context.",
          "The shares below the plots compare peak, average and highlight limits.");
    entry("Clipping and shadow maps",
          "Red flags pixels above peak. Blue flags nonzero values below black.",
          "These maps show risk. Replay a frame to refresh an expired map.");
}
} // namespace cinema
