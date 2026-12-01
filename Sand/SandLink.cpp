/***************************************************
Copyright (c) 2020-2026 Luis Llamas
(www.luisllamas.es)

This program is free software: you can redistribute it and/or modify it under the terms of the GNU Affero General Public License as published by
the Free Software Foundation, either version 3 of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU Affero General Public License for more details.

You should have received a copy of the GNU Affero General Public License along with this program.  If not, see <http://www.gnu.org/licenses>
****************************************************/

#include "SandLink.h"

#include <string.h>

#include <WiFi.h>
#include <esp_arduino_version.h>
#include <esp_now.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>

namespace
{
	const uint8_t BROADCAST[6] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };
	constexpr uint8_t MAGIC = 'S';            // tags our packets, other ESP-NOW traffic is ignored
	constexpr size_t MAX_GRAINS = 64;         // per packet (ESP-NOW payloads are up to 250 bytes)
	constexpr size_t QUEUE_LENGTH = 512;      // grains waiting to enter the neck

	struct Packet
	{
		uint8_t magic;
		uint8_t count;
		int8_t offsets[MAX_GRAINS];
	};

	QueueHandle_t queue = nullptr;

	// Runs in the Wi-Fi task: only copy into the queue. Grains that do not fit are lost.
	void Receive(const uint8_t* data, int length)
	{
		if (length < 2 || data[0] != MAGIC) return;
		const int count = data[1] < length - 2 ? data[1] : length - 2;
		for (int i = 0; i < count; i++) xQueueSend(queue, &data[2 + i], 0);
	}

#if ESP_ARDUINO_VERSION_MAJOR >= 3
	void OnReceive(const esp_now_recv_info_t*, const uint8_t* data, int length) { Receive(data, length); }
#else
	void OnReceive(const uint8_t*, const uint8_t* data, int length) { Receive(data, length); }
#endif
}

bool SandLink::Begin()
{
	if (queue == nullptr) queue = xQueueCreate(QUEUE_LENGTH, sizeof(int8_t));

	WiFi.mode(WIFI_STA);
	if (esp_now_init() != ESP_OK) return false;
	esp_now_register_recv_cb(OnReceive);

	esp_now_peer_info_t peer = {};
	memcpy(peer.peer_addr, BROADCAST, sizeof(BROADCAST));
	peer.channel = 0;          // current channel
	peer.ifidx = WIFI_IF_STA;
	peer.encrypt = false;
	return esp_now_add_peer(&peer) == ESP_OK;
}

void SandLink::Send(const int8_t* offsets, size_t count)
{
	Packet packet;
	packet.magic = MAGIC;
	while (count > 0)
	{
		const size_t n = count < MAX_GRAINS ? count : MAX_GRAINS;
		packet.count = (uint8_t)n;
		memcpy(packet.offsets, offsets, n);
		esp_now_send(BROADCAST, (const uint8_t*)&packet, 2 + n);
		offsets += n;
		count -= n;
	}
}

bool SandLink::Peek(int8_t& offset)
{
	return queue != nullptr && xQueuePeek(queue, &offset, 0) == pdTRUE;
}

void SandLink::Pop()
{
	int8_t discard;
	if (queue != nullptr) xQueueReceive(queue, &discard, 0);
}
