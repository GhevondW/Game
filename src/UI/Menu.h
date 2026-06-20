#ifndef _UI_MENU_H_
#define _UI_MENU_H_

#include <SFML/Graphics.hpp>
#include "Button.h"

namespace game { namespace ui {

	// The start menu: title, Play / How to Play / Quit, and a How-to-Play panel.
	class Menu
	{
	public:
		enum class Action { None, Play, Quit };

		Menu(unsigned int width, unsigned int height);

		Action HandleEvent(const sf::Event& event, const sf::RenderWindow& window);
		void Update(const sf::RenderWindow& window);   // refresh hover state
		void Draw(sf::RenderWindow& window);

	private:
		unsigned int	_w;
		unsigned int	_h;
		sf::Font		_font;
		sf::Text		_title;

		Button			_play;
		Button			_howto;
		Button			_quit;
		Button			_back;

		sf::RectangleShape	_panel;
		sf::Text			_help_text;
		bool				_show_help{ false };
	};

}} // namespace game::ui

#endif // !_UI_MENU_H_
