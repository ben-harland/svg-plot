// svg-plot.h - single-header C++ library for plotting data as SVG.
#ifndef SVG_PLOT_H
#define SVG_PLOT_H

#include <math.h>
#include <stdarg.h>

#include <fstream>
#include <sstream>
#include <string>
#include <vector>

namespace svg_plot {

/// A simple RGB color stored as an SVG hex string, e.g. "#ff0000".
struct Color {
  std::string hex;

  Color() : hex("#000000") {}
  Color(const std::string &hex_) : hex(hex_) {}
};

/// Configuration of a single axis (X or Y).
struct AxisConfig {
  double start = 0.0;         ///< value at the axis origin
  double end = 1.0;           ///< value at the end of the axis
  int markings = 6;           ///< number of tick marks along the axis
  bool logarithmic = false;   ///< logarithmic scale (start/end must be > 0)
  std::string label;          ///< axis title, drawn next to the axis
  std::string tickFormat = "%g"; ///< printf format for tick labels
};

/// All visual settings of a plot. Every field has a sane default.
struct Style {
  double widthInches = 8.0;        ///< image width in inches
  double heightInches = 6.0;       ///< image height in inches (4:3 by default)
  Color background = Color("#ffffff");
  Color gridColor = Color("#dddddd");
  Color axisColor = Color("#333333");
  Color textColor = Color("#000000");
  std::vector<Color> seriesColors = {
      Color("#1f77b4"), Color("#d62728"), Color("#2ca02c"), Color("#ff7f0e"),
      Color("#9467bd"), Color("#8c564b"), Color("#e377c2"), Color("#7f7f7f")};
  double lineWidth = 2.0;
  double fontSize = 12.0;
  double titleFontSize = 16.0;
  std::string fontFamily = "sans-serif";
  std::string title;               ///< optional plot title
  bool showGrid = true;
  bool showLegend = true;
  double marginLeftInches = 0.6;   ///< small margin for axis labels
  double marginRightInches = 0.2;
  double marginTopInches = 0.3;
  double marginBottomInches = 0.5;
};

/// One named data series plotted in a single color.
struct Series {
  std::string name;
  std::vector<std::pair<double, double>> points;
  Color color;
};

inline std::string FormatTick(const std::string &format, double value) {
  char buffer[64];
  snprintf(buffer, sizeof(buffer), format.c_str(), value);
  return std::string(buffer);
}

/// Formats a tick label on a logarithmic axis as 10^k.
inline std::string FormatLogTick(double exponent) {
  std::ostringstream out;
  out << "10^" << static_cast<int>(lround(exponent));
  return out.str();
}

/// Escapes text so it is safe inside SVG/XML content.
inline std::string EscapeXml(const std::string &text) {
  std::string out;
  for (char c : text) {
    switch (c) {
    case '&': out += "&amp;"; break;
    case '<': out += "&lt;"; break;
    case '>': out += "&gt;"; break;
    case '"': out += "&quot;"; break;
    default: out += c; break;
    }
  }
  return out;
}

/// A two-axis plot rendered as an SVG image.
class Plot {
public:
  Plot() {}

  /// Sets the configuration of the horizontal (X) axis.
  void SetXAxis(const AxisConfig &config) { _xAxis = config; }

  /// Sets the configuration of the vertical (Y) axis.
  void SetYAxis(const AxisConfig &config) { _yAxis = config; }

  /// Returns a mutable reference to the style, for configuring the plot.
  Style &GetStyle() { return _style; }

  /// Adds a data series. If no explicit color was set, the next default
  /// color from the style palette is used.
  void AddSeries(const std::string &name,
                 const std::vector<std::pair<double, double>> &points) {
    Series series;
    series.name = name;
    series.points = points;
    series.color = _style.seriesColors[_series.size() % _style.seriesColors.size()];
    _series.push_back(series);
  }

  /// Adds a data series with an explicit color.
  void AddSeries(const std::string &name,
                 const std::vector<std::pair<double, double>> &points,
                 const Color &color) {
    Series series;
    series.name = name;
    series.points = points;
    series.color = color;
    _series.push_back(series);
  }

