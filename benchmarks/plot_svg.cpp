// plot_svg.cpp
// =========================================================================
// Turn benchmarks/results/benchmark_results.csv into self-contained SVG line
// charts for Section 4 of the report -- NO external plotting library needed.
//
// Produces (into both benchmarks/results/ and report/):
//   plot_query_time.svg   (log y)   plot_memory.svg
//   plot_build_time.svg              plot_throughput.svg
// =========================================================================
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#if defined(_WIN32)
#include <direct.h>
#define MKDIR(p) _mkdir(p)
#else
#include <sys/stat.h>
#define MKDIR(p) mkdir(p, 0755)
#endif

struct Pt { double x, y; };

static const char* COLORS[3] = {"#d1495b", "#2e86ab", "#3fa34d"};
static const char* NAMES[3]  = {"DynamicArray", "Trie", "BitsetIndex"};

// series[structure] -> list of (N, value)
typedef std::map<std::string, std::vector<Pt> > Series;

static Series readColumn(const std::string& csvPath, const std::string& col) {
    std::ifstream in(csvPath.c_str());
    Series out;
    std::string header;
    if (!std::getline(in, header)) return out;

    // map column name -> index
    std::vector<std::string> cols;
    std::stringstream hs(header);
    std::string c;
    while (std::getline(hs, c, ',')) cols.push_back(c);
    int structIdx = -1, nIdx = -1, valIdx = -1;
    for (size_t i = 0; i < cols.size(); ++i) {
        if (cols[i] == "structure") structIdx = (int)i;
        if (cols[i] == "N") nIdx = (int)i;
        if (cols[i] == col) valIdx = (int)i;
    }
    if (structIdx < 0 || nIdx < 0 || valIdx < 0) return out;

    std::string line;
    while (std::getline(in, line)) {
        if (line.empty()) continue;
        std::vector<std::string> f;
        std::stringstream ls(line);
        std::string tok;
        while (std::getline(ls, tok, ',')) f.push_back(tok);
        if ((int)f.size() <= valIdx) continue;
        Pt p;
        p.x = std::atof(f[nIdx].c_str());
        p.y = std::atof(f[valIdx].c_str());
        out[f[structIdx]].push_back(p);
    }
    return out;
}

