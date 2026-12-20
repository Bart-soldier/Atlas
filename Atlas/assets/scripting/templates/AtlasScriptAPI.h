#pragma once

#include <cstdint>
#include <cstring>

#ifndef ATLAS_FIELD
#define ATLAS_FIELD
#endif

struct AtlasVec3
{
	float x = 0.0f;
	float y = 0.0f;
	float z = 0.0f;
};

enum class AtlasKeyCode : uint16_t
{
	// From glfw3.h
	Space      = 32,
	Apostrophe = 39, /* ' */
	Comma      = 44, /* , */
	Minus      = 45, /* - */
	Period     = 46, /* . */
	Slash      = 47, /* / */

	D0 = 48, /* 0 */
	D1 = 49, /* 1 */
	D2 = 50, /* 2 */
	D3 = 51, /* 3 */
	D4 = 52, /* 4 */
	D5 = 53, /* 5 */
	D6 = 54, /* 6 */
	D7 = 55, /* 7 */
	D8 = 56, /* 8 */
	D9 = 57, /* 9 */

	Semicolon = 59, /* ; */
	Equal     = 61, /* = */

	A = 65,
	B = 66,
	C = 67,
	D = 68,
	E = 69,
	F = 70,
	G = 71,
	H = 72,
	I = 73,
	J = 74,
	K = 75,
	L = 76,
	M = 77,
	N = 78,
	O = 79,
	P = 80,
	Q = 81,
	R = 82,
	S = 83,
	T = 84,
	U = 85,
	V = 86,
	W = 87,
	X = 88,
	Y = 89,
	Z = 90,

	LeftBracket  = 91,  /* [ */
	Backslash    = 92,  /* \ */
	RightBracket = 93,  /* ] */
	GraveAccent  = 96,  /* ` */

	World1 = 161, /* non-US #1 */
	World2 = 162, /* non-US #2 */

	/* Function keys */
	Escape      = 256,
	Enter       = 257,
	Tab         = 258,
	Backspace   = 259,
	Insert      = 260,
	Delete      = 261,
	Right       = 262,
	Left        = 263,
	Down        = 264,
	Up          = 265,
	PageUp      = 266,
	PageDown    = 267,
	Home        = 268,
	End         = 269,
	CapsLock    = 280,
	ScrollLock  = 281,
	NumLock     = 282,
	PrintScreen = 283,
	Pause       = 284,
	F1          = 290,
	F2          = 291,
	F3          = 292,
	F4          = 293,
	F5          = 294,
	F6          = 295,
	F7          = 296,
	F8          = 297,
	F9          = 298,
	F10         = 299,
	F11         = 300,
	F12         = 301,
	F13         = 302,
	F14         = 303,
	F15         = 304,
	F16         = 305,
	F17         = 306,
	F18         = 307,
	F19         = 308,
	F20         = 309,
	F21         = 310,
	F22         = 311,
	F23         = 312,
	F24         = 313,
	F25         = 314,

	/* Keypad */
	KP0        = 320,
	KP1        = 321,
	KP2        = 322,
	KP3        = 323,
	KP4        = 324,
	KP5        = 325,
	KP6        = 326,
	KP7        = 327,
	KP8        = 328,
	KP9        = 329,
	KPDecimal  = 330,
	KPDivide   = 331,
	KPMultiply = 332,
	KPSubtract = 333,
	KPAdd      = 334,
	KPEnter    = 335,
	KPEqual    = 336,

	LeftShift    = 340,
	LeftControl  = 341,
	LeftAlt      = 342,
	LeftSuper    = 343,
	RightShift   = 344,
	RightControl = 345,
	RightAlt     = 346,
	RightSuper   = 347,
	Menu         = 348
};

using AtlasEntityID    = uint64_t;
// TODO: Asset Manager?
using AtlasAssetHandle = uint64_t;

enum class AtlasFieldType : uint8_t
{
	None = 0,
	Bool,
	Int,
	Float,
	Vec3,
	String,
	Entity,
	Texture
};

struct AtlasScriptValue
{
	AtlasFieldType Type = AtlasFieldType::None;
	union
	{
		bool             Bool;
		int32_t          Int;
		float            Float;
		AtlasVec3        Vec3;
		AtlasEntityID    Entity;
		AtlasAssetHandle Texture;
	};
	const char* String = nullptr;
};

struct AtlasScriptFieldDesc
{
	const char*      Name         = nullptr;
	AtlasFieldType   Type         = AtlasFieldType::None;
	size_t           Offset       = 0;
	AtlasScriptValue DefaultValue {};
};

// Pure virtual host interface implemented by AtlasEngine
class IScriptHost
{
public:
	virtual ~IScriptHost() = default;

	virtual AtlasVec3 GetEntityPosition(uint64_t entityID)                     const = 0;
	virtual void      SetEntityPosition(uint64_t entityID, AtlasVec3 position)       = 0;
	virtual bool      IsKeyPressed     (AtlasKeyCode keyCode)                  const = 0;
	virtual void      LogInfo          (const char* message)                   const = 0;
};

// Pure virtual script base class implemented by user scripts
class Script
{
public:
	virtual ~Script() = default;

	virtual void OnCreate ()                {}
	virtual void OnUpdate (float deltaTime) {}
	virtual void OnDestroy()                {}

	virtual void SetField(const char* name, const AtlasScriptValue& value) {}
	virtual void SetFieldBytes(size_t offset, AtlasFieldType type, const void* data, size_t size)
	{
		if (!data || size == 0 || type == AtlasFieldType::None)
			return;
		auto* dst = reinterpret_cast<uint8_t*>(this) + offset;
		std::memcpy(dst, data, size);
	}

	void Bind(uint64_t entityID, IScriptHost* host)
	{
		m_EntityID = entityID;
		m_Host     = host;
	}

protected:
	uint64_t GetEntityID() const { return m_EntityID; }

	AtlasVec3 GetPosition() const
	{
		return m_Host ? m_Host->GetEntityPosition(m_EntityID) : AtlasVec3{};
	}

	void SetPosition(AtlasVec3 position)
	{
		if (m_Host)
		{
			m_Host->SetEntityPosition(m_EntityID, position);
		}
	}

	bool IsKeyDown(AtlasKeyCode key) const
	{
		return m_Host ? m_Host->IsKeyPressed(key) : false;
	}

	void Log(const char* message) const
	{
		if (m_Host)
		{
			m_Host->LogInfo(message);
		}
	}

private:
	uint64_t     m_EntityID = 0;
	IScriptHost* m_Host     = nullptr;
};