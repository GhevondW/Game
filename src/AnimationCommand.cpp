#include "IAnimationCommand.h"

using namespace game;

//---------------------------------MoveCommand

MoveCommand::MoveCommand(Element& ref, sf::Vector2f target, float duration, EasingFn ease)
	:_element_ref(ref),
	_target(target),
	_duration(MAX(0.0001f, duration)),
	_ease(ease ? ease : EaseLinear)
{}

auto MoveCommand::Update(float dt) -> ExecutionPhase
{
	if (!_started) {
		_begin = _element_ref.GetPosition();
		_started = true;
	}

	_elapsed += dt;
	const float t = Clamp01(_elapsed / _duration);
	_element_ref.SetPosition(Lerp(_begin, _target, _ease(t)));

	if (t >= 1.f) {
		_element_ref.SetPosition(_target);
		return ExecutionPhase::End;
	}
	return ExecutionPhase::Progress;
}

//---------------------------------SpawnCommand

SpawnCommand::SpawnCommand(Element& ref, float duration)
	:_element_ref(ref),
	_duration(MAX(0.0001f, duration))
{
	auto& sprite = _element_ref.GetSprite();
	const auto rect = sprite.getTextureRect();
	_half_w = rect.width * 0.5f;
	_half_h = rect.height * 0.5f;

	const auto pos = sprite.getPosition();
	_center = { pos.x + _half_w, pos.y + _half_h };

	// Start collapsed at the centre.
	sprite.setScale(0.f, 0.f);
	sprite.setPosition(_center);
}

auto SpawnCommand::Update(float dt) -> ExecutionPhase
{
	_elapsed += dt;
	const float t = Clamp01(_elapsed / _duration);
	auto& sprite = _element_ref.GetSprite();

	if (t >= 1.f) {
		sprite.setScale(1.f, 1.f);
		sprite.setPosition(_center.x - _half_w, _center.y - _half_h);
		return ExecutionPhase::End;
	}

	const float s = EaseOutBack(t);
	sprite.setScale(s, s);
	sprite.setPosition(_center.x - s * _half_w, _center.y - s * _half_h);
	return ExecutionPhase::Progress;
}

//---------------------------------ClearCommand

ClearCommand::ClearCommand(Element& ref, float duration)
	:_element_ref(ref),
	_duration(MAX(0.0001f, duration))
{
	auto& sprite = _element_ref.GetSprite();
	const auto rect = sprite.getTextureRect();
	_half_w = rect.width * 0.5f;
	_half_h = rect.height * 0.5f;

	const auto pos = sprite.getPosition();
	_center = { pos.x + _half_w, pos.y + _half_h };
}

auto ClearCommand::Update(float dt) -> ExecutionPhase
{
	_elapsed += dt;
	const float t = Clamp01(_elapsed / _duration);
	auto& sprite = _element_ref.GetSprite();

	// Pop up to 1.25x in the first 30%, then shrink to zero.
	float s;
	if (t < 0.3f) {
		s = 1.f + 0.25f * (t / 0.3f);
	} else {
		s = 1.25f * (1.f - (t - 0.3f) / 0.7f);
	}
	if (s < 0.f) s = 0.f;

	sprite.setScale(s, s);
	sprite.setPosition(_center.x - s * _half_w, _center.y - s * _half_h);
	sprite.setColor(sf::Color(255, 255, 255, static_cast<sf::Uint8>(255.f * (1.f - t))));

	return t >= 1.f ? ExecutionPhase::End : ExecutionPhase::Progress;
}
