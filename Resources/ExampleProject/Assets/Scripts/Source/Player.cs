using System;
using System.Numerics;
using Atlas;

namespace Sandbox
{
    public class Player : Entity
    {
        private TransformComponent      m_Transform;
        private SpriteRendererComponent m_SpriteRendererComponent;

        void OnCreate()
        {
            Console.WriteLine($"Player.OnCreate - {ID}");

            m_Transform               = GetComponent<TransformComponent>();
            m_SpriteRendererComponent = GetComponent<SpriteRendererComponent>();
        }

        void OnUpdate(float ts)
        {
            Console.WriteLine($"Player.OnUpdate: {ts}");

            float   speed    = 5.0f;
            Vector3 velocity = Vector3.Zero;

            if (Input.IsKeyDown(KeyCode.W)) velocity.Y =  1.0f;
            if (Input.IsKeyDown(KeyCode.S)) velocity.Y = -1.0f;
            if (Input.IsKeyDown(KeyCode.A)) velocity.X = -1.0f;
            if (Input.IsKeyDown(KeyCode.D)) velocity.X =  1.0f;

            if (Input.IsKeyDown(KeyCode.E)) m_SpriteRendererComponent.Animated = !m_SpriteRendererComponent.Animated;

            Vector3 translation = Translation;
            translation += velocity * speed * ts;
            Translation = translation;
        }
    }
}