/***************************************************
Copyright (c) 2020-2026 Luis Llamas
(www.luisllamas.es)

This program is free software: you can redistribute it and/or modify it under the terms of the GNU Affero General Public License as published by
the Free Software Foundation, either version 3 of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU Affero General Public License for more details.

You should have received a copy of the GNU Affero General Public License along with this program.  If not, see <http://www.gnu.org/licenses>
****************************************************/

#pragma once

#include <stdint.h>
#include <vector>

// Falling sand cellular automaton. Every cell of the grid is empty, wall or a
// grain of sand. On each step every grain tries to move one cell in the
// direction of gravity and, if that cell is taken, to one of the two cells
// 45 degrees to each side.
class SandGrid
{
public:
	enum Layout : uint8_t
	{
		HOURGLASS,       // full hourglass, closed on every side
		HALF_HOURGLASS,  // one bulb with the neck open on the top edge
	};

	static constexpr uint8_t EMPTY = 0;
	static constexpr uint8_t WALL = 1;
	static constexpr uint8_t SAND = 2;     // SAND .. SAND + SHADES - 1 are grains
	static constexpr uint8_t SHADES = 4;   // each grain keeps a random shade

	void Begin(int width, int height);

	// Draws the walls of the layout and fills `fill` (0..1) of one bulb with sand:
	// the top bulb of the hourglass, the only bulb of the half hourglass
	void Load(Layout layout, float fill);

	// Gravity vector in screen coordinates (+x right, +y down). It is snapped to
	// one of the 8 neighbours. Below `minimum` (device lying flat) sand stops.
	void SetGravity(float gx, float gy, float minimum);

	void Step();

	// Drops a grain into the open neck, as close as possible to `offset` cells from
	// its centre. Fails if the neck is full or gravity does not point into the device.
	bool Spawn(int offset);

	// Neck offsets of the grains that fell out of the open neck since the last Clear
	std::vector<int8_t>& Exits() { return exits; }

	int Width() const { return width; }
	int Height() const { return height; }
	Layout GetLayout() const { return layout; }
	uint8_t At(int x, int y) const { return cells[y * width + x]; }

private:
	bool IsWall(int x, int y) const;
	bool InNeck(int x) const;
	void Move(int x, int y);
	uint32_t Random();

	int width = 0, height = 0;
	std::vector<uint8_t> cells;
	std::vector<int8_t> exits;
	Layout layout = HOURGLASS;

	bool hasGravity = true;
	int8_t dirX = 0, dirY = 1;            // main move
	int8_t sideX[2] = { -1, 1 };          // the two moves at +-45 degrees
	int8_t sideY[2] = { 1, 1 };
	bool flip = false;                    // alternates the scan order of each row
	uint32_t seed = 0x9E3779B9;
};
