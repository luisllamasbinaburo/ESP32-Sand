// Just enough of M5Unified to run the sketch on a PC: a StickC Plus sized
// display, an off-screen canvas, the IMU and buttons A and B, all driven by
// the script in main.cpp.
#pragma once

#include "Arduino.h"

#include <algorithm>
#include <vector>

// Frame buffer with the drawing primitive the sketch uses
class SimGfx
{
public:
	int w = 0, h = 0;
	std::vector<uint16_t> px;

	int width() const { return w; }
	int height() const { return h; }
	void resize(int W, int H) { w = W; h = H; px.assign(size_t(W) * H, 0); }

	void drawPixel(int x, int y, uint16_t c) { if (x >= 0 && y >= 0 && x < w && y < h) px[size_t(y) * w + x] = c; }
};

class SimDisplay : public SimGfx
{
public:
	void setRotation(uint8_t r) { resize((r & 1) ? 240 : 135, (r & 1) ? 135 : 240); }   // StickC Plus
};

class M5Canvas : public SimGfx
{
public:
	explicit M5Canvas(SimDisplay* parent) : _parent(parent) {}
	void setColorDepth(int) {}
	void* createSprite(int W, int H) { resize(W, H); return px.data(); }
	void pushSprite(int x, int y)
	{
		for (int j = 0; j < h; j++)
			for (int i = 0; i < w; i++) _parent->drawPixel(x + i, y + j, px[size_t(j) * w + i]);
	}

private:
	SimDisplay* _parent;
};

// Buttons only report clicks. The script queues them with Click() and they are
// true during the next M5.update() only.
struct SimButton
{
	bool queued = false, clicked = false;
	void Click() { queued = true; }
	bool wasClicked() const { return clicked; }
	void update() { clicked = queued; queued = false; }
};

struct SimImu
{
	float ax = 0, ay = 1, az = 0;   // upright, screen facing the user
	bool getAccel(float* x, float* y, float* z) { *x = ax; *y = ay; *z = az; return true; }
};

struct SimConfig {};

struct SimM5
{
	SimDisplay Display;
	SimImu Imu;
	SimButton BtnA, BtnB;

	SimConfig config() { return {}; }
	void begin(SimConfig) { Display.setRotation(0); }
	void update() { BtnA.update(); BtnB.update(); }
};

inline SimM5 M5;
