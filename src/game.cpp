module;
#include <iostream>
#include <string>
#include <array>
#include <optional>
#include <vector>
#include <algorithm>
#include <filesystem>
#include <system_error>
module tamagotchi.game;
namespace tama {
    namespace {
        void printChanges(const Stats &before, const Stats &after) {
            bool first = true;
            const auto change = [&](const char *label, int difference) {
                if (!difference) return;
                std::cout << (first ? "За ход: " : " | ") << label << ' '
                          << (difference > 0 ? "+" : "") << difference;
                first = false;
            };
            change("сытость", after.hunger - before.hunger);
            change("счастье", after.happiness - before.happiness);
            change("энергия", after.energy - before.energy);
            change("чистота", after.cleanliness - before.cleanliness);
            change("здоровье", after.health - before.health);
            int earned = after.experience - before.experience;
            for (int level = before.level; level < after.level; ++level) earned += level * 100;
            change("опыт", earned);
            if (!first) std::cout << '\n';
        }

        const char *activityRefusal(const Pet &pet, int energy) {
            if (pet.sleeping()) return "спит.";
            if (pet.stats().hunger < 20) return "слишком голоден. Сначала покорми его.";
            if (pet.stats().health <= 10) return "плохо себя чувствует. Сначала нужно лечение.";
            if (pet.stats().energy < energy) return "слишком устал. Пора поспать.";
            return nullptr;
        }

        const char *itemRefusal(const Pet &pet, ItemType type) {
            if (pet.sleeping()) return "спит.";
            switch (type) {
                case ItemType::Food: return "сыт и доволен.";
                case ItemType::Toy:
                    if (const auto reason = activityRefusal(pet, 15)) return reason;
                    return "уже вдоволь наигрался.";
                case ItemType::Cleaning: return "уже чист, здоров и доволен.";
                case ItemType::Medicine: return "полностью здоров.";
                case ItemType::Special: return "и так счастлив на все сто.";
            }
            return "не может использовать этот предмет.";
        }

        std::string readName() {
            std::string name;
            while (std::getline(std::cin, name)) {
                const auto first = name.find_first_not_of(" \t\r");
                if (first == std::string::npos) return {};
                name = name.substr(first, name.find_last_not_of(" \t\r") - first + 1);
                const auto length = std::count_if(name.begin(), name.end(),
                                                  [](unsigned char ch) { return (ch & 0xc0) != 0x80; });
                if (length <= 30) return name;
                std::cout << "Введи до 30 символов: ";
            }
            return {};
        }
    }

    bool Game::loadSlot() {
        const auto path = chooseSaveSlot();
        if (path.empty()) return false;
        if (!storage_.load(path, pet_, world_, inventory_, achievements_)) {
            std::cout << "Ячейка пуста, недоступна или файл повреждён.\n";
            return false;
        }
        rewardedLevel_ = pet_.stats().level;
        activeSlot_ = world_.runId.empty() ? "" : path;
        std::cout << "Загружено.\n";
        return true;
    }

    bool Game::start() {
        while (std::cin) {
            std::cout << "\nМОЙ МАЛЕНЬКИЙ ТАМАГОЧИ\n1. Новая игра\n2. Загрузить\n0. Выход\n";
            const int choice = readChoice(0, 2);
            if (!choice) return false;
            if (choice == 2) {
                if (loadSlot()) return true;
                continue;
            }

            std::cout << "1. Котик — быстрее восстанавливает энергию во сне\n"
                    << "2. Пёс — больше радости от игр\n3. Хомяк — медленнее голодает днём\n0. Назад\n";
            const int kind = readChoice(0, 3);
            if (!kind) continue;
            std::cout << "1. Обычный режим\n2. Хардкор — автосохранение в одной пустой ячейке.\n"
                    << "При нулевом здоровье питомец погибнет, а ячейка будет удалена.\n0. Назад\n";
            const int mode = readChoice(0, 2);
            if (!mode) continue;
            std::cout << "Как назовём питомца? (Enter — Пиксель): ";
            const auto name = readName();
            if (!std::cin) return false;
            const std::array kinds{"Котик", "Пёс", "Хомяк"};
            pet_ = Pet(name.empty() ? "Пиксель" : name, kinds[kind - 1]);
            world_ = GameWorld{};
            if (mode == 1) return true;

            const auto path = chooseSaveSlot();
            if (path.empty()) continue;
            std::error_code error;
            if (std::filesystem::symlink_status(path, error).type() != std::filesystem::file_type::not_found) {
                std::cout << "Для хардкора нужна пустая ячейка.\n";
                continue;
            }
            for (int i = 0; i < 24; ++i) world_.runId += std::to_string(world_.randomInt(0, 9));
            if (storage_.save(path, pet_, world_, inventory_, achievements_)) {
                activeSlot_ = path;
                return true;
            }
            std::cout << "Ошибка создания сохранения.\n";
        }
        return false;
    }

