#pragma once

#include "Module.h"
#include "Keyboard.h"
#include "Mouse.h"

class ModuleCamera : public Module
{
public:
	bool init() override;
	void update() override;
	
	void setFov(float horizontalRadians); 
	void setAspectRatio(float aspect); 
	void setPlaneDistances(float nearDistance, float farDistance);
	void setPosition(const Vector3& newPosition) { position = newPosition; }
	void setOrientation(const Vector3& newFront, const Vector3& newUp);
	void lookAt(const Vector3& point);
	const Matrix& getView() const { return view; }
	const Matrix& getProjection() const { return projection; }
	const Vector3& getPosition() const { return position; }
	const Vector3& getFront() const { return front; }
	const Vector3& getUp() const { return up; }
	float getFov() const { return horizontalFov; }
	float getVerticalFov() const { return verticalFov; }
	float getNearPlane() const { return nearPlane; }
	float getFarPlane() const { return farPlane; }
	float getMoveSpeed() const { return moveSpeed; }
	void setMoveSpeed(float speed) { moveSpeed = speed; }
	float getRotationSpeed() const { return rotationSpeed; }
	void setRotationSpeed(float speed) { rotationSpeed = speed; }
	void setFocusTarget(const Vector3& center, float radius) { focusCenter = center; focusRadius = radius; }
	void focus();
private:
	Vector3 getRight() const;
	void rotate(float yawAngle, float pitchAngle);
	void zoom(float amount);
	void handleFreeLook(const Vector2& mouseDelta, const Keyboard::State& keys, float dt);
	void handleArrowKeys(const Keyboard::State& keys, float dt);
	void handleOrbit(const Vector2& mouseDelta);
	void handlePan(const Vector2& mouseDelta);
	void checkWindowSize();
	void updateProjection();
	void updateView();
	Vector3 position = { 0.0f, 1.0f, 4.0f };
	Vector3 front = Vector3::Forward; 
	Vector3 up = Vector3::Up; 
	Vector3 target = Vector3::Zero; 
	Vector3 focusCenter = Vector3::Zero;
	float focusRadius = 1.0f;
	float horizontalFov = XM_PIDIV2; 
	float verticalFov = XM_PIDIV4; 
	float aspectRatio = 16.0f / 9.0f;
	float nearPlane = 0.1f;
	float farPlane = 1000.0f;
	float moveSpeed = 3.0f; 
	float rotationSpeed = 0.004f; 
	float keyRotationSpeed = 1.5f; 
	float panSpeed = 0.01f; 
	float zoomSpeed = 0.005f; 
	float dragZoomSpeed = 0.02f; 
	UINT windowWidth = 0;
	UINT windowHeight = 0;
	int previousWheel = 0;
	bool relativeMode = false;
	Keyboard::KeyboardStateTracker keyTracker;
	Matrix view = Matrix::Identity;
	Matrix projection = Matrix::Identity;
};
