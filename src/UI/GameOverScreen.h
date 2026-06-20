#ifndef _UI_GAME_OVER_SCREEN_H_
#define _UI_GAME_OVER_SCREEN_H_

#include <SFML/Graphics.hpp>
#include "Button.h"

namespace game { namespace ui {

	// The win/lose overlay drawn on top of the (frozen) board.
	class GameOverScreen
	{
	public:
		enum class Action { None, PlayAgain, MainMenu };

		GameOverScreen(unsigned int width, unsigned int height);

		void SetResult(bool won);
		Action HandleEvent(const sf::Event& event, const sf::RenderWindow& window);
		void Update(const sf::RenderWindow& window);
		void Draw(sf::RenderWindow& window);

	private:
		unsigned int		_w;
		unsigned int		_h;
		sf::Font			_font;
		sf::RectangleShape	_dim;
		sf::RectangleShape	_panel;
		sf::Text			_title;
		Button				_again;
		Button				_menu;
		bool				_won{ false };
	};

}} // namespace game::ui

#endif // !_UI_GAME_OVER_SCREEN_H_
