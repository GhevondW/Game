#include "Board.h"
#include "Models/Kernel.h"
#include <set>
#include <algorithm>

using namespace game;

namespace
{
	constexpr float SWAP_DUR   = 0.16f;   // seconds for a swap slide
	constexpr float CLEAR_DUR  = 0.22f;   // seconds for the clear pop/fade
	constexpr float SPAWN_DUR  = 0.28f;   // seconds for the initial pop-in
	constexpr float FALL_SPEED = 1100.f;  // pixels per second for falls/refills
	constexpr float MIN_FALL_DUR = 0.10f;
}

Board::Board(std::shared_ptr<IConfigDataProvider> config,
	std::shared_ptr<IElementFactory> factory,
	std::shared_ptr<IScoreController> score_controller,
	std::shared_ptr<KernelProvider> kernels,
	int window_width,
	int window_height)
	:_config_dp(config),
	_factory(factory),
	_score_controller(score_controller),
	_kernels(kernels),
	_window_width(window_width),
	_window_height(window_height),
	_animations(std::make_shared<AnimationController>())
{}

Board::~Board()
{
	_Dealloc();
}

bool Board::Init()
{
	_Dealloc();

	size_t rows = _config_dp->GetRow();
	size_t cols = _config_dp->GetColumn();
	const std::string& config_string = _config_dp->GetBoard();

	if (config_string.empty()) return false;

	_tiles.resize(rows);
	_board.resize(rows);

	_board_rect.width = cols * TILE_SIZE;
	_board_rect.height = rows * TILE_SIZE;

	int ow = _window_width;
	int oh = _window_height;
	int cw = _board_rect.width;
	int ch = _board_rect.height;
	if (cw < ow && ch < oh) {
		_board_rect.left = (ow - cw) / 2;
		_board_rect.top = (oh - ch) / 2;
	}

	auto tokens = _Split(config_string, "-");
	if (tokens.size() < rows * cols) return false;

	int top_x = _board_rect.left;
	int top_y = _board_rect.top;

	_animations->AddGroup();

	for (size_t y = 0; y < rows; y++)
	{
		int row_begin_color = y % 2;
		_tiles[y].resize(cols);
		_board[y].resize(cols);
		for (size_t x = 0; x < cols; x++)
		{
			int xPos = top_x + x * TILE_SIZE;
			int yPos = top_y + y * TILE_SIZE;

			int color = (x % 2);
			color = row_begin_color ? row_begin_color - color : color;
			_tiles[y][x] = _factory->CreateTile(Tile::TYPE(color));
			_tiles[y][x]->SetPosition(xPos, yPos);

			int str_index = y * cols + x;
			auto type = _factory->GetElemTypeByCode(tokens[str_index]);
			_board[y][x] = _factory->CreateElement(type);
			_board[y][x]->SetCenterOfRect(_tiles[y][x]->GetRectPosition());

			_animations->AddCommand(ICommand(new SpawnCommand(*_board[y][x], SPAWN_DUR)));
		}
	}

	_animations->CheckLastGroup();

	_state = State::Idle;
	_ResetCoords();

	return _score_controller != nullptr;
}

void Board::HandleClick(sf::Event click)
{
	if (!IsIdle()) return;
	if (click.type != sf::Event::MouseButtonPressed) return;

	auto position = _GetElementPosition({ click.mouseButton.x, click.mouseButton.y });
	if (position.x == -1 || position.y == -1) {
		_ResetCoords();
		return;
	}

	// Right click - activate a booster.
	if (click.mouseButton.button == sf::Mouse::Right) {
		if (_IsElementBomb(position)) {
			_score_controller->UpdateMovesCount();   // tap on a bomb counts as a move
			_SpawnExplosion(position);
			_BeginClear(_BombCells(position));        // -> Clearing
			_ResetCoords();
		}
		return;
	}

	if (click.mouseButton.button != sf::Mouse::Left) return;

	if (_IsElementEmpty(position)) {
		_ResetCoords();
		return;
	}

	// First selection.
	if (_position_c.x == -1) {
		_position_c = position;
		_position_n = { -1, -1 };
		return;
	}

	// Clicking the same cell deselects it.
	if (position == _position_c) {
		_ResetCoords();
		return;
	}

	if (_AreNeighbours(_position_c, position)) {
		_position_n = position;
		// Two boosters swapped is never a successful match.
		if (_IsElementBomb(_position_c) && _IsElementBomb(_position_n)) {
			_ResetCoords();
			return;
		}
		_AnimateSwap(_position_c, _position_n);
		_state = State::Swapping;
	}
	else {
		// Not adjacent - treat as a fresh selection.
		_position_c = position;
		_position_n = { -1, -1 };
	}
}

