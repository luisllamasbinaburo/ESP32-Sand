// ESP32-Sand simulator
// Compiles the real sketch for the PC, drives it with a script (tilt angle and
// button presses) and records what it draws. Generates the images of the README.
//
//   sand_sim [output_folder]

#include <cmath>
#include <cstdio>
#include <deque>
#include <string>
#include <unordered_map>
#include <vector>

#include "Arduino.h"
#include "M5Unified.h"
#include "GifWriter.h"

unsigned long g_simMillis = 0;

#include "../../Sand/Sand.ino"

// ---------------------------------------------------------------------------
// Colours. A GIF has a single palette of up to 256 colours: index 0 is
// "unchanged since the previous frame" (transparent), then the background and
// the device body, then every colour the sketch can draw.

static const uint32_t BODY = 0xFF6A13, BUTTON = 0xE85A0C, BUTTON_PRESSED = 0xFFC08A, SIDE_KEY = 0xC94E08;
static const uint32_t BEZEL = 0x111111, BACKGROUND = 0x0D1117;

static uint32_t Rgb565To888(uint16_t c)
{
	uint32_t r = (c >> 11) & 0x1F, g = (c >> 5) & 0x3F, b = c & 0x1F;
	return ((r * 255 / 31) << 16) | ((g * 255 / 63) << 8) | (b * 255 / 31);
}

class ColorTable
{
public:
	std::vector<uint32_t> Rgb{ 0x000000 };   // 0 = transparent
	std::unordered_map<uint32_t, uint8_t> Index;

	ColorTable()
	{
		for (uint32_t c : { BACKGROUND, BODY, BUTTON, BUTTON_PRESSED, SIDE_KEY, BEZEL }) Add(c);
		for (uint16_t c : { BACKGROUND_COLOR, HOURGLASS_WALL_COLOR, LINKED_WALL_COLOR }) Add565(c);
		for (uint16_t c : SAND_COLORS) Add565(c);
	}

	uint8_t Of(uint32_t rgb) const
	{
		auto it = Index.find(rgb);
		if (it == Index.end()) { printf("Colour %06X not in the GIF palette\n", rgb); return 0; }
		return it->second;
	}
	uint8_t Of565(uint16_t c) const { return Of(Rgb565To888(c)); }

private:
	void Add(uint32_t rgb) { if (!Index.count(rgb)) { Index[rgb] = (uint8_t)Rgb.size(); Rgb.push_back(rgb); } }
	void Add565(uint16_t c) { Add(Rgb565To888(c)); }
};

static ColorTable colors;

// ---------------------------------------------------------------------------
// Indexed image and the M5StickC Plus drawn around the screen

struct Image
{
	int W, H;
	std::vector<uint8_t> Px;
	Image(int w, int h) : W(w), H(h), Px(size_t(w) * h, colors.Of(BACKGROUND)) {}
	uint8_t& At(int x, int y) { return Px[size_t(y) * W + x]; }
	uint8_t Get(int x, int y) const { return (x >= 0 && y >= 0 && x < W && y < H) ? Px[size_t(y) * W + x] : colors.Of(BACKGROUND); }

	void FillRoundRect(int x0, int y0, int w, int h, int r, uint8_t c)
	{
		for (int y = y0; y < y0 + h; y++)
			for (int x = x0; x < x0 + w; x++)
			{
				const int dx = x < x0 + r ? x0 + r - x : (x >= x0 + w - r ? x - (x0 + w - r - 1) : 0);
				const int dy = y < y0 + r ? y0 + r - y : (y >= y0 + h - r ? y - (y0 + h - r - 1) : 0);
				if (dx * dx + dy * dy <= r * r && x >= 0 && y >= 0 && x < W && y < H) At(x, y) = c;
			}
	}

	// Copies `src` with its top-left corner at (x0, y0), turned 180 degrees if `flip`
	void Blit(const Image& src, int x0, int y0, bool flip)
	{
		for (int y = 0; y < src.H; y++)
			for (int x = 0; x < src.W; x++)
				At(x0 + x, y0 + y) = flip ? src.Px[size_t(src.H - 1 - y) * src.W + (src.W - 1 - x)] : src.Px[size_t(y) * src.W + x];
	}
};

