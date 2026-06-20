#include "AnimationController.h"

using namespace game;
using namespace std;

auto AnimationController::AddGroup() -> void
{
	_commands[_groups];
	++_groups;
}

auto AnimationController::CheckLastGroup() -> void
{
	if (Empty()) return;
	auto end = std::end(_commands);
	--end;
	if (end->second.empty()) {
		_commands.erase(end);
	}
}

auto AnimationController::AddCommand(ICommand command) -> void
{
	if (_commands.empty()) AddGroup();

	auto iter = _commands.rbegin();
	if (command != nullptr) {
		iter->second.push_back(std::move(command));
	}
}

auto AnimationController::EraseFirstGroup() -> void
{
	if (!_commands.empty()) {
		_commands.erase(_commands.begin());
	}
	if (Empty()) _groups = 0;
}

auto AnimationController::GetFirstGroup() const -> const std::deque<ICommand>&
{
	const auto& begin = std::begin(_commands);
	if (begin == end(_commands)) throw "invalid operation";
	return begin->second;
}

auto AnimationController::Update(float dt) -> void
{
	if (Empty()) return;

	const auto& group = GetFirstGroup();
	bool all_done = true;
	for (const auto& command : group)
	{
		if (command->Update(dt) != ExecutionPhase::End) {
			all_done = false;
		}
	}

	if (all_done) {
		EraseFirstGroup();
	}
}

auto AnimationController::Empty() const -> bool
{
	return _commands.empty();
}