static void writeSvg(const std::string& fname, const std::string& title,
                     const std::string& ylabel, const Series& series,
                     bool logY) {
    const int W = 720, H = 460;
    const int L = 80, R = 180, T = 50, B = 70;  // margins (R leaves room for legend)
    const int pw = W - L - R, ph = H - T - B;

    // data ranges
    double minX = 1e18, maxX = -1e18, minY = 1e18, maxY = -1e18;
    for (Series::const_iterator it = series.begin(); it != series.end(); ++it)
        for (size_t i = 0; i < it->second.size(); ++i) {
            double x = it->second[i].x, y = it->second[i].y;
            if (x < minX) minX = x; if (x > maxX) maxX = x;
            double yt = logY ? (y > 0 ? std::log10(y) : 0) : y;
            if (yt < minY) minY = yt; if (yt > maxY) maxY = yt;
        }
    if (minX == maxX) maxX = minX + 1;
    if (minY == maxY) maxY = minY + 1;
    double padY = (maxY - minY) * 0.08;
    minY -= padY; maxY += padY;
    if (!logY && minY > 0) minY = 0;

    std::ostringstream s;
    s << "<svg xmlns='http://www.w3.org/2000/svg' width='" << W << "' height='"
      << H << "' font-family='Segoe UI,Arial,sans-serif'>\n";
    s << "<rect width='" << W << "' height='" << H << "' fill='white'/>\n";
    s << "<text x='" << W / 2 << "' y='28' text-anchor='middle' font-size='18' "
         "font-weight='bold'>" << title << "</text>\n";

    // axes
    s << "<line x1='" << L << "' y1='" << T << "' x2='" << L << "' y2='"
      << (T + ph) << "' stroke='#333'/>\n";
    s << "<line x1='" << L << "' y1='" << (T + ph) << "' x2='" << (L + pw)
      << "' y2='" << (T + ph) << "' stroke='#333'/>\n";

    // y gridlines + labels (5 ticks)
    for (int k = 0; k <= 5; ++k) {
        double yv = minY + (maxY - minY) * k / 5.0;
        int py = T + ph - (int)(ph * (yv - minY) / (maxY - minY));
        double shown = logY ? std::pow(10.0, yv) : yv;
        s << "<line x1='" << L << "' y1='" << py << "' x2='" << (L + pw)
          << "' y2='" << py << "' stroke='#eee'/>\n";
        char buf[32];
        if (shown >= 1000) std::snprintf(buf, sizeof(buf), "%.0f", shown);
        else if (shown >= 1) std::snprintf(buf, sizeof(buf), "%.1f", shown);
        else std::snprintf(buf, sizeof(buf), "%.2f", shown);
        s << "<text x='" << (L - 8) << "' y='" << (py + 4)
          << "' text-anchor='end' font-size='11' fill='#555'>" << buf
          << "</text>\n";
    }
    // x labels
    for (Series::const_iterator it = series.begin(); it != series.end(); ++it) {
        for (size_t i = 0; i < it->second.size(); ++i) {
            double x = it->second[i].x;
            int px = L + (int)(pw * (x - minX) / (maxX - minX));
            char buf[32];
            std::snprintf(buf, sizeof(buf), "%.0fk", x / 1000.0);
            s << "<text x='" << px << "' y='" << (T + ph + 20)
              << "' text-anchor='middle' font-size='11' fill='#555'>" << buf
              << "</text>\n";
        }
        break;  // one set of x labels is enough
    }
    s << "<text x='" << (L + pw / 2) << "' y='" << (H - 18)
      << "' text-anchor='middle' font-size='13'>N (number of words)</text>\n";
    s << "<text x='18' y='" << (T + ph / 2)
      << "' text-anchor='middle' font-size='13' transform='rotate(-90 18 "
      << (T + ph / 2) << ")'>" << ylabel << "</text>\n";

    // series polylines + points + legend
    int ci = 0, legendY = T + 10;
    for (int idx = 0; idx < 3; ++idx) {
        Series::const_iterator it = series.find(NAMES[idx]);
        const char* color = COLORS[idx % 3];
        if (it == series.end() || it->second.empty()) { ci++; continue; }
        std::ostringstream poly;
        for (size_t i = 0; i < it->second.size(); ++i) {
            double x = it->second[i].x, y = it->second[i].y;
            double yt = logY ? (y > 0 ? std::log10(y) : minY) : y;
            int px = L + (int)(pw * (x - minX) / (maxX - minX));
            int py = T + ph - (int)(ph * (yt - minY) / (maxY - minY));
            poly << px << ',' << py << ' ';
        }
        s << "<polyline fill='none' stroke='" << color
          << "' stroke-width='2.5' points='" << poly.str() << "'/>\n";
        for (size_t i = 0; i < it->second.size(); ++i) {
            double x = it->second[i].x, y = it->second[i].y;
            double yt = logY ? (y > 0 ? std::log10(y) : minY) : y;
            int px = L + (int)(pw * (x - minX) / (maxX - minX));
            int py = T + ph - (int)(ph * (yt - minY) / (maxY - minY));
            s << "<circle cx='" << px << "' cy='" << py
              << "' r='4' fill='" << color << "'/>\n";
        }
        // legend entry
        s << "<rect x='" << (L + pw + 20) << "' y='" << legendY
          << "' width='14' height='14' fill='" << color << "'/>\n";
        s << "<text x='" << (L + pw + 40) << "' y='" << (legendY + 12)
          << "' font-size='12'>" << NAMES[idx] << "</text>\n";
        legendY += 24;
        ci++;
    }
    s << "</svg>\n";

    // write to report/ and benchmarks/results/
    const char* dirs[2] = {"report", "benchmarks/results"};
    for (int d = 0; d < 2; ++d) {
        MKDIR(dirs[d]);
        std::string p = std::string(dirs[d]) + "/" + fname;
        std::ofstream out(p.c_str());
        out << s.str();
    }
    std::cout << "saved " << fname << "\n";
}