  /// Renders the plot and returns the SVG document as a string.
  std::string ToString() const {
    const double dpi = 96.0;
    const double width = _style.widthInches * dpi;
    const double height = _style.heightInches * dpi;
    const double left = _style.marginLeftInches * dpi;
    const double right = width - _style.marginRightInches * dpi;
    const double top = _style.marginTopInches * dpi;
    const double bottom = height - _style.marginBottomInches * dpi;

    std::ostringstream out;
    out << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n";
    out << "<svg width=\"" << _style.widthInches << "in\" height=\""
        << _style.heightInches << "in\" viewBox=\"0 0 " << width << " "
        << height << "\" xmlns=\"http://www.w3.org/2000/svg\">\n";

    out << "<rect x=\"0\" y=\"0\" width=\"" << width << "\" height=\""
        << height << "\" fill=\"" << _style.background.hex << "\"/>\n";

    if (!_style.title.empty()) {
      out << "<text x=\"" << (width / 2) << "\" y=\"" << (top - 6)
          << "\" font-family=\"" << _style.fontFamily << "\" font-size=\""
          << _style.titleFontSize << "\" fill=\"" << _style.textColor.hex
          << "\" text-anchor=\"middle\">" << EscapeXml(_style.title)
          << "</text>\n";
    }

    WriteGridAndTicks(out, left, right, top, bottom);
    WriteSeries(out, left, right, top, bottom);
    WriteAxisLines(out, left, right, top, bottom);
    WriteAxisLabels(out, left, right, top, bottom, height);
    if (_style.showLegend) {
      WriteLegend(out, right, top);
    }

    out << "</svg>\n";
    return out.str();
  }

  /// Renders the plot and writes it to a file. Returns true on success.
  bool SaveToFile(const std::string &path) const {
    std::ofstream file(path.c_str());
    if (!file.is_open()) {
      return false;
    }
    file << ToString();
    return file.good();
  }

private:
  double NormalizeX(double value) const {
    if (_xAxis.logarithmic) {
      double lo = log10(_xAxis.start);
      double hi = log10(_xAxis.end);
      return (log10(value) - lo) / (hi - lo);
    }
    return (value - _xAxis.start) / (_xAxis.end - _xAxis.start);
  }

  double NormalizeY(double value) const {
    if (_yAxis.logarithmic) {
      double lo = log10(_yAxis.start);
      double hi = log10(_yAxis.end);
      return (log10(value) - lo) / (hi - lo);
    }
    return (value - _yAxis.start) / (_yAxis.end - _yAxis.start);
  }

  double PixelX(double value, double left, double right) const {
    return left + NormalizeX(value) * (right - left);
  }

  double PixelY(double value, double top, double bottom) const {
    return bottom - NormalizeY(value) * (bottom - top);
  }

  std::vector<double> TickValues(const AxisConfig &axis) const {
    std::vector<double> values;
    int count = axis.markings < 2 ? 2 : axis.markings;
    for (int i = 0; i < count; i++) {
      double t = static_cast<double>(i) / static_cast<double>(count - 1);
      if (axis.logarithmic) {
        double lo = log10(axis.start);
        double hi = log10(axis.end);
        values.push_back(pow(10.0, lo + t * (hi - lo)));
      }
      else {
        values.push_back(axis.start + t * (axis.end - axis.start));
      }
    }
    return values;
  }

  void WriteGridAndTicks(std::ostringstream &out, double left, double right,
                         double top, double bottom) const {
    const double tickLength = 4.0;
    for (double value : TickValues(_xAxis)) {
      double x = PixelX(value, left, right);
      if (_style.showGrid) {
        out << "<line x1=\"" << x << "\" y1=\"" << top << "\" x2=\"" << x
            << "\" y2=\"" << bottom << "\" stroke=\"" << _style.gridColor.hex
            << "\" stroke-width=\"1\"/>\n";
      }
      out << "<line x1=\"" << x << "\" y1=\"" << bottom << "\" x2=\"" << x
          << "\" y2=\"" << (bottom + tickLength) << "\" stroke=\""
          << _style.axisColor.hex << "\" stroke-width=\"1\"/>\n";
      std::string label = _xAxis.logarithmic
                              ? FormatLogTick(log10(value))
                              : FormatTick(_xAxis.tickFormat, value);
      out << "<text x=\"" << x << "\" y=\"" << (bottom + tickLength + 14)
          << "\" font-family=\"" << _style.fontFamily << "\" font-size=\""
          << _style.fontSize << "\" fill=\"" << _style.textColor.hex
          << "\" text-anchor=\"middle\">" << EscapeXml(label) << "</text>\n";
    }
    for (double value : TickValues(_yAxis)) {
      double y = PixelY(value, top, bottom);
      if (_style.showGrid) {
        out << "<line x1=\"" << left << "\" y1=\"" << y << "\" x2=\"" << right
            << "\" y2=\"" << y << "\" stroke=\"" << _style.gridColor.hex
            << "\" stroke-width=\"1\"/>\n";
      }
      out << "<line x1=\"" << (left - tickLength) << "\" y1=\"" << y
          << "\" x2=\"" << left << "\" y2=\"" << y << "\" stroke=\""
          << _style.axisColor.hex << "\" stroke-width=\"1\"/>\n";
      std::string label = _yAxis.logarithmic
                              ? FormatLogTick(log10(value))
                              : FormatTick(_yAxis.tickFormat, value);
      out << "<text x=\"" << (left - tickLength - 4) << "\" y=\"" << (y + 4)
          << "\" font-family=\"" << _style.fontFamily << "\" font-size=\""
          << _style.fontSize << "\" fill=\"" << _style.textColor.hex
          << "\" text-anchor=\"end\">" << EscapeXml(label) << "</text>\n";
    }
  }

