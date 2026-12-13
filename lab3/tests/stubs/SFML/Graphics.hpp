#pragma once
#include <cstdint>
#include <optional>
#include <string>

namespace sf {
struct Vector2u {
	unsigned int x = 0, y = 0;
	Vector2u() = default;
	Vector2u(unsigned int a, unsigned int b) : x(a), y(b) {}
};
struct Vector2f {
	float x = 0, y = 0;
	Vector2f() = default;
	Vector2f(float a, float b) : x(a), y(b) {}
};

struct Color {
	std::uint8_t r = 0, g = 0, b = 0, a = 255;
	Color() = default;
	Color(std::uint8_t rr, std::uint8_t gg, std::uint8_t bb, std::uint8_t aa = 255) : r(rr), g(gg), b(bb), a(aa) {}
	static const Color Black, White, Red, Green, Blue, Yellow, Transparent;
};
inline const Color Color::Black{0, 0, 0, 255};
inline const Color Color::White{255, 255, 255, 255};
inline const Color Color::Red{255, 0, 0, 255};
inline const Color Color::Green{0, 255, 0, 255};
inline const Color Color::Blue{0, 0, 255, 255};
inline const Color Color::Yellow{255, 255, 0, 255};
inline const Color Color::Transparent{0, 0, 0, 0};

struct Keyboard {
	enum class Key {
		Unknown = -1,
		A, B, C, D, E, F, G, H, I, J, K, L, M, N, O, P, Q, R, S, T, U, V, W, X, Y, Z,
		Num0, Num1, Num2, Num3, Num4, Num5, Num6, Num7, Num8, Num9,
		Escape, Space, Enter, Tab,
		Left, Right, Up, Down,
		F1, F2, F3, F4, F5, F6, F7, F8, F9, F10, F11, F12
	};
};

struct Event {
	struct Closed {};
	struct KeyPressed { Keyboard::Key code = Keyboard::Key::Unknown; };
	bool closed = false;
	bool hasKey = false;
	KeyPressed keyData{};
	template <typename T> bool is() const { return false; }
	template <typename T> const T* getIf() const { return nullptr; }
};
template <> inline bool Event::is<Event::Closed>() const { return closed; }
template <> inline const Event::KeyPressed* Event::getIf<Event::KeyPressed>() const { return hasKey ? &keyData : nullptr; }

struct VideoMode {
	Vector2u size;
	explicit VideoMode(Vector2u s) : size(s) {}
};

struct Texture {
	bool loadFromFile(const std::string&) { return true; }
	Vector2u getSize() const { return {64, 64}; }
};

struct Font {
	bool openFromFile(const std::string&) { return true; }
};

struct Drawable {};
struct Sprite : Drawable {
	explicit Sprite(const Texture&) {}
	void setPosition(Vector2f) {}
	void setColor(Color) {}
	void setScale(Vector2f) {}
};
struct RectangleShape : Drawable {
	explicit RectangleShape(Vector2f) {}
	void setPosition(Vector2f) {}
	void setFillColor(Color) {}
	void setOutlineColor(Color) {}
	void setOutlineThickness(float) {}
};
struct CircleShape : Drawable {
	explicit CircleShape(float) {}
	void setPosition(Vector2f) {}
	void setFillColor(Color) {}
};
struct Text : Drawable {
	Text(const Font&, const std::string&, unsigned int = 30u) {}
	void setFillColor(Color) {}
	void setPosition(Vector2f) {}
};

struct RenderWindow {
	RenderWindow(VideoMode, const std::string&) {}
	bool isOpen() const { return false; }
	void close() {}
	void clear(Color = Color::Black) {}
	void draw(const Drawable&) {}
	void display() {}
	Vector2u getSize() const { return {800, 934}; }
	std::optional<Event> pollEvent() { return std::nullopt; }
};
}  // namespace sf
