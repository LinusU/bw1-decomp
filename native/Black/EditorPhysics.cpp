// Native, non-matching implementation of EditorPhysics::Load.
#include <Black/EditorPhysics.h>

#include <stdio.h>

#define EDITOR_PHYSICS_FILE_PATH "data\\physicsconstants.txt"
#define EDITOR_PHYSICS_TYPE_COUNT 0x18
#define EDITOR_PHYSICS_VALUE_COUNT 6

// Lower and upper limit of each PhysicsData value, in member order.
static const float PhysicsMinimum[EDITOR_PHYSICS_VALUE_COUNT] = {0.05f, 0.0f, 0.0f, 0.0f, 0.2f, 0.0f};
static const float PhysicsMaximum[EDITOR_PHYSICS_VALUE_COUNT] = {3.0f, 240.0f, 10.0f, 3.0f, 1.0f, 4.0f};

// BW1W120 005249d0 BW1M119 012bbcb0
void EditorPhysics::Load()
{
	FILE* file = fopen(EDITOR_PHYSICS_FILE_PATH, "r");
	if (file == NULL)
		return;

	int count;
	int unused;
	fscanf(file, "%d %d", &count, &unused);
	for (int type = 0; type < EDITOR_PHYSICS_TYPE_COUNT; type++)
	{
		PhysicsData& data = PhysicsConstants[type];
		if (type < count)
		{
			fscanf(file, "%f %f %f %f %f %f", &data.Density, &data.SpringK, &data.DampK, &data.FrictionK,
			       &data.RotDamp, &data.WindResist);
			float* values = &data.Density;
			for (int i = 0; i < EDITOR_PHYSICS_VALUE_COUNT; i++)
			{
				if (values[i] <= PhysicsMinimum[i])
					values[i] = PhysicsMinimum[i];
				else if (values[i] >= PhysicsMaximum[i])
					values[i] = PhysicsMaximum[i];
			}
		}
		else
			data = PhysicsConstants[0];
	}
	fclose(file);
}

// BW1W120 00cc63e0
PhysicsData EditorPhysics::PhysicsConstants[EDITOR_PHYSICS_TYPE_COUNT];
