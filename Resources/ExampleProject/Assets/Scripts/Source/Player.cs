using System;
using System.Numerics;
using System.Xml;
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

            if (Input.IsKeyDown(KeyCode.E)) m_SpriteRendererComponent.Animated = !m_SpriteRendererComponent.Animated;

            Vector3 translation = Translation;
            translation += velocity * m_Speed * ts;
            Translation = translation;
        }
    }
}