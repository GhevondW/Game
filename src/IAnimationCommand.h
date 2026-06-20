#ifndef _I_ANIMATION_COMMAND_H_
#define _I_ANIMATION_COMMAND_H_

#include <SFML/Graphics.hpp>
#include "Models/Element.h"
#include "Easing.h"
#include "GlobalDefines.h"

namespace game
{

	enum ExecutionPhase
	{
		Begin,
		Progress,
		End
	};

	struct IAnimationCommand
	{
		IAnimationCommand() = default;
		virtual ~IAnimationCommand() = default;

		// Advance the animation by dt seconds. Returns End when finished.
		virtual auto Update(float dt) -> ExecutionPhase = 0;
	};

	// Slides an element from its current position to a target (top-left) position
	// over a fixed duration, using the given easing function.
	struct MoveCommand : public IAnimationCommand
	{
		MoveCommand(Element& ref, sf::Vector2f target, float duration,
		            EasingFn ease = EaseOutCubic);
		auto Update(float dt) -> ExecutionPhase override;

	private:
		Element&		_element_ref;
		sf::Vector2f	_begin{};
		sf::Vector2f	_target{};
		float			_duration{};
		float			_elapsed{};
		EasingFn		_ease{};
		bool			_started{false};
	};

	// Scales an element in from zero to full size about its centre with a small
	// overshoot ("pop in").
	struct SpawnCommand : public IAnimationCommand
	{
		SpawnCommand(Element& ref, float duration);
		auto Update(float dt) -> ExecutionPhase override;

	private:
		Element&		_element_ref;
		sf::Vector2f	_center{};
		float			_half_w{};
		float			_half_h{};
		float			_duration{};
		float			_elapsed{};
	};

	// Pops an element up briefly then shrinks and fades it out ("clear").
	struct ClearCommand : public IAnimationCommand
	{
		ClearCommand(Element& ref, float duration);
		auto Update(float dt) -> ExecutionPhase override;

	private:
		Element&		_element_ref;
		sf::Vector2f	_center{};
		float			_half_w{};
		float			_half_h{};
		float			_duration{};
		float			_elapsed{};
	};

}

#endif // !_I_ANIMATION_COMMAND_H_