void Board::Update(float dt)
{
	_animations->Update(dt);

	for (auto& effect : _effects) effect.Update(dt);
	_effects.erase(std::remove_if(_effects.begin(), _effects.end(),
		[](const ShockwaveEffect& e) { return !e.Alive(); }), _effects.end());

	if (_animations->Empty()) {
		_AdvanceState();
	}
}

bool Board::IsIdle() const
{
	return _state == State::Idle && _animations->Empty();
}

auto Board::_AdvanceState() -> void
{
	switch (_state)
	{
	case State::Idle:
		break;

	case State::Swapping:
	{
		MatchResult mr = _FindMatches();
		if (!mr.cells.empty()) {
			_score_controller->UpdateMovesCount();   // successful swap = one move
			_BeginClear(mr);                          // -> Clearing
		}
		else {
			_AnimateSwap(_position_c, _position_n);    // no match - swap back
			_state = State::SwapBack;
		}
		break;
	}

	case State::SwapBack:
		_ResetCoords();
		_state = State::Idle;
		break;

	case State::Clearing:
		_ApplyClear();
		_QueueGravity();
		_state = State::Falling;
		break;

	case State::Falling:
		_QueueRefill();
		_state = State::Refilling;
		break;

	case State::Refilling:
	{
		MatchResult mr = _FindMatches();
		if (!mr.cells.empty()) {
			_BeginClear(mr);                          // cascade - no move consumed
		}
		else {
			_ResetCoords();
			_state = State::Idle;
		}
		break;
	}
	}
}

auto Board::_AnimateSwap(sf::Vector2i a, sf::Vector2i b) -> void
{
	std::swap(_board[a.y][a.x], _board[b.y][b.x]);

	_animations->AddGroup();
	auto ta = _GetPositionInTile(_board[a.y][a.x], _tiles[a.y][a.x]);
	auto tb = _GetPositionInTile(_board[b.y][b.x], _tiles[b.y][b.x]);
	_animations->AddCommand(ICommand(new MoveCommand(*_board[a.y][a.x], ta, SWAP_DUR)));
	_animations->AddCommand(ICommand(new MoveCommand(*_board[b.y][b.x], tb, SWAP_DUR)));
	_animations->CheckLastGroup();
}

auto Board::_FindMatches() -> MatchResult
{
	MatchResult result;
	const auto& kernels = _kernels->Get();
	const int rows = static_cast<int>(_config_dp->GetRow());
	const int cols = static_cast<int>(_config_dp->GetColumn());

	for (auto current = kernels.rbegin(); current != kernels.rend(); ++current)
	{
		const Kernel& kernel = *current;
		const int kr = static_cast<int>(kernel.GetRows());
		const int kc = static_cast<int>(kernel.GetCols());

		for (int y = 0; y < rows; ++y)
		{
			for (int x = 0; x < cols; ++x)
			{
				Element::TYPE type = _board[y][x]->GetType();
				if (_IsElementBomb({ x, y })) continue;
				if (type == Element::TYPE::EMPTY) continue;

				if (y + kr - 1 < rows && x + kc - 1 < cols)
				{
					std::set<Cell> same;
					for (int ky = 0; ky < kr; ++ky)
						for (int kx = 0; kx < kc; ++kx)
							if (kernel.At(ky, kx) == 1 && _board[y + ky][x + kx]->GetType() == type)
								same.insert({ y + ky, x + kx });

					if (same.size() == kernel.GetRank())
					{
						if (kernel.GetRewardType() != Element::TYPE::EMPTY)
						{
							auto it = same.find({ _position_c.y, _position_c.x });
							if (it == same.end()) it = same.find({ _position_n.y, _position_n.x });
							if (it == same.end()) it = same.begin();
							const Cell rc = *it;
							bool exists = false;
							for (const auto& r : result.rewards)
								if (r.first == rc) { exists = true; break; }
							if (!exists) result.rewards.push_back({ rc, kernel.GetRewardType() });
						}
						for (const auto& c : same) result.cells.insert(c);
					}
				}
			}
		}
	}

	return result;
}

