module;
#include <algorithm>
#include <utility>
#include <string>
module tamagotchi.pet;
namespace tama {
    Pet::Pet(std::string n, std::string s) : name_(std::move(n)), species_(std::move(s)) {
    }

    const std::string &Pet::name() const { return name_; }
    const std::string &Pet::species() const { return species_; }
    const Stats &Pet::stats() const { return stats_; }

    const char *Pet::stage() const {
        if (age_ >= 14) return "Взрослый";
        if (age_ >= 3) return "Подросток";
        if (species_ == "Котик") return "Котёнок";
        if (species_ == "Пёс") return "Щенок";
        return "Малыш";
    }

    bool Pet::sleeping() const { return sleeping_; }
    int Pet::ageDays() const { return age_; }
    int Pet::actions() const { return actions_; }
    int Pet::feedCount() const { return feeds_; }
    int Pet::playCount() const { return plays_; }
    void Pet::setSpecies(const std::string &value) { species_ = value; }
    void Pet::rename(const std::string &v) { if (!v.empty())name_ = v; }
    void Pet::setSleeping(bool v) { sleeping_ = v; }
    void Pet::ageOneDay() { ++age_; }
    void Pet::addAction() { ++actions_; }
    void Pet::addFeed() { ++feeds_; }
    void Pet::addPlay() { ++plays_; }

    void Pet::apply(int h, int joy, int e, int clean, int hp) {
        stats_.hunger = clampStat(stats_.hunger + h);
        stats_.happiness = clampStat(stats_.happiness + joy);
        stats_.energy = clampStat(stats_.energy + e);
        stats_.cleanliness = clampStat(stats_.cleanliness + clean);
        stats_.health = clampStat(stats_.health + hp);
    }

    void Pet::addExperience(int v) {
        if (v <= 0)return;
        stats_.experience += v;
        while (stats_.experience >= stats_.level * 100) {
            stats_.experience -= stats_.level * 100;
            ++stats_.level;
            apply(0, 5, 0, 0, 10);
        }
    }

    Mood Pet::mood() const {
        if (sleeping_) return Mood::Sleeping;
        if (stats_.health < 30) return Mood::Sick;
        if (stats_.hunger < 20) return Mood::Angry;
        if (stats_.energy < 25) return Mood::Tired;
        if (stats_.happiness < 20) return Mood::Sad;
        if (stats_.happiness < 45) return Mood::Bored;

        if (stats_.happiness > 75 && stats_.health > 70) {
            return Mood::Happy;
        }

        return Mood::Calm;
    }

    bool Pet::critical() const { return stats_.health <= 0 || stats_.hunger <= 0; }

    std::string Pet::greeting() const {
        const auto say = [&](const char *cat, const char *dog, const char *hamster) {
            if (species_ == "Пёс") return dog;
            if (species_ == "Хомяк") return hamster;
            return cat;
        };
        switch (mood()) {
            case Mood::Happy:
                return say("Мур-р! Почешешь за ушком?", "Гав! Я так рад, что ты здесь!", "Ура! Побегу крутить колесо!");
            case Mood::Calm:
                return say("Мяу! Я пригрелся на подоконнике.", "Я уже принёс поводок. Погуляем?", "Я как раз обустраиваю норку.");
            case Mood::Bored:
                return say("Куда укатился мой клубок?", "Может, покидаешь мне мячик?", "Мне скучно в домике. Поиграем?");
            case Mood::Sad:
                return say("Можно я посижу у тебя на коленях?", "Мне грустно. Погладишь меня?", "Возьми меня на ладошку.");
            case Mood::Angry:
                return say("Мяу! Миска пустая!", "Гав! Давно пора обедать!", "За щёчками пусто. Есть что погрызть?");
            case Mood::Sick:
                return say("Мне плохо, даже мурлыкать тяжело.", "Я приболел. Достань аптечку.", "Лежу в норке, мне нужно лекарство.");
            case Mood::Sleeping:
                return "Хр-р-р...";
            case Mood::Tired:
                return say("Глаза слипаются. Свернусь клубочком.", "Лапы устали. Пора спать.", "Колесо подождёт. Хочу в норку спать.");
        }
        return {};
    }

    void Pet::restore(const Stats &s, bool sl, int age, int actions, int feeds, int plays) {
        stats_ = s;
        sleeping_ = sl;
        age_ = std::max(0, age);
        actions_ = std::max(0, actions);
        feeds_ = std::max(0, feeds);
        plays_ = std::max(0, plays);
    }
}