    bool Game::ownsSlot() const {
        Pet pet;
        GameWorld world;
        Inventory inventory;
        AchievementManager achievements;
        return !world_.runId.empty()
               && storage_.load(activeSlot_, pet, world, inventory, achievements)
               && world.runId == world_.runId;
    }

    void Game::checkpoint() {
        if (world_.runId.empty()) return;
        if (!ownsSlot() || !storage_.save(activeSlot_, pet_, world_, inventory_, achievements_)) {
            std::cout << "Ошибка автосохранения. Проверь ячейку и права доступа. Игра остановлена.\n";
            running_ = false;
        }
    }

    void Game::finishRun() {
        running_ = false;
        std::error_code error;
        std::cout << pet_.name() << " погиб. Игра окончена.\n";
        if (ownsSlot() && std::filesystem::remove(activeSlot_, error)) {
            std::cout << "Сохранение хардкора удалено.\n";
        } else {
            std::cout << "Не удалось удалить сохранение. Проверь " << activeSlot_ << '\n';
        }
    }

    std::string Game::chooseSaveSlot() const {
        const std::array<std::string, 3> paths{
            "saves/tamagotchi.sav",
            "saves/tamagotchi_2.sav",
            "saves/tamagotchi_3.sav"
        };

        std::cout << "\nВыбери ячейку сохранения:\n";
        for (std::size_t index = 0; index < paths.size(); ++index) {
            std::error_code error;
            const bool exists = std::filesystem::exists(paths[index], error);

            std::cout << index + 1 << ". Ячейка " << index + 1 << " — ";
            if (error) {
                std::cout << "не удалось проверить\n";
            } else {
                Pet pet;
                GameWorld world;
                Inventory inventory;
                AchievementManager achievements;
                if (!exists) std::cout << "пустая\n";
                else if (storage_.load(paths[index], pet, world, inventory, achievements)) {
                    std::cout << pet.name() << " • " << pet.species() << " • день " << world.day()
                            << " • " << world.timeString() << (world.runId.empty() ? "" : " • Хардкор") << '\n';
                } else std::cout << "файл недоступен или повреждён\n";
            }
        }

        std::cout << "0. Отмена\n";
        const int choice = readChoice(0, static_cast<int>(paths.size()));
        if (!std::cin || choice == 0) return {};

        return paths[static_cast<std::size_t>(choice - 1)];
    }

    bool Game::saveToSlot() const {
        if (!world_.runId.empty()) {
            std::cout << "Хардкор сохраняется автоматически в " << activeSlot_ << '\n';
            return true;
        }
        const std::string path = chooseSaveSlot();
        if (path.empty()) return false;

        std::error_code error;
        const bool exists = std::filesystem::exists(path, error);
        if (error) {
            std::cout << "Не удалось проверить выбранную ячейку.\n";
            return false;
        }

        if (exists) {
            Pet pet;
            GameWorld world;
            Inventory inventory;
            AchievementManager achievements;
            if (storage_.load(path, pet, world, inventory, achievements) && !world.runId.empty()) {
                std::cout << "Ячейка хардкора защищена от перезаписи.\n";
                return false;
            }
            std::cout << "Ячейка занята. Перезаписать? (1 — да, 0 — нет):\n";
            const int choice = readChoice(0, 1);
            if (!std::cin || choice == 0) return false;
        }

        if (!storage_.save(path, pet_, world_, inventory_, achievements_)) {
            std::cout << "Ошибка сохранения.\n";
            return false;
        }

        std::cout << "Сохранено.\n";
        return true;
    }

