#include <Lionhead/LH3DLib/development/Route.h>
#include <Lionhead/LH3DLib/development/RPHolder.h>

#include <stddef.h> /* For NULL */
#include <Lionhead/LH3DLib/development/LHPoint.h>
#include <Lionhead/LH3DLib/development/RPFollow.h>

#define RPHOLDER_BUCKETS_PER_ROW        64
#define RPHOLDER_BUCKET_COUNT           0x1000
#define RPHOLDER_BUCKET_SIZE            8
#define RPHOLDER_NO_NODE                0xffff
#define RPHOLDER_MIN_RAY_LENGTH_SQ      0.0001f
#define RPHOLDER_MIN_MARGIN_LENGTH      0.001f
#define RPHOLDER_END_BACKOFF            0.005f
#define RPHOLDER_HIT_SLACK              0.001f
#define RPHOLDER_RADIUS_SLACK           0.002f
#define RPHOLDER_MAX_AVOIDS             0x4000
#define RPHOLDER_MAX_NODES              0x4000
#define RPHOLDER_MIN_FOLLOW_RANGE       0.1f
#define RPHOLDER_NO_OBJECT              -1
#define RPHOLDER_MIN_CENTRE_DISTANCE_SQ 0.0001f
#define RPHOLDER_MIN_CIRCLE_DISTANCE_SQ 0.000001f
#define RPHOLDER_INSIDE_SLACK           0.001f

const float RP_BUCKET_SIZE = 80.0f;

namespace
{
int Sign(int value)
{
	return value > 0 ? 1 : (value < 0 ? -1 : 0);
}

float Cross(const Point2D& a, const Point2D& b)
{
	return a.x * b.y - a.y * b.x;
}
} // namespace

void(__cdecl* RPHolder::SearchSquare)(int x, int z, RPHolder* holder) = NULL;
void(__cdecl* RPHolder::AddSpecialObjects)(RPHolder* holder) = NULL;

RPHolder::RPHolder()
{
	Follow = NULL;
	Empty();
}

void RPHolder::InitialiseSystem(void(__cdecl* search_square)(int, int, RPHolder*),
                                void(__cdecl* add_special_objects)(RPHolder*))
{
	SearchSquare = search_square;
	AddSpecialObjects = add_special_objects;
}

void RPHolder::Init(RPFollow* follow)
{
	Follow = follow;
}

void RPHolder::Empty()
{
	IgnoredStart = NULL;
	IgnoredDest = NULL;
	field_0x5001c = 0;
	AvoidCount = 0;
	ObjectMargin = 0;
	field_0x64028 = 0;
	for (int i = 0; i < RPHOLDER_BUCKET_COUNT; i++)
	{
		field_0x50028[i].x = 0;
		field_0x50028[i].y = RPHOLDER_NO_NODE;
	}
}

void RPHolder::SearchRPSquare(int x, int z)
{
	field_0x50028[z * RPHOLDER_BUCKETS_PER_ROW + x].x = 1;
	for (int dz = 0; dz < RPHOLDER_BUCKET_SIZE; dz++)
	{
		for (int dx = 0; dx < RPHOLDER_BUCKET_SIZE; dx++)
			SearchSquare(x * RPHOLDER_BUCKET_SIZE + dx, z * RPHOLDER_BUCKET_SIZE + dz, this);
	}
}

bool32_t RPHolder::SquareDoesNotContain(RPHandle object_id, int x, int z)
{
	uint16_t node = field_0x50028[(z >> 3) * RPHOLDER_BUCKETS_PER_ROW + (x >> 3)].y;
	while (node != RPHOLDER_NO_NODE)
	{
		const vec2u16& entry = field_0x54028[(int16_t)node];
		if (AvoidArray[(int16_t)entry.x].ObjectId == object_id)
			return false;
		node = entry.y;
	}
	return true;
}

