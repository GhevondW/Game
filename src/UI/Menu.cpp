#include "Menu.h"
#include "GlobalDefines.h"

using namespace game;
using namespace game::ui;

namespace
{
	const sf::Color kButtonBase{ 76, 175, 128 };
	const sf::Color kButtonHover{ 104, 205, 156 };
	const sf::Color kQuitBase{ 198, 110, 110 };
	const sf::Color kQuitHover{ 224, 134, 134 };
	const sf::Color kTextDark{ 38, 70, 58 };
}

Menu::Menu(unsigned int width, unsigned int height)
	: _w(width), _h(height)
{
	const std::string path = std::string(R_PATH) + "font.ttf";
	_font.loadFromFile(path);

	const float cx = _w / 2.f;

	_title.setFont(_font);
	_title.setString("MATCH 3");
	_title.setCharacterSize(96);
	_title.setStyle(sf::Text::Bold);
	_title.setFillColor(kTextDark);
	{
		auto b = _title.getLocalBounds();
		_title.setOrigin(b.left + b.width / 2.f, b.top + b.height / 2.f);
		_title.setPosition(cx, _h * 0.27f);
	}

	const float bw = 320.f, bh = 78.f;
	const float bx = cx - bw / 2.f;

	_play  = Button(_font, "PLAY",        40, { bx, _h * 0.46f, bw, bh });
	_howto = Button(_font, "HOW TO PLAY", 34, { bx, _h * 0.58f, bw, bh });
	_quit  = Button(_font, "QUIT",        40, { bx, _h * 0.70f, bw, bh });

	_play.SetColors(kButtonBase, kButtonHover);
	_howto.SetColors(kButtonBase, kButtonHover);
	_quit.SetColors(kQuitBase, kQuitHover);

	// How-to-play panel.
	const float pw = _w * 0.84f, ph = _h * 0.60f;
	_panel.setSize({ pw, ph });
	_panel.setPosition(cx - pw / 2.f, _h * 0.16f);
	_panel.setFillColor(sf::Color(245, 252, 245, 245));
	_panel.setOutlineThickness(3.f);
	_panel.setOutlineColor(kButtonBase);

	_help_text.setFont(_font);
	_help_text.setCharacterSize(26);
	_help_text.setFillColor(kTextDark);
	_help_text.setString(
		"HOW TO PLAY\n\n"
		"- Left-click two neighbouring figures\n"
		"  to swap them.\n"
		"- Line up 3 or more of one colour to\n"
		"  clear them.\n"
		"- Match 4 in a row to create a line\n"
		"  booster.\n"
		"- Match a 2x2 square to create a\n"
		"  radial bomb.\n"
		"- Right-click a booster to detonate it.\n\n"
		"Clear all coloured goals before you\n"
		"run out of moves!");
	_help_text.setPosition(cx - pw / 2.f + 28.f, _h * 0.16f + 28.f);

	_back = Button(_font, "BACK", 34, { cx - 110.f, _h * 0.68f, 220.f, 64.f });
	_back.SetColors(kButtonBase, kButtonHover);
}

Menu::Action Menu::HandleEvent(const sf::Event& event, const sf::RenderWindow& window)
{
	if (event.type != sf::Event::MouseButtonPressed) return Action::None;
	if (event.mouseButton.button != sf::Mouse::Left) return Action::None;

	const sf::Vector2f p(static_cast<float>(event.mouseButton.x),
	                     static_cast<float>(event.mouseButton.y));

	if (_show_help) {
		if (_back.Contains(p)) _show_help = false;
		return Action::None;
	}

	if (_play.Contains(p)) return Action::Play;
	if (_quit.Contains(p)) return Action::Quit;
	if (_howto.Contains(p)) { _show_help = true; return Action::None; }

	return Action::None;
}

void Menu::Update(const sf::RenderWindow& window)
{
	const sf::Vector2f m(sf::Mouse::getPosition(window));
	if (_show_help) {
		_back.UpdateHover(m);
	}
	else {
		_play.UpdateHover(m);
		_howto.UpdateHover(m);
		_quit.UpdateHover(m);
	}
}

void Menu::Draw(sf::RenderWindow& window)
{
	if (_show_help) {
		window.draw(_panel);
		window.draw(_help_text);
		_back.Draw(window);
		return;
	}

	window.draw(_title);
	_play.Draw(window);
	_howto.Draw(window);
	_quit.Draw(window);
}
