#ifndef DICE_H
#define DICE_H

#include <string>
#include <vector>

struct DiceGroup {
    int count;
    int sides;
    int modifier;
};

struct DiceSpec {
    std::vector<DiceGroup> groups;
};

bool parse_dice(const std::string& text, DiceSpec& spec);
std::string spec_to_string(const DiceSpec& spec);

void seed_dice(unsigned seed);
int dice(const DiceSpec& spec);
int dice(const std::string& text);

int dice_min(const DiceSpec& spec);
int dice_max(const DiceSpec& spec);

#endif