auto Board::_BeginClear(const MatchResult& mr) -> void
{
	_pending = mr;

	_animations->AddGroup();
	for (const auto& c : mr.cells)
	{
		bool is_reward = false;
		for (const auto& r : mr.rewards)
			if (r.first == c) { is_reward = true; break; }
		if (is_reward) continue;   // reward cell morphs into a booster instead

		Element* elem = _board[c.first][c.second];
		if (elem && elem->GetType() != Element::TYPE::EMPTY) {
			_animations->AddCommand(ICommand(new ClearCommand(*elem, CLEAR_DUR)));
		}
	}
	_animations->CheckLastGroup();

	_state = State::Clearing;
}

auto Board::_ApplyClear() -> void
{
	for (const auto& c : _pending.cells)
	{
		const int y = c.first;
		const int x = c.second;

		Element::TYPE reward = Element::TYPE::EMPTY;
		for (const auto& r : _pending.rewards)
			if (r.first == c) { reward = r.second; break; }

		if (_board[y][x])
			_score_controller->UpdateScore(_board[y][x]->GetType(), 1);

		delete _board[y][x];
		_board[y][x] = _factory->CreateElement(reward);   // reward, or EMPTY
		_board[y][x]->SetCenterOfRect(_tiles[y][x]->GetRectPosition());
	}

	_pending = MatchResult{};
}

auto Board::_QueueGravity() -> void
{
	const int rows = static_cast<int>(_config_dp->GetRow());
	const int cols = static_cast<int>(_config_dp->GetColumn());

	_animations->AddGroup();
	for (int x = 0; x < cols; ++x)
	{
		for (int y = rows - 1; y >= 0; --y)
		{
			if (_board[y][x]->GetType() == Element::TYPE::EMPTY) continue;

			int yy = y;
			while (yy + 1 < rows && _board[yy + 1][x]->GetType() == Element::TYPE::EMPTY)
			{
				std::swap(_board[yy][x], _board[yy + 1][x]);
				++yy;
			}

			if (yy != y)
			{
				auto target = _GetPositionInTile(_board[yy][x], _tiles[yy][x]);
				float dist = target.y - _board[yy][x]->GetPosition().y;
				if (dist < 0.f) dist = -dist;
				float dur = MAX(MIN_FALL_DUR, dist / FALL_SPEED);
				_animations->AddCommand(ICommand(new MoveCommand(*_board[yy][x], target, dur, EaseOutQuad)));
			}
		}
	}
	_animations->CheckLastGroup();
}

auto Board::_QueueRefill() -> void
{
	const int rows = static_cast<int>(_config_dp->GetRow());
	const int cols = static_cast<int>(_config_dp->GetColumn());
	const size_t colors = _config_dp->GetFigColorsCount();

	_animations->AddGroup();
	for (int x = 0; x < cols; ++x)
	{
		int empties = 0;
		for (int y = 0; y < rows; ++y)
			if (_board[y][x]->GetType() == Element::TYPE::EMPTY) ++empties;

		int placed = 0;
		for (int y = 0; y < rows; ++y)
		{
			if (_board[y][x]->GetType() != Element::TYPE::EMPTY) continue;

			delete _board[y][x];
			_board[y][x] = _factory->CreateRandomElement(colors);
			_board[y][x]->SetCenterOfRect(_tiles[y][x]->GetRectPosition());

			auto target = _GetPositionInTile(_board[y][x], _tiles[y][x]);
			sf::Vector2f start = target;
			start.y = static_cast<float>(_board_rect.top) - TILE_SIZE * (empties - placed);
			_board[y][x]->SetPosition(start);

			float dist = target.y - start.y;
			if (dist < 0.f) dist = -dist;
			float dur = MAX(MIN_FALL_DUR, dist / FALL_SPEED);
			_animations->AddCommand(ICommand(new MoveCommand(*_board[y][x], target, dur, EaseOutQuad)));
			++placed;
		}
	}
	_animations->CheckLastGroup();
}

auto Board::_BombCells(sf::Vector2i point) -> MatchResult
{
	MatchResult mr;
	const int rows = static_cast<int>(_config_dp->GetRow());
	const int cols = static_cast<int>(_config_dp->GetColumn());
	const auto type = _board[point.y][point.x]->GetType();

	if (type == Element::TYPE::VBOMB) {
		for (int y = 0; y < rows; ++y) mr.cells.insert({ y, point.x });
	}
	else if (type == Element::TYPE::HBOMB) {
		for (int x = 0; x < cols; ++x) mr.cells.insert({ point.y, x });
	}
	else if (type == Element::TYPE::BOMB) {
		const int bx = MAX(point.x - 1, 0);
		const int by = MAX(point.y - 1, 0);
		const int ex = MIN(point.x + 1, cols - 1);
		const int ey = MIN(point.y + 1, rows - 1);
		for (int y = by; y <= ey; ++y)
			for (int x = bx; x <= ex; ++x)
				mr.cells.insert({ y, x });
	}

	return mr;
}

