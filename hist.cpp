#include "dice.h"

#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace {

constexpr int kTrials = 1000000;
constexpr int kBarWidth = 40;

const char* shape_line(int count) {
    if (count <= 1) {
        return "равномерное: у каждой грани почти одинаковая доля";
    }
    if (count == 2) {
        return "треугольное: края редкие, середина частая";
    }
    return "колоколообразное: ещё сильнее собрано вокруг среднего";
}

void show(const std::string& text, std::ofstream& csv) {
    DiceSpec spec;
    if (!parse_dice(text, spec) || spec.groups.size() != 1) {
        std::cout << "не разобралось: " << text << "\n";
        return;
    }

    const int lo = dice_min(spec);
    const int hi = dice_max(spec);
    std::vector<int> counts(static_cast<std::size_t>(hi - lo + 1), 0);
    long long sum = 0;
    int outside = 0;
    for (int n = 0; n < kTrials; ++n) {
        int value = dice(spec);
        if (value < lo || value > hi) {
            ++outside;
            continue;
        }
        sum += value;
        ++counts[static_cast<std::size_t>(value - lo)];
    }

    int peak = 0;
    for (int count : counts) {
        if (count > peak) {
            peak = count;
        }
    }

    const double mean = static_cast<double>(sum) / kTrials;
    std::cout << text << "\n";
    std::cout << shape_line(spec.groups[0].count) << "\n";
    std::cout << "среднее по " << kTrials << " броскам: " << mean << "\n";
    std::cout << "значение    доля\n";
    for (int value = lo; value <= hi; ++value) {
        int count = counts[static_cast<std::size_t>(value - lo)];
        double share = 100.0 * count / kTrials;
        int width = 0;
        if (peak > 0) {
            width = static_cast<int>(
                (static_cast<long long>(count) * kBarWidth + peak / 2) / peak);
        }
        std::cout << std::setw(5) << value << "  " << std::setw(6) << share << "%  "
                  << std::string(static_cast<std::size_t>(width), '#') << "\n";
        if (csv) {
            csv << text << "," << value << "," << count << ","
                << (static_cast<double>(count) / kTrials) << "\n";
        }
    }
    if (outside != 0) {
        std::cout << "вне диапазона: " << outside << "\n";
    }
    std::cout << "\n";
}

void roll_example() {
    const char* text = "2d6+2,3d10";
    DiceSpec spec;
    if (!parse_dice(text, spec)) {
        std::cout << "не разобралось: " << text << "\n";
        return;
    }
    std::cout << spec_to_string(spec) << "\n";
    std::cout << "от " << dice_min(spec) << " до " << dice_max(spec) << "\n";
    for (int i = 0; i < 8; ++i) {
        std::cout << dice(spec) << "\n";
    }
    std::cout << "\n";
}

}

int main(int argc, char** argv) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    std::cout.imbue(std::locale::classic());
    std::cout << std::fixed << std::setprecision(2);
    seed_dice(20251212);

    if (argc > 1) {
        DiceSpec spec;
        if (!parse_dice(argv[1], spec)) {
            std::cout << "неверная запись\n";
            return 1;
        }
        std::cout << spec_to_string(spec) << "\n";
        std::cout << "от " << dice_min(spec) << " до " << dice_max(spec) << "\n";
        for (int i = 0; i < 10; ++i) {
            std::cout << dice(spec) << "\n";
        }
        return 0;
    }

    roll_example();

    std::ofstream csv("distributions.csv");
    csv.imbue(std::locale::classic());
    csv << std::fixed << std::setprecision(6);
    if (csv) {
        csv << "spec,value,count,share\n";
    }

    const char* specs[] = {"1d6", "2d6", "3d6", "1d10", "2d10", "3d10"};
    for (const char* spec : specs) {
        show(spec, csv);
    }

    std::cout << "Одна кость — равномерное распределение.\n";
    std::cout << "Две кости — треугольное: средних сумм больше, их дают разные пары граней.\n";
    std::cout << "Три кости — колоколообразное. Сумма многих независимых костей\n";
    std::cout << "приближается к нормальному распределению (центральная предельная теорема).\n";
    if (csv) {
        std::cout << "Таблица: distributions.csv\n";
    }
    return 0;
}
