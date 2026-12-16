module;
#include <cstddef>
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <limits>
#include <string>
#include <system_error>
#include <vector>

module tamagotchi.storage;

import tamagotchi.types;
import tamagotchi.pet;
import tamagotchi.world;
import tamagotchi.inventory;
import tamagotchi.achievements;

namespace tama {
    bool Storage::save(const std::string &path, const Pet &pet, const GameWorld &world,
                       const Inventory &inventory,
                       const AchievementManager &achievements) const {
        const std::filesystem::path target(path);
        const auto directory = target.parent_path();
        std::error_code error;

        if (!directory.empty()) {
            std::filesystem::create_directories(directory, error);
            if (error) return false;
        }

        auto temporary = target;
        temporary += ".tmp";

        const auto status = std::filesystem::symlink_status(temporary, error);
        if (status.type() != std::filesystem::file_type::not_found) {
            if (!std::filesystem::is_regular_file(status)
                || !std::filesystem::remove(temporary, error))
                return false;
        }
        std::ofstream out(temporary);
        if (!out) return false;

        const Stats &stats = pet.stats();
        out << "TAMA_SAVE_6\n" << pet.name() << '\n' << pet.species() << '\n';
        out << stats.hunger << ' ' << stats.happiness << ' ' << stats.energy << ' '
                << stats.cleanliness << ' ' << stats.health << ' '
                << stats.experience << ' ' << stats.level << '\n';
        out << pet.sleeping() << ' ' << pet.ageDays() << ' ' << pet.actions() << ' '
                << pet.feedCount() << ' ' << pet.playCount() << '\n';
        out << world.day() << ' ' << world.hour() << ' ' << world.minute() << ' '
                << world.coins() << '\n';

        out << inventory.items().size() << '\n';
        for (const auto &item: inventory.items()) {
            out << item.id << '\n' << item.name << '\n' << item.description << '\n'
                    << static_cast<int>(item.type) << ' ' << item.price << ' '
                    << item.power << ' ' << item.quantity << ' ' << item.remaining << '\n';
        }

        const auto unlocked = achievements.unlockedIds();
        out << unlocked.size() << '\n';
        for (const auto &id: unlocked) {
            out << id << '\n';
        }

        out << static_cast<int>(world.dailyTask()) << ' ' << world.dailyProgress() << '\n';
        out << (world.runId.empty() ? "-" : world.runId) << ' ' << world.eventProgress << '\n';
        out.close();
        if (!out) {
            std::filesystem::remove(temporary, error);
            return false;
        }

        std::filesystem::rename(temporary, target, error);
        if (error) {
            std::filesystem::remove(temporary, error);
            return false;
        }

        return true;
    }

