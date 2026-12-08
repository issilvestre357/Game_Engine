#include "Globals.h"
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
	checkWindowSize(); 
	lookAt(target); 
	previousWheel = Mouse::Get().GetState().scrollWheelValue;
	updateView();
	return true;
}
void ModuleCamera::update()
{
	const float dt = std::min(float(app->getElapsedMilis()) / 1000.0f, 0.1f);
	checkWindowSize();
	const Mouse::State mouse = Mouse::Get().GetState();
	const Keyboard::State keys = Keyboard::Get().GetState();
	keyTracker.Update(keys);
	const bool hasImGui = ImGui::GetCurrentContext() != nullptr;
	const bool mouseFree = !hasImGui || !ImGui::GetIO().WantCaptureMouse || relativeMode;
	const bool keyboardFree = !hasImGui || !ImGui::GetIO().WantTextInput;
	const bool alt = keys.LeftAlt || keys.RightAlt;
	const bool freeLook = mouseFree && !alt && mouse.rightButton; 
	const bool dragZoom = mouseFree && alt && mouse.rightButton;
	const bool orbiting = mouseFree && alt && mouse.leftButton && !mouse.rightButton; 
	const bool panning = mouseFree && !alt && !mouse.rightButton && (mouse.leftButton || mouse.middleButton);
	const bool wantRelative = freeLook || dragZoom || orbiting || panning;
	if (wantRelative != relativeMode)
	{
		Mouse::Get().SetMode(wantRelative ? Mouse::MODE_RELATIVE : Mouse::MODE_ABSOLUTE);
		relativeMode = wantRelative;
	}
	Vector2 mouseDelta = Vector2::Zero;
	if (mouse.positionMode == Mouse::MODE_RELATIVE)
	{
		mouseDelta = Vector2(float(mouse.x), float(mouse.y));
	}
	if (freeLook)
	{
		handleFreeLook(mouseDelta, keys, dt);
	}
	else if (dragZoom)
	{
		zoom((mouseDelta.x - mouseDelta.y) * dragZoomSpeed); 

	}
	else if (orbiting)
	{
		handleOrbit(mouseDelta);
	}
	else if (panning)
	{
		handlePan(mouseDelta);
	}
	if (mouseFree)
	{
		zoom(float(mouse.scrollWheelValue - previousWheel) * zoomSpeed); 
	}
	previousWheel = mouse.scrollWheelValue;
	if (keyboardFree)
	{
		handleArrowKeys(keys, dt);
		if (keyTracker.pressed.F) 
		{
			focus();
		}
	}
	updateView();
}
void ModuleCamera::setFov(float horizontalRadians)
{
	horizontalFov = horizontalRadians;
	updateProjection();
}
void ModuleCamera::setAspectRatio(float aspect)
{
	aspectRatio = aspect;
	updateProjection();
}
void ModuleCamera::setPlaneDistances(float nearDistance, float farDistance)
{
	nearPlane = nearDistance;
	farPlane = farDistance;
	updateProjection();
}
void ModuleCamera::setOrientation(const Vector3& newFront, const Vector3& newUp)
{
	Vector3 newFrontNormalized = newFront;
	newFrontNormalized.Normalize();
	Vector3 right = newFrontNormalized.Cross(newUp);
	if (right.LengthSquared() < 1e-6f)
	{
		return;
	}
	right.Normalize();
	front = newFrontNormalized;
	up = right.Cross(front);
}
void ModuleCamera::lookAt(const Vector3& point)
{
	const Vector3 direction = point - position;
	if (direction.LengthSquared() < 1e-6f)
	{
		return;
	}
	target = point;
	setOrientation(direction, Vector3::Up);
}
void ModuleCamera::focus()
{
	target = focusCenter;
	const float narrowestFov = std::min(horizontalFov, verticalFov);
	const float distance = focusRadius / sinf(narrowestFov * 0.5f) * 1.2f;
	position = target - front * distance;
}
Vector3 ModuleCamera::getRight() const
{
	Vector3 right = front.Cross(up);
	right.Normalize();
	return right;
}
void ModuleCamera::rotate(float yawAngle, float pitchAngle)
{
	const float currentPitch = asinf(std::clamp(front.y, -1.0f, 1.0f));
	pitchAngle = std::clamp(currentPitch + pitchAngle, -MAX_PITCH, MAX_PITCH) - currentPitch;
	const Quaternion pitchRotation = Quaternion::CreateFromAxisAngle(getRight(), pitchAngle);
	const Quaternion yawRotation = Quaternion::CreateFromAxisAngle(Vector3::Up, yawAngle);
	const Quaternion rotationDelta = pitchRotation * yawRotation;
	setOrientation(Vector3::Transform(front, rotationDelta), Vector3::Transform(up, rotationDelta));
}
void ModuleCamera::zoom(float amount)
{
	if (amount > 0.0f)
	{
		const float distance = (target - position).Length();
		amount = std::min(amount, std::max(distance - 0.1f, 0.0f));
	}
	position += front * amount;
}
void ModuleCamera::handleFreeLook(const Vector2& mouseDelta, const Keyboard::State& keys, float dt)
{
	const float targetDistance = (target - position).Length();
	rotate(-mouseDelta.x * rotationSpeed, -mouseDelta.y * rotationSpeed);
	const float speed = moveSpeed * dt * ((keys.LeftShift || keys.RightShift) ? 2.0f : 1.0f);
	const Vector3 right = getRight();
	Vector3 move = Vector3::Zero;
	if (keys.W) { move += front; }
	if (keys.S) { move -= front; }
	if (keys.D) { move += right; }
	if (keys.A) { move -= right; }
	if (keys.E) { move += Vector3::Up; }
	if (keys.Q) { move -= Vector3::Up; }
	position += move * speed;
	target = position + front * std::max(targetDistance, 0.1f);
}
void ModuleCamera::handleArrowKeys(const Keyboard::State& keys, float dt)
{
	float yawAngle = 0.0f;
	float pitchAngle = 0.0f;
	if (keys.Left) { yawAngle += 1.0f; }
	if (keys.Right) { yawAngle -= 1.0f; }
	if (keys.Up) { pitchAngle += 1.0f; }
	if (keys.Down) { pitchAngle -= 1.0f; }
	if (yawAngle == 0.0f && pitchAngle == 0.0f)
	{
		return;
	}
	const float targetDistance = (target - position).Length();
	rotate(yawAngle * keyRotationSpeed * dt, pitchAngle * keyRotationSpeed * dt);
	target = position + front * std::max(targetDistance, 0.1f);
}
void ModuleCamera::handleOrbit(const Vector2& mouseDelta)
{
	// Always orbit the focused object (the quad), even after flying or panning away from it
	lookAt(focusCenter);
	const float distance = (position - target).Length();
	rotate(-mouseDelta.x * rotationSpeed, -mouseDelta.y * rotationSpeed);
	position = target - front * distance;
}
void ModuleCamera::handlePan(const Vector2& mouseDelta)
{
	const Vector3 offset = (getRight() * -mouseDelta.x + up * mouseDelta.y) * panSpeed;
	position += offset;
	target += offset;
}
void ModuleCamera::checkWindowSize()
{
	const ModuleD3D12* d3d12 = app->getD3D12();
	const UINT width = d3d12->getWidth();
	const UINT height = d3d12->getHeight();
	if ((width == windowWidth && height == windowHeight) || width == 0 || height == 0)
	{
		return; 
	}
	windowWidth = width;
	windowHeight = height;
	setAspectRatio(float(width) / float(height));
}
void ModuleCamera::updateProjection()
{
	verticalFov = 2.0f * atanf(tanf(horizontalFov * 0.5f) / aspectRatio);
	projection = Matrix::CreatePerspectiveFieldOfView(verticalFov, aspectRatio, nearPlane, farPlane);
}
void ModuleCamera::updateView()
{
	view = Matrix::CreateWorld(position, front, up).Invert();
}
