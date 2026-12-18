#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>
#include <json.hpp>

using Json = nlohmann::json;

static double number(const Json& row, const char* field) {
    const auto& value = row.at(field);
    if (!value.is_number() || value < 0) throw std::invalid_argument(field);
    return value.get<double>();
}

struct Resources {
    size_t samples = 0;
    double elapsed = 0, weighted_cpu = 0, peak_cpu = 0, peak_rss = 0;

    void add(const Json& row) {
        const auto ms = number(row, "interval_ms");
        const auto cpu = number(row, "cpu_pct");
        if (ms == 0) throw std::invalid_argument("interval_ms");
        peak_rss = std::max(peak_rss, number(row, "rss_bytes"));
        peak_cpu = std::max(peak_cpu, cpu);
        weighted_cpu += cpu * ms;
        elapsed += ms;
        if (!std::isfinite(weighted_cpu) || !std::isfinite(elapsed))
            throw std::overflow_error("resource");
        ++samples;
    }
};

struct Report {
    std::map<unsigned, Resources> processes;
    std::vector<double> durations;
    size_t failures = 0, outcomes = 0, ignored = 0, logs = 0;
    std::map<std::string, size_t> levels;

    void add(const Json& row) {
        if (!row.is_object()) throw std::invalid_argument("object");
        const auto type = row.value("type", "");
        if (type == "resource") {
            const auto pid = number(row, "pid");
            if (pid < 1 || pid > 2147483647 || std::floor(pid) != pid)
                throw std::invalid_argument("pid");
            processes[static_cast<unsigned>(pid)].add(row);
        } else if (type == "Point") {
            const auto metric = row.at("metric").get<std::string>();
            if (metric == "http_req_duration") {
                durations.push_back(number(row.at("data"), "value"));
            } else if (metric == "http_req_failed") {
                const auto value = number(row.at("data"), "value");
                if (value != 0 && value != 1) throw std::invalid_argument("http_req_failed");
                failures += value == 1;
                ++outcomes;
            } else ++ignored;
        } else if (row.contains("level")) {
            // Só agrega severidades conhecidas. Mensagens e tags ficam fora do relatório.
            auto level = row.at("level").get<std::string>();
            for (char& ch : level) if (ch >= 'A' && ch <= 'Z') ch += 'a' - 'A';
            if (level == "warning") level = "warn";
            if (level != "trace" && level != "debug" && level != "info" &&
                level != "warn" && level != "error" && level != "fatal") level = "other";
            ++levels[level];
            ++logs;
        } else ++ignored;
    }

    Json finish() {
        if (processes.empty() && durations.empty() && !outcomes && !logs)
            throw std::invalid_argument("empty");
        Json result = {{"ignored", ignored}, {"logs", levels}, {"processes", Json::object()}};
        for (const auto& [pid, r] : processes) {
            result["processes"][std::to_string(pid)] = {
                {"samples", r.samples}, {"cpu_avg_pct", r.weighted_cpu / r.elapsed},
                {"cpu_peak_pct", r.peak_cpu}, {"rss_peak_bytes", r.peak_rss}};
        }
        // Interpolação linear sobre as amostras ordenadas, como no Trend do k6.
        if (!durations.empty()) {
            std::sort(durations.begin(), durations.end());
            auto percentile = [&](double p) {
                const double index = p * (durations.size() - 1);
                const auto i = static_cast<size_t>(index);
                return std::lerp(durations[i], durations[std::min(i + 1, durations.size() - 1)], index - i);
            };
            result["http_ms"] = {{"samples", durations.size()}, {"p50", percentile(.50)},
                                {"p95", percentile(.95)}, {"p99", percentile(.99)}};
        }
        if (outcomes) result["http_failures"] = {{"samples", outcomes}, {"failed", failures},
            {"rate", static_cast<double>(failures) / outcomes}};
        return result;
    }
};

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cerr << "Usage: qa-analyze FILE.jsonl [FILE.jsonl ...] (use - for stdin)\n";
        return 2;
    }
    Report report;
    size_t line = 0;
    int file = 1;
    try {
        for (; file < argc; ++file) {
            std::ifstream input;
            if (std::string(argv[file]) != "-") {
                input.open(argv[file]);
                if (!input) throw std::runtime_error("open");
            }
            auto& stream = input.is_open() ? static_cast<std::istream&>(input) : std::cin;
            line = 0;
            for (std::string text; std::getline(stream, text);) {
                ++line;
                if (text.find_first_not_of(" \t\r") == std::string::npos) continue;
                report.add(Json::parse(text));
            }
            if (!stream.eof()) throw std::runtime_error("read");
        }
        std::cout << report.finish().dump(2) << '\n';
        return std::cout ? 0 : 1;
    } catch (const std::exception&) {
        if (file == argc) std::cerr << "No supported samples or invalid summary\n";
        else std::cerr << "Cannot read input " << file << " at line " << line << '\n';
        return 1;
    }
}
