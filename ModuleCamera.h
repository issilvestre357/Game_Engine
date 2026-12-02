#pragma once

#include "Module.h"
#include "Keyboard.h"
#include "Mouse.h"

class ModuleCamera : public Module
{
public:

	bool init() override;
	void update() override;

	const Matrix& getView() const		{ return view; }
	const Matrix& getProjection() const { return projection; }
	const Vector3& getPosition() const	{ return position;  }

	float getFov() const			{ return fov; }
	void setFov(float radians)		{ fov = radians; }
	float getMoveSpeed() const		{ return moveSpeed; }
	void setMoveSpeed(float speed)	{ moveSpeed = speed; }


private:

	void rotateFromMouse(const Mouse::State& mouse);
	void handleFreeLook(const Mouse::State& mouse, const Keyboard::State& keys, float dt);
	Vector3 getForward() const;
	void updateMatrices();

	Vector3 position = { 0.0f, 1.0f, 4.0f };
	float yaw = 0.0f;
	float pitch = 0.0f;

	float fov = XM_PIDIV4;
	float nearPlane = 0.1f;
	float farPlane = 1000.0f;
	float moveSpeed = 3.0f;
	float rotationSpeed = 0.004f;

	bool relativeMode = false;

	Matrix view = Matrix::Identity;
	Matrix projection = Matrix::Identity;
};