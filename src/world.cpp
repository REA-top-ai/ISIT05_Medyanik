module;
#include <algorithm>
#include <iomanip>
#include <sstream>
#include <random>
module tamagotchi.world;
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

    std::string GameWorld::randomEvent() {
        switch (randomInt(1, 6)) {
            case 1: addCoins(10);
                return "Ты нашёл 10 монет!";
            case 2: return "Солнечный день поднял настроение.";
            case 3: return "Питомец увидел бабочку.";
            case 4: return "Тихий день без происшествий.";
            case 5: addCoins(5);
                return "Сосед подарил 5 монет.";
            default: return "Питомец исследовал комнату.";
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
