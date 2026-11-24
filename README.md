# svg-plot

`svg-plot` is a single-header C++ library for plotting data as SVG images.

> This is a building block for my personal AI-driven DSP experiments. The only
> reason it's publicly available on GitHub is so that agents running in heavily
> constrained containers can easily access it without credentials (don't let
> agents run loose on your system with full disk access, people!) I don't claim
> this is well designed or fit for production use, but feel free to use it as
> you wish in your projects.

## Scope

- Two-axis plots (X and Y) with configurable axis titles, start/end values,
  number of tick markings, and tick label formatting.
- Linear or logarithmic scales on each axis, independently.
- Multiple data series in the same plot, each drawn in its own color, with an
  automatic legend describing what each color represents.
- Sane defaults for everything (colors, font size and family, grid, margins,
  8 inch width, 4:3 aspect ratio, white background), all configurable through
  the `Style` struct.

Out of scope: bar charts, scatter markers, interactive elements, raster
output. The library only produces static line plots as SVG strings or files.

## Agent skill

This repository ships an OpenCode (or other coding-agent) skill in
`skills/svg-plot/SKILL.md` that teaches coding agents how to download and use
this library to create SVG plots from C++ applications. To let your agent
plot data with svg-plot, copy that directory into your agent's skill
location:

```sh
# OpenCode: project-level skills
mkdir -p .opencode/skill
cp -r /path/to/svg-plot/skills/svg-plot .opencode/skill/

# OpenCode: user-level skills
cp -r /path/to/svg-plot/skills/svg-plot ~/.config/opencode/skill/
```

Other coding agent applications have equivalent skill/agent-instructions
directories; copy the `svg-plot` folder (or just the `SKILL.md` contents)
into the appropriate place there. The skill is self-contained: it explains
how to fetch the header from GitHub and how to write plotting code with it.

## Usage

Include the header (it has no dependencies beyond the standard library):

```cpp
#include "svg-plot.h"
```

### Minimal example

```cpp
#include "svg-plot.h"
#include <math.h>

int main() {
  svg_plot::Plot plot;

  plot.SetXAxis({.start = 0.0, .end = 10.0, .markings = 6, .label = "x"});
  plot.SetYAxis({.start = -1.0, .end = 1.0, .markings = 5, .label = "sin(x)"});

  std::vector<std::pair<double, double>> sine;
  for (int i = 0; i <= 100; i++) {
    double x = 10.0 * i / 100.0;
    sine.push_back({x, sin(x)});
  }
  plot.AddSeries("sine", sine);

  plot.SaveToFile("sine.svg");
  return 0;
}
```

### Multiple series, custom style, logarithmic axis

```cpp
svg_plot::Plot plot;

svg_plot::AxisConfig x;
x.start = 1.0;
x.end = 1000.0;
x.markings = 4;
x.logarithmic = true;
x.label = "frequency (Hz)";
plot.SetXAxis(x);

svg_plot::AxisConfig y;
y.start = 0.0;
y.end = 100.0;
y.markings = 6;
y.label = "amplitude";
plot.SetYAxis(y);

plot.AddSeries("signal A", pointsA);
plot.AddSeries("signal B", pointsB);

svg_plot::Style &style = plot.GetStyle();
style.title = "Frequency response";
style.background = svg_plot::Color("#f8f8f8");
style.lineWidth = 1.5;

std::string svg = plot.ToString();
```

Every field of `svg_plot::Style` and `svg_plot::AxisConfig` has a default
value; you only need to set what you want to change. The aspect ratio is
controlled by `widthInches` / `heightInches` (8 x 6 by default).

## Testing

Run `./build-tests` in this directory. It builds and runs the test program in
`tests/`, which writes one `.svg` per test case into `tests/output/` together
with a matching `.txt` file describing what the image is supposed to show.