void RPHolder::AddObject(RPHandle object_id, const Point2D& point, float radius, int update)
{
	if (IgnoredDest != NULL)
	{
		float dx = IgnoredDest->x - point.x;
		float dy = IgnoredDest->y - point.y;
		if (radius * radius > dx * dx + dy * dy)
		{
			return;
		}
	}
	if (IgnoredStart != NULL)
	{
		float dx = IgnoredStart->x - point.x;
		float dy = IgnoredStart->y - point.y;
		if (radius * radius > dx * dx + dy * dy)
		{
			return;
		}
	}
	if (AvoidCount >= RPHOLDER_MAX_AVOIDS)
	{
		return;
	}
	if (Follow != NULL)
	{
		float range = Follow->Pos.GetRange(point);
		if (range < RPHOLDER_MIN_FOLLOW_RANGE)
		{
			return;
		}
		if (radius > range)
		{
			radius = range;
		}
	}
	int first_x = (int)((point.x - radius) / RP_BUCKET_SIZE);
	int last_x = (int)((radius + point.x) / RP_BUCKET_SIZE);
	int first_z = (int)((point.y - radius) / RP_BUCKET_SIZE);
	int last_z = (int)((radius + point.y) / RP_BUCKET_SIZE);
	if ((last_z - first_z + 1) * (last_x - first_x + 1) + (int)field_0x64028 > RPHOLDER_MAX_NODES)
	{
		return;
	}
	if (first_x < 0 || last_x >= RPHOLDER_BUCKETS_PER_ROW || first_z < 0 || last_z >= RPHOLDER_BUCKETS_PER_ROW)
	{
		return;
	}
	for (int z = first_z; z <= last_z; z++)
	{
		for (int x = first_x; x <= last_x; x++)
		{
			uint16_t node = field_0x50028[z * RPHOLDER_BUCKETS_PER_ROW + x].y;
			for (; node != RPHOLDER_NO_NODE; node = field_0x54028[(int16_t)node].y)
			{
				RPAvoid* existing = &AvoidArray[(int16_t)field_0x54028[(int16_t)node].x];
				if (existing->ObjectId == RPHOLDER_NO_OBJECT && object_id == RPHOLDER_NO_OBJECT &&
				    existing->Centre.x == point.x && existing->Centre.y == point.y)
				{
					return;
				}
				float range = existing->Centre.GetRange(point);
				if (range + radius - RPAVOID_MARGIN < existing->Radius)
				{
					return;
				}
				if (range + existing->Radius - RPAVOID_MARGIN < radius)
				{
					existing->Active = false;
				}
			}
		}
	}
	int      index = AvoidCount;
	RPAvoid* avoid = &AvoidArray[index];
	avoid->Init(object_id, point, radius);
	RegisterOnMapSquares(avoid, index);
	AvoidCount++;
	if (update == 1)
	{
		Follow->CheckIfAnyRoutesAreBlockedByObject(avoid);
	}
}

void RPHolder::RegisterOnMapSquares(RPAvoid* avoid, int index)
{
	int first_x = (int)((avoid->Centre.x - avoid->Radius) / RP_BUCKET_SIZE);
	int last_x = (int)((avoid->Radius + avoid->Centre.x) / RP_BUCKET_SIZE);
	int first_z = (int)((avoid->Centre.y - avoid->Radius) / RP_BUCKET_SIZE);
	int last_z = (int)((avoid->Centre.y + avoid->Radius) / RP_BUCKET_SIZE);
	for (int z = first_z; z <= last_z; z++)
	{
		for (int x = first_x; x <= last_x; x++)
		{
			vec2u16* bucket = &field_0x50028[z * RPHOLDER_BUCKETS_PER_ROW + x];
			uint16_t previous_head = bucket->y;
			bucket->y = (uint16_t)field_0x64028;
			if (field_0x64028 < RPHOLDER_MAX_NODES)
			{
				vec2u16* node = &field_0x54028[field_0x64028++];
				node->x = (uint16_t)index;
				node->y = previous_head;
			}
		}
	}
}