auto Board::_SpawnExplosion(sf::Vector2i point) -> void
{
	auto rect = _tiles[point.y][point.x]->GetRectPosition();
	sf::Vector2f center{ rect.left + rect.width / 2.f, rect.top + rect.height / 2.f };

	const auto type = _board[point.y][point.x]->GetType();
	float radius = TILE_SIZE * 1.6f;
	if (type == Element::TYPE::VBOMB || type == Element::TYPE::HBOMB)
		radius = TILE_SIZE * 2.4f;

	_effects.emplace_back(center, radius);
}

void Board::Draw(sf::RenderWindow& window)
{
	const size_t rows = _config_dp->GetRow();
	const size_t cols = _config_dp->GetColumn();

	for (size_t y = 0; y < rows; y++)
	{
		for (size_t x = 0; x < cols; x++)
		{
			if (_state == State::Idle &&
				_position_c.x == static_cast<int>(x) && _position_c.y == static_cast<int>(y))
				_tiles[y][x]->SetTexture(_factory->GetTextureSelectedTile(_tiles[y][x]->GetType()));
			else
				_tiles[y][x]->SetTexture(_factory->GetTextureTile(_tiles[y][x]->GetType()));

			window.draw(_tiles[y][x]->GetSprite());
			if (_board[y][x]) {
				window.draw(_board[y][x]->GetSprite());
			}
		}
	}

	for (const auto& effect : _effects) effect.Draw(window);
}

auto Board::_GetElementPosition(sf::Vector2i coord) -> sf::Vector2i
{
	sf::Vector2i ret{ -1, -1 };
	if (_board_rect.contains(coord)) {
		ret.x = (coord.x - _board_rect.left) / TILE_SIZE;
		ret.y = (coord.y - _board_rect.top) / TILE_SIZE;
	}
	return ret;
}

auto Board::_ResetCoords() -> void
{
	_position_c = { -1 , -1 };
	_position_n = { -1 , -1 };
}

auto Board::_AreNeighbours(sf::Vector2i a, sf::Vector2i b) const -> bool
{
	const int dx = a.x - b.x;
	const int dy = a.y - b.y;
	return (dx == 0 && (dy == 1 || dy == -1)) || (dy == 0 && (dx == 1 || dx == -1));
}

auto Board::_IsElementBomb(sf::Vector2i point) const -> bool
{
	const auto type = _board[point.y][point.x]->GetType();
	return type == Element::TYPE::BOMB ||
		type == Element::TYPE::VBOMB ||
		type == Element::TYPE::HBOMB;
}

auto Board::_IsElementEmpty(sf::Vector2i point) const -> bool
{
	return _board[point.y][point.x]->GetType() == Element::TYPE::EMPTY;
}

auto Board::_Split(std::string str, const std::string& token) -> std::vector<std::string>
{
	using namespace std;
	vector<string> result;
	while (str.size()) {
		size_t index = str.find(token);
		if (index != string::npos) {
			result.push_back(str.substr(0, index));
			str = str.substr(index + token.size());
			if (str.size() == 0) result.push_back(str);
		}
		else {
			result.push_back(str);
			str = "";
		}
	}
	return result;
}

void Board::_Dealloc()
{
	for (size_t i = 0; i < _board.size(); i++)
	{
		for (size_t j = 0; j < _board[i].size(); j++)
		{
			delete _board[i][j];
			delete _tiles[i][j];
			_board[i][j] = nullptr;
			_tiles[i][j] = nullptr;
		}
	}
	_board.clear();
	_tiles.clear();
	_effects.clear();
}

auto Board::_GetPositionInTile(const Element* elem, const Tile* tile) const -> sf::Vector2f
{
	sf::Vector2f res;
	if (elem == nullptr || tile == nullptr) return res;

	auto current_rec = elem->GetRectPosition();
	auto position = tile->GetRectPosition();
	int cw = current_rec.width;
	int ch = current_rec.height;
	int ow = position.width;
	int oh = position.height;
	if (cw < ow && ch < oh) {
		int dw = (ow - cw) / 2;
		int dh = (oh - ch) / 2;
		res.x = position.left + dw;
		res.y = position.top + dh;
	}

	return res;
}