    bool Storage::load(const std::string &path, Pet &pet, GameWorld &world,
                       Inventory &inventory, AchievementManager &achievements) const {
        std::error_code error;
        if (!std::filesystem::is_regular_file(std::filesystem::symlink_status(path, error))
            || std::filesystem::file_size(path, error) > 1024 * 1024 || error)
            return false;
        std::ifstream in(path);
        if (!in) return false;

        std::string marker;
        if (!std::getline(in, marker)) return false;

        const bool legacy = marker == "TAMA_SAVE_1";
        const bool fixedTask = marker == "TAMA_SAVE_3";
        const bool durability = marker == "TAMA_SAVE_6";
        const bool current = durability || marker == "TAMA_SAVE_5";
        const bool randomTask = current || marker == "TAMA_SAVE_4";

        if (!legacy && !fixedTask && !randomTask && marker != "TAMA_SAVE_2") {
            return false;
        }

        std::string name;
        std::string species;
        if (!std::getline(in, name) || !std::getline(in, species)) return false;

        if (name.empty() || (species != "Котик" && species != "Пёс" && species != "Хомяк")) return false;
        Stats stats;
        if (!(in >> stats.hunger >> stats.happiness >> stats.energy
              >> stats.cleanliness >> stats.health >> stats.experience >> stats.level)
            || stats.level < 1 || stats.level > 1000000
            || stats.experience < 0 || stats.experience >= stats.level * 100) {
            return false;
        }

        for (int value: {stats.hunger, stats.happiness, stats.energy, stats.cleanliness, stats.health}) {
            if (value < 0 || value > 100) return false;
        }

        bool sleeping = false;
        int age = 0, actions = 0, feeds = 0, plays = 0;
        if (!(in >> sleeping >> age >> actions >> feeds >> plays)) return false;

        int day = 0, hour = 0, minute = 0, coins = 0;
        if (!(in >> day >> hour >> minute >> coins)) return false;

        if (day < 1 || hour < 0 || hour > 23 || minute < 0 || minute > 59) return false;
        for (int value: {age, actions, feeds, plays, day, coins}) {
            if (value < 0 || value > 1000000000) return false;
        }

        std::size_t itemCount = 0;
        if (!(in >> itemCount) || itemCount > 500) return false;
        in.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

        std::vector<Item> items;
        items.reserve(itemCount);
        for (std::size_t index = 0; index < itemCount; ++index) {
            Item item;
            int type = 0;

            if (!std::getline(in, item.id) || !std::getline(in, item.name)
                || !std::getline(in, item.description)
                || !(in >> type >> item.price >> item.power >> item.quantity)) {
                return false;
            }

            if (type < static_cast<int>(ItemType::Food)
                || type > static_cast<int>(ItemType::Special)) {
                return false;
            }

            const auto &catalog = inventory.shop();
            const auto found = std::find_if(catalog.begin(), catalog.end(),
                                            [&](const Item &entry) { return entry.id == item.id; });
            if (found == catalog.end() || static_cast<int>(found->type) != type
                || item.quantity < 0 || item.quantity > 1000000)
                return false;
            if (durability) {
                if (!(in >> item.remaining) || item.remaining < 1 || item.remaining > found->capacity)
                    return false;
            } else {
                item.remaining = found->capacity;
            }
            if (std::any_of(items.begin(), items.end(),
                            [&](const Item &entry) { return entry.id == item.id; }))
                return false;
            items.push_back(*found);
            items.back().remaining = item.remaining;
            items.back().quantity = item.quantity;
            in.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }

        std::vector<std::string> unlocked;
        if (!legacy) {
            std::size_t achievementCount = 0;
            if (!(in >> achievementCount) || achievementCount > 500) return false;

            unlocked.reserve(achievementCount);
            for (std::size_t index = 0; index < achievementCount; ++index) {
                std::string id;
                if (!(in >> id)) return false;
                unlocked.push_back(id);
            }
        }

        int taskId = static_cast<int>(DailyTask::Play);
        int dailyProgress = 0;

        if (fixedTask) {
            if (!(in >> dailyProgress) || dailyProgress < 0 || dailyProgress > 2) {
                return false;
            }

            if (dailyProgress == 2) dailyProgress = 3;
        } else if (randomTask) {
            if (!(in >> taskId >> dailyProgress)
                || taskId < static_cast<int>(DailyTask::Feed)
                || taskId > static_cast<int>(DailyTask::Clean)
                || dailyProgress < 0 || dailyProgress > 3) {
                return false;
            }
        }

        std::string runId;
        int progress = 0;
        if (current) {
            if (!(in >> runId >> progress) || progress < 0 || progress > 3) return false;
            if (runId == "-") runId.clear();
            else if (runId.size() != 24 || runId.find_first_not_of("0123456789") != std::string::npos
                     || stats.health == 0)
                return false;
        }
        in >> std::ws;
        if (!in.eof()) return false;
        GameWorld restored;
        restored.restore(day, hour, minute, coins, static_cast<DailyTask>(taskId), dailyProgress);
        if (dailyProgress != restored.dailyProgress()) return false;
        restored.runId = runId;
        restored.eventProgress = progress;
        pet = Pet(name, species);
        pet.restore(stats, false, age, actions, feeds, plays);
        world = restored;
        inventory.restoreItems(items);

        if (legacy) {
            achievements.restoreLegacy(pet);
        } else {
            achievements.restoreUnlocked(unlocked);
        }

        return true;
    }
}