    Game::Game() = default;

    void Game::header() const {
        if (!world_.runId.empty()) std::cout << "\n[Хардкор • автосохранение]";
        std::cout <<
                "\n========================================\nМОЙ МАЛЕНЬКИЙ ТАМАГОЧИ\n========================================\nДень "
                << world_.day() << " | " << world_.timeString() << " | Монеты: " << world_.coins() << "\n";
    }

    void Game::meter(const std::string &label, int v) const {
        std::cout << label << ' ' << progressBar(v) << ' ' << v << "/100\n";
    }

    void Game::status() const {
        header();
        const auto &s = pet_.stats();
        std::cout << pet_.species() << " по имени " << pet_.name() << "\nНастроение: " << moodName(pet_.mood()) << "\n"
                << pet_.greeting() << "\n\n";
        meter("Сытость ", s.hunger);
        meter("Счастье ", s.happiness);
        meter("Энергия ", s.energy);
        meter("Чистота ", s.cleanliness);
        meter("Здоровье", s.health);
        const int age = pet_.ageDays();
        const int lastDigit = age % 10;
        const int lastTwoDigits = age % 100;

        const char *dayWord = "дней";

        if (lastTwoDigits < 11 || lastTwoDigits > 14) {
            if (lastDigit == 1) {
                dayWord = "день";
            } else if (lastDigit >= 2 && lastDigit <= 4) {
                dayWord = "дня";
            }
        }

        std::cout << "Уровень: " << s.level
                << " | Опыт: " << s.experience
                << '/' << s.level * 100 << '\n';

        std::cout << "Стадия: " << pet_.stage() << "\nВозраст: " << age << ' ' << dayWord << '\n';
        if (s.health < 30) std::cout << "Нужно лечение.\n";
        if (s.hunger < 30) std::cout << "Пора подкрепиться.\n";
        if (pet_.critical())std::cout << "ВНИМАНИЕ: питомцу нужна помощь!\n";
        std::cout << "Задание дня: " << world_.dailyTaskText() << " — "
                << world_.dailyProgress() << '/' << world_.dailyGoal();

        if (world_.dailyProgress() == world_.dailyGoal()) {
            std::cout << " (награда получена)\n";
        } else {
            std::cout << " (награда: " << coinAmount(GameWorld::dailyReward) << ")\n";
        }
    }

    int Game::readChoice(int lo, int hi, bool allowAdmin) const {
        while (true) {
            std::cout << "> ";
            std::string line;
            if (!std::getline(std::cin, line))return 0;
            if (allowAdmin && line == "admin") return adminCommand;
            try {
                std::size_t n = 0;
                int v = std::stoi(line, &n);
                if (n == line.size() && v >= lo && v <= hi)return v;
            } catch (...) {
            }
            std::cout << "Введите число от " << lo << " до " << hi << ".\n";
        }
    }

    void Game::pause() const {
        std::cout << "\nEnter — продолжить...";
        std::string s;
        std::getline(std::cin, s);
    }

    void Game::advanceTime(Stats before, int m, DailyTask action) {
        if (world_.recordDailyAction(action)) {
            world_.addCoins(GameWorld::dailyReward);
            std::cout << "Задание дня выполнено: +"
                    << coinAmount(GameWorld::dailyReward) << "!\n";
        }

        constexpr int minutesPerTick = 30;
        const int oldDay = world_.day();
        const int minutesIntoTick = world_.minute() % minutesPerTick;

        world_.advance(m);

        const int ticks = (minutesIntoTick + m) / minutesPerTick;
        for (int i = 0; i < ticks; ++i) {
            needs_.tick(pet_);
            if (!world_.runId.empty() && pet_.stats().health == 0) {
                finishRun();
                return;
            }
        }

        if (oldDay != world_.day()) {
            pet_.ageOneDay();
            std::cout << "Наступил новый день!\n";
        }

        const auto event = world_.nextEvent(pet_, action);
        if (!event.empty()) std::cout << "Событие: " << event << '\n';
        pet_.setSleeping(false);
        rewardProgress();
        printChanges(before, pet_.stats());
        checkpoint();
    }

