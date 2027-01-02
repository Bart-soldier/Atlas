using System;
using System.Numerics;
using Atlas;

namespace Sandbox
{
    public class Player : Entity
    {
        private TransformComponent      m_Transform;
        private SpriteRendererComponent m_SpriteRendererComponent;

        public float m_Speed = 5.0f;
        public float m_Time;
        public Entity m_Entity;
        public Vector2 m_Vector;
        public Vector4 m_Vector4;

        void OnCreate()
        {
            m_Time = 0.0f;

            m_Transform               = GetComponent<TransformComponent>();
            m_SpriteRendererComponent = GetComponent<SpriteRendererComponent>();
        }

        void OnUpdate(float ts)
        {
            m_Time += ts;

            Vector3 velocity = Vector3.Zero;

            if (Input.IsKeyDown(KeyCode.W)) velocity.Y =  1.0f;
            if (Input.IsKeyDown(KeyCode.S)) velocity.Y = -1.0f;
            if (Input.IsKeyDown(KeyCode.A)) velocity.X = -1.0f;
            if (Input.IsKeyDown(KeyCode.D)) velocity.X =  1.0f;

            if (Input.IsKeyDown(KeyCode.R)) m_SpriteRendererComponent.Animated = !m_SpriteRendererComponent.Animated;

            Entity cameraEntity = FindEntityByName("Camera");
            if(cameraEntity != null)
            {
                Camera camera = cameraEntity.As<Camera>();
                if(camera != null)
                {
                    if (Input.IsKeyDown(KeyCode.Q)) camera.DistanceFromPlayer += 1.0f * ts;
                    if (Input.IsKeyDown(KeyCode.E)) camera.DistanceFromPlayer -= 1.0f * ts;
                }
            }

            Vector3 translation = Translation;
            translation += velocity * m_Speed * ts;
            Translation = translation;
        }
    }
}