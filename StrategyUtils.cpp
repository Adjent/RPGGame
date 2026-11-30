#include "StrategyUtils.h"
#include "GameField.h"
#include "Unit.h"

#include <cstdlib>
#include <cmath>
#include <string>
#include <queue>
#include <vector>
#include <utility>

using namespace std;

ActionResult moveRandomly(Unit* unit, GameField* field) {
    int dx[] = { 0, 0, -1, 1 };
    int dy[] = { -1, 1, 0, 0 };

    string dirNames[] = {
        "up", "down", "left", "right"
    };

    int x = field->getX(unit);
    int y = field->getY(unit);
    int dir = rand() % 4;
    int nx = x + dx[dir];
    int ny = y + dy[dir];
    bool success = unit->move(field, nx, ny);

    return {
        ActionType::Move,
        dirNames[dir],
        success
    };
}

ActionResult moveTowards(
    Unit* unit,
    GameField* field,
    int targetX,
    int targetY
) {
    int startX = field->getX(unit);
    int startY = field->getY(unit);
    int width = field->getWidth();
    int height = field->getHeight();

    if (abs(startX - targetX) + abs(startY - targetY) <= 1) {
        return { ActionType::Wait, "", false };
    }

    const int dx[] = { 0, 0, -1, 1 };
    const int dy[] = { -1, 1, 0, 0 };

    std::vector<std::vector<bool>> visited(height, std::vector<bool>(width, false));

    std::vector<std::vector<std::pair<int, int>>> firstStep(height,
    std::vector<std::pair<int, int>>(width, { -1, -1 }));
    std::queue<std::pair<int, int>> q;

    q.push({ startX, startY });
    visited[startY][startX] = true;

    int destinationX = -1;
    int destinationY = -1;

    while (!q.empty()) {
        int x = q.front().first;
        int y = q.front().second;
        q.pop();
        for (int i = 0; i < 4; ++i) {
            int nx = x + dx[i];
            int ny = y + dy[i];

            if (nx < 0 || ny < 0 ||
                nx >= width || ny >= height) {
                continue;
            }
            if (nx == targetX && ny == targetY) {
                destinationX = x;
                destinationY = y;
                break;
            }

            if (visited[ny][nx])
                continue;
            const Terrain* terrain = field->getTerrainAt(nx, ny);
            if (terrain == nullptr || !terrain->canEnter())
                continue;
            if (field->getUnitAt(nx, ny) != nullptr)
                continue;

            visited[ny][nx] = true;
            if (x == startX && y == startY) {
                firstStep[ny][nx] = { nx, ny };
            }
            else {
                firstStep[ny][nx] = firstStep[y][x];
            }
            q.push({ nx, ny });
        }

        if (destinationX != -1)
            break;
    }

    if (destinationX == -1) {
        return { ActionType::Wait, "", false };
    }

    int nextX = firstStep[destinationY][destinationX].first;
    int nextY = firstStep[destinationY][destinationX].second;

    if (nextX == -1 || nextY == -1) {
        return { ActionType::Wait, "", false };
    }

    std::string direction;

    if (nextY < startY) direction = "up";
    else if (nextY > startY) direction = "down";
    else if (nextX < startX) direction = "left";
    else if (nextX > startX) direction = "right";

    bool success = unit->move(field, nextX, nextY);

    return {
        success ? ActionType::Move : ActionType::Wait,
        success ? direction : "",
        success
    };
}