#include "Components/Transform.hpp"

Matrix4x4 Transform2D::GetModelMatrix() const noexcept
{
    Matrix4x4 m = Matrix4x4(1.0f);

    m = glm::translate(m, Vector3(m_position, 0.0f));
    m = glm::rotate(m, m_rotation, Vector3(0.0f, 0.0f, 1.0f));
    return glm::scale(m, Vector3(m_scale, 1.0f));
}