// Device proportions at scale 1: the screen is 135x240 and each screen pixel
// is drawn as a `scale` x `scale` block
struct DeviceLayout
{
	int Scale, ScreenW, ScreenH, Bezel, Side, Top, Bottom, KeyB, BodyW, BodyH, W, H, ScreenX, ScreenY;
	explicit DeviceLayout(int s) : Scale(s), ScreenW(135 * s), ScreenH(240 * s), Bezel(5 * s), Side(11 * s), Top(18 * s),
		Bottom(75 * s), KeyB(4 * s), BodyW(ScreenW + 2 * (Bezel + Side)), BodyH(Top + ScreenH + 2 * Bezel + Bottom),
		W(BodyW + 2 * KeyB), H(BodyH), ScreenX(KeyB + Side + Bezel), ScreenY(Top + Bezel) {}
};

static Image DrawDevice(const DeviceLayout& d, const SimGfx& screen, bool pressA, bool pressB)
{
	const int s = d.Scale;
	Image img(d.W, d.H);

	// Button B on the right side, button A below the screen
	img.FillRoundRect(d.W - d.KeyB - 2 * s, 65 * s, d.KeyB + 2 * s, 40 * s, 2 * s, colors.Of(pressB ? BUTTON_PRESSED : SIDE_KEY));
	img.FillRoundRect(d.KeyB, 0, d.BodyW, d.BodyH, 17 * s, colors.Of(BODY));
	img.FillRoundRect(d.ScreenX - d.Bezel, d.ScreenY - d.Bezel, d.ScreenW + 2 * d.Bezel, d.ScreenH + 2 * d.Bezel, 4 * s, colors.Of(BEZEL));
	const int keyW = 60 * s, keyH = 32 * s;
	img.FillRoundRect(d.KeyB + (d.BodyW - keyW) / 2, d.ScreenY + d.ScreenH + d.Bezel + (d.Bottom - keyH) / 2, keyW, keyH, 9 * s,
		colors.Of(pressA ? BUTTON_PRESSED : BUTTON));

	for (int y = 0; y < d.ScreenH; y++)
		for (int x = 0; x < d.ScreenW; x++)
			img.At(d.ScreenX + x, d.ScreenY + y) = colors.Of565(screen.px[size_t(y / s) * screen.w + x / s]);
	return img;
}

// Rotates an image (nearest neighbour) into a square frame, as if the user were
// holding it tilted by `degrees` clockwise
static void Rotate(const Image& src, Image& dst, float degrees)
{
	const float a = degrees * (float)PI / 180, c = cosf(a), s = sinf(a);
	const float cx = dst.W / 2.0f, cy = dst.H / 2.0f, sx = src.W / 2.0f, sy = src.H / 2.0f;
	for (int y = 0; y < dst.H; y++)
		for (int x = 0; x < dst.W; x++)
		{
			const float dx = x + 0.5f - cx, dy = y + 0.5f - cy;
			dst.At(x, y) = src.Get((int)floorf(dx * c + dy * s + sx), (int)floorf(-dx * s + dy * c + sy));
		}
}

// Writes frames to a GIF, storing the pixels that did not change as transparent
class GifRecorder
{
public:
	bool Open(const std::string& path, int w, int h)
	{
		if (!gif.Open(path.c_str(), w, h, 1, colors.Rgb)) { printf("Cannot write %s\n", path.c_str()); return false; }
		printf("Writing %s\n", path.c_str());
		return true;
	}

	void Add(const Image& frame, int delayCs)
	{
		std::vector<uint8_t> out(frame.Px);
		if (!previous.empty())
			for (size_t i = 0; i < out.size(); i++)
				if (frame.Px[i] == previous[i]) out[i] = 0;
		gif.AddFrame(out, delayCs, 0);
		previous = frame.Px;
	}

	void Close() { gif.Close(); }

private:
	GifWriter gif;
	std::vector<uint8_t> previous;
};

// ---------------------------------------------------------------------------
// Script: tilt keyframes and button clicks, in seconds

struct Key { float t, degrees; };
struct Click { float t; char button; };

static float AngleAt(const std::vector<Key>& keys, float t)
{
	if (t <= keys.front().t) return keys.front().degrees;
	for (size_t i = 1; i < keys.size(); i++)
		if (t <= keys[i].t)
		{
			float u = (t - keys[i - 1].t) / (keys[i].t - keys[i - 1].t);
			u = u * u * (3 - 2 * u);   // smoothstep
			return keys[i - 1].degrees + (keys[i].degrees - keys[i - 1].degrees) * u;
		}
	return keys.back().degrees;
}

// Accelerometer reading when holding the device tilted by `degrees` clockwise
static void TiltToAccel(float degrees, float& ax, float& ay)
{
	const float a = degrees * (float)PI / 180;
	ax = -sinf(a);
	ay = cosf(a);
}

static const int EVERY = 3;       // record 1 of every 3 frames: 10 fps

// ---------------------------------------------------------------------------