    void Game::rewardProgress() {
        achievements_.check(pet_, world_);
        if (pet_.stats().level > rewardedLevel_) {
            const int bonus = 20 * (pet_.stats().level - rewardedLevel_);
            rewardedLevel_ = pet_.stats().level;
            world_.addCoins(bonus);
            std::cout << "Новый уровень " << rewardedLevel_ << "! +" << coinAmount(bonus) << ".\n";
        }
    }

    void Game::careMenu() {
        while (running_) {
            header();
            std::cout
                    << "\n1. Покормить\n2. Поиграть\n3. Помыть\n4. Лечить\n"
                    << "5. Погладить\n6. Тренировка\n7. Спать\n"
                    << "8. Предмет из инвентаря\n9. Погулять\n0. Назад\n";

            const int c = readChoice(0, 9);
            if (!std::cin || c == 0) return;

            if (c == 8) {
                inventoryMenu();
                pause();
                continue;
            }

            if (c == 2 || c == 6 || c == 9) {
                if (const auto reason = activityRefusal(pet_, c == 6 ? 20 : 15)) {
                    std::cout << pet_.name() << ' ' << reason << '\n';
                    pause();
                    continue;
                }
            }

            if (c >= 1 && c <= 4) {
                constexpr std::array categories{ItemType::Food, ItemType::Toy, ItemType::Cleaning, ItemType::Medicine};
                inventoryMenu(categories[c - 1]);
                pause();
                continue;
            }

            const Stats before = pet_.stats();
            const auto &name = pet_.name();
            switch (c) {
                case 5:
                    if (needs_.pet(pet_)) {
                        std::cout << name << " радуется ласке.\n";
                        advanceTime(before, 30);
                    } else std::cout << name << " и так счастлив на все сто.\n";
                    break;
                case 6:
                    if (needs_.train(pet_)) {
                        std::cout << name << " закончил тренировку.\n";
                        advanceTime(before, 30);
                    } else std::cout << name << " уже здоров и доволен. Тренировка пока не нужна.\n";
                    break;
                case 7:
                    if (needs_.sleep(pet_)) {
                        advanceTime(before, 8 * 60);
                        if (!running_) return;
                        std::cout << name << " поспал 8 часов и проснулся.\n";
                    } else std::cout << name << " полон энергии и пока не хочет спать.\n";
                    break;
                case 9:
                    if (needs_.walk(pet_)) {
                        std::cout << name << " вернулся с прогулки.\n";
                        advanceTime(before, 30, DailyTask::Walk);
                    }
                    break;
            }
            pause();
        }
    }

    void Game::shopMenu() {
        while (running_) {
            header();
            inventory_.printShop(std::cout);
            std::cout << "0. Назад\n";
            int c = readChoice(0, static_cast<int>(inventory_.shop().size()));
            if (!c)return;
            int money = world_.coins();
            if (inventory_.buy(static_cast<std::size_t>(c - 1), money)) {
                world_.spendCoins(world_.coins() - money);
                const auto &item = inventory_.shop()[c - 1];
                std::cout << "В инвентаре новый предмет «" << item.name << "». Цена: "
                          << coinAmount(item.price) << ".\n";
                advanceTime(pet_.stats(), 10);
            } else std::cout << "Недостаточно монет.\n";
            pause();
        }
    }

