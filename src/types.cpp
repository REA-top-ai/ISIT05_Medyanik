module;
#include <algorithm>
#include <string>
module tamagotchi.types;
namespace tama {
    std::string coinAmount(int amount) {
        const int last = amount % 10;
        const int pair = amount % 100;
        const char *unit = "монет";
        if (pair < 11 || pair > 14) {
            if (last == 1) unit = "монета";
            else if (last >= 2 && last <= 4) unit = "монеты";
        }
        return std::to_string(amount) + " " + unit;
    }

    int clampStat(int v) { return std::clamp(v, 0, 100); }

    std::string moodName(Mood m) {
        switch (m) {
            case Mood::Happy: return "Счастлив";
            case Mood::Calm: return "Спокоен";
            case Mood::Bored: return "Скучает";
            case Mood::Sad: return "Грустит";
            case Mood::Angry: return "Сердится";
            case Mood::Sick: return "Болеет";
            case Mood::Sleeping: return "Спит";
            case Mood::Tired: return "Устал";
        }

        return "Неизвестно";
    }

    std::string itemTypeName(ItemType t) {
        switch (t) {
            case ItemType::Food: return "Еда";
            case ItemType::Toy: return "Игрушки";
            case ItemType::Medicine: return "Медицина";
            case ItemType::Cleaning: return "Гигиена";
            case ItemType::Special: return "Особое";
        }
        return "Другое";
    }

    std::string progressBar(int value, int width) {
        value = clampStat(value);
        int n = value * width / 100;
        return "[" + std::string(static_cast<std::size_t>(n), '#') +
               std::string(static_cast<std::size_t>(width - n), '-') + "]";
    }
}