bool32_t RPHolder::GetSidePointOfStartObject(int avoid, const Point2D& from, Point2D& side_point, int side)
{
	RPAvoid* object = &AvoidArray[avoid];
	Point2D  to_centre(object->Centre.x - from.x, object->Centre.y - from.y);
	float    distance_sq = to_centre.GetSizeSq();
	if (distance_sq < RPHOLDER_MIN_CENTRE_DISTANCE_SQ)
	{
		side_point = Point2D(object->Centre.x, object->Centre.y + object->Radius);
		return false;
	}
	float radius = object->Radius;
	float radius_sq = radius * radius;
	if (radius_sq + RPHOLDER_INSIDE_SLACK > distance_sq)
	{
		Point2D outward(from.x - object->Centre.x, from.y - object->Centre.y);
		outward.SetSize(radius);
		side_point = Point2D(outward.x + object->Centre.x, outward.y + object->Centre.y);
		return false;
	}
	// The tangent leaves `from` at an angle of asin(radius / distance) from the line to the centre, and touches the
	// circle at cos(angle) of the distance; sin_cos and cos_sq are the parts of that for the direction vector.
	float tan_sq = radius_sq / (distance_sq - radius_sq);
	if (tan_sq <= 0.0f)
	{
		tan_sq = 0.0f;
	}
	float cos_sq = 1.0f / (tan_sq + 1.0f);
	float sin_cos = (float)sqrt(tan_sq) * cos_sq;
	if (side == ROUTE_NODE_SIDE_ANTICLOCKWISE)
	{
		side_point.x = to_centre.x * cos_sq + from.x - to_centre.y * sin_cos;
		side_point.y = to_centre.x * sin_cos + to_centre.y * cos_sq + from.y;
	}
	else
	{
		side_point.x = to_centre.y * sin_cos + to_centre.x * cos_sq + from.x;
		side_point.y = from.y - to_centre.x * sin_cos + to_centre.y * cos_sq;
	}
	return true;
}

bool32_t RPHolder::WorkOutSidePoints(int avoid, int side, Point2D& side_point, int dest_avoid, int dest_side,
                                     Point2D& dest_point)
{
	RPAvoid* object = &AvoidArray[avoid];
	RPAvoid* dest_object = &AvoidArray[dest_avoid];
	Point2D  between(dest_object->Centre.x - object->Centre.x, dest_object->Centre.y - object->Centre.y);
	Point2D  across =
		side == ROUTE_NODE_SIDE_CLOCKWISE ? Point2D(-between.y, between.x) : Point2D(between.y, -between.x);
	float radius = object->Radius;
	float dest_radius = dest_object->Radius;
	float radius_difference = dest_side == side ? radius - dest_radius : dest_radius + radius;
	float distance = between.GetSize();
	float cos_angle = radius_difference / distance;
	float sin_sq = 1.0f - cos_angle * cos_angle;
	if (sin_sq <= 0.0f)
	{
		return false;
	}
	float   along = cos_angle / distance;
	float   perpendicular = (float)sqrt(sin_sq) / distance;
	Point2D normal(between.x * along + across.x * perpendicular, between.y * along + across.y * perpendicular);
	side_point = Point2D(normal.x * radius + object->Centre.x, normal.y * radius + object->Centre.y);
	if (dest_side == side)
	{
		dest_point =
			Point2D(normal.x * dest_radius + dest_object->Centre.x, normal.y * dest_radius + dest_object->Centre.y);
	}
	else
	{
		dest_point =
			Point2D(dest_object->Centre.x - normal.x * dest_radius, dest_object->Centre.y - normal.y * dest_radius);
	}
	return true;
}