// One device: the hourglass draining, tilted, turned over, then the linked layout
static void RecordDemo(const std::string& folder)
{
	setup();

	const std::vector<Key> keys = {
		{ 0, 0 }, { 5.0f, 0 }, { 6.0f, 70 }, { 8.0f, 70 }, { 9.5f, 180 }, { 15.0f, 180 }, { 16.0f, 110 }, { 18.0f, 110 }, { 19.0f, 180 },
	};
	const std::vector<Click> clicks = {};
	const float until = 21.0f;

	const DeviceLayout d(2);
	const int side = 2 * (int)ceilf(0.5f * sqrtf((float)d.W * d.W + (float)d.H * d.H)) + 4;
	Image frame(side, side);
	GifRecorder gif;
	if (!gif.Open(folder + "/demo.gif", side, side)) return;

	int lastA = -100, lastB = -100;
	for (int n = 0; n * FRAME_MS < until * 1000; n++)
	{
		const float t = n * FRAME_MS / 1000.0f;
		for (auto& c : clicks)
			if (c.t >= t && c.t < t + FRAME_MS / 1000.0f)
			{
				(c.button == 'A' ? M5.BtnA : M5.BtnB).Click();
				(c.button == 'A' ? lastA : lastB) = n;
			}
		const float angle = AngleAt(keys, t);
		TiltToAccel(angle, M5.Imu.ax, M5.Imu.ay);
		loop();

		if (n % EVERY != 0) continue;
		Rotate(DrawDevice(d, M5.Display, n - lastA < 8, n - lastB < 8), frame, angle);
		gif.Add(frame, EVERY * FRAME_MS / 10);
	}
	gif.Close();
}

// Two devices top to top in linked mode. The one on top is upside down and pours
// its sand into the one below through ESP-NOW, emulated here with a queue.
static void RecordLink(const std::string& folder)
{
	SimDisplay screens[2];
	M5Canvas canvases[2] = { M5Canvas(&screens[0]), M5Canvas(&screens[1]) };
	SandGrid grids[2];
	std::deque<int8_t> air[2];   // grains on their way to each device

	for (int i = 0; i < 2; i++)
	{
		screens[i].setRotation(ROTATION);
		canvases[i].createSprite(screens[i].width(), screens[i].height());
		grids[i].Begin(screens[i].width(), screens[i].height());
		grids[i].Load(SandGrid::HALF_HOURGLASS, i == 0 ? LINKED_FILL : 0);
	}

	// Device 0 on top, upside down. Halfway through, the pair is turned over.
	const std::vector<Key> keys = { { 0, 0 }, { 15.0f, 0 }, { 16.5f, 180 } };
	const float until = 26.0f;

	const DeviceLayout d(1);
	const int gap = 2;
	Image pair(d.W, 2 * d.H + gap);
	const int side = 2 * (int)ceilf(0.5f * sqrtf((float)pair.W * pair.W + (float)pair.H * pair.H)) + 4;
	Image frame(side, side);
	GifRecorder gif;
	if (!gif.Open(folder + "/link.gif", side, side)) return;

	for (int n = 0; n * FRAME_MS < until * 1000; n++)
	{
		const float angle = AngleAt(keys, n * FRAME_MS / 1000.0f);
		for (int i = 0; i < 2; i++)
		{
			// Device 0 is mounted turned 180 degrees
			float ax, ay;
			TiltToAccel(angle + (i == 0 ? 180 : 0), ax, ay);
			grids[i].SetGravity(-ax, ay, MIN_TILT);

			// Same as ReceiveGrains() and SendGrains() in the sketch
			for (int k = 0; k < STEPS_PER_FRAME; k++)
			{
				while (!air[i].empty() && grids[i].Spawn(-air[i].front())) air[i].pop_front();
				grids[i].Step();
			}
			for (int8_t o : grids[i].Exits()) air[1 - i].push_back(o);
			grids[i].Exits().clear();

			DrawSand(canvases[i], grids[i]);
			canvases[i].pushSprite(0, 0);
		}

		if (n % EVERY != 0) continue;
		pair.Blit(DrawDevice(d, screens[0], false, false), 0, 0, true);
		pair.Blit(DrawDevice(d, screens[1], false, false), 0, d.H + gap, false);
		Rotate(pair, frame, angle);
		gif.Add(frame, EVERY * FRAME_MS / 10);
	}
	gif.Close();
}

int main(int argc, char** argv)
{
	const std::string folder = argc > 1 ? argv[1] : ".";
	RecordDemo(folder);
	RecordLink(folder);
	return 0;
}
