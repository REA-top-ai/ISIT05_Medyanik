module;
#include <string>
#include <optional>
export module tamagotchi.game;
import tamagotchi.types;
import tamagotchi.pet;
import tamagotchi.needs;
import tamagotchi.world;
import tamagotchi.inventory;
import tamagotchi.storage;
import tamagotchi.achievements;
export namespace tama {
    class Game {
    public:
        Game();

        void run();

    private:
        Pet pet_;
        GameWorld world_;
        NeedsSystem needs_;
        Inventory inventory_;
        Storage storage_;
        AchievementManager achievements_;
        int rewardedLevel_ = 1;
        bool running_ = true;
        std::string activeSlot_;

        bool start();

        bool loadSlot();

        bool ownsSlot() const;

        void checkpoint();

        void finishRun();

        std::string chooseSaveSlot() const;

        bool saveToSlot() const;

        void deleteSaveSlot() const;

        static constexpr int adminCommand = -1;

        int readChoice(int, int, bool allowAdmin = false) const;

        void adminMenu();

        bool adminEdit(int choice, std::optional<int> value = std::nullopt);

        bool confirmDeath() const;

        void rewardProgress();

        void pause() const;

        void header() const;

        void status() const;

        void meter(const std::string &, int) const;

        void advanceTime(Stats before, int m, DailyTask action = DailyTask::None);

        void careMenu();

        void shopMenu();

        void inventoryMenu(std::optional<ItemType> filter = std::nullopt);

        void miniGames();

        int guessNumber();

        int quickMath();

        int rockPaperScissors();

        void renamePet();

        void help() const;

        void achievementsMenu() const;
    };
}