    void Game::inventoryMenu(std::optional<ItemType> filter) {
        const auto selection = inventory_.print(std::cout, filter);
        if (selection.empty()) {
            if (filter) std::cout << "Нет предметов категории «" << itemTypeName(*filter) << "».\n";
            else std::cout << "Инвентарь пуст.\n";
            std::cout << "1. Перейти в магазин\n0. Назад\n";
            if (readChoice(0, 1) == 1) shopMenu();
            return;
        }
        std::cout << "Номер предмета для использования (0 — отмена):\n";
        const int c = readChoice(0, static_cast<int>(selection.size()));
        if (!c) return;

        const auto index = selection[c - 1];
        const Stats before = pet_.stats();
        // Using the last copy can erase the inventory entry.
        const Item item = inventory_.items()[index];
        const auto type = item.type;
        if (!inventory_.use(index, pet_, needs_)) {
            std::cout << pet_.name() << ' ' << itemRefusal(pet_, type) << '\n';
            return;
        }

        DailyTask action = DailyTask::None;
        switch (type) {
            case ItemType::Food: action = DailyTask::Feed;
                break;
            case ItemType::Toy: action = DailyTask::Play;
                break;
            case ItemType::Cleaning: action = DailyTask::Clean;
                break;
            case ItemType::Medicine:
            case ItemType::Special: break;
        }

        std::cout << pet_.name() << ' ' << item.description << ".\n";
        if (item.remaining == 1 && item.quantity == 1)
            std::cout << "Предмет «" << item.name << "» закончился.\n";
        advanceTime(before, type == ItemType::Special ? 20 : 30, action);
    }

    int Game::guessNumber() {
        const int secret = world_.randomInt(1, 10);
        std::cout << "Угадай число от 1 до 10. Три попытки, 0 — выход.\n";
        for (int attempt = 0; attempt < 3; ++attempt) {
            const int guess = readChoice(0, 10);
            if (!guess) return 0;
            if (guess == secret) return 15 - 5 * attempt;
            if (attempt < 2) std::cout << (guess < secret ? "Больше!\n" : "Меньше!\n");
        }
        std::cout << "Загаданное число — " << secret << ".\n";
        return 0;
    }

    int Game::quickMath() {
        std::cout << "Четыре примера. Каждый верный ответ приносит 5 монет. 0 — завершить.\n";
        int score = 0;
        for (int round = 0; round < 4; ++round) {
            const int a = world_.randomInt(1, 49);
            const int b = world_.randomInt(1, 49);
            std::cout << a << " + " << b << " = ?\n";
            const int answer = readChoice(0, 98);
            if (!answer) break;
            if (answer == a + b) {
                score += 5;
                std::cout << "Верно!\n";
            } else std::cout << "Ответ — " << a + b << ".\n";
        }
        return score;
    }

    int Game::rockPaperScissors() {
        constexpr std::array names{"Камень", "Ножницы", "Бумага"};
        std::cout << "1. Камень\n2. Ножницы\n3. Бумага\n0. Назад\n";
        const int choice = readChoice(0, 3);
        if (!choice) return 0;
        const int opponent = world_.randomInt(0, 2);
        std::cout << "Соперник выбрал «" << names[opponent] << "».\n";
        if (choice - 1 == opponent) {
            std::cout << "Ничья!\n";
            return 5;
        }
        if (choice % 3 == opponent) {
            std::cout << "Победа!\n";
            return 10;
        }
        std::cout << "Победил соперник.\n";
        return 0;
    }

    void Game::miniGames() {
        while (running_ && std::cin) {
            header();
            std::cout << "\n1. Угадай число (5–15 монет)\n2. Быстрый счёт (до 20 монет)\n"
                    << "3. Камень, ножницы, бумага (5 за ничью, 10 за победу)\n0. Назад\n";
            int prize = 0;
            switch (readChoice(0, 3)) {
                case 0: return;
                case 1: prize = guessNumber();
                    break;
                case 2: prize = quickMath();
                    break;
                case 3: prize = rockPaperScissors();
                    break;
            }
            if (prize > 0) {
                world_.addCoins(prize);
                std::cout << "Награда: +" << coinAmount(prize) << "!\n";
                checkpoint();
            }
        }
    }

    void Game::renamePet() {
        std::cout << "Новое имя: ";
        const auto n = readName();
        if (!n.empty()) {
            pet_.rename(n);
            checkpoint();
        } else std::cout << "Имя должно быть длиной 1–30 символов.\n";
    }

