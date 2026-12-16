module;
#include <array>
#include <optional>
#include <sstream>
#include <iostream>
#include <string>
#include <vector>

module tamagotchi.game;

namespace tama {
    bool Game::confirmDeath() const {
        if (world_.runId.empty()) {
            std::cout << "Здоровье станет нулевым. В обычном режиме доступно лечение.\n";
        } else {
            std::cout << "Питомец " << pet_.name() << " погибнет. Будет удалён файл "
                    << activeSlot_ << ".\n";
        }
        std::cout << "Для подтверждения введи СМЕРТЬ. Enter — отмена.\n> ";
        std::string line;
        return std::getline(std::cin, line) && line == "СМЕРТЬ";
    }

    void Game::adminMenu() {
        const char *password = std::getenv("PET_ADMIN_PASSWORD");
        std::cout << "Пароль разработчика: ";
        std::string input;
        if (!std::getline(std::cin, input)) return;
        if (input != (password && *password ? password : "Pixel2026")) {
            std::cout << "Неверный пароль.\n";
            return;
        }
        std::cout << "Введи номер или команду, например: сытость 40\n"
                << "Команды: сытость, счастье, энергия, чистота, здоровье (0–100), "
                << "монеты (0–999999), возраст (0–99999).\n";
        while (running_ && std::cin) {
            header();
            const auto &s = pet_.stats();
            std::cout << "\nРЕЖИМ РАЗРАБОТЧИКА • " << pet_.name() << " • " << pet_.species()
                    << "\n1. Сытость (" << s.hunger << ")\n2. Счастье (" << s.happiness
                    << ")\n3. Энергия (" << s.energy << ")\n4. Чистота (" << s.cleanliness
                    << ")\n5. Здоровье (" << s.health << ")\n6. Монеты (" << world_.coins()
                    << ")\n7. Уровень и опыт (" << s.level << ", " << s.experience
                    << ")\n8. Возраст в днях (" << pet_.ageDays() << ")\n9. День и время\n"
                    << "10. Добавить предметы\n11. Восстановить пять показателей\n"
                    << "12. Вызвать событие\n13. Заменить задание дня\n"
                    << "14. Открыть все достижения без наград\n15. Сменить вид питомца\n"
                    << "16. Имитировать смерть\n0. Вернуться в игру\n";
            std::cout << "admin> ";
            std::string line;
            if (!std::getline(std::cin, line)) return;
            std::istringstream command(line);
            std::string key, extra;
            if (!(command >> key)) continue;
            if (key == "0" || key == "выход") return;

            struct Field {
                const char *name;
                int choice;
                int maximum;
            };
            constexpr Field fields[] = {
                {"сытость", 1, 100}, {"счастье", 2, 100}, {"энергия", 3, 100},
                {"чистота", 4, 100}, {"здоровье", 5, 100},
                {"монеты", 6, 999999}, {"возраст", 8, 99999}
            };
            int choice = 0;
            std::optional<int> value;
            for (const auto &field: fields) {
                if (key != field.name) continue;
                choice = field.choice;
                int number;
                if (command >> number && number >= 0 && number <= field.maximum && !(command >> extra))
                    value = number;
                else std::cout << "Укажи целое число от 0 до " << field.maximum << ".\n";
                break;
            }
            if (choice && !value) continue;
            if (!choice) {
                std::istringstream menu(line);
                if (!(menu >> choice) || choice < 1 || choice > 16 || menu >> extra) {
                    std::cout << "Введи номер пункта или команду, например: энергия 80\n";
                    continue;
                }
            }
            if (!adminEdit(choice, value)) continue;
            if (!world_.runId.empty() && pet_.stats().health == 0) {
                finishRun();
                return;
            }
            checkpoint();
            if (running_) std::cout << "Изменения применены.\n";
        }
    }

