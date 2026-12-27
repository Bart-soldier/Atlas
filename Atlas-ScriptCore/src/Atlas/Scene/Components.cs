using System.Numerics;

namespace Atlas
{
    public abstract class Component
    {
        public Entity Entity { get; internal set; }
    }

    public class TransformComponent : Component
    {
        public Vector3 Translation
        {
            get
            {
                InternalCalls.TransformComponent_GetTranslation(Entity.ID, out Vector3 translation);
                return translation;
            }

            set
            {
                InternalCalls.TransformComponent_SetTranslation(Entity.ID, ref value);
            }
        }
    }

    public class SpriteRendererComponent : Component
    {
        public bool Animated
        {
            get
            {
                InternalCalls.SpriteRendererComponent_GetAnimated(Entity.ID, out bool animated);
                return animated;
            }

            set
            {
                InternalCalls.SpriteRendererComponent_SetAnimated(Entity.ID, ref value);
            }
        }
    }
}