  void WriteSeries(std::ostringstream &out, double left, double right,
                   double top, double bottom) const {
    for (const Series &series : _series) {
      if (series.points.empty()) {
        continue;
      }
      out << "<polyline fill=\"none\" stroke=\"" << series.color.hex
          << "\" stroke-width=\"" << _style.lineWidth << "\" points=\"";
      for (size_t i = 0; i < series.points.size(); i++) {
        double x = PixelX(series.points[i].first, left, right);
        double y = PixelY(series.points[i].second, top, bottom);
        if (i > 0) {
          out << " ";
        }
        out << x << "," << y;
      }
      out << "\"/>\n";
    }
  }

  void WriteAxisLines(std::ostringstream &out, double left, double right,
                      double top, double bottom) const {
    out << "<line x1=\"" << left << "\" y1=\"" << bottom << "\" x2=\""
        << right << "\" y2=\"" << bottom << "\" stroke=\""
        << _style.axisColor.hex << "\" stroke-width=\"1.5\"/>\n";
    out << "<line x1=\"" << left << "\" y1=\"" << top << "\" x2=\"" << left
        << "\" y2=\"" << bottom << "\" stroke=\"" << _style.axisColor.hex
        << "\" stroke-width=\"1.5\"/>\n";
  }

  void WriteAxisLabels(std::ostringstream &out, double left, double right,
                       double top, double bottom, double height) const {
    if (!_xAxis.label.empty()) {
      out << "<text x=\"" << ((left + right) / 2) << "\" y=\"" << (height - 8)
          << "\" font-family=\"" << _style.fontFamily << "\" font-size=\""
          << _style.fontSize << "\" fill=\"" << _style.textColor.hex
          << "\" text-anchor=\"middle\">" << EscapeXml(_xAxis.label)
          << "</text>\n";
    }
    if (!_yAxis.label.empty()) {
      double x = 14;
      double y = (top + bottom) / 2;
      out << "<text x=\"" << x << "\" y=\"" << y
          << "\" font-family=\"" << _style.fontFamily << "\" font-size=\""
          << _style.fontSize << "\" fill=\"" << _style.textColor.hex
          << "\" text-anchor=\"middle\" transform=\"rotate(-90 " << x << " "
          << y << ")\">" << EscapeXml(_yAxis.label) << "</text>\n";
    }
  }

  void WriteLegend(std::ostringstream &out, double right, double top) const {
    if (_series.empty()) {
      return;
    }
    const double sampleLength = 24.0;
    const double rowHeight = _style.fontSize + 8.0;
    double textWidth = 0.0;
    for (const Series &series : _series) {
      if (series.name.size() > textWidth) {
        textWidth = static_cast<double>(series.name.size());
      }
    }
    textWidth *= _style.fontSize * 0.6;
    double boxWidth = sampleLength + 8.0 + textWidth + 10.0;
    double boxHeight = _series.size() * rowHeight + 8.0;
    double x = right - boxWidth;
    double y = top + 6.0;

    out << "<rect x=\"" << x << "\" y=\"" << y << "\" width=\"" << boxWidth
        << "\" height=\"" << boxHeight
        << "\" fill=\"" << _style.background.hex << "\" stroke=\""
        << _style.gridColor.hex << "\" stroke-width=\"1\"/>\n";
    for (size_t i = 0; i < _series.size(); i++) {
      double rowY = y + 4.0 + static_cast<double>(i) * rowHeight + rowHeight / 2;
      out << "<line x1=\"" << (x + 6) << "\" y1=\"" << rowY << "\" x2=\""
          << (x + 6 + sampleLength) << "\" y2=\"" << rowY << "\" stroke=\""
          << _series[i].color.hex << "\" stroke-width=\"" << _style.lineWidth
          << "\"/>\n";
      out << "<text x=\"" << (x + 6 + sampleLength + 6) << "\" y=\""
          << (rowY + _style.fontSize / 3) << "\" font-family=\""
          << _style.fontFamily << "\" font-size=\"" << _style.fontSize
          << "\" fill=\"" << _style.textColor.hex << "\">"
          << EscapeXml(_series[i].name) << "</text>\n";
    }
  }

  AxisConfig _xAxis;
  AxisConfig _yAxis;
  Style _style;
  std::vector<Series> _series;
};

} // namespace svg_plot

#endif // SVG_PLOT_H
