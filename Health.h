#pragma once
class Health {
private:
    int value;
    int maxValue;
public:
    Health(int val = 0);
    void decrease(int amount);
    void increase(int amount);
    bool isZero() const;
    int getValue() const;
    int getMaxValue() const;
    void increaseMaxAndCurrent(int amount);
    void decreaseMaxAndCurrent(int amount);
};