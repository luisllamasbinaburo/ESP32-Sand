/***************************************************
Copyright (c) 2020-2026 Luis Llamas
(www.luisllamas.es)

This program is free software: you can redistribute it and/or modify it under the terms of the GNU Affero General Public License as published by
the Free Software Foundation, either version 3 of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU Affero General Public License for more details.

You should have received a copy of the GNU Affero General Public License along with this program.  If not, see <http://www.gnu.org/licenses>
****************************************************/

#include "SandGrid.h"

#include <math.h>
#include <stdlib.h>

namespace
{
	constexpr float NECK_HALF_WIDTH = 2.0f;    // the neck is 2 * 2 + 1 = 5 cells wide
	constexpr float HOURGLASS_FLAT = 1 / 12.0f; // straight part at each end, fraction of the height
	constexpr float HALF_TAPER = 0.6f;          // the half hourglass narrows over this fraction of the height

	// The 8 neighbours, counter-clockwise from +x. Consecutive entries are 45 degrees apart.
	constexpr int8_t DIR_X[8] = { 1, 1, 0, -1, -1, -1, 0, 1 };
	constexpr int8_t DIR_Y[8] = { 0, 1, 1, 1, 0, -1, -1, -1 };
}

void SandGrid::Begin(int w, int h)
{
	width = w;
	height = h;
	cells.assign(size_t(w) * h, EMPTY);
	exits.reserve(64);
}

bool SandGrid::InNeck(int x) const
{
	return fabsf(x - (width - 1) / 2.0f) <= NECK_HALF_WIDTH;
}

// The walls are two straight funnels. Each row is open for a width that grows
// linearly from the neck to the full screen.
bool SandGrid::IsWall(int x, int y) const
{
	if (x == 0 || x == width - 1 || y == height - 1) return true;
	if (y == 0) return layout == HOURGLASS || !InNeck(x);

	const float cx = (width - 1) / 2.0f;
	float distance, taper;
	if (layout == HOURGLASS)
	{
		const float cy = (height - 1) / 2.0f;
		distance = fabsf(y - cy);
		taper = cy - height * HOURGLASS_FLAT;
	}
	else
	{
		distance = (float)y;
		taper = height * HALF_TAPER;
	}
	if (distance >= taper) return false;

	const float halfOpen = NECK_HALF_WIDTH + (cx - NECK_HALF_WIDTH) * distance / taper;
	return fabsf(x - cx) > halfOpen;
}

void SandGrid::Load(Layout newLayout, float fill)
{
	layout = newLayout;
	exits.clear();

	// The bulb that starts with sand: rows [top, bottom)
	const int top = 1;
	const int bottom = layout == HOURGLASS ? height / 2 : height - 1;
	int capacity = 0;
	for (int y = 0; y < height; y++)
		for (int x = 0; x < width; x++)
		{
			const bool wall = IsWall(x, y);
			cells[y * width + x] = wall ? WALL : EMPTY;
			if (!wall && y >= top && y < bottom) capacity++;
		}

	// Fill from the bottom of the bulb up, as if the sand had already settled
	int grains = (int)(capacity * fill);
	for (int y = bottom - 1; y >= top && grains > 0; y--)
		for (int x = 0; x < width && grains > 0; x++)
			if (cells[y * width + x] == EMPTY)
			{
				cells[y * width + x] = SAND + Random() % SHADES;
				grains--;
			}
}

void SandGrid::SetGravity(float gx, float gy, float minimum)
{
	hasGravity = sqrtf(gx * gx + gy * gy) >= minimum;
	if (!hasGravity) return;

	// Snap the angle to the nearest of the 8 neighbours (0.785 rad = 45 degrees)
	const int index = (int)lroundf(atan2f(gy, gx) / 0.78539816f) & 7;
	dirX = DIR_X[index];
	dirY = DIR_Y[index];
	for (int side = 0; side < 2; side++)
	{
		const int i = (index + (side ? 1 : 7)) & 7;
		sideX[side] = DIR_X[i];
		sideY[side] = DIR_Y[i];
	}
}

// Grains are visited from the far end of gravity backwards, so a grain always
// moves into a cell that has already been visited this step and never moves
// twice. All three possible moves share the sign of gravity on its non-zero
// axes, which is what makes this order valid.
void SandGrid::Step()
{
	if (!hasGravity) return;
	flip = !flip;

	if (dirY != 0)
	{
		// Row by row. If gravity is vertical the order inside a row does not
		// matter for correctness, so it alternates to avoid a left/right bias.
		const int ys = dirY > 0 ? -1 : 1;
		const int xs = dirX > 0 ? -1 : (dirX < 0 ? 1 : (flip ? -1 : 1));
		for (int j = 0, y = ys < 0 ? height - 1 : 0; j < height; j++, y += ys)
			for (int i = 0, x = xs < 0 ? width - 1 : 0; i < width; i++, x += xs)
				if (cells[y * width + x] >= SAND) Move(x, y);
	}
	else
	{
		// Horizontal gravity: column by column
		const int xs = dirX > 0 ? -1 : 1;
		const int ys = flip ? -1 : 1;
		for (int i = 0, x = xs < 0 ? width - 1 : 0; i < width; i++, x += xs)
			for (int j = 0, y = ys < 0 ? height - 1 : 0; j < height; j++, y += ys)
				if (cells[y * width + x] >= SAND) Move(x, y);
	}
}

void SandGrid::Move(int x, int y)
{
	// Straight first, then the two diagonals in random order. Always trying the
	// same diagonal first would make every pile lean to one side.
	const int first = Random() & 1;
	const int8_t mx[3] = { dirX, sideX[first], sideX[1 - first] };
	const int8_t my[3] = { dirY, sideY[first], sideY[1 - first] };

	const int from = y * width + x;
	for (int k = 0; k < 3; k++)
	{
		const int nx = x + mx[k], ny = y + my[k];
		if (nx < 0 || nx >= width || ny >= height) continue;

		if (ny < 0)
		{
			// Only the open neck of the half hourglass reaches the top edge
			if (layout == HALF_HOURGLASS && InNeck(x))
			{
				exits.push_back((int8_t)(x - (width - 1) / 2));
				cells[from] = EMPTY;
				return;
			}
			continue;
		}

		const int to = ny * width + nx;
		if (cells[to] == EMPTY)
		{
			cells[to] = cells[from];
			cells[from] = EMPTY;
			return;
		}
	}
}

bool SandGrid::Spawn(int offset)
{
	if (layout != HALF_HOURGLASS || !hasGravity || dirY <= 0) return false;

	// Bring the grain inside this neck, which may be narrower than the sender's
	const int centre = (width - 1) / 2;
	int target = centre + offset;
	while (!InNeck(target)) target += target < centre ? 1 : -1;

	// The free cell of the neck (row 0) closest to where the grain left the other device
	for (int d = 0; d < width; d++)
		for (int x : { target - d, target + d })
			if (x > 0 && x < width - 1 && InNeck(x) && cells[x] == EMPTY)
			{
				cells[x] = SAND + Random() % SHADES;
				return true;
			}
	return false;
}

uint32_t SandGrid::Random()
{
	// xorshift32: fast and the same on the ESP32 and the PC simulator
	seed ^= seed << 13;
	seed ^= seed >> 17;
	seed ^= seed << 5;
	return seed;
}
