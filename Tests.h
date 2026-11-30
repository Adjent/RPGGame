#pragma once

#include <vector>

class UnitFactory;

void runTestMenu(const std::vector<UnitFactory*>& factories);
void runAllTests(const std::vector<UnitFactory*>& factories);