    bool Game::adminEdit(int choice, std::optional<int> value) {
        const auto readValue = [&](int maximum) {
            if (value) return *value;
            std::cout << "Новое значение от 0 до " << maximum << ":\n";
            return readChoice(0, maximum);
        };
        Stats stats = pet_.stats();
        int age = pet_.ageDays();
        switch (choice) {
            case 1:
            case 2:
            case 3:
            case 4:
            case 5: {
                std::array fields{
                    &stats.hunger, &stats.happiness, &stats.energy,
                    &stats.cleanliness, &stats.health
                };
                *fields[choice - 1] = readValue(100);
                if (choice == 5 && stats.health == 0 && !confirmDeath()) return false;
                break;
            }
            case 6: {
                const int amount = readValue(999999);
                if (!std::cin) return false;
                world_.addCoins(amount - world_.coins());
                return true;
            }
            case 7:
                std::cout << "Уровень от 1 до 9999:\n";
                stats.level = readChoice(1, 9999);
                if (!std::cin) return false;
                std::cout << "Опыт от 0 до " << stats.level * 100 - 1 << ":\n";
                stats.experience = readChoice(0, stats.level * 100 - 1);
                break;
            case 8:
                age = readValue(99999);
                break;
            case 9: {
                std::cout << "День от 1 до 99999:\n";
                const int day = readChoice(1, 99999);
                std::cout << "Часы (0–23):\n";
                const int hour = readChoice(0, 23);
                std::cout << "Минуты (0–59):\n";
                const int minute = readChoice(0, 59);
                if (!std::cin) return false;
                world_.restore(day, hour, minute, world_.coins(), world_.dailyTask(), world_.dailyProgress());
                return true;
            }
            case 10: {
                inventory_.printShop(std::cout);
                std::cout << "Выбери предмет. 0 — отмена.\n";
                const auto &shop = inventory_.shop();
                const int index = readChoice(0, static_cast<int>(shop.size()));
                if (!index) return false;
                const auto &item = shop[index - 1];
                std::cout << "Количество от 1 до 999. 0 — отмена.\n";
                const int count = readChoice(0, 999);
                if (!count) return false;
                for (const auto &owned: inventory_.items()) {
                    if (owned.id == item.id && owned.quantity + count > 1000000) {
                        std::cout << "Превышен лимит предметов.\n";
                        return false;
                    }
                }
                inventory_.add(item, count);
                std::cout << item.name << " ×" << count << '\n';
                return true;
            }
            case 11:
                pet_.apply(100, 100, 100, 100, 100);
                return true;
            case 12:
                std::cout << "Событие: " << world_.triggerEvent(pet_, DailyTask::None) << '\n';
                rewardProgress();
                return true;
            case 13: {
                std::cout << "Прогресс задания сбросится.\n1. Покормить\n2. Поиграть\n"
                        << "3. Погулять\n4. Помыть\n0. Отмена\n";
                const int task = readChoice(0, 4);
                if (!task) return false;
                world_.restore(world_.day(), world_.hour(), world_.minute(), world_.coins(),
                               static_cast<DailyTask>(task), 0);
                std::cout << world_.dailyTaskText() << '\n';
                return true;
            }
            case 14:
                std::cout << "Открыть все достижения без начисления наград? 1 — да, 0 — отмена.\n";
                if (!readChoice(0, 1)) return false;
                achievements_.unlockAll();
                return true;
            case 15: {
                constexpr std::array species{"Котик", "Пёс", "Хомяк"};
                std::cout << "1. Котик\n2. Пёс\n3. Хомяк\n0. Отмена\n";
                const int kind = readChoice(0, 3);
                if (!kind) return false;
                pet_.setSpecies(species[kind - 1]);
                return true;
            }
            case 16:
                if (!confirmDeath()) return false;
                stats.health = 0;
                break;
            default:
                return false;
        }
        if (!std::cin) return false;
        pet_.restore(stats, pet_.sleeping(), age, pet_.actions(), pet_.feedCount(), pet_.playCount());
        rewardedLevel_ = stats.level;
        return true;
    }
}
