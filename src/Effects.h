#ifndef _EFFECTS_H_
#define _EFFECTS_H_

#include <SFML/Graphics.hpp>
#include "Easing.h"
#include "GlobalDefines.h"

namespace game
{
	// An expanding, fading ring with a soft inner flash - drawn when a booster
	// detonates.
	class ShockwaveEffect
	{
	public:
		ShockwaveEffect(sf::Vector2f center, float max_radius,
		                sf::Color color = sf::Color(255, 225, 120),
		                float duration = 0.40f)
			: _center(center),
			_max_radius(max_radius),
			_color(color),
			_duration(MAX(0.0001f, duration))
		{}

		bool Alive() const { return _elapsed < _duration; }

		void Update(float dt) { _elapsed += dt; }

		void Draw(sf::RenderWindow& window) const
		{
			const float t = Clamp01(_elapsed / _duration);
			const float fade = 1.f - t;
			const float r = Lerp(0.f, _max_radius, EaseOutQuad(t));

			sf::CircleShape ring(r);
			ring.setOrigin(r, r);
			ring.setPosition(_center);
			ring.setFillColor(sf::Color::Transparent);
			ring.setOutlineThickness(6.f * fade + 1.f);
			sf::Color outline = _color;
			outline.a = static_cast<sf::Uint8>(220.f * fade);
			ring.setOutlineColor(outline);
			window.draw(ring);

			const float ir = r * 0.6f;
			sf::CircleShape flash(ir);
			flash.setOrigin(ir, ir);
			flash.setPosition(_center);
			sf::Color fill = _color;
			fill.a = static_cast<sf::Uint8>(90.f * fade);
			flash.setFillColor(fill);
			window.draw(flash);
		}

	private:
		sf::Vector2f	_center;
		float			_max_radius;
		sf::Color		_color;
		float			_duration;
		float			_elapsed{0.f};
	};
}

#endif // !_EFFECTS_H_
