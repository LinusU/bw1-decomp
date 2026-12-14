// Native, non-matching implementations of the animated gesture patterns that upstream has not decompiled yet.
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <vector>

#include <Lionhead/LH3DLib/development/LH3DCamera.h>
#include <Lionhead/LH3DLib/development/LH3DMem.h>
#include <Lionhead/LHFile/ver3.0/LHOSFile.h>

#include <Black/AnimatedGesture.h>

#define ANIMATED_GESTURE_PATH_FORMAT    ".\\data\\symbols\\PathSymbol%d.cam"
#define ANIMATED_GESTURE_FALLBACK_TYPE  GESTURE_TYPE_CIRCLE
#define ANIMATED_GESTURE_PATH_CENTRE    100.0f
#define ANIMATED_GESTURE_PATH_SCALE     0.005f
#define ANIMATED_GESTURE_BOUNDS_LIMIT   10000000.0f
#define ANIMATED_GESTURE_MIN_HEIGHT     0.0001f
#define ANIMATED_GESTURE_PATH_NAME_SIZE 0x100

// A path of points that knows how far along it each point lies, so that a point can be found from a distance.
// BW1M119 01412cb0
class DistanceIndexedPointArray
{
public:
	struct PntAndDist
	{
		LHPoint Point;
		float   Distance;
	};

	std::vector<PntAndDist> Entries;

	void Add(const LHPoint& point)
	{
		PntAndDist entry;
		entry.Point = point;
		entry.Distance = 0.0f;
		Entries.push_back(entry);
	}

	void CalculateDistances()
	{
		if (Entries.empty())
		{
			return;
		}
		Entries[0].Distance = 0.0f;
		for (size_t i = 1; i < Entries.size(); i++)
		{
			float x = Entries[i].Point.x - Entries[i - 1].Point.x;
			float y = Entries[i].Point.y - Entries[i - 1].Point.y;
			float z = Entries[i].Point.z - Entries[i - 1].Point.z;
			Entries[i].Distance = Entries[i - 1].Distance + sqrtf(x * x + y * y + z * z);
		}
	}

	float GetTotalDistance() const { return Entries.empty() ? 0.0f : Entries.back().Distance; }

	void GetPointAtDistance(float distance, LHPoint* point) const
	{
		if (distance >= Entries.back().Distance)
		{
			*point = Entries.back().Point;
			return;
		}
		size_t index = 0;
		while (index + 2 < Entries.size() && distance > Entries[index + 1].Distance)
		{
			index++;
		}
		const PntAndDist& from = Entries[index];
		const PntAndDist& to = Entries[index + 1];
		float             length = to.Distance - from.Distance;
		if (length == 0.0f)
		{
			*point = from.Point;
			return;
		}
		float fraction = (distance - from.Distance) / length;
		point->x = from.Point.x + (to.Point.x - from.Point.x) * fraction;
		point->y = from.Point.y + (to.Point.y - from.Point.y) * fraction;
		point->z = from.Point.z + (to.Point.z - from.Point.z) * fraction;
	}
};

// BW1W120 00d4e760
AnimatedGesture* AnimatedGestures::Gestures[GESTURE_TYPE_LAST];

// BW1W120 0068c0e0 BW1M119 inlined
AnimatedGesture::AnimatedGesture()
{
	TotalDistance = 0.0f;
	AspectRatio = 1.0f;
	MaxX = 1.0f;
	MinX = 0.0f;
	MaxZ = 1.0f;
	MinZ = 0.0f;
}

// BW1W120 0068c340 BW1M119 0140da40
void AnimatedGesture::LoadFromFile(GESTURE_TYPE type)
{
	if (type == GESTURE_TYPE_NONE)
	{
		return;
	}
	char     path[ANIMATED_GESTURE_PATH_NAME_SIZE];
	uint32_t length = 0;
	for (;;)
	{
		snprintf(path, sizeof(path), ANIMATED_GESTURE_PATH_FORMAT, (int)type);
		LHFileLength(path, &length);
		if (length != 0)
		{
			break;
		}
		if (type == ANIMATED_GESTURE_FALLBACK_TYPE)
		{
			return;
		}
		type = ANIMATED_GESTURE_FALLBACK_TYPE;
	}

	void* data = LH3DMem::Alloc(length);
	LHLoadData(path, data, length, NULL);
	LH3DCamera* camera = LH3DCamera::Create(data, false);
	LH3DMem::Free(data);

	MaxX = -ANIMATED_GESTURE_BOUNDS_LIMIT;
	MinX = ANIMATED_GESTURE_BOUNDS_LIMIT;
	MaxZ = -ANIMATED_GESTURE_BOUNDS_LIMIT;
	MinZ = ANIMATED_GESTURE_BOUNDS_LIMIT;
	DistanceIndexedPointArray path_points;
	for (unsigned long i = 0; i < camera->NumKeys; i++)
	{
		const LHPoint& position = camera->Keys[i].Position;
		LHPoint        point((position.x + ANIMATED_GESTURE_PATH_CENTRE) * ANIMATED_GESTURE_PATH_SCALE, position.y,
		                     (ANIMATED_GESTURE_PATH_CENTRE - position.z) * ANIMATED_GESTURE_PATH_SCALE);
		path_points.Add(point);
		MaxX = point.x > MaxX ? point.x : MaxX;
		MinX = point.x < MinX ? point.x : MinX;
		MaxZ = point.z > MaxZ ? point.z : MaxZ;
		MinZ = point.z < MinZ ? point.z : MinZ;
	}
	path_points.CalculateDistances();
	AspectRatio = 1.0f;
	if (MaxZ - MinZ > ANIMATED_GESTURE_MIN_HEIGHT)
	{
		AspectRatio = (MaxX - MinX) / (MaxZ - MinZ);
	}

	unsigned long count = camera->NumKeys;
	float         step = 1.0f / (float)count;
	Points.SetSize(count);
	for (unsigned long i = 0; i < count; i++)
	{
		path_points.GetPointAtDistance(step * i * path_points.GetTotalDistance(), &Points.Data[i]);
	}
	TotalDistance = path_points.GetTotalDistance();
	camera->Release();
}

// BW1W120 0068c1d0 BW1M119 0140e130
void AnimatedGesture::GetPointAtFrac(float frac, LHPoint* point)
{
	if (frac >= 1.0f)
	{
		*point = Points.Data[Points.Size - 1];
		return;
	}
	if (frac < 0.0f)
	{
		frac = 0.0f;
	}
	float          position = (float)(Points.Size - 1) * frac;
	long           index = (long)position;
	float          along = position - (float)index;
	const LHPoint& from = Points.Data[index];
	const LHPoint& to = Points.Data[index + 1];
	point->x = (to.x - from.x) * along + from.x;
	point->y = (to.y - from.y) * along + from.y;
	point->z = (to.z - from.z) * along + from.z;
}

// BW1W120 0068c650 BW1M119 0140d950
AnimatedGesture* AnimatedGestures::GetGesture(GESTURE_TYPE type)
{
	if (Gestures[type] == NULL)
	{
		Gestures[type] = NEW(0x7f7) AnimatedGesture();
		Gestures[type]->LoadFromFile(type);
	}
	return Gestures[type];
}

// BW1W120 0068c110 BW1M119 0140e1e0
float AnimatedGestures::RelativeTotalDistance(GESTURE_TYPE type)
{
	return GetGesture(type)->TotalDistance / GetGesture(GESTURE_TYPE_CIRCLE)->TotalDistance;
}
