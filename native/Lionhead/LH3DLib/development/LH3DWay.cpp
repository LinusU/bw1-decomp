// Native implementation of the camera and walk paths that upstream has not decompiled yet.
//
// A way is read from disk as one block: a header followed by, for each of its points, the point itself, the two
// Bezier control points leading out of it, the time it is reached at and the speed it is passed with.
#include <Lionhead/LH3DLib/development/LH3DWay.h>

#include <Lionhead/LH3DLib/development/LH3DMem.h>

#include <math.h>

// BW1W120 00ef6554 BW1M119 01342384 (LHCombined Release)
LH3DColor LH3DWay::g_color(0xffffffff);

namespace
{
// Size of the header that the per-point data follows.
const size_t WAY_HEADER_SIZE = 0x24;

// The unit that way times are given in.
const float WAY_SECONDS_PER_TIME_UNIT = 0.001f;

// A way with no length is given this one so that it can be divided by.
const float WAY_MINIMUM_LENGTH = 0.1f;

// Samples taken along a segment to measure it.
const int WAY_SEGMENT_SAMPLES = 128;

// Distance between the samples, in the units of the Bezier parameter.
const float WAY_SAMPLE_STEP = 1.0f / (WAY_SEGMENT_SAMPLES - 1);

struct WayPointData
{
	LHPoint* Points;
	LHPoint* ControlPoints;
	float*   Times;
	float*   Speeds;
};

WayPointData GetWayPointData(LH3DWay* way)
{
	WayPointData data;
	int          count = way->field_0x4;
	data.Points = (LHPoint*)((char*)way + WAY_HEADER_SIZE);
	data.ControlPoints = data.Points + count;
	data.Times = (float*)(data.ControlPoints + count * 2);
	data.Speeds = data.Times + count;
	return data;
}

struct BezierCurve
{
	LHPoint Start;
	LHPoint StartControl;
	LHPoint EndControl;
	LHPoint End;

	LHPoint At(float t) const
	{
		float u = 1.0f - t;
		float start_weight = u * u * u;
		float start_control_weight = u * u * t * 3.0f;
		float end_control_weight = u * (t * t) * 3.0f;
		float end_weight = t * t * t;
		return Start * start_weight + StartControl * start_control_weight + EndControl * end_control_weight +
		       End * end_weight;
	}
};

BezierCurve GetSegmentCurve(LH3DWay* way, long segment)
{
	WayPointData data = GetWayPointData(way);
	BezierCurve  curve;
	curve.Start = data.Points[segment];
	curve.StartControl = data.ControlPoints[segment * 2];
	curve.EndControl = data.ControlPoints[segment * 2 + 1];
	curve.End = data.Points[segment + 1];
	return curve;
}

float GetSegmentLength(LH3DWay* way, long segment)
{
	WayPointData data = GetWayPointData(way);
	return (data.Points[segment + 1] - data.Points[segment]).GetNorme();
}

// Entries of the table kept for the segment being followed; the one after the last is the fraction field.
const int WAY_TABLE_LAST_ENTRY = WAY_SEGMENT_SAMPLES - 1;

float* GetTable(LH3DWay::Running* running)
{
	return (float*)running->field_0x4;
}

void ComputeTransform(LH3DWay::Running* running)
{
	BezierCurve curve = GetSegmentCurve(running->way, running->Segment);
	float*      table = GetTable(running);

	LHPoint previous = curve.Start;
	float   total = 0.0f;
	for (int i = 0; i < WAY_SEGMENT_SAMPLES; i++)
	{
		LHPoint point = curve.At(i * WAY_SAMPLE_STEP);
		total += (point - previous).GetNorme();
		previous = point;
	}

	table[WAY_TABLE_LAST_ENTRY] = 1.0f;
	table[0] = 0.0f;
	previous = curve.Start;
	float distance = 0.0f;
	for (int i = 0; i < WAY_TABLE_LAST_ENTRY; i++)
	{
		LHPoint point = curve.At(i * WAY_SAMPLE_STEP);
		distance += (point - previous).GetNorme();
		previous = point;
		if (i != 0)
		{
			table[i] = distance * WAY_TABLE_LAST_ENTRY / total;
		}
	}
}
} // namespace

// BW1W120 00842f10 BW1M119 010d4100 (LHCombined Release)
void LH3DWay::Release()
{
	LH3DMem::Free(this);
}

// BW1W120 00844570 BW1M119 010d2200 (LHCombined Release)
void LH3DWay::AdjustPtr()
{
	WayPointData data = GetWayPointData(this);
	field_0xc = 0.0f;
	for (int i = 0; i < field_0x4 - 1; i++)
	{
		if (data.Times[i] == data.Times[i + 1])
		{
			continue;
		}
		float start_time = data.Times[i] * WAY_SECONDS_PER_TIME_UNIT;
		float duration = data.Times[i + 1] * WAY_SECONDS_PER_TIME_UNIT - start_time;
		float acceleration = (data.Speeds[i + 1] - data.Speeds[i]) / duration;
		float start_speed = data.Speeds[i] - acceleration * start_time;
		field_0xc += (start_speed + acceleration * 0.5f) * duration;
	}
	if (field_0xc == 0.0f)
	{
		field_0xc = WAY_MINIMUM_LENGTH;
	}
}

// BW1W120 008439c0 BW1M119 010d3100 (LHCombined Release)
void LH3DWay::GetPosAtSegment(long segment, float t, LHPoint* point)
{
	*point = GetSegmentCurve(this, segment).At(t);
}

// BW1W120 00843ed0 BW1M119 010d2c70 (LHCombined Release)
LH3DWay::Running::Running(LH3DWay* way)
{
	Segment = 0;
	Fraction = 0.0f;
	this->way = way;
	ComputeTransform(this);
}

// BW1W120 00844280 BW1M119 010d2480 (LHCombined Release)
void LH3DWay::Running::GetPosAtTime(long time, LHPoint* point)
{
	WayPointData data = GetWayPointData(way);
	float        current_time = (float)time;

	long segment = 0;
	while (segment < way->field_0x4 - 2 && data.Times[segment + 1] < current_time)
	{
		segment++;
	}
	if (segment != (long)Segment)
	{
		Segment = segment;
		ComputeTransform(this);
	}

	if (time >= way->NumFrames)
	{
		*point = data.Points[way->field_0x4 - 1];
		return;
	}
	if (time <= 0)
	{
		*point = data.Points[0];
		Fraction = 0.0f;
		return;
	}

	float length = GetSegmentLength(way, segment);
	float duration = (data.Times[segment + 1] - data.Times[segment]) * WAY_SECONDS_PER_TIME_UNIT;
	float elapsed = (current_time - data.Times[segment]) * WAY_SECONDS_PER_TIME_UNIT;
	float acceleration = (length - duration * data.Speeds[segment]) * 2.0f / (duration * duration);
	float travelled = (data.Speeds[segment] + acceleration * elapsed * 0.5f) * elapsed;
	float progress = travelled / length;

	float* table = GetTable(this);
	int    index = (int)(progress * WAY_TABLE_LAST_ENTRY);
	float  lower = table[index];
	float  upper = index + 1 == WAY_SEGMENT_SAMPLES ? Fraction : table[index + 1];
	float  t = lower;
	if (progress != lower)
	{
		float weight = (upper - progress) / (upper - lower);
		t = weight * lower + (1.0f - weight) * upper;
	}

	*point = GetSegmentCurve(way, segment).At(t);
	Fraction = t;
}
