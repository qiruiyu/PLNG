#include "plng.hpp"
#include <charconv>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string_view>

using namespace plng;

Id number(std::string_view s) {
    Id value;
    auto end = s.data() + s.size();
    auto result = std::from_chars(s.data(), end, value);
    if (result.ec != std::errc{} || result.ptr != end) throw std::invalid_argument("Invalid integer");
    return value;
}

Point parse(const std::string& line) {
    auto bar = line.find('|');
    if (bar == std::string::npos) throw std::invalid_argument("Missing |");
    std::istringstream left(line.substr(0, bar)), right(line.substr(bar + 1));
    Point point;
    for (std::string s; left >> s;) {
        size_t used;
        float x = std::stof(s, &used);
        if (used != s.size()) throw std::invalid_argument("Invalid coordinate");
        point.x.push_back(x);
    }
    for (std::string s; right >> s;) point.labels.push_back(number(s));
    std::sort(point.labels.begin(), point.labels.end());
    return point;
}

int main(int argc, char** argv) try {
    if (argc != 6 && argc != 8)
        throw std::invalid_argument("Usage: plng_search fv|sv data queries k Ls [R Lc]");
    std::string_view mode(argv[1]);
    if (mode != "fv" && mode != "sv") throw std::invalid_argument("Expected fv or sv");
    std::ifstream base(argv[2]), queries(argv[3]);
    if (!base || !queries) throw std::runtime_error("Cannot open input");
    Id k = number(argv[4]), width = number(argv[5]);
    if (!k || width < k) throw std::invalid_argument("Require 1 <= k <= Ls");
    Data data;
    std::string line;
    while (std::getline(base, line)) data.push_back(parse(line));
    if (base.bad()) throw std::runtime_error("Cannot read data");
    auto index = build(data, mode == "fv" ? Method::FV : Method::SV,
                       argc == 8 ? number(argv[6]) : 64, argc == 8 ? number(argv[7]) : 200);
    while (std::getline(queries, line)) {
        auto q = parse(line);
        if (q.labels.size() != 1) throw std::invalid_argument("Expected one query label");
        auto ids = search(data, index, q.x, q.labels.front(), k, width);
        for (size_t i = 0; i < ids.size(); ++i) std::cout << (i ? " " : "") << ids[i];
        std::cout << '\n';
    }
    if (queries.bad()) throw std::runtime_error("Cannot read queries");
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}