int RPHolder::GetFirstObject(const Point2D& start, Point2D& end, int ignore_avoid, Point2D& hit, int& hit_side,
                             float margin)
{
	Point2D direction(end.x - start.x, end.y - start.y);
	if (direction.x * direction.x + direction.y * direction.y < RPHOLDER_MIN_RAY_LENGTH_SQ)
	{
		return ROUTE_NODE_NO_AVOID;
	}
	float length = direction.MakeUnit();
	if (margin > 0.0f)
	{
		length -= margin;
		if (length < RPHOLDER_MIN_MARGIN_LENGTH)
		{
			end = start;
			return ROUTE_NODE_NO_AVOID;
		}
		float reach = length - RPHOLDER_END_BACKOFF;
		end = Point2D(start.x + reach * direction.x, start.y + reach * direction.y);
	}
	Point2D normal(-direction.y, direction.x);
	int     found = ROUTE_NODE_NO_AVOID;
	float   found_distance = 0.0f;

	int     bucket_x = (int)(start.x / RP_BUCKET_SIZE);
	int     bucket_z = (int)(start.y / RP_BUCKET_SIZE);
	int     end_bucket_x = (int)(end.x / RP_BUCKET_SIZE);
	int     end_bucket_z = (int)(end.y / RP_BUCKET_SIZE);
	int     step_x = Sign(end_bucket_x - bucket_x);
	int     step_z = Sign(end_bucket_z - bucket_z);
	Point2D position = start;

	while (bucket_x > 0 && bucket_x < RPHOLDER_BUCKETS_PER_ROW && bucket_z > 0 && bucket_z < RPHOLDER_BUCKETS_PER_ROW)
	{
		vec2u16* bucket = &field_0x50028[bucket_z * RPHOLDER_BUCKETS_PER_ROW + bucket_x];
		if (bucket->x == 0)
		{
			SearchRPSquare(bucket_x, bucket_z);
		}
		for (uint16_t node = bucket->y; node != RPHOLDER_NO_NODE; node = field_0x54028[(int16_t)node].y)
		{
			int      index = (int16_t)field_0x54028[(int16_t)node].x;
			RPAvoid* avoid = &AvoidArray[index];
			if (!avoid->Active || index == ignore_avoid)
			{
				continue;
			}
			Point2D to_centre(avoid->Centre.x - start.x, avoid->Centre.y - start.y);
			float   along = to_centre.y * direction.y + to_centre.x * direction.x;
			if (along <= 0.0f || length + avoid->Radius <= along)
			{
				continue;
			}
			float across = normal.y * to_centre.y + to_centre.x * normal.x;
			float reduced_radius = avoid->Radius - RPHOLDER_RADIUS_SLACK;
			if (!(-reduced_radius < across && across < reduced_radius))
			{
				continue;
			}
			float linear = along * -2.0f;
			float constant = to_centre.GetSizeSq() - avoid->Radius * avoid->Radius;
			float discriminant = linear * linear - constant * 4.0f;
			if (discriminant < 0.0f)
			{
				continue;
			}
			float distance = (sqrt(discriminant) + linear) * -0.5f;
			if (distance <= -RPHOLDER_HIT_SLACK || length - RPHOLDER_HIT_SLACK <= distance)
			{
				continue;
			}
			if (found == ROUTE_NODE_NO_AVOID || distance < found_distance)
			{
				found = index;
				found_distance = distance;
				hit_side = across > 0.0f ? ROUTE_NODE_SIDE_ANTICLOCKWISE : ROUTE_NODE_SIDE_CLOCKWISE;
			}
		}
		if (found != ROUTE_NODE_NO_AVOID)
		{
			hit.x = found_distance * direction.x + start.x;
			hit.y = found_distance * direction.y + start.y;
			return found;
		}
		bool reached_x = step_x == 0 ? true : (step_x > 0 ? bucket_x >= end_bucket_x : bucket_x <= end_bucket_x);
		bool reached_z = step_z == 0 ? true : (step_z > 0 ? bucket_z >= end_bucket_z : bucket_z <= end_bucket_z);
		if (reached_x && reached_z)
		{
			break;
		}
		if (step_z == 0)
		{
			bucket_x += step_x;
		}
		else if (step_x == 0)
		{
			bucket_z += step_z;
		}
		else
		{
			float boundary_x = (step_x > 0 ? bucket_x + 1 : bucket_x) * RP_BUCKET_SIZE;
			float boundary_z = (step_z > 0 ? bucket_z + 1 : bucket_z) * RP_BUCKET_SIZE;
			float x_distance = (boundary_x - position.x) / direction.x;
			float z_distance = (boundary_z - position.y) / direction.y;
			if (x_distance <= z_distance)
			{
				position.x = boundary_x;
				position.y += x_distance * direction.y;
				bucket_x += step_x;
			}
			else
			{
				position.y = boundary_z;
				position.x += z_distance * direction.x;
				bucket_z += step_z;
			}
		}
	}
	hit = start;
	return ROUTE_NODE_NO_AVOID;
}

