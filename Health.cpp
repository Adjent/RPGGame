#include "Health.h"
Health::Health(int val) : value(val < 0 ? 0 : val), maxValue(val < 0 ? 0 : val) {}
void Health::decrease(int amount) { value -= amount; if (value < 0) value = 0;}
void Health::increase(int amount) { value += amount; if (value > maxValue)value = maxValue;}
bool Health::isZero() const { return value <= 0; }
int Health::getValue() const { return value;}
int Health::getMaxValue() const { return maxValue;}
void Health::increaseMaxAndCurrent(int amount) { if (amount > 0) { maxValue += amount; value += amount; } }
void Health::decreaseMaxAndCurrent(int amount) {
	if (amount > 0) {
		maxValue -= amount;
		if (maxValue < 0) maxValue = 0;
		if (value > maxValue) value = maxValue;
	}
}