    void Game::help() const {
        header();
        std::cout <<
            "\nУХОД И ВРЕМЯ\n"
            "1 — состояние и задание дня. 2 — уход. 3 — все предметы. 4 — магазин.\n"
            "Еда, игрушки, средства гигиены и лекарства расходуются при успешном действии.\n"
            "Мячик ×2 [7/10] — у первого осталось 7 игр, второй целый.\n"
            "Уход занимает 30 минут, покупка — 10, жетон — 20. Сон длится 8 часов.\n"
            "Для сна нужна энергия ниже 80. Для игры и прогулки — от 15, тренировки — от 20.\n"
            "Для активности нужны сытость от 20 и здоровье выше 10.\n"
            "Строка «За ход» учитывает время, события и награды.\n"
            "\nЗАРАБОТОК\n"
            "11 — бесплатные мини-игры. Два верных ответа в быстром счёте дадут 10 монет.\n"
            "Задание дня приносит 15 монет и обновляется в полночь.\n"
            "5 — достижения. За каждое дают 10 монет и 15 опыта, за уровень — 20 монет.\n"
            "\nЗДОРОВЬЕ И СОХРАНЕНИЯ\n"
            "При сытости ниже 15 или чистоте ниже 10 здоровье убывает каждые полчаса.\n"
            "При здоровье ниже 35 нужно лечение. Во сне опасна нулевая сытость.\n"
            "7 — сохранить, 8 — загрузить, 10 — удалить. В обычной игре доступно лечение даже при 0.\n"
            "В хардкоре игра сохраняется сама. Ноль здоровья удаляет активную ячейку.\n";
        pause();
    }

    void Game::achievementsMenu() const {
        header();
        achievements_.print(std::cout);
        pause();
    }

    void Game::deleteSaveSlot() const {
        const std::string path = chooseSaveSlot();
        if (path.empty()) return;

        std::error_code error;
        if (path == activeSlot_) {
            std::cout << "Нельзя удалить активную ячейку хардкора.\n";
            return;
        }
        const auto status = std::filesystem::symlink_status(path, error);

        if (status.type() == std::filesystem::file_type::not_found) {
            std::cout << "Ячейка уже пуста.\n";
            return;
        }

        if (error || !std::filesystem::is_regular_file(status)) {
            std::cout << "Не удалось открыть файл сохранения для удаления.\n";
            return;
        }

        std::cout << "Удалить сохранение из выбранной ячейки? (1 — да, 0 — нет):\n";
        const int choice = readChoice(0, 1);
        if (!std::cin || choice == 0) return;

        const bool removed = std::filesystem::remove(path, error);
        if (error) {
            std::cout << "Не удалось удалить сохранение.\n";
        } else if (!removed) {
            std::cout << "Ячейка уже пуста.\n";
        } else {
            std::cout << "Сохранение удалено.\n";
        }
    }

    void Game::run() {
        if (!start()) return;

        while (running_) {
            header();
            std::cout
                    << "\n1. Состояние\n2. Забота\n3. Инвентарь\n4. Магазин\n"
                    << "5. Достижения\n6. Переименовать\n7. Сохранить\n"
                    << "8. Загрузить\n9. Справка\n10. Удалить сохранение\n11. Мини-игры\n0. Выход\n";

            const int choice = readChoice(0, 11, true);
            if (!std::cin) return;

            switch (choice) {
                case adminCommand:
                    adminMenu();
                    break;
                case 1:
                    status();
                    pause();
                    break;
                case 2:
                    careMenu();
                    break;
                case 3:
                    inventoryMenu();
                    pause();
                    break;
                case 4:
                    shopMenu();
                    break;
                case 5:
                    achievementsMenu();
                    break;
                case 6:
                    renamePet();
                    pause();
                    break;
                case 7:
                    saveToSlot();
                    pause();
                    break;
                case 8:
                    loadSlot();
                    pause();
                    break;
                case 11:
                    miniGames();
                    break;
                case 10:
                    deleteSaveSlot();
                    pause();
                    break;
                case 9:
                    help();
                    break;
                case 0: {
                    if (!world_.runId.empty()) return;
                    std::cout << "Сохранить перед выходом? (1 — да, 0 — нет):\n";
                    const int saveChoice = readChoice(0, 1);
                    if (!std::cin) return;

                    if (saveChoice == 1 && !saveToSlot()) break;

                    running_ = false;
                    std::cout << "До встречи!\n";
                    break;
                }
            }
        }
    }
}
