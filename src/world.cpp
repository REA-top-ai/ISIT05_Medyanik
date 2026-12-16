module;
#include <algorithm>
#include <string>

#include <iomanip>
#include <sstream>
#include <random>
module tamagotchi.world;
import tamagotchi.types;

namespace tama {
    GameWorld::GameWorld() : random_(std::random_device{}()) {
        chooseDailyTask();
    }

    void GameWorld::chooseDailyTask() {
        dailyTask_ = static_cast<DailyTask>(
            randomInt(static_cast<int>(DailyTask::Feed),
                      static_cast<int>(DailyTask::Clean)));
        dailyProgress_ = 0;
    }

    const char *GameWorld::dailyTaskText() const {
        switch (dailyTask_) {
            case DailyTask::Feed: return "Покормить питомца дважды";
            case DailyTask::Play: return "Поиграть с питомцем трижды";
            case DailyTask::Walk: return "Погулять с питомцем";
            case DailyTask::Clean: return "Помыть питомца";
            case DailyTask::None: return "";
        }

        return "";
    }

    DailyTask GameWorld::dailyTask() const { return dailyTask_; }

    int GameWorld::dailyProgress() const { return dailyProgress_; }

    int GameWorld::dailyGoal() const {
        switch (dailyTask_) {
            case DailyTask::Feed: return 2;
            case DailyTask::Play: return 3;
            case DailyTask::Walk:
            case DailyTask::Clean: return 1;
            case DailyTask::None: return 0;
        }

        return 0;
    }

    bool GameWorld::recordDailyAction(DailyTask action) {
        if (action != dailyTask_ || dailyProgress_ >= dailyGoal()) return false;

        ++dailyProgress_;
        return dailyProgress_ == dailyGoal();
    }

    int GameWorld::day() const { return day_; }
    int GameWorld::hour() const { return hour_; }
    int GameWorld::minute() const { return minute_; }
    int GameWorld::coins() const { return coins_; }
    void GameWorld::addCoins(int n) { coins_ = std::max(0, coins_ + n); }

    bool GameWorld::spendCoins(int n) {
        if (n < 0 || coins_ < n)return false;
        coins_ -= n;
        return true;
    }

    void GameWorld::advance(int n) {
        if (n < 0)return;
        minute_ += n;
        while (minute_ >= 60) {
            minute_ -= 60;
            ++hour_;
            if (hour_ >= 24) {
                hour_ = 0;
                ++day_;
                chooseDailyTask();
            }
        }
    }

    int GameWorld::randomInt(int a, int b) {
        std::uniform_int_distribution<int> d(a, b);
        return d(random_);
    }

    bool GameWorld::chance(int p) { return randomInt(1, 100) <= p; }

    std::string GameWorld::timeString() const {
        std::ostringstream s;
        s << std::setfill('0') << std::setw(2) << hour_ << ':' << std::setw(2) << minute_;
        return s.str();
    }

    std::string GameWorld::nextEvent(Pet &pet, DailyTask action) {
        if (pet.sleeping() || ++eventProgress < 4) return {};
        eventProgress = 0;
        return triggerEvent(pet, action);
    }

    std::string GameWorld::triggerEvent(Pet &pet, DailyTask action) {
        const auto before = pet.stats();
        if (action == DailyTask::Walk && chance(50)) {
            pet.apply(0, 0, 0, -6, 0);
            return "Питомец пробежал по луже. Чистота " + std::to_string(pet.stats().cleanliness - before.cleanliness);
        }
        if (action == DailyTask::Clean && chance(50)) {
            addCoins(5);
            return "В полотенце нашлось 5 монет.";
        }
        switch (randomInt(1, 6)) {
            case 1:
                addCoins(10);
                return "Нашлись монеты! +10 монет.";
            case 2:
                pet.apply(0, 0, 8, 0, 0);
                return "Короткий отдых. Энергия +" + std::to_string(pet.stats().energy - before.energy);
            case 3: {
                pet.apply(0, 8, 0, 0, 0);
                const std::string sight = action == DailyTask::Walk
                                              ? "Встреча в парке."
                                              : hour_ >= 7 && hour_ < 20
                                                    ? "Бабочка у окна."
                                                    : "Огоньки за окном.";
                return sight + " Счастье +" + std::to_string(pet.stats().happiness - before.happiness);
            }
            case 4:
                if (action == DailyTask::Play || action == DailyTask::Feed) {
                    pet.apply(0, 0, 0, -6, 0);
                    const std::string reason = action == DailyTask::Play
                                                   ? "Игрушка закатилась под шкаф."
                                                   : "Питомец испачкал мордочку.";
                    return reason + " Чистота " + std::to_string(pet.stats().cleanliness - before.cleanliness);
                }
                addCoins(8);
                return "Бонус за заботу. +8 монет.";
            case 5:
                addCoins(5);
                return "Подарок соседа. +5 монет.";
            default:
                pet.addExperience(5);
                return "Питомец освоил новый трюк. +5 опыта.";
        }
    }

    void GameWorld::restore(int d, int h, int m, int c,
                            DailyTask task, int progress) {
        day_ = std::max(1, d);
        hour_ = std::clamp(h, 0, 23);
        minute_ = std::clamp(m, 0, 59);
        coins_ = std::max(0, c);
        dailyTask_ = task;
        dailyProgress_ = std::clamp(progress, 0, dailyGoal());
    }
}
