using System;
using System.Numerics;
using Atlas;

namespace Sandbox
{
    public class Camera : Entity
    {
        public float DistanceFromPlayer = 5.0f;

        Entity m_Player;

        void OnCreate()
        {
            m_Player = FindEntityByName("Player");
        }

        void OnUpdate(float ts)
        {
            if(m_Player != null)
            {
                Translation = new Vector3(m_Player.Translation.X, m_Player.Translation.Y, DistanceFromPlayer);
            }
            else
            {
                Console.WriteLine("Player is null.");
            }
        }
    }
}