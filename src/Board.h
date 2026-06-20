#ifndef _BOARD_
#define _BOARD_

#include "DataProviders/ConfigDataProvider.h"
#include "Models/Element.h"
#include <vector>
#include <set>
#include <utility>
#include <SFML/Graphics.hpp>
#include "Models/Kernel.h"
#include "ScoreManager.h"
#include "IDrawable.h"
#include "AnimationController.h"
#include "Effects.h"

namespace game
{

	struct IBoard : public IDrawable
	{
		IBoard() = default;
		virtual ~IBoard() = default;

		virtual bool Init() = 0;
		virtual void HandleClick(sf::Event click) = 0;
		virtual void Update(float dt) = 0;
		virtual bool IsIdle() const = 0;
	};

	class Board : public IBoard
	{
	public:
		Board(std::shared_ptr<IConfigDataProvider>,
			std::shared_ptr<IElementFactory>,
			std::shared_ptr<IScoreController>,
			std::shared_ptr<KernelProvider>,
			int window_width = 0,
			int window_height = 0);
		~Board();

		bool Init() override;
		void Draw(sf::RenderWindow& window) override;
		void HandleClick(sf::Event click) override;
		void Update(float dt) override;
		bool IsIdle() const override;

	private:

		// Phases of the resolve pipeline. Each phase queues an animation group;
		// the next phase runs once the controller is empty again.
		enum class State { Idle, Swapping, SwapBack, Clearing, Falling, Refilling };

		using Cell = std::pair<int, int>;   // (row, column)

		struct MatchResult
		{
			std::set<Cell>							cells{};      // cells to clear
			std::vector<std::pair<Cell, Element::TYPE>>	rewards{};	// cell -> booster type
		};

		auto _Dealloc() -> void;
		auto _Split(std::string str, const std::string& token) -> std::vector<std::string>;
		auto _GetElementPosition(sf::Vector2i coord) -> sf::Vector2i;
		auto _GetPositionInTile(const Element* elem, const Tile* tile) const -> sf::Vector2f;
		auto _ResetCoords() -> void;
		auto _AreNeighbours(sf::Vector2i a, sf::Vector2i b) const -> bool;
		auto _IsElementBomb(sf::Vector2i point) const -> bool;
		auto _IsElementEmpty(sf::Vector2i point) const -> bool;

		auto _AdvanceState() -> void;
		auto _AnimateSwap(sf::Vector2i a, sf::Vector2i b) -> void;
		auto _FindMatches() -> MatchResult;
		auto _BeginClear(const MatchResult& mr) -> void;
		auto _ApplyClear() -> void;
		auto _QueueGravity() -> void;
		auto _QueueRefill() -> void;
		auto _BombCells(sf::Vector2i point) -> MatchResult;
		auto _SpawnExplosion(sf::Vector2i point) -> void;

	private:
		std::shared_ptr<IConfigDataProvider>	_config_dp{nullptr};
		std::shared_ptr<IElementFactory>		_factory{nullptr};
		std::shared_ptr<IScoreController>		_score_controller{ nullptr };
		std::shared_ptr<KernelProvider>			_kernels{nullptr};
		std::shared_ptr<AnimationController>	_animations{nullptr};

		Matrix<Tile*>			                _tiles{};
		Matrix<Element*>		                _board{};
		std::vector<ShockwaveEffect>            _effects{};

		const int								_window_width;
		const int								_window_height;
		sf::IntRect								_board_rect{};

		sf::Vector2i							_position_c{ -1, -1 };
		sf::Vector2i							_position_n{ -1, -1 };

		State									_state{ State::Idle };
		MatchResult								_pending{};
	};
}

#endif // !_BOARD_
