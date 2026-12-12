// Native implementation of the sprite pool the particle system draws from.
#include <Black/SpriteBank.h>

#include <Lionhead/LH3DLib/development/LH3DSprite.h>

#include <vector>

#define SPRITE_BANK_MAX_POOLED 2000

static std::vector<LH3DSprite*> Pool;

// BW1W120 006a84c0 BW1M119 0101d230
LH3DSprite* SpriteBank::CreateSprite(bool32_t use_material)
{
	if (!Pool.empty())
	{
		LH3DSprite* sprite = Pool.back();
		Pool.pop_back();
		if (sprite != NULL)
		{
			sprite->SetToZero();
			if (use_material)
			{
				sprite->UseMaterial = true;
			}
			return sprite;
		}
	}
	return LH3DSprite::Create(1, use_material);
}

// BW1W120 006a8510 BW1M119 01093fc0
void SpriteBank::ReleaseSprite(LH3DSprite* sprite)
{
	if (Pool.size() >= SPRITE_BANK_MAX_POOLED)
	{
		sprite->Release();
		return;
	}
	Pool.push_back(sprite);
}

// BW1W120 006a8460 BW1M119 01448e80
void SpriteBank::Reset()
{
	for (LH3DSprite* sprite : Pool)
	{
		if (sprite != NULL)
		{
			sprite->Release();
		}
	}
	Pool.clear();
}
