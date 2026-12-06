#include "Atlas/src/atlaspch.h"

#include "Atlas/src/Scene/SceneCamera.h"

#include <glm/gtc/matrix_transform.hpp>

namespace Atlas
{
	SceneCamera::SceneCamera()
	{
		RecalculateProjection();
	}

	void SceneCamera::SetPerspective(float verticalFOV, float nearClip, float farClip)
	{
		m_ProjectionType  = ProjectionType::Perspective;
		m_PerspectiveFOV  = verticalFOV;
		m_PerspectiveNear = nearClip;
		m_PerspectiveFar  = farClip;
		RecalculateProjection();
	}

	void SceneCamera::SetOrthographic(float size, float nearClip, float farClip)
	{
		m_ProjectionType   = ProjectionType::Orthographic;
		m_OrthographicSize = size;
		m_OrthographicNear = nearClip;
		m_OrthographicFar  = farClip;
		RecalculateProjection();
	}

	void SceneCamera::SetViewportSize(uint32_t width, uint32_t height)
	{
		ATLAS_CORE_ASSERT(width > 0 && height > 0);
		float aspectRatio = (float)width / (float)height;

		if (m_AspectRatio != aspectRatio)
		{
			m_AspectRatio = aspectRatio;
			RecalculateProjection();
		}
	}

	void SceneCamera::RecalculateProjection()
	{
		if (m_ProjectionType == ProjectionType::Perspective)
		{
			m_Projection = glm::perspective(m_PerspectiveFOV, m_AspectRatio, m_PerspectiveNear, m_PerspectiveFar);
		}
		else
		{
			float orthoLeft   = -m_OrthographicSize * 0.5f * m_AspectRatio;
			float orthoRight  =  m_OrthographicSize * 0.5f * m_AspectRatio;
			float orthoBottom = -m_OrthographicSize * 0.5f;
			float orthoTop    =  m_OrthographicSize * 0.5f;

			m_Projection = glm::ortho(orthoLeft, orthoRight,
				orthoBottom, orthoTop, m_OrthographicNear, m_OrthographicFar);
		}
	}
}