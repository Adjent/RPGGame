#include "Attack.h"

Attack::Attack(int dmg, int rng) : damage(dmg), range(rng) {}

int Attack::getValue() const { return damage; }
int Attack::getRange() const { return range; }
void Attack::increaseDamage(int amount) { if (amount > 0)damage += amount; }
void Attack::decreaseDamage(int amount) {
	if (amount > 0) {
		damage -= amount;
		if (damage < 0) damage = 0;
	}
}