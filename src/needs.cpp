module;
#include <string>

module tamagotchi.needs;
import tamagotchi.types;

namespace tama {
    namespace {
        bool canIncrease(int value, int amount) {
            return amount > 0 && value < 100;
        }
    }

    bool NeedsSystem::feed(Pet &p, int strength) const {
        if (p.sleeping()) return false;

        const Stats &s = p.stats();
        if (!canIncrease(s.hunger, strength) &&
            !canIncrease(s.happiness, 3)) {
            return false;
        }

        p.apply(strength, 3, -2, -1, 0);
        p.addFeed();
        p.addExperience(8);
        p.addAction();
        return true;
    }

    bool NeedsSystem::play(Pet &p, int fun) const {
        if (!canPlay(p)) return false;
        if (p.stats().hunger < 20) return false;
        if (!canIncrease(p.stats().happiness, fun)) return false;

        if (p.species() == "Пёс") fun += 5;
        p.apply(-5, fun, -12, -3, 0);
        p.addPlay();
        p.addExperience(12);
        p.addAction();

        return true;
    }

    bool NeedsSystem::walk(Pet &p) const {
        if (!canPlay(p)) return false;
        if (p.stats().hunger < 20) return false;

        p.apply(-5, 15, -8, -3, 0);
        p.addExperience(10);
        p.addAction();

        return true;
    }

    bool NeedsSystem::clean(Pet &p, int strength) const {
        if (p.sleeping()) return false;

        const Stats &s = p.stats();
        if (!canIncrease(s.happiness, 7) &&
            !canIncrease(s.cleanliness, strength) &&
            !canIncrease(s.health, 2)) {
            return false;
        }

        p.apply(0, 7, -3, strength, 2);
        p.addExperience(6);
        p.addAction();
        return true;
    }

    bool NeedsSystem::heal(Pet &p, int amount) const {
        if (p.sleeping()) return false;

        const Stats &s = p.stats();

        if (!canIncrease(s.health, amount)) {
            return false;
        }

        p.apply(0, 0, 0, 0, amount);
        p.addExperience(5);
        p.addAction();

        return true;
    }

    bool NeedsSystem::sleep(Pet &p) const {
        if (p.sleeping()) return false;
        if (p.stats().energy >= 80) return false;

        p.setSleeping(true);
        p.addAction();

        return true;
    }

    bool NeedsSystem::train(Pet &p) const {
        if (!canPlay(p)) return false;
        if (p.stats().hunger < 20) return false;
        if (p.stats().energy < 20) return false;

        const Stats &s = p.stats();

        if (!canIncrease(s.happiness, 5) &&
            !canIncrease(s.health, 1)) {
            return false;
        }

        p.apply(-7, 5, -18, -2, 1);
        p.addExperience(p.ageDays() >= 14 ? 25 : 20);
        p.addAction();

        return true;
    }

    bool NeedsSystem::pet(Pet &p) const {
        if (p.sleeping()) return false;
        if (!canIncrease(p.stats().happiness, 12)) return false;

        p.apply(0, 12, 0, 0, 0);
        p.addExperience(3);
        p.addAction();
        return true;
    }

    void NeedsSystem::tick(Pet &p) const {
        if (p.sleeping()) {
            p.apply(-1, 1, p.species() == "Котик" ? 6 : 5, 0, 0);
            if (p.stats().hunger == 0) p.apply(0, 0, 0, 0, -2);
            return;
        }

        p.apply(p.species() == "Хомяк" ? -2 : -3, -2, -2, -1, 0);

        if (p.stats().hunger < 15 || p.stats().cleanliness < 10) {
            p.apply(0, -2, 0, 0, -2);
        }

        if (p.stats().health < 35) {
            p.apply(0, -1, 0, 0, -1);
        }
    }

    bool NeedsSystem::canPlay(const Pet &p) const {
        return !p.sleeping() &&
               p.stats().energy >= 15 &&
               p.stats().health > 10;
    }

    bool NeedsSystem::needsFood(const Pet &p) const {
        return p.stats().hunger < 45;
    }

    bool NeedsSystem::needsRest(const Pet &p) const {
        return p.stats().energy < 25;
    }
}
