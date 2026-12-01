/***************************************************
Copyright (c) 2020-2026 Luis Llamas
(www.luisllamas.es)

This program is free software: you can redistribute it and/or modify it under the terms of the GNU Affero General Public License as published by
the Free Software Foundation, either version 3 of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU Affero General Public License for more details.

You should have received a copy of the GNU Affero General Public License along with this program.  If not, see <http://www.gnu.org/licenses>
****************************************************/

#pragma once

#include <stddef.h>
#include <stdint.h>

// Sends the grains that leave through the neck to any other device running this
// sketch, and queues the ones that arrive. It uses ESP-NOW broadcast, so there
// is nothing to pair or configure: every device in range gets every grain.
namespace SandLink
{
	// Starts Wi-Fi in station mode and ESP-NOW. Call once.
	bool Begin();

	// Each grain is its offset from the centre of the neck
	void Send(const int8_t* offsets, size_t count);

	// Next received grain, without removing it from the queue
	bool Peek(int8_t& offset);
	void Pop();
}
