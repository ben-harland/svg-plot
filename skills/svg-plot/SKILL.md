---
name: svg-plot
description: Use when plotting data from a C++ application as an SVG image (line plots with two axes, linear or logarithmic, multiple series with a legend, minor subdivisions and arbitrary reference lines). Covers how to fetch the svg-plot single-header library and how to write plotting code with it.
---

# svg-plot

svg-plot is a single-header C++ library that renders data plots as SVG
images. Use it when a C++ program needs to produce a chart: it supports
two-axis line plots, linear or logarithmic scales with arbitrary start/end
values and tick counts, minor subdivision lines, arbitrary reference lines,
multiple data series in different colors with an automatic legend, and
configurable styling (colors, fonts, margins, aspect ratio). It has no
dependencies beyond the C++ standard library.

## Getting the library

First, check if svg-plot.h already exists in the current project.

If you can't find it locally, get it at https://github.com/ben-harland/svg-plot.
To add it to a project, download just the header:

```sh
curl -fsSL -o svg-plot.h \
  https://raw.githubusercontent.com/ben-harland/svg-plot/main/svg-plot/svg-plot.h
```

Then `#include "svg-plot.h"` in the source file that draws the plot. There is
nothing to compile or link separately; the header is self-contained. Any
C++17-capable compiler works, e.g. `clang++ -std=c++17 main.cpp`.

## How to use it

### Basic plot

Create a `svg_plot::Plot`, configure the two axes, add one or more series,
then save the SVG:

```cpp
#include "svg-plot.h"
#include <math.h>
#include <vector>

int main() {
  svg_plot::Plot plot;

  // Axis: start value, end value, number of tick marks, axis title.
  plot.SetXAxis({.start = 0.0, .end = 10.0, .markings = 6, .label = "x"});
  plot.SetYAxis({.start = -1.0, .end = 1.0, .markings = 5, .label = "sin(x)"});

  std::vector<std::pair<double, double>> sine;
  for (int i = 0; i <= 100; i++) {
    double x = 10.0 * i / 100.0;
    sine.push_back({x, sin(x)});
  }
  plot.AddSeries("sine", sine);

  plot.SaveToFile("sine.svg");   // returns false on failure to open the file
  return 0;
}
```

### Multiple series and the legend

Call `AddSeries` once per data series. Each series gets the next color from
the style's palette automatically, and a legend box describing which color is
which is drawn in the top-right corner. To choose colors explicitly, pass a
`svg_plot::Color`:

```cpp
plot.AddSeries("measured", points, svg_plot::Color("#e91e63"));
plot.AddSeries("model", modelPoints, svg_plot::Color("#00bcd4"));
```

Series names appear in the legend, so give them meaningful names.

### Logarithmic axes

Set `logarithmic = true` on an axis. Start and end must be positive; ticks are
placed at decade values within the range and labelled with their actual values:

```cpp
svg_plot::AxisConfig x;
x.start = 1.0;
x.end = 1000.0;
x.markings = 4;          // ticks at 1, 10, 100, 1000
x.logarithmic = true;
x.label = "frequency (Hz)";
plot.SetXAxis(x);
```

The two axes are independent: one can be log while the other is linear.

Tick labels default to `%g` formatting on both linear and logarithmic axes;
change `AxisConfig::tickFormat` to any printf format (e.g. `"%.2f"`).

### Subdivisions and reference lines

Set `subdivisions` on an axis to add minor lines between its major ticks.
Linear axes space them equally in value; log axes subdivide each decade, so
10 subdivisions between the 10 and 100 ticks gives lines at 10, 20, ... 100.

```cpp
svg_plot::AxisConfig x;
x.start = 1.0;
x.end = 1000.0;
x.markings = 4;
x.subdivisions = 10;
x.logarithmic = true;
plot.SetXAxis(x);

svg_plot::Style &style = plot.GetStyle();
style.subdivisionColor = svg_plot::Color("#bbbbbb");
```

If `subdivisionColor` is left unset (empty hex string), subdivision lines use
`gridColor` at 50% opacity; an explicit `subdivisionColor` is drawn fully
opaque. Use `AddLine` for arbitrary reference lines. Coordinates are data
values, so the library handles whatever scale each axis uses. These lines are
drawn behind the series and do not appear in the legend:

```cpp
plot.AddLine(200.0, 0.0, 200.0, 100.0, svg_plot::Color("#d62728"));
```

### Configuring the look

Everything visual has a sane default and can be changed through
`plot.GetStyle()` (returns a mutable `svg_plot::Style&`):

```cpp
svg_plot::Style &style = plot.GetStyle();
style.title = "Frequency response";        // optional plot title
style.background = svg_plot::Color("#222831");
style.gridColor = svg_plot::Color("#393e46");
style.subdivisionColor = svg_plot::Color("#bbbbbb");
style.axisColor = svg_plot::Color("#eeeeee");
style.textColor = svg_plot::Color("#eeeeee");
style.seriesColors = {svg_plot::Color("#ffd369")};  // palette for auto colors
style.lineWidth = 3.0;
style.fontSize = 14.0;
style.fontFamily = "serif";
style.showGrid = false;    // hide the background grid
style.showLegend = false;  // hide the legend box
style.widthInches = 8.0;   // image size in inches; default 8 x 6 (4:3)
style.heightInches = 4.0;
style.marginLeftInches = 0.6;   // margins; defaults are small
```

### Getting the SVG as a string

Use `plot.ToString()` instead of `SaveToFile` when the SVG is needed in
memory (e.g. to embed it in another document or send it over a network).

## Tips for agents

- The library needs C++17 (designated initializers are used in the examples).
- Always set the axis ranges explicitly; the defaults are 0..1.
- If the user wants a custom look, set only the `Style` fields that differ
  from the defaults - every field already has a reasonable value.
- To regenerate the library's own example/test images, run `./build-tests`
  in a checkout of the repository; outputs land in `tests/output/`.