// Grouped bar chart (histogram): one group per N value, 3 bars per group
// (one per structure).  Used to add the histogram view the brief rewards.
static void writeBarChart(const std::string& fname, const std::string& title,
                          const std::string& ylabel, const Series& series,
                          bool logY) {
    const int W = 760, H = 470;
    const int L = 80, R = 180, T = 50, B = 70;
    const int pw = W - L - R, ph = H - T - B;

    // collect sorted unique x (N) values and the global y range
    std::vector<double> xs;
    double minY = 1e18, maxY = -1e18;
    for (int idx = 0; idx < 3; ++idx) {
        Series::const_iterator it = series.find(NAMES[idx]);
        if (it == series.end()) continue;
        for (size_t i = 0; i < it->second.size(); ++i) {
            double xv = it->second[i].x, yv = it->second[i].y;
            bool seen = false;
            for (size_t k = 0; k < xs.size(); ++k) if (xs[k] == xv) seen = true;
            if (!seen) xs.push_back(xv);
            double yt = logY ? (yv > 0 ? std::log10(yv) : 0) : yv;
            if (yt < minY) minY = yt;
            if (yt > maxY) maxY = yt;
        }
    }
    std::sort(xs.begin(), xs.end());
    if (xs.empty()) return;
    if (logY) { minY -= 0.4; }                 // give the smallest bar some height
    else      { minY = 0; }
    maxY += (maxY - minY) * 0.12;
    if (minY == maxY) maxY = minY + 1;

    std::ostringstream s;
    s << "<svg xmlns='http://www.w3.org/2000/svg' width='" << W << "' height='"
      << H << "' font-family='Segoe UI,Arial,sans-serif'>\n";
    s << "<rect width='" << W << "' height='" << H << "' fill='white'/>\n";
    s << "<text x='" << W / 2 << "' y='28' text-anchor='middle' font-size='18' "
         "font-weight='bold'>" << title << "</text>\n";
    // axes
    s << "<line x1='" << L << "' y1='" << T << "' x2='" << L << "' y2='"
      << (T + ph) << "' stroke='#333'/>\n";
    s << "<line x1='" << L << "' y1='" << (T + ph) << "' x2='" << (L + pw)
      << "' y2='" << (T + ph) << "' stroke='#333'/>\n";
    // y gridlines + labels
    for (int k = 0; k <= 5; ++k) {
        double yv = minY + (maxY - minY) * k / 5.0;
        int py = T + ph - (int)(ph * (yv - minY) / (maxY - minY));
        double shown = logY ? std::pow(10.0, yv) : yv;
        s << "<line x1='" << L << "' y1='" << py << "' x2='" << (L + pw)
          << "' y2='" << py << "' stroke='#eee'/>\n";
        char buf[32];
        if (shown >= 1000) std::snprintf(buf, sizeof(buf), "%.0f", shown);
        else if (shown >= 1) std::snprintf(buf, sizeof(buf), "%.1f", shown);
        else std::snprintf(buf, sizeof(buf), "%.2f", shown);
        s << "<text x='" << (L - 8) << "' y='" << (py + 4)
          << "' text-anchor='end' font-size='11' fill='#555'>" << buf << "</text>\n";
    }

    int groups = (int)xs.size();
    double groupW = (double)pw / groups;
    double barW = groupW * 0.72 / 3.0;         // 3 bars per group
    for (int g = 0; g < groups; ++g) {
        double gx = L + groupW * (g + 0.5);     // group centre
        // x-group label
        char xb[32]; std::snprintf(xb, sizeof(xb), "%.0fk", xs[g] / 1000.0);
        s << "<text x='" << (int)gx << "' y='" << (T + ph + 20)
          << "' text-anchor='middle' font-size='12' fill='#333'>" << xb << "</text>\n";
        for (int idx = 0; idx < 3; ++idx) {
            Series::const_iterator it = series.find(NAMES[idx]);
            if (it == series.end()) continue;
            double yv = -1;
            for (size_t i = 0; i < it->second.size(); ++i)
                if (it->second[i].x == xs[g]) yv = it->second[i].y;
            if (yv < 0) continue;
            double yt = logY ? (yv > 0 ? std::log10(yv) : minY) : yv;
            double bx = gx - groupW * 0.36 + idx * barW;
            int top = T + ph - (int)(ph * (yt - minY) / (maxY - minY));
            int h = (T + ph) - top;
            s << "<rect x='" << (int)bx << "' y='" << top << "' width='"
              << (int)(barW * 0.9) << "' height='" << h << "' fill='"
              << COLORS[idx] << "'/>\n";
            // value label above the bar
            char vb[32];
            if (yv >= 100) std::snprintf(vb, sizeof(vb), "%.0f", yv);
            else std::snprintf(vb, sizeof(vb), "%.1f", yv);
            s << "<text x='" << (int)(bx + barW * 0.45) << "' y='" << (top - 3)
              << "' text-anchor='middle' font-size='9' fill='#333'>" << vb << "</text>\n";
        }
    }
    // axis titles + legend
    s << "<text x='" << (L + pw / 2) << "' y='" << (H - 16)
      << "' text-anchor='middle' font-size='13'>N (number of words)</text>\n";
    s << "<text x='18' y='" << (T + ph / 2)
      << "' text-anchor='middle' font-size='13' transform='rotate(-90 18 "
      << (T + ph / 2) << ")'>" << ylabel << "</text>\n";
    int legendY = T + 10;
    for (int idx = 0; idx < 3; ++idx) {
        s << "<rect x='" << (L + pw + 20) << "' y='" << legendY
          << "' width='14' height='14' fill='" << COLORS[idx] << "'/>\n";
        s << "<text x='" << (L + pw + 40) << "' y='" << (legendY + 12)
          << "' font-size='12'>" << NAMES[idx] << "</text>\n";
        legendY += 24;
    }
    s << "</svg>\n";

    const char* dirs[2] = {"report", "benchmarks/results"};
    for (int d = 0; d < 2; ++d) {
        MKDIR(dirs[d]);
        std::string p = std::string(dirs[d]) + "/" + fname;
        std::ofstream out(p.c_str());
        out << s.str();
    }
    std::cout << "saved " << fname << "\n";
}

