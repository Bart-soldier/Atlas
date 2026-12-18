#include "AtlasScriptAPI.h"

class PlayerController : public Script
{
public:
	float Speed = 5.0f;

	void OnUpdate(float dt) override
	{
		AtlasVec3 pos = GetPosition();
		if (IsKeyDown(AtlasKeyCode::A) || IsKeyDown(AtlasKeyCode::Left))  pos.x -= Speed * dt;
		if (IsKeyDown(AtlasKeyCode::D) || IsKeyDown(AtlasKeyCode::Right)) pos.x += Speed * dt;
		if (IsKeyDown(AtlasKeyCode::W) || IsKeyDown(AtlasKeyCode::Up))    pos.y += Speed * dt;
		if (IsKeyDown(AtlasKeyCode::S) || IsKeyDown(AtlasKeyCode::Down))  pos.y -= Speed * dt;
		SetPosition(pos);
	}
};