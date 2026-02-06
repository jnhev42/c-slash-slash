#pragma once

#include <map>
#include <iosfwd>
#include <iostream>
#include <fstream>
#include <sstream>
#include <regex>
#include <variant>
#include <optional>
#include <ranges>

#include "vec2.h"

inline std::vector<std::string> splitString(const std::string& s, char delim) {
    std::vector<std::string> split {};
    for (const auto elem : std::views::split(s, delim)) {
        split.emplace_back(elem.begin(), elem.end());
    }
    return split;
}

inline std::optional<std::smatch>
        better_regex_search(const std::string& s, const std::string& regex) {
    std::regex r(regex);
    std::smatch match;
    if (std::regex_search(s, match, r)) {
        return match;
    }
    return {};
}

/*
 * A markup language for people who are laughing
 *
 */
class OAML {
public:
    struct Prop {
        std::variant<
                float,
                long,
                vec2i,
                vec2f,
                std::string,
                std::vector<Prop>
        > v;

        template<typename T>
        T& get() {
            return std::get<T>(v);
        }
    };
    using Props = std::vector<Prop>;


    struct Object {
        std::map<std::string, Prop> props {};

        template<typename TProp>
        constexpr TProp& get(const std::string& name) {
            Prop& p = props[name];
            return std::get<TProp>(p.v);
        }

        template<typename TProp>
        constexpr bool has(const std::string& name) {
            if (!props.contains(name)) return false;
            return std::holds_alternative<TProp>(props[name].v);
        }
    };

    std::map<std::string, Object> objs {};

    Object& operator[](const std::string& name) {
        return objs[name];
    }

private:
    // says it's recursive but the parser doesn't work for nested lists so it isn't really
    static Prop parseProp(const std::string& prop_str) { // NOLINT(*-no-recursion)
        if (auto vector_match = better_regex_search(prop_str, R"(\[((?:[^,\]]*)(?:,[^,\]]*)*)\])")) {

            std::vector<Prop> props {};
            auto props_str = splitString((*vector_match)[1], ',');
            for (auto& prop_s : props_str) {
                auto prop = parseProp(prop_s);
                props.push_back(prop);
            }

            return { props };
        }

        if (auto vec2i_match = better_regex_search(prop_str, R"("([^"]*)\")")) {
            return { (*vec2i_match)[1] };
        }

        if (auto vec2i_match = better_regex_search(prop_str, R"(\{([-+]?\d+)\|([-+]?\d+)\})")) {
            return { vec2i { int(std::stol((*vec2i_match)[1])), int(std::stol((*vec2i_match)[2])) } };
        }

        if (auto vec2f_match = better_regex_search(prop_str, R"(\{([-+]?\d*.\d+)\|([-+]?\d*.\d+)\})")) {
            return { vec2f { std::stof((*vec2f_match)[1]), std::stof((*vec2f_match)[2]) } };
        }

        if (auto float_match = better_regex_search(prop_str, R"(([+-]?\d*[.]\d+))")) {
            return {std::stof((*float_match)[1]) };
        }
        if (auto long_match = better_regex_search(prop_str, R"(([0-9]+))")) {
            return { std::stol((*long_match)[1]) };
        }

        return { prop_str };
    }

public:
    static inline OAML load(const std::string& filename) {
        std::ifstream file { filename };
        std::stringstream buf;
        buf << file.rdbuf();
        std::string file_str = buf.str();

        for (auto it = file_str.begin(); it != file_str.end(); ++it) {
            if (*it == '\n') {
                if (it == file_str.begin()) continue;
                if (*(it - 1) == '\\') {
                    file_str.erase(it - 1, it + 1);
                }
            }
        }

        buf = std::stringstream { file_str };

        OAML out {};
        std::optional<std::string> cur_obj {};

        std::string line;
        while (std::getline(buf, line)) {
            if (line.empty()) continue;

            line.erase(std::remove_if(
                    line.begin(), line.end(),
                    [](auto& v) { return std::isspace(v); }),
                       line.end());


            if (auto object_match = better_regex_search(line, R"(\[([-\w\.]+)\])")) {
                auto name = (*object_match)[1].str();
                if (!out.objs.contains(name)) {
                    out.objs.insert({name, OAML::Object {}});
                }
                cur_obj = name;
                continue;
            }

            if (auto prop_match = better_regex_search(line, R"((\w+)=(.*))")) {
                if (!cur_obj) {
                    std::cout << "[Warning] Missing header for \"" << line << "\"\n";
                    continue;
                }

                auto prop_name = (*prop_match)[1].str();
                auto prop_val_str = (*prop_match)[2].str();
                auto prop_val = parseProp(prop_val_str);
                auto& props = out.objs[*cur_obj].props;

                props.insert({prop_name, prop_val });
            }
        }
        return out;
    }
};