int main(int argc, char** argv) {
    std::string csvPath = "benchmarks/results/benchmark_results.csv";
    if (argc > 1) csvPath = argv[1];

    std::ifstream probe(csvPath.c_str());
    if (!probe) {
        std::cerr << "CSV not found: " << csvPath
                  << " (run benchmark.exe first)\n";
        return 1;
    }
    probe.close();

    writeSvg("plot_query_time.svg", "Pattern-filter query time vs N",
             "avg query time (us, log scale)",
             readColumn(csvPath, "query_avg_us"), true);
    writeSvg("plot_memory.svg", "Estimated memory vs N",
             "memory (MB)", readColumn(csvPath, "est_mem_mb"), false);
    writeSvg("plot_build_time.svg", "Build (ingest) time vs N",
             "build time (ms)", readColumn(csvPath, "build_ms"), false);
    writeSvg("plot_throughput.svg", "Query throughput vs N",
             "queries / second (log scale)",
             readColumn(csvPath, "query_throughput_ops"), true);
    // histograms (grouped bar charts) per structure
    writeBarChart("plot_hist_query.svg", "Query time per structure (histogram)",
                  "avg query time (us, log scale)",
                  readColumn(csvPath, "query_avg_us"), true);
    writeBarChart("plot_hist_memory.svg", "Memory per structure (histogram)",
                  "memory (MB)", readColumn(csvPath, "est_mem_mb"), false);
    std::cout << "done.\n";
    return 0;
}
