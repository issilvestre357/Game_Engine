#include "globals.h"
#include "ModuleCamera.h"

#include "Application.h"
#include "ModuleD3D12.h"

#include <algorithm>

namespace 
{
	const float MAX_PITCH = XMConvertToRadians(89.0f);
}

bool ModuleCamera::init()
{
	Vector3 direction = Vector3::Zero - position;
	direction.Normalize();

	yaw = atan2f(-direction.x, -direction.z);
	pitch = asinf(direction.y);

	updateMatrices();
	return true;
}

void ModuleCamera::update()
{
	const float dt = std::min(float(app->getElapsedMilis()) / 1000.0f, 0.1f);

	const Mouse::State mouse = Mouse::Get().GetState();	
	const Keyboard::State keys = Keyboard::Get().GetState();


	const bool hasImGui = ImGui::GetCurrentContext() != nullptr;
	const bool mouseFree = !hasImGui || !ImGui::GetIO().WantCaptureMouse || relativeMode;

	const bool freeLook = mouseFree && mouse.rightButton;

	if (freeLook != relativeMode)
	{
		Mouse::Get().SetMode(freeLook ? Mouse::MODE_RELATIVE : Mouse::MODE_ABSOLUTE);
		relativeMode = freeLook;
	}

	if (freeLook)
	{
		handleFreeLook(mouse, keys, dt);
	}
	updateMatrices();

}

Vector3 ModuleCamera::getForward() const
{
	return Matrix::CreateFromYawPitchRoll(yaw, pitch, 0.0f).Forward();
}

void ModuleCamera::rotateFromMouse(const Mouse::State& mouse)
{
	if (mouse.positionMode != Mouse::MODE_RELATIVE)
	{
		return;
	}

	yaw -= float(mouse.x) * rotationSpeed;
	pitch -= float(mouse.y) * rotationSpeed;
	pitch = std::clamp(pitch, -MAX_PITCH, MAX_PITCH);
}						

void ModuleCamera::handleFreeLook(const Mouse::State& mouse, const Keyboard::State& keys, float dt)
{
	rotateFromMouse(mouse);

	const float speed = moveSpeed * dt;

	const Matrix rotation = Matrix::CreateFromYawPitchRoll(yaw, pitch, 0.0f);
	const Vector3 forward = rotation.Forward();
	const Vector3 right = rotation.Right();

	Vector3 move = Vector3::Zero;
	if (keys.W) move += forward;
	if (keys.S) move -= forward;
	if (keys.D) move += right;
	if (keys.A) move -= right;
	if (keys.E) move += Vector3::Up;
	if (keys.Q) move -= Vector3::Up;

	position += move * speed;

}

void ModuleCamera::updateMatrices()
{
	view = Matrix::CreateLookAt(position, position + getForward(), Vector3::Up);

	const ModuleD3D12* d3d12 = app->getD3D12();
	const float aspect = float(d3d12->getWidth()) / float(std::max(d3d12->getHeight(), 1u));

	projection = Matrix::CreatePerspectiveFieldOfView(fov, aspect, nearPlane, farPlane);

}


