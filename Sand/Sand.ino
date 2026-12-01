/***************************************************
Copyright (c) 2020-2026 Luis Llamas
(www.luisllamas.es)

This program is free software: you can redistribute it and/or modify it under the terms of the GNU Affero General Public License as published by
the Free Software Foundation, either version 3 of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU Affero General Public License for more details.

You should have received a copy of the GNU Affero General Public License along with this program.  If not, see <http://www.gnu.org/licenses>
****************************************************/

// Falling sand hourglass for the M5StickC Plus. Tilt the device and the sand
// falls that way. In linked mode the screen is half an hourglass: put two
// devices top to top and the sand pours from one into the other over ESP-NOW.
//
//   Tilt       sand falls towards the ground
//   Button A   refill
//   Button B   switch between hourglass and linked half hourglass

#include <M5Unified.h>

#include "SandGrid.h"
#include "SandLink.h"

static constexpr uint8_t ROTATION = 0;        // portrait, as the IMU axes are mapped below
static constexpr uint32_t FRAME_MS = 33;      // ~30 fps
static constexpr int STEPS_PER_FRAME = 3;     // automaton steps per frame: more = faster sand
static constexpr float HOURGLASS_FILL = 0.6f; // fraction of the top bulb filled with sand
static constexpr float LINKED_FILL = 0.3f;    // fraction of the half hourglass filled with sand
static constexpr float MIN_TILT = 0.3f;       // in g. Flatter than this, the sand stays still

static constexpr uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b)
{
	return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}

static constexpr uint16_t BACKGROUND_COLOR = rgb565(0, 0, 0);
static constexpr uint16_t HOURGLASS_WALL_COLOR = rgb565(0, 0, 120);
static constexpr uint16_t LINKED_WALL_COLOR = rgb565(0, 72, 88);
static constexpr uint16_t SAND_COLORS[SandGrid::SHADES] = {
	rgb565(250, 210, 130), rgb565(240, 185, 95), rgb565(225, 160, 70), rgb565(200, 130, 50),
};

M5Canvas canvas(&M5.Display);
SandGrid grid;
bool linkStarted = false;

void DrawSand(M5Canvas& target, const SandGrid& sand)
{
	const uint16_t wall = sand.GetLayout() == SandGrid::HOURGLASS ? HOURGLASS_WALL_COLOR : LINKED_WALL_COLOR;
	for (int y = 0; y < sand.Height(); y++)
		for (int x = 0; x < sand.Width(); x++)
		{
			const uint8_t cell = sand.At(x, y);
			const uint16_t color = cell == SandGrid::EMPTY ? BACKGROUND_COLOR
				: cell == SandGrid::WALL ? wall
				: SAND_COLORS[cell - SandGrid::SAND];
			target.drawPixel(x, y, color);
		}
}

void LoadLayout(SandGrid::Layout layout)
{
	grid.Load(layout, layout == SandGrid::HOURGLASS ? HOURGLASS_FILL : LINKED_FILL);

	// The radio is only turned on the first time linked mode is used
	if (layout == SandGrid::HALF_HOURGLASS && !linkStarted) linkStarted = SandLink::Begin();
}

// Grains arriving from the other device enter through the neck. The other device
// is upside down, so its left is our right: the offset is mirrored.
void ReceiveGrains()
{
	int8_t offset;
	while (SandLink::Peek(offset) && grid.Spawn(-offset)) SandLink::Pop();
}

void SendGrains()
{
	auto& exits = grid.Exits();
	if (!exits.empty() && linkStarted) SandLink::Send(exits.data(), exits.size());
	exits.clear();
}

void setup()
{
	auto cfg = M5.config();
	M5.begin(cfg);
	M5.Display.setRotation(ROTATION);

	canvas.setColorDepth(16);
	canvas.createSprite(M5.Display.width(), M5.Display.height());

	grid.Begin(canvas.width(), canvas.height());
	LoadLayout(SandGrid::HOURGLASS);
}

void loop()
{
	const uint32_t frameStart = millis();
	M5.update();

	if (M5.BtnA.wasClicked()) LoadLayout(grid.GetLayout());
	if (M5.BtnB.wasClicked())
		LoadLayout(grid.GetLayout() == SandGrid::HOURGLASS ? SandGrid::HALF_HOURGLASS : SandGrid::HOURGLASS);

	// The accelerometer reads +1 g on the axis pointing up, so the sand falls
	// along -X and +Y of the screen
	float accX = 0, accY = 0, accZ = 0;
	if (M5.Imu.getAccel(&accX, &accY, &accZ)) grid.SetGravity(-accX, accY, MIN_TILT);

	for (int i = 0; i < STEPS_PER_FRAME; i++)
	{
		if (grid.GetLayout() == SandGrid::HALF_HOURGLASS) ReceiveGrains();
		grid.Step();
	}
	SendGrains();

	DrawSand(canvas, grid);
	canvas.pushSprite(0, 0);

	const uint32_t elapsed = millis() - frameStart;
	if (elapsed < FRAME_MS) delay(FRAME_MS - elapsed);
}
