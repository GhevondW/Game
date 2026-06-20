#ifndef _UI_BUTTON_H_
#define _UI_BUTTON_H_

#include <SFML/Graphics.hpp>
#include <string>

namespace game { namespace ui {

	// A simple clickable, hover-highlighting rectangular button with a centred label.
	class Button
	{
	public:
		Button() = default;

		Button(const sf::Font& font, const std::string& label,
		       unsigned int char_size, sf::FloatRect rect)
			: _rect(rect)
		{
			_box.setPosition(rect.left, rect.top);
			_box.setSize({ rect.width, rect.height });
			_box.setFillColor(_base);
			_box.setOutlineThickness(2.f);
			_box.setOutlineColor(sf::Color(255, 255, 255, 170));

			_text.setFont(font);
			_text.setString(label);
			_text.setCharacterSize(char_size);
			_text.setFillColor(sf::Color::White);
			_text.setStyle(sf::Text::Bold);

			auto b = _text.getLocalBounds();
			_text.setOrigin(b.left + b.width / 2.f, b.top + b.height / 2.f);
			_text.setPosition(rect.left + rect.width / 2.f, rect.top + rect.height / 2.f);
		}

		void SetColors(sf::Color base, sf::Color hover)
		{
			_base = base;
			_hover = hover;
			_box.setFillColor(_base);
		}

		bool Contains(sf::Vector2f p) const { return _rect.contains(p); }

		void UpdateHover(sf::Vector2f mouse)
		{
			_hovered = _rect.contains(mouse);
			_box.setFillColor(_hovered ? _hover : _base);
		}

		void Draw(sf::RenderWindow& window) const
		{
			window.draw(_box);
			window.draw(_text);
		}

	private:
		sf::FloatRect		_rect{};
		sf::RectangleShape	_box{};
		sf::Text			_text{};
		bool				_hovered{ false };
		sf::Color			_base{ sf::Color(76, 175, 128) };
		sf::Color			_hover{ sf::Color(104, 205, 156) };
	};

}} // namespace game::ui

#endif // !_UI_BUTTON_H_