bool32_t RPHolder::GetNearestPossiblePointRoundObjectToPoint(int avoid, int side, Point2D& point, const Point2D& from,
                                                             int& blocking_object)
{
	RPAvoid* object = &AvoidArray[avoid];
	Point2D  point_offset(point.x - object->Centre.x, point.y - object->Centre.y);
	Point2D  from_offset(from.x - object->Centre.x, from.y - object->Centre.y);
	bool32_t found = false;
	int      first_x = (int)((object->Centre.x - object->Radius) / RP_BUCKET_SIZE);
	int      last_x = (int)((object->Radius + object->Centre.x) / RP_BUCKET_SIZE);
	int      first_z = (int)((object->Centre.y - object->Radius) / RP_BUCKET_SIZE);
	int      last_z = (int)((object->Radius + object->Centre.y) / RP_BUCKET_SIZE);
	for (int z = first_z; z <= last_z; z++)
	{
		for (int x = first_x; x <= last_x; x++)
		{
			vec2u16* bucket = &field_0x50028[z * RPHOLDER_BUCKETS_PER_ROW + x];
			if (bucket->x == 0)
			{
				SearchRPSquare(x, z);
			}
			for (uint16_t node = bucket->y; node != RPHOLDER_NO_NODE; node = field_0x54028[(int16_t)node].y)
			{
				int      index = (int16_t)field_0x54028[(int16_t)node].x;
				RPAvoid* other = &AvoidArray[index];
				if (other == object || !other->Active)
				{
					continue;
				}
				float   reach = object->Radius + other->Radius;
				Point2D to_other(other->Centre.x - object->Centre.x, other->Centre.y - object->Centre.y);
				float   distance_sq = to_other.GetSizeSq();
				if (reach * reach <= distance_sq)
				{
					continue;
				}
				if (distance_sq < RPHOLDER_MIN_CIRCLE_DISTANCE_SQ)
				{
					return false;
				}
				// Whether the other circle's crossing points lie on the arc is told from the sides of the three
				// directions to each other; when they do not, the circle only matters if it holds the point.
				float from_to_point = Cross(from_offset, point_offset);
				float from_to_other = Cross(from_offset, to_other);
				float point_to_other = Cross(point_offset, to_other);
				bool  crosses_arc;
				bool  clockwise = side == ROUTE_NODE_SIDE_CLOCKWISE;
				if (clockwise)
				{
					if (from_to_point < 0.0f)
					{
						crosses_arc = from_to_other <= 0.0f && point_to_other >= 0.0f;
					}
					else
					{
						crosses_arc = from_to_other <= 0.0f || point_to_other >= 0.0f;
					}
				}
				else
				{
					if (from_to_point > 0.0f)
					{
						crosses_arc = from_to_other >= 0.0f && point_to_other <= 0.0f;
					}
					else
					{
						crosses_arc = from_to_other >= 0.0f || point_to_other <= 0.0f;
					}
				}
				if (!crosses_arc)
				{
					float dx = other->Centre.x - point.x;
					float dy = other->Centre.y - point.y;
					if (other->Radius * other->Radius <= dx * dx + dy * dy)
					{
						continue;
					}
				}
				float radius_sq = object->Radius * object->Radius;
				float distance = (float)sqrt(distance_sq);
				float radius_difference_sq = other->Radius * other->Radius - radius_sq;
				float cos_angle = (radius_difference_sq - distance_sq) / (distance * object->Radius * 2.0f);
				float half_chord_sq = (1.0f - cos_angle * cos_angle) * radius_sq;
				if (half_chord_sq <= 0.0f)
				{
					return false;
				}
				float half_chord = (float)sqrt(half_chord_sq);
				float along = (float)sqrt(radius_sq - half_chord_sq);
				if (distance_sq < radius_difference_sq)
				{
					along = -along;
				}
				float along_scale = along / distance;
				float chord_scale = (clockwise ? half_chord : -half_chord) / distance;
				point_offset.x = to_other.x * along_scale - to_other.y * chord_scale;
				point_offset.y = to_other.y * along_scale + to_other.x * chord_scale;
				point.x = point_offset.x + object->Centre.x;
				point.y = point_offset.y + object->Centre.y;
				blocking_object = index;
				found = true;
			}
		}
	}
	return found;
}
