module;
#include <random>
#include <string>

export module tamagotchi.world;

import tamagotchi.pet;

export namespace tama {
    enum class DailyTask {
        None = 0,
        Feed = 1,
        Play = 2,
        Walk = 3,
        Clean = 4
    };

    class GameWorld {
    public:
        GameWorld();

        int day() const;

        int hour() const;

        int minute() const;

        int coins() const;

        void addCoins(int);

        bool spendCoins(int);

        void advance(int);

        int randomInt(int, int);

        bool chance(int);

        std::string timeString() const;

        std::string triggerEvent(Pet &, DailyTask action);

        std::string nextEvent(Pet &, DailyTask action);

        // Empty for normal games. Identifies the run, independently of pet names.
        std::string runId;
        int eventProgress = 0;

        static constexpr int dailyReward = 15;

        const char *dailyTaskText() const;

        DailyTask dailyTask() const;

        int dailyProgress() const;

        int dailyGoal() const;

        bool recordDailyAction(DailyTask action);

        void restore(int day, int hour, int minute, int coins,
                     DailyTask task, int progress);

    private:
        int day_ = 1, hour_ = 8, minute_ = 0, coins_ = 100;
        std::mt19937 random_;

        DailyTask dailyTask_ = DailyTask::Play;
        int dailyProgress_ = 0;

        void chooseDailyTask();
    };
}
