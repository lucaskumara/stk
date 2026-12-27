#pragma once

#include <QtGlobal>

// Live numbers for one extra output. Kept free of OBS so it can be tested.
struct StreamStats {
	double kbps = 0;
	int dropped = 0;
	int total = 0;
};

// Average bitrate in kilobits per second over the last `ms` milliseconds. 0 when there is no
// usable interval, or the byte counter went backwards (an output that restarted).
inline double bitrateKbps(quint64 previousBytes, quint64 bytes, qint64 ms)
{
	if (ms <= 0 || bytes < previousBytes)
		return 0;
	return double(bytes - previousBytes) * 8.0 / double(ms);
}
