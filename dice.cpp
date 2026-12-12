#include "dice.h"

#include <cassert>
#include <limits>
#include <random>

namespace {

std::mt19937& generator() {
    static std::mt19937 gen{std::random_device{}()};
    return gen;
}

void skip_spaces(const std::string& text, std::size_t& i) {
    while (i < text.size() && (text[i] == ' ' || text[i] == '\t')) {
        ++i;
    }
}

bool read_int(const std::string& text, std::size_t& i, int& value) {
    skip_spaces(text, i);
    if (i >= text.size() || text[i] < '0' || text[i] > '9') {
        return false;
    }
    long long number = 0;
    int digits = 0;
    while (i < text.size() && text[i] >= '0' && text[i] <= '9') {
        if (digits == 10) {
            return false;
        }
        number = number * 10 + (text[i] - '0');
        ++i;
        ++digits;
    }
    if (number > std::numeric_limits<int>::max()) {
        return false;
    }
    value = static_cast<int>(number);
    return true;
}

bool parse_group(const std::string& text, std::size_t& i, DiceGroup& group) {
    skip_spaces(text, i);
    int count = 1;
    if (i < text.size() && text[i] >= '0' && text[i] <= '9') {
        if (!read_int(text, i, count) || count < 1) {
            return false;
        }
    }
    skip_spaces(text, i);
    if (i >= text.size() || (text[i] != 'd' && text[i] != 'D')) {
        return false;
    }
    ++i;
    int sides = 0;
    if (!read_int(text, i, sides) || sides < 1) {
        return false;
    }
    int modifier = 0;
    skip_spaces(text, i);
    if (i < text.size() && (text[i] == '+' || text[i] == '-')) {
        int sign = text[i] == '+' ? 1 : -1;
        ++i;
        int magnitude = 0;
        if (!read_int(text, i, magnitude)) {
            return false;
        }
        modifier = sign * magnitude;
    }
    group.count = count;
    group.sides = sides;
    group.modifier = modifier;
    return true;
}

}

bool parse_dice(const std::string& text, DiceSpec& spec) {
    DiceSpec parsed;
    std::size_t i = 0;
    skip_spaces(text, i);
    if (i >= text.size()) {
        return false;
    }
    for (;;) {
        DiceGroup group;
        if (!parse_group(text, i, group)) {
            return false;
        }
        parsed.groups.push_back(group);
        skip_spaces(text, i);
        if (i >= text.size()) {
            spec = parsed;
            return true;
        }
        if (text[i] != ',') {
            return false;
        }
        ++i;
        skip_spaces(text, i);
        if (i >= text.size()) {
            return false;
        }
    }
}

std::string spec_to_string(const DiceSpec& spec) {
    std::string text;
    for (std::size_t i = 0; i < spec.groups.size(); ++i) {
        if (i > 0) {
            text += ',';
        }
        const DiceGroup& group = spec.groups[i];
        text += std::to_string(group.count);
        text += 'd';
        text += std::to_string(group.sides);
        if (group.modifier > 0) {
            text += '+';
            text += std::to_string(group.modifier);
        } else if (group.modifier < 0) {
            text += std::to_string(group.modifier);
        }
    }
    return text;
}

void seed_dice(unsigned seed) {
    generator().seed(seed);
}

int dice(const DiceSpec& spec) {
    int total = 0;
    for (const DiceGroup& group : spec.groups) {
        if (group.count > 0 && group.sides > 0) {
            std::uniform_int_distribution<int> face(1, group.sides);
            for (int n = 0; n < group.count; ++n) {
                total += face(generator());
            }
        }
        total += group.modifier;
    }
    return total;
}

int dice(const std::string& text) {
    DiceSpec spec;
    bool ok = parse_dice(text, spec);
    assert(ok);
    if (!ok) {
        return 0;
    }
    return dice(spec);
}

int dice_min(const DiceSpec& spec) {
    int total = 0;
    for (const DiceGroup& group : spec.groups) {
        if (group.count > 0 && group.sides > 0) {
            total += group.count;
        }
        total += group.modifier;
    }
    return total;
}

int dice_max(const DiceSpec& spec) {
    int total = 0;
    for (const DiceGroup& group : spec.groups) {
        if (group.count > 0 && group.sides > 0) {
            total += group.count * group.sides;
        }
        total += group.modifier;
    }
    return total;
}
