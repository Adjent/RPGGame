#include "StrategyUtils.h"
#include "GameField.h"
#include "Unit.h"

#include <cstdlib>
#include <cmath>
#include <string>
#include <queue>
#include <vector>
#include <utility>

ActionResult moveRandomly(Unit* unit, GameField* field) {
    int dx[] = { 0, 0, -1, 1 };
    int dy[] = { -1, 1, 0, 0 };

    std::string dirNames[] = {
        "up", "down", "left", "right"
    };

    int x = field->getX(unit);
    int y = field->getY(unit);
    int dir = rand() % 4;
    int nx = x + dx[dir];
    int ny = y + dy[dir];
    MoveResult moved = unit->move(field, nx, ny);

    return {
        ActionType::Move,
        dirNames[dir],
        moved.success,
        moved.message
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
    const int dx[] = { 0, 0, -1, 1 };
    const int dy[] = { -1, 1, 0, 0 };

    std::vector<std::vector<bool>> visited(height, std::vector<bool>(width, false));
    std::vector<std::vector<std::pair<int, int>>> firstStep(height, std::vector<std::pair<int, int>>(width, { -1, -1 }));
    std::queue<std::pair<int, int>> q;

    q.push({ startX, startY });
    visited[startY][startX] = true;

    bool found = false;

    while (!q.empty() && !found) {
        int x = q.front().first;
        int y = q.front().second;
        q.pop();

        for (int i = 0; i < 4; ++i) {
            int nx = x + dx[i];
            int ny = y + dy[i];
            if (nx < 0 || ny < 0 || nx >= width || ny >= height)continue;
            if (visited[ny][nx])continue;
            if (nx == targetX && ny == targetY) {
                if (x == startX && y == startY) {
                    firstStep[ny][nx] = { nx, ny };
                }
                else {
                    firstStep[ny][nx] = firstStep[y][x];
                }

                found = true;
                break;
            }

            const Terrain* terrain = field->getTerrainAt(nx, ny);

            if (terrain == nullptr || !terrain->canEnter())continue;
            if (field->getUnitAt(nx, ny) != nullptr)continue;

            visited[ny][nx] = true;
            if (x == startX && y == startY) {
                firstStep[ny][nx] = { nx, ny };
            }
            else {
                firstStep[ny][nx] = firstStep[y][x];
            }
            q.push({ nx, ny });
        }
    }

    if (!found) {
        return { ActionType::Wait, "", false };
    }

    int nextX = firstStep[targetY][targetX].first;
    int nextY = firstStep[targetY][targetX].second;

    if (nextX == -1 || nextY == -1) {
        return { ActionType::Wait, "", false };
    }

    std::string direction;

    if (nextY < startY) direction = "up";
    else if (nextY > startY) direction = "down";
    else if (nextX < startX) direction = "left";
    else if (nextX > startX) direction = "right";

    MoveResult moved = unit->move(field, nextX, nextY);

    return { moved.success ? ActionType::Move : ActionType::Wait, moved.success ? direction : "", moved.success, moved.message };
}
