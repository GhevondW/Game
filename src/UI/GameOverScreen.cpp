#include "GameOverScreen.h"
#include "GlobalDefines.h"

using namespace game;
using namespace game::ui;

namespace
{
	const sf::Color kButtonBase{ 76, 175, 128 };
	const sf::Color kButtonHover{ 104, 205, 156 };
	const sf::Color kMenuBase{ 96, 140, 180 };
	const sf::Color kMenuHover{ 122, 166, 206 };
}

GameOverScreen::GameOverScreen(unsigned int width, unsigned int height)
	: _w(width), _h(height)
{
	_font.loadFromFile(std::string(R_PATH) + "font.ttf");

	_dim.setSize({ static_cast<float>(_w), static_cast<float>(_h) });
	_dim.setFillColor(sf::Color(0, 0, 0, 150));

	const float cx = _w / 2.f;
	const float pw = 480.f, ph = 380.f;
	_panel.setSize({ pw, ph });
	_panel.setPosition(cx - pw / 2.f, _h / 2.f - ph / 2.f);
	_panel.setFillColor(sf::Color(245, 252, 245, 250));
	_panel.setOutlineThickness(3.f);
	_panel.setOutlineColor(kButtonBase);

	_title.setFont(_font);
	_title.setCharacterSize(70);
	_title.setStyle(sf::Text::Bold);

	const float bw = 300.f, bh = 72.f;
	const float bx = cx - bw / 2.f;
	_again = Button(_font, "PLAY AGAIN", 36, { bx, _h / 2.f + 10.f, bw, bh });
	_menu  = Button(_font, "MAIN MENU",  36, { bx, _h / 2.f + 100.f, bw, bh });
	_again.SetColors(kButtonBase, kButtonHover);
	_menu.SetColors(kMenuBase, kMenuHover);

	SetResult(false);
}

void GameOverScreen::SetResult(bool won)
{
	_won = won;
	_title.setString(won ? "YOU WIN!" : "YOU LOSE");
	_title.setFillColor(won ? sf::Color(76, 175, 96) : sf::Color(200, 92, 92));

	auto b = _title.getLocalBounds();
	_title.setOrigin(b.left + b.width / 2.f, b.top + b.height / 2.f);
	_title.setPosition(_w / 2.f, _h / 2.f - 110.f);
}

GameOverScreen::Action GameOverScreen::HandleEvent(const sf::Event& event, const sf::RenderWindow& window)
{
	if (event.type != sf::Event::MouseButtonPressed) return Action::None;
	if (event.mouseButton.button != sf::Mouse::Left) return Action::None;

	const sf::Vector2f p(static_cast<float>(event.mouseButton.x),
	                     static_cast<float>(event.mouseButton.y));

	if (_again.Contains(p)) return Action::PlayAgain;
	if (_menu.Contains(p))  return Action::MainMenu;
	return Action::None;
}

void GameOverScreen::Update(const sf::RenderWindow& window)
{
	const sf::Vector2f m(sf::Mouse::getPosition(window));
	_again.UpdateHover(m);
	_menu.UpdateHover(m);
}

void GameOverScreen::Draw(sf::RenderWindow& window)
{
	window.draw(_dim);
	window.draw(_panel);
	window.draw(_title);
	_again.Draw(window);
	_menu.Draw(window);
}
