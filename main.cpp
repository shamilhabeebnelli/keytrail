// keytrail - find every path to a key or value in JSON.
// MIT License, (c) 2026 shamilhabeebnelli. See LICENSE.
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include "vendor/json.hpp"

using nlohmann::ordered_json;
using json = nlohmann::ordered_json;

static const char* VERSION = "1.0.0";

struct Options {
    std::vector<std::string> keys;      // --key NAME: final key equals NAME
    std::vector<std::string> values;    // --value V: scalar value equals V
    std::vector<std::string> contains;  // --contains SUB: string value contains SUB
    bool showValues = false;            // --values
    bool jsonpath = false;              // --jsonpath output style
    std::string file;                   // empty = stdin
};

static bool jqSafe(const std::string& k) {
    if (k.empty() || !(isalpha((unsigned char)k[0]) || k[0] == '_')) return false;
    for (char c : k) if (!(isalnum((unsigned char)c) || c == '_')) return false;
    return true;
}

static std::string esc(const std::string& s) {
    std::string out;
    for (char c : s) {
        if (c == '\\' || c == '"') out += '\\';
        out += c;
    }
    return out;
}

struct Path {
    // segments: object keys or array indices; rendered per output style
    std::vector<std::string> segs;      // key, or "#i" for array index i
    std::string render(bool jsonpath) const {
        std::string out;
        for (const auto& s : segs) {
            if (!s.empty() && s[0] == '#') { out += jsonpath ? "[" + s.substr(1) + "]" : "[" + s.substr(1) + "]"; continue; }
            if (jsonpath) out += "[\"" + esc(s) + "\"]";
            else if (jqSafe(s)) out += "." + s;
            else out += ".[\"" + esc(s) + "\"]";
        }
        if (out.empty()) out = jsonpath ? "$" : ".";
        if (jsonpath && out[0] == '[') out = "$" + out;
        return out;
    }
};

static bool scalarEquals(const json& v, const std::string& want) {
    if (v.is_string()) return v.get<std::string>() == want;
    if (v.is_boolean()) return want == (v.get<bool>() ? "true" : "false");
    if (v.is_null()) return want == "null";
    if (v.is_number()) {
        // normalize: compare as double when the query parses as a number, else as text
        try { size_t p = 0; double d = std::stod(want, &p); if (p != want.size()) return false; return v.get<double>() == d; }
        catch (...) { return v.dump() == want; }
    }
    return false; // containers never match --value
}

static std::string preview(const json& v) {
    if (v.is_string()) return v.get<std::string>();
    return v.dump();
}

static void walk(const json& node, Path& path, const Options& opt, std::vector<std::string>& out) {
    auto consider = [&](const json& v, bool hasKey, const std::string& key) {
        bool hit = false;
        if (hasKey) for (const auto& k : opt.keys) if (key == k) { hit = true; break; }
        if (!hit) for (const auto& w : opt.values) if (scalarEquals(v, w)) { hit = true; break; }
        if (!hit && v.is_string()) for (const auto& c : opt.contains)
            if (v.get<std::string>().find(c) != std::string::npos) { hit = true; break; }
        if (hit) {
            std::string line = path.render(opt.jsonpath);
            if (opt.showValues) line += "  =  " + preview(v);
            out.push_back(line);
        }
    };
    if (node.is_object()) {
        for (auto it = node.begin(); it != node.end(); ++it) {
            path.segs.push_back(it.key());
            consider(it.value(), true, it.key());
            walk(it.value(), path, opt, out);
            path.segs.pop_back();
        }
    } else if (node.is_array()) {
        for (size_t i = 0; i < node.size(); ++i) {
            path.segs.push_back("#" + std::to_string(i));
            consider(node[i], false, "");
            walk(node[i], path, opt, out);
            path.segs.pop_back();
        }
    }
}

static void usage(std::ostream& os) {
    os <<
"keytrail " << VERSION << " - find every path to a key or value in JSON.\n"
"usage: keytrail [options] [file.json]     (reads stdin when no file)\n"
"  --key NAME       final key equals NAME (repeatable)\n"
"  --value V        scalar value equals V: string, number, true/false/null (repeatable)\n"
"  --contains SUB   string value contains SUB (repeatable)\n"
"  --values         also print the value at each matching path\n"
"  --jsonpath       print $[\"a\"][0] paths instead of jq-style .a[0]\n"
"  --version        print version\n"
"exit code: 0 when at least one path matches, 1 when none, 2 on error\n";
}

int main(int argc, char** argv) {
    Options opt;
    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        auto next = [&](const char* flag) -> std::string {
            if (i + 1 >= argc) { std::cerr << "keytrail: " << flag << " needs a value\n"; exit(2); }
            return argv[++i];
        };
        if (a == "--key") opt.keys.push_back(next("--key"));
        else if (a == "--value") opt.values.push_back(next("--value"));
        else if (a == "--contains") opt.contains.push_back(next("--contains"));
        else if (a == "--values") opt.showValues = true;
        else if (a == "--jsonpath") opt.jsonpath = true;
        else if (a == "--version") { std::cout << VERSION << "\n"; return 0; }
        else if (a == "-h" || a == "--help") { usage(std::cout); return 0; }
        else if (a.size() && a[0] == '-') { std::cerr << "keytrail: unknown option " << a << "\n"; usage(std::cerr); return 2; }
        else if (opt.file.empty()) opt.file = a;
        else { std::cerr << "keytrail: one input file only\n"; return 2; }
    }
    if (opt.keys.empty() && opt.values.empty() && opt.contains.empty()) {
        std::cerr << "keytrail: give at least one of --key, --value, --contains\n";
        usage(std::cerr);
        return 2;
    }
    std::ostringstream buf;
    if (opt.file.empty()) buf << std::cin.rdbuf();
    else {
        std::ifstream f(opt.file);
        if (!f) { std::cerr << "keytrail: cannot open " << opt.file << "\n"; return 2; }
        buf << f.rdbuf();
    }
    json doc = json::parse(buf.str(), nullptr, false);
    if (doc.is_discarded()) { std::cerr << "keytrail: invalid JSON\n"; return 2; }
    Path root;
    std::vector<std::string> hits;
    // top-level scalar can match --value/--contains at path "." / "$"
    walk(doc, root, opt, hits);
    if (!doc.is_object() && !doc.is_array()) {
        bool hit = false;
        for (const auto& w : opt.values) if (scalarEquals(doc, w)) hit = true;
        if (!hit && doc.is_string()) for (const auto& c : opt.contains)
            if (doc.get<std::string>().find(c) != std::string::npos) hit = true;
        if (hit) hits.push_back(root.render(opt.jsonpath) + (opt.showValues ? "  =  " + preview(doc) : ""));
    }
    for (const auto& h : hits) std::cout << h << "\n";
    return hits.empty() ? 1 : 0;
}
