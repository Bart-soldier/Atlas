using System;
using System.Numerics;
using Atlas;

namespace Sandbox
{
    public class Player : Entity
    {
        void OnCreate()
        {
            Console.WriteLine($"Player.OnCreate - {ID}");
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

            Vector3 translation = Translation;
            translation += velocity * speed * ts;
            Translation = translation;
        }
    }
}