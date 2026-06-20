#ifndef _ANIMATION_CONTROLLER_H_
#define _ANIMATION_CONTROLLER_H_

#include "IAnimationCommand.h"
#include <map>
#include <deque>
#include <memory>

namespace game
{

	using ICommand = std::unique_ptr<IAnimationCommand>;

	// Plays animation commands grouped into sequential phases: the first group
	// runs to completion (all commands reach End) before the next group starts.
	class AnimationController
	{
	public:
		AnimationController() = default;
		~AnimationController() = default;

		auto Empty() const -> bool;
		auto AddGroup() -> void;
		auto CheckLastGroup() -> void;
		auto AddCommand(ICommand command) -> void;
		auto EraseFirstGroup() -> void;
		auto GetFirstGroup() const -> const std::deque<ICommand>&;
		auto Update(float dt) -> void;

	private:
		size_t								_groups{0};
		std::map<int, std::deque<ICommand>>	_commands{};
	};

}

#endif // !_ANIMATION_CONTROLLER_H